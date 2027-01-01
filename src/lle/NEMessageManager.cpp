#include "NEMessageManager.h"

#include "ErrorSystem.h"
#include "NEMessages.h"
#include "NESynchronousServer.h"
#include "TMTimer.h"
#include "TSScheduler.h"
#include "UString.h"

#include <string.h>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NEMessageManager.cpp"), line, #condition)

enum {
    kXferPieceSize = 1024,
    kXferStatusPeriod = 2000,           // milliseconds
    kXferMaxRetries = 1000
};

NEMessageManager::NEMessageManager(NESynchronousServer *server)
{
    mServer = server;
    for (U32 i = 0; i < kSentMessages; i++) {
        mSentMessages[i].mMessage = NULL;
        mSentMessages[i].mTimeSent = 0;
        mSentMessages[i].mUnanswered = 0;
    }
    mCurrentMessage = mSentMessages;
    mMessagesLock = NULL;
    mXfersLock = NULL;
    mNextMessageNumber = 0;
    mUnused4e0 = kSentMessages;
    mNumberOfSlots = 0;
    mIsWaitingForAll = false;
    mNextXferID = 1;
    S32 theResult = TSScheduler::CreateCriticalSection(mMessagesLock);
    VERIFY(62, theResult == keseOK);
    theResult = TSScheduler::CreateCriticalSection(mXfersLock);
    VERIFY(66, theResult == keseOK);
}

// the files that are still queued leak
NEMessageManager::~NEMessageManager()
{
    TSScheduler::DestroyCriticalSection(mMessagesLock);
    TSScheduler::DestroyCriticalSection(mXfersLock);
    for (U32 i = 0; i < kSentMessages; i++) {
        if (mSentMessages[i].mMessage != NULL)
            mSentMessages[i].mMessage->Dereference();
    }
    for (std::map<unsigned char, std::deque<NEXferFile *> *>::iterator xfer = mXfers.begin();
         xfer != mXfers.end(); ++xfer)
        delete xfer->second;
    mXfers.clear();
    for (std::map<unsigned char, NEPlayerTiming *>::iterator timing = mTimings.begin();
         timing != mTimings.end(); ++timing)
        delete timing->second;
    mTimings.clear();
}

void NEMessageManager::AbortXfer(U32 xferID)
{
    std::map<unsigned char, std::deque<NEXferFile *> *>::iterator at;
    bool isFound = false;
    mXfersLock->Enter();
    for (at = mXfers.begin(); at != mXfers.end() && !isFound; ++at) {
        if (at->second->size() > 0) {
            for (U32 i = 0; i < at->second->size() && !isFound; i++) {
                NEXferFile *file = (*at->second)[i];
                if (file->mXferID == xferID) {
                    file->mIsAborted = true;
                    isFound = true;
                }
            }
        }
    }
    mXfersLock->Leave();
}

S32 NEMessageManager::QueueXfer(const FSFileSpec &file, U32 fileID, unsigned char slot, U32 &xferID, bool isUnknown)
{
    S32 result;
    mXfersLock->Enter();
    std::map<unsigned char, std::deque<NEXferFile *> *>::iterator at = mXfers.find(slot);
    if (at != mXfers.end()) {
        NEXferFile *xfer = new NEXferFile(file, slot, isUnknown);
        xferID = mNextXferID++;
        xfer->mXferID = xferID;
        xfer->mFileID = fileID;
        at->second->push_back(xfer);
        result = keseOK;
    } else {
        result = kErrorNotFound;
    }
    mXfersLock->Leave();
    return result;
}

unsigned short NEMessageManager::GetSlowestPhysicsTickTime()
{
    std::map<unsigned char, NEPlayerTiming *>::iterator at;
    unsigned short slowest = 0;
    for (at = mTimings.begin(); at != mTimings.end(); ++at) {
        if (at->second->mPhysicsTickTime > slowest)
            slowest = at->second->mPhysicsTickTime;
    }
    return slowest;
}

U32 NEMessageManager::GetSlowestResponseTime()
{
    std::map<unsigned char, NEPlayerTiming *>::iterator at;
    U32 slowest = 0;
    for (at = mTimings.begin(); at != mTimings.end(); ++at) {
        if (at->second->mAverageResponseTime > slowest)
            slowest = at->second->mAverageResponseTime;
    }
    return slowest;
}

U32 NEMessageManager::GetLowestCTProcessed()
{
    std::map<unsigned char, NEPlayerTiming *>::iterator at;
    U32 lowest = kNotConnected;
    for (at = mTimings.begin(); at != mTimings.end(); ++at) {
        if (at->second->mLastCTProcessed < lowest)
            lowest = at->second->mLastCTProcessed;
    }
    return lowest;
}

NESentMessage *NEMessageManager::FindMessage(U32 number)
{
    NESentMessage *message = NULL;
    if (number < mNextMessageNumber && mNextMessageNumber - number <= kSentMessages) {
        U32 index = (mCurrentMessage - mSentMessages - mNextMessageNumber + number + 1 + kSentMessages) %
                    kSentMessages;
        message = &mSentMessages[index];
    }
    return message;
}

unsigned char NEMessageManager::GetSlowestResponder()
{
    std::map<unsigned char, NEPlayerTiming *>::iterator at;
    U32 slowest = 0;
    unsigned char slot = knessPlayerSlotNotAvailable;
    for (at = mTimings.begin(); at != mTimings.end(); ++at) {
        if (at->second->mAverageResponseTime > slowest) {
            slot = at->first;
            slowest = at->second->mAverageResponseTime;
        }
    }
    return slot;
}

void NEMessageManager::ProcessLocally(NEMessage *message)
{
    NEMessage *response;
    switch (message->GetType()) {
    case kNEMCommunicationsTick: {
        U32 tick = ((NEMCommunicationsTick *)message)->GetCurrentCommunicationsTick();
        if (mServer->GetLastTickReceived() == kNotConnected || tick > mServer->GetLastTickReceived()) {
            LogTimes(kNESlotServer, mServer->GetNumberOfCTsProcessedInPhysics() + 1,
                     mServer->GetAveragePhysicsUpdateTime());
            mServer->HandleMessage(message);
            mServer->SetLastTickReceived(tick);
        }
        response = new NEMCommunicationsTickResponse(
            mServer->GetNumberOfCTsProcessedInPhysics(),
            ((NEMCommunicationsTick *)message)->GetCurrentCommunicationsTick(),
            mServer->GetAveragePhysicsUpdateTime());
        response->SetOriginatingSlot(kNESlotServer);
        LogResponse(response);
        response->Dereference();
        break;
    }
    case kNEMPauseGame:
        response = new NEMPauseGameResponse(((NEMPauseGame *)message)->GetUniqueID());
        response->SetOriginatingSlot(kNESlotServer);
        LogResponse(response);
        response->Dereference();
        break;
    case kNEMUnPauseGame:
        response = new NEMUnPauseGameResponse(((NEMUnPauseGame *)message)->GetUniqueID());
        response->SetOriginatingSlot(kNESlotServer);
        LogResponse(response);
        response->Dereference();
        break;
    case kNEMServerIsAlive:
        break;
    default:
        mServer->HandleMessage(message);
        break;
    }
}

#ifdef PORT
bool NEMessageManager::HasAnswered(NEMessage *response)
{
    bool hasAnswered = false;
    mMessagesLock->Enter();
    for (U32 i = 0; i < kSentMessages; i++) {
        NEMessage *sent = mSentMessages[i].mMessage;
        if (sent == NULL || !sent->IsResponse(response))
            continue;
        std::map<unsigned char, bool>::iterator at = mSentMessages[i].mAnswered.find(response->GetOriginatingSlot());
        hasAnswered = at == mSentMessages[i].mAnswered.end() || at->second;
        break;
    }
    mMessagesLock->Leave();
    return hasAnswered;
}
#endif

S32 NEMessageManager::LogResponse(NEMessage *message)
{
    mMessagesLock->Enter();
    unsigned char slot = message->GetOriginatingSlot();
    for (U32 i = 0; i < kSentMessages; i++) {
        NEMessage *sent = mSentMessages[i].mMessage;
        if (sent != NULL && sent->IsResponse(message)) {
            std::map<unsigned char, bool>::iterator at = mSentMessages[i].mAnswered.find(slot);
            if (at != mSentMessages[i].mAnswered.end() && at->second != true) {
                at->second = true;
                mSentMessages[i].mUnanswered--;
                if (mIsWaitingForAll == true && mSentMessages[i].mUnanswered == 0)
                    mServer->ForceNextCT();
                break;
            }
        }
    }
    mMessagesLock->Leave();
    return keseOK;
}

void NEMessageManager::LogTimes(unsigned char slot, U32 lastCTProcessed, unsigned short physicsTickTime)
{
    U32 sum = 0;
    std::map<unsigned char, NEPlayerTiming *>::iterator at = mTimings.find(slot);
    if (at != mTimings.end()) {
        if (at->second->mLastResponseTime == &at->second->mResponseTimes[NEPlayerTiming::kResponseTimes - 1]) {
            at->second->mLastResponseTime = at->second->mResponseTimes;
            for (U32 i = 0; i < NEPlayerTiming::kResponseTimes; i++)
                sum += at->second->mResponseTimes[i];
            at->second->mAverageResponseTime = sum / NEPlayerTiming::kResponseTimes;
        } else {
            at->second->mLastResponseTime++;
        }
        if (at->second->mLastPhysicsTickTime ==
            &at->second->mPhysicsTickTimes[NEPlayerTiming::kPhysicsTickTimes - 1])
            at->second->mLastPhysicsTickTime = at->second->mPhysicsTickTimes;
        else
            at->second->mLastPhysicsTickTime++;
        // timed by the last tick, whichever tick this answers
        NESentMessage *message = FindMessage(mServer->mLastCTMessageID);
        if (message != NULL) {
            if (slot == kNESlotServer)
                *at->second->mLastResponseTime = 0;
            else
                *at->second->mLastResponseTime = TMGetTime() - message->mTimeSent;
            *at->second->mLastPhysicsTickTime = physicsTickTime;
        }
        at->second->mLastCTProcessed = lastCTProcessed;
        at->second->mPhysicsTickTime = physicsTickTime;
    }
}

unsigned char NEMessageManager::CountUnanswered(U32 number)
{
    unsigned char result = 0;
    std::map<unsigned char, bool>::iterator at;
    unsigned char unanswered = 0;
    NESentMessage *message = FindMessage(number);
    if (message != NULL) {
        for (at = message->mAnswered.begin(); at != message->mAnswered.end(); ++at) {
            if (at->second == false)
                unanswered++;
        }
        result = message->mUnanswered;
        if (result != unanswered) {
            message->mUnanswered = unanswered;
            result = unanswered;
        }
    }
    return result;
}

// Every payload that's made here is lost: ExportMessage makes its own.
bool NEMessageManager::ProcessXfers()
{
    std::map<unsigned char, std::deque<NEXferFile *> *>::iterator at;
    bool isAnyLeft = false;
    mXfersLock->Enter();
    for (at = mXfers.begin(); at != mXfers.end(); ++at) {
        if (at->second->size() > 0) {
            unsigned char data[kXferPieceSize];
            unsigned char id;
            unsigned char percentDone;
            U32 size;
            unsigned char *payload;
            NEMXferMessage *message;
            isAnyLeft = true;
            NEXferFile *file = at->second->front();
            if (file->mIsAborted) {
                id = kXferAborted;
                size = 0;
                message = new NEMXferMessage(id, NULL, size);
#ifndef PORT                                    // lost: ExportMessage makes one itself
                payload = new unsigned char[message->ExportSize()];
#endif
                message->ExportMessage(&payload, size);
                message->Dereference();
                mServer->mServer->XferSendTo(file->mSlot, payload, size);
                delete[] payload;
                percentDone = 100;
                id = kXferWasAborted;
                mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
                file->mFile.Close();
                at->second->pop_front();
                delete file;
            } else {
                switch (file->mState) {
                case 0:
                    if (file->mFile.GetIsOpen())
                        file->mFile.Close();
                    if (file->mFile.Open(kfsaRead) == keseOK) {
                        file->mState = 1;
                        file->mSent = 0;
                        file->mFile.GetLength(file->mLength);
                        id = kXferHeader;
                        memcpy(data, &file->mXferID, sizeof(file->mXferID));
                        memcpy(data + 4, &file->mFileID, sizeof(file->mFileID));
                        size = strlen(file->mFile.GetFile()) + 1;
                        memcpy(data + 8, (const char *)file->mFile.GetFile(), size);
                        size += 8;
                        message = new NEMXferMessage(id, data, size);
#ifndef PORT                                    // lost: ExportMessage makes one itself
                        payload = new unsigned char[message->ExportSize()];
#endif
                        message->ExportMessage(&payload, size);
                        S32 result = mServer->mServer->XferSendTo(file->mSlot, payload, size);
                        message->Dereference();
                        delete[] payload;
                        if (result == keseOK) {
                            percentDone = 0;
                            id = kXferStarted;
                            mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
                        } else {
                            if (file->mRetries++ >= kXferMaxRetries)
                                file->mIsAborted = true;
                            file->mState = 0;
                        }
                    } else {
#ifdef PORT                                     // the original tells nobody
                        percentDone = 100;
                        id = kXferReadFailed;
                        mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
#endif
                        at->second->pop_front();
                        delete file;
                    }
                    break;
                case 1:
                    if (file->mFile.Read(data, sizeof(data), size) == keseOK) {
                        U32 read = size;
                        file->mSent += read;
                        id = kXferData;
                        message = new NEMXferMessage(id, data, size);
#ifndef PORT                                    // lost: ExportMessage makes one itself
                        payload = new unsigned char[message->ExportSize()];
#endif
                        message->ExportMessage(&payload, size);
                        message->Dereference();
                        if (mServer->mServer->XferSendTo(file->mSlot, payload, size) == keseOK) {
                            delete[] payload;
                            if (read < sizeof(data)) {
                                size = 0;
                                id = kXferEnd;
                                message = new NEMXferMessage(id, NULL, size);
#ifndef PORT                                    // lost: ExportMessage makes one itself
                                payload = new unsigned char[message->ExportSize()];
#endif
                                message->ExportMessage(&payload, size);
                                message->Dereference();
                                mServer->mServer->XferSendTo(file->mSlot, payload, size);
                                delete[] payload;
                                percentDone = 100;
                                id = kXferDone;
                                mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
                                file->mFile.Close();
                                at->second->pop_front();
                                delete file;
                            } else if (TMGetTime() - file->mLastStatusTime > kXferStatusPeriod) {
                                file->mLastStatusTime = TMGetTime();
                                percentDone = (unsigned char)((KEPT)file->mSent / (KEPT)file->mLength * 100.0f);
                                if (percentDone > 100)
                                    percentDone = 100;
                                id = kXferRunning;
                                mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
                            }
                        } else {
                            delete[] payload;
                            size = 0;
                            id = kXferEnd;
#ifdef PORT
                            id = kXferAborted;              // the end would say that it's whole
#endif
                            message = new NEMXferMessage(id, NULL, size);
#ifndef PORT                                    // lost: ExportMessage makes one itself
                            payload = new unsigned char[message->ExportSize()];
#endif
                            message->ExportMessage(&payload, size);
                            message->Dereference();
                            mServer->mServer->XferSendTo(file->mSlot, payload, size);
                            delete[] payload;
                            percentDone = 100;
                            id = kXferReadFailed;
                            mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
                            file->mFile.Close();
                            at->second->pop_front();
                            delete file;
                        }
                    } else {
                        id = kXferEnd;
#ifdef PORT
                            id = kXferAborted;              // the end would say that it's whole
#endif
                        size = 0;
                        message = new NEMXferMessage(id, NULL, size);
#ifndef PORT                                    // lost: ExportMessage makes one itself
                        payload = new unsigned char[message->ExportSize()];
#endif
                        message->ExportMessage(&payload, size);
                        message->Dereference();
                        mServer->mServer->XferSendTo(file->mSlot, payload, size);
                        delete[] payload;
                        percentDone = 100;
                        id = kXferReadFailed;
                        mServer->OnXferStatus(file->mSlot, percentDone, file->mXferID, id);
                        file->mFile.Close();
                        at->second->pop_front();
                        delete file;
                    }
                    break;
                }
            }
        }
    }
    mXfersLock->Leave();
    return isAnyLeft;
}

S32 NEMessageManager::RegisterSlot(unsigned char slot)
{
    S32 result = kErrorNative;          // not a good one: the slot is there
    std::map<unsigned char, bool>::iterator at = mSentMessages[0].mAnswered.find(slot);
    if (at == mSentMessages[0].mAnswered.end()) {
        for (U32 i = 0; i < kSentMessages; i++)
            mSentMessages[i].mAnswered.insert(std::pair<const unsigned char, bool>(slot, false));

        NEPlayerTiming *timing = new NEPlayerTiming;
        for (U32 j = 0; j < NEPlayerTiming::kResponseTimes; j++)
            timing->mResponseTimes[j] = 0;
        for (U32 k = 0; k < NEPlayerTiming::kPhysicsTickTimes; k++)
            timing->mPhysicsTickTimes[k] = 0;
        timing->mLastResponseTime = &timing->mResponseTimes[NEPlayerTiming::kResponseTimes - 1];
        timing->mLastPhysicsTickTime = &timing->mPhysicsTickTimes[NEPlayerTiming::kPhysicsTickTimes - 1];
        timing->mLastCTProcessed = kNotConnected;
        timing->mPhysicsTickTime = 0;
        timing->mAverageResponseTime = 0;
        mTimings.insert(std::pair<const unsigned char, NEPlayerTiming *>(slot, timing));

        mXfersLock->Enter();
        mXfers.insert(std::pair<const unsigned char, std::deque<NEXferFile *> *>(slot,
                                                                                 new std::deque<NEXferFile *>));
        mXfersLock->Leave();
        mNumberOfSlots++;
        result = keseOK;
    }
    return result;
}

S32 NEMessageManager::Resend(U32 number)
{
    std::map<unsigned char, bool>::iterator at;
    S32 result = -1;
    NESentMessage *message = FindMessage(number);
    if (message != NULL) {
        for (at = message->mAnswered.begin(); at != message->mAnswered.end(); ++at) {
            if (at->second == false)
                mServer->SendMessageTo(at->first, message->mMessage, false);
        }
        result = keseOK;
    }
    return result;
}

U32 NEMessageManager::SendToAll(NEMessage *message, bool isGuaranteed)
{
    std::map<unsigned char, bool>::iterator at;
    U32 number = 0xffffffff;
    if (mNumberOfSlots > 0) {
        if (isGuaranteed)
            number = Store(message, kNESlotAll, isGuaranteed);
        for (at = mCurrentMessage->mAnswered.begin(); at != mCurrentMessage->mAnswered.end(); ++at) {
            if (at->first != kNESlotServer) {
                unsigned char *payload;
                U32 size;
                message->ExportMessage(&payload, size);
                mServer->mServer->SendTo(at->first, payload, size);
                delete payload;
            }
        }
        ProcessLocally(message);
    } else {
        message->Dereference();
    }
    return number;
}

U32 NEMessageManager::SendTo(NEMessage *message, unsigned char slot, bool isGuaranteed)
{
    unsigned char *payload;
    U32 size;
    U32 result = 0xffffffff;
    std::map<unsigned char, bool>::iterator at = mCurrentMessage->mAnswered.find(slot);
    if (at != mCurrentMessage->mAnswered.end()) {
        if (slot == kNESlotServer) {
            ProcessLocally(message);
            result = Store(message, slot, isGuaranteed);
        } else {
            message->ExportMessage(&payload, size);
            result = mServer->mServer->SendTo(slot, payload, size);
            delete payload;
            if (result == keseOK)
                result = Store(message, slot, isGuaranteed);
        }
    }
    return result;
}

U32 NEMessageManager::SendToAllAndWait(NEMessage *message, U32 waitTime, U32 retries)
{
    U32 number = SendToAll(message, true);
    if (number != 0xffffffff) {
        mServer->mWaitMessageID = number;
        mServer->mWaitMessageType = message->GetType();
        mServer->mWaitTime = waitTime;
        mServer->mWaitRetries = retries;
        mIsWaitingForAll = true;
        mServer->mWaitForResponseEvent->Set();
    }
    return number;
}

void NEMessageManager::SetLowestCTs(U32 tick)
{
    std::map<unsigned char, NEPlayerTiming *>::iterator at;
    for (at = mTimings.begin(); at != mTimings.end(); ++at)
        at->second->mLastCTProcessed = tick;
}

U32 NEMessageManager::Store(NEMessage *message, unsigned char slot, bool isGuaranteed)
{
    std::map<unsigned char, bool>::iterator at;
    mMessagesLock->Enter();
    if (mCurrentMessage == &mSentMessages[kSentMessages - 1])
        mCurrentMessage = mSentMessages;
    else
        mCurrentMessage++;
    if (mCurrentMessage->mMessage != NULL)
        mCurrentMessage->mMessage->Dereference();
    message->Reference();
    mCurrentMessage->mMessage = message;
    for (at = mCurrentMessage->mAnswered.begin(); at != mCurrentMessage->mAnswered.end(); ++at) {
        at->second = slot == kNESlotAll && isGuaranteed == true ? false : true;
    }
    if (isGuaranteed == true) {
        if (slot != kNESlotAll) {
            at = mCurrentMessage->mAnswered.find(slot);
            at->second = false;
            mCurrentMessage->mUnanswered = 1;
        } else {
            mCurrentMessage->mUnanswered = mNumberOfSlots;
        }
        mCurrentMessage->mTimeSent = TMGetTime();
    } else {
        mCurrentMessage->mUnanswered = 0;
        mCurrentMessage->mTimeSent = 0;
    }
    U32 number = mNextMessageNumber++;
    mMessagesLock->Leave();
    return number;
}

void NEMessageManager::UnregisterSlot(unsigned char slot)
{
    std::map<unsigned char, bool>::iterator at = mSentMessages[0].mAnswered.find(slot);
    if (at != mSentMessages[0].mAnswered.end()) {
        for (U32 i = 0; i < kSentMessages; i++) {
            at = mSentMessages[i].mAnswered.find(slot);
            if (at != mSentMessages[i].mAnswered.end()) {
                if (at->second == false && mSentMessages[i].mUnanswered != 0)
                    mSentMessages[i].mUnanswered--;
                mSentMessages[i].mAnswered.erase(at);
            }
        }
        std::map<unsigned char, NEPlayerTiming *>::iterator timing = mTimings.find(slot);
        if (timing != mTimings.end()) {
            delete timing->second;
            mTimings.erase(timing);
        }
        mNumberOfSlots--;
        mServer->ResetClientConnection(slot);
    }
}

unsigned char NEMessageManager::GetFirstUnanswered(U32 number)
{
    std::map<unsigned char, bool>::iterator at;
    unsigned char slot = knessPlayerSlotNotAvailable;
    NESentMessage *message = FindMessage(number);
    if (message != NULL) {
        at = message->mAnswered.begin();
        while (at->second == true && at != message->mAnswered.end())
            ++at;
        if (at != message->mAnswered.end())
            slot = at->first;
    }
    return slot;
}

unsigned char NEMessageManager::GetNextUnanswered(unsigned char slot, U32 number)
{
    std::map<unsigned char, bool>::iterator at;
    unsigned char next = knessPlayerSlotNotAvailable;
    NESentMessage *message = FindMessage(number);
    if (message != NULL) {
        at = message->mAnswered.find(slot);
        do {
            ++at;
        } while (at->second == true && at != message->mAnswered.end());
        if (at != message->mAnswered.end())
            next = at->first;
    }
    return next;
}
