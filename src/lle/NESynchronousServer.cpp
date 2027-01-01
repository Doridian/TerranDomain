#include "NESynchronousServer.h"

#include "ErrorSystem.h"
#include "NEPacket.h"
#include "FSFileSpec.h"
#include "NEMessageManager.h"
#include "NEMessages.h"
#include "NEPlayer.h"          // for its functions, which lle exports
#include "NERecordPlayback.h"
#include "TMTimer.h"
#include "TSScheduler.h"
#include "TSThread.h"
#include "UMath.h"
#include "UString.h"

#include <algorithm>
#include <float.h>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NESynchronousServer.cpp"), line, #condition)

// milliseconds
enum {
    kWaitTime = 3000,                   // and as often as
    kWaitRetries = 40,                  // this, then those who haven't answered are out
    kPingPeriod = 3000,
    kReconnectTime = 20000,
    kSendAhead = 50,                    // the ticks go out so much before their time
    kIntervalNotReduced = 350           // steps down end here
};

enum {
#ifdef PORT
    kReceiveBufferSize = NEPacket::kLargest,
#else
    kReceiveBufferSize = 0x200,
#endif
    kMaxTickSize = 0x240,               // what the clients' receive buffers hold
    kTickSizeMargin = 0x1c
};

#ifdef PORT
U32 NESynchronousServer::sMaxTickSize = kMaxTickSize;       // until there is a transport that takes more
#define MOST_IN_TICK sMaxTickSize
#else
#define MOST_IN_TICK kMaxTickSize
#endif

// What TuneForSlowNetwork does about the last tick next time
enum {
    kTuningNewTick = 0,
    kTuningWaiting = 1,
    kTuningLate = 2,                    // sent again for the first time
    kTuningVeryLate = 3,
    kTuningGivenUp = 4,
    kTuningAlwaysSlow = 5
};

NESynchronousServer::NESynchronousServer(unsigned char inMaxPlayers, U32 sendInterval,
                                         unsigned char physicsTicksPerCT, U32 maxPhysicsTicksPerSecond,
                                         U32 minPhysicsTicksPerSecond, float physicsTickRateTuning,
                                         U32 maxSendInterval, U32 sendIntervalStepUp, U32 sendIntervalStepDown,
                                         U32 currentCT, U32 currentPhysicsTick, UNCHANGED UWideString &name, bool publish,
                                         bool unknown13, U32 unknown14)
    : NESynchronousCommunications(currentCT)
{
    VERIFY(133, NEProtocol::GetCount() > 0);
    S32 theResult = NEProtocol::GetProtocol(0, mProtocol);
    VERIFY(135, theResult == keseOK);
    VERIFY(144, inMaxPlayers < knessPlayerSlotNotAvailable+1);
    mMaxPlayers = inMaxPlayers;
    mOriginalSendInterval = sendInterval;
    mOriginalPTsPerCT = physicsTicksPerCT;
    mPTsPerSecond = (unsigned char)(1000 / sendInterval * physicsTicksPerCT);
    mGameStartTime = 0;
    mCurrentCommunicationsTick = currentCT;
    mCurrentPhysicsTick = currentPhysicsTick;
    mGameState = kGameWaiting;
    mNumberOfPlayers = 0;
    mPTsPerCT = mOriginalPTsPerCT;
    mLastCTMessageID = 0xffffffff;
    mLastPingTime = 0;
    mPublish = publish;
    mName = name;
    mLowestRestartCT = 0xffffffff;
    mMaxPTsPerSecond = maxPhysicsTicksPerSecond;
    mMinPTsPerSecond = minPhysicsTicksPerSecond;
    mWaitMessageID = 0;
    mWaitMessageType = 0;
    mWaitTime = kWaitTime;
    mWaitRetries = kWaitRetries;
    mUnused200 = false;
    mReconnectsExpected = 0;
    mUnused1d0 = 1;
    mIsPinging = false;
    mSlowCPUCount = 0;
    mTuningState = kTuningNewTick;
    mUnansweredCount = 0;
    mResendCount = 0;
    mLateRounds = 0;
    mTimesAtMaxInterval = 0;
    mSlowestResponseTime = 0;
    mLateCount = 0;
    mLaggersWereReported = false;
    mReconnected = 0;
    mUnused205 = true;
    mProcessingSendToAllAndWait = false;
    mLaggingIsSerious = false;
    mIsOOS = false;
    mPTRateTuning = physicsTickRateTuning;
#ifdef PORT
    mHasFineTicks = false;
#endif
    mMessageManager = new NEMessageManager(this);
    mMessageManager->RegisterSlot(kNESlotServer);
    mNextChecksumCT = 40;
    mChecksumStep = 1;
    mUnused17c = 100;
    mApplicationStartTime = TMGetTime();
    mSendInterval = INFINITE;
    mMaxSendInterval = maxSendInterval;
    mSendIntervalStepUp = sendIntervalStepUp;
    mSendIntervalStepDown = sendIntervalStepDown;
    VERIFY(226, TSScheduler::CreateEvent(this->mInputAvailableEvent) == keseOK);
    VERIFY(229, TSScheduler::CreateEvent(this->mXferInputAvailableEvent) == keseOK);
    VERIFY(232, TSScheduler::CreateEvent(this->mXferAcceptEvent) == keseOK);
    VERIFY(235, TSScheduler::CreateEvent(this->mXferStuffWaitingToGoEvent) == keseOK);
    theResult = mProtocol->Publish("EEService", mName, kProtocolDatagrams, mInputAvailableEvent,
                                   mXferInputAvailableEvent, mXferAcceptEvent, mServer, mPublish, unknown13,
                                   unknown14);
    if (theResult != keseOK) {
        mGameWasPublished = false;
        mRecordPlayback = NULL;
    } else {
        mGameWasPublished = true;
        VERIFY(250, TSScheduler::CreateEvent(this->mChangeSendIntervalEvent) == keseOK);
        VERIFY(251, TSScheduler::CreateEvent(this->mMainThreadStartedEvent) == keseOK);
        VERIFY(252, TSScheduler::CreateEvent(this->mMainThreadExitEvent) == keseOK);
        VERIFY(253, TSScheduler::CreateEvent(this->mMainThreadFinishedEvent) == keseOK);
        VERIFY(254, TSScheduler::CreateEvent(this->mSendThreadStartedEvent) == keseOK);
        VERIFY(255, TSScheduler::CreateEvent(this->mSendThreadExitEvent) == keseOK);
        VERIFY(256, TSScheduler::CreateEvent(this->mSendThreadFinishedEvent) == keseOK);
        VERIFY(257, TSScheduler::CreateEvent(this->mSendThreadForceCTEvent) == keseOK);
        VERIFY(258, TSScheduler::CreateEvent(this->mStartGameEvent) == keseOK);
        VERIFY(259, TSScheduler::CreateEvent(this->mPauseGameEvent) == keseOK);
        VERIFY(260, TSScheduler::CreateEvent(this->mUnpauseGameEvent) == keseOK);
        VERIFY(261, TSScheduler::CreateEvent(this->mResumeMigratedGame) == keseOK);
        VERIFY(262, TSScheduler::CreateEvent(this->mStopGameEvent) == keseOK);
        VERIFY(263, TSScheduler::CreateEvent(this->mWaitForResponseEvent) == keseOK);
        VERIFY(264, TSScheduler::CreateEvent(this->mWaitForReconnectsEvent) == keseOK);
        VERIFY(265, TSScheduler::CreateEvent(this->mStartPingEvent) == keseOK);
        VERIFY(266, TSScheduler::CreateEvent(this->mStopPingEvent) == keseOK);
        VERIFY(267, TSScheduler::CreateEvent(this->mXferThreadStartedEvent) == keseOK);
        VERIFY(268, TSScheduler::CreateEvent(this->mXferThreadExitEvent) == keseOK);
        VERIFY(269, TSScheduler::CreateEvent(this->mXferThreadFinishedEvent) == keseOK);
        mRecordPlayback = new NERecordPlayback(RecordPlaybackCallback, this);
        VERIFY(273, this->mRecordPlayback != NULL);
        mRecordPlayback->PassMode();
        theResult = TSScheduler::CreateCriticalSection(mChecksumsLock);
        VERIFY(278, theResult == keseOK);
        VERIFY(281, TSScheduler::CreateCriticalSection(this->mSendToAllLock) == keseOK);
        VERIFY(284, TSScheduler::CreateCriticalSection(this->mPauseUnpauseLock) == keseOK);
        VERIFY(287, TSScheduler::CreateCriticalSection(this->mSendCommunicationsTickLock) == keseOK);
        VERIFY(290, TSScheduler::CreateCriticalSection(this->mIncomingPlayerInputsLock) == keseOK);
    }
}

NESynchronousServer::~NESynchronousServer()
{
    if (mGameWasPublished == true) {
        delete mRecordPlayback;
        TSScheduler::DestroyEvent(mChangeSendIntervalEvent);
        TSScheduler::DestroyEvent(mMainThreadStartedEvent);
        TSScheduler::DestroyEvent(mMainThreadExitEvent);
        TSScheduler::DestroyEvent(mMainThreadFinishedEvent);
        TSScheduler::DestroyEvent(mResumeMigratedGame);
        TSScheduler::DestroyEvent(mSendThreadStartedEvent);
        TSScheduler::DestroyEvent(mSendThreadExitEvent);
        TSScheduler::DestroyEvent(mSendThreadFinishedEvent);
        TSScheduler::DestroyEvent(mSendThreadForceCTEvent);
        TSScheduler::DestroyEvent(mStartGameEvent);
        TSScheduler::DestroyEvent(mPauseGameEvent);
        TSScheduler::DestroyEvent(mUnpauseGameEvent);
        TSScheduler::DestroyEvent(mStopGameEvent);
        TSScheduler::DestroyEvent(mWaitForResponseEvent);
        TSScheduler::DestroyEvent(mWaitForReconnectsEvent);
        TSScheduler::DestroyEvent(mXferThreadStartedEvent);
        TSScheduler::DestroyEvent(mXferThreadExitEvent);
        TSScheduler::DestroyEvent(mXferThreadFinishedEvent);
        TSScheduler::DestroyThread(mSendThread);
        TSScheduler::DestroyThread(mMainThread);
        TSScheduler::DestroyThread(mXferThread);
        TSScheduler::DestroyCriticalSection(mChecksumsLock);
        TSScheduler::DestroyCriticalSection(mIncomingPlayerInputsLock);
        TSScheduler::DestroyCriticalSection(mSendToAllLock);
        TSScheduler::DestroyCriticalSection(mPauseUnpauseLock);
        TSScheduler::DestroyCriticalSection(mSendCommunicationsTickLock);
    }
#ifdef PORT
    if (mGameWasPublished == true)                  // before the events that it sets
        mServer->Close();
#endif
    TSScheduler::DestroyEvent(mInputAvailableEvent);
    TSScheduler::DestroyEvent(mXferInputAvailableEvent);
    TSScheduler::DestroyEvent(mXferAcceptEvent);
    TSScheduler::DestroyEvent(mXferStuffWaitingToGoEvent);
    delete mMessageManager;
#ifndef PORT
    if (mGameWasPublished == true)
        mServer->Close();
#endif
}

void NESynchronousServer::AbortXfer(U32 xferID)
{
    mMessageManager->AbortXfer(xferID);
}

// everyone who hasn't answered a message
void NESynchronousServer::BootAllLaggers(U32 messageID)
{
    unsigned char count = 0;
    if (mGameState == kGameRunning) {
        mPauseGameEvent->Set();
        BeforePause();
        mUnpauseGameEvent->Set();
    }
    unsigned char *slots = new unsigned char[mMessageManager->mNumberOfSlots];
    unsigned char slot = mMessageManager->GetFirstUnanswered(messageID);
    if (slot != knessPlayerSlotNotAvailable) {
        slots[0] = slot;
        count = 1;
    }
    while ((slot = mMessageManager->GetNextUnanswered(slot, messageID)) != knessPlayerSlotNotAvailable)
        slots[count++] = slot;
    for (unsigned char i = 0; i < count; i++)
        BootPlayer(slots[i], true, false);
    if (slots != NULL)
        delete slots;
}

void NESynchronousServer::BootTheSlowestClientCPU()
{
    if (mIsMultiplayerSession == true) {
        unsigned char slot = GetSlowestClientCPU();
        if (slot != knessPlayerSlotNotAvailable && slot != kNESlotServer) {
            UnregisterSlot(slot);
            NEMRemovePlayer *message = new NEMRemovePlayer(slot, true, false, false);
            if (message != NULL)
                ProcessLocalUserInput(message, kNESlotAll);
        }
    }
}

void NESynchronousServer::BootTheSlowestResponder()
{
    if (mGameState == kGameRunning) {
        mPauseGameEvent->Set();
        BeforePause();
        mUnpauseGameEvent->Set();
    }
    unsigned char slot = mMessageManager->GetSlowestResponder();
    if (slot != knessPlayerSlotNotAvailable)
        BootPlayer(slot, true, false);
}

S32 NESynchronousServer::BroadcastMessage(NEMessage *message)
{
    unsigned char *payload;
    U32 size;
    S32 result = keseOK;
    message->ExportMessage(&payload, size);
    for (unsigned char i = 0; i < mMaxPlayers; i++) {
        if (IsPlayerThere(i)) {
            unsigned char slot = GetPlayerSlot(i);
            if (slot != knessPlayerSlotNotAvailable) {
                result = mServer->SendTo(slot, payload, size);
                if (result != keseOK)
                    break;
            }
        }
    }
    delete payload;
    return result;
}

U32 NESynchronousServer::GetMessageManagerCurrentMessageNumber()
{
    return mMessageManager->mNextMessageNumber;
}

unsigned char NESynchronousServer::GetSendToSlotForPlayer(unsigned char player)
{
    unsigned char slot = knessPlayerSlotNotAvailable;
    std::map<unsigned char, unsigned char>::iterator at = mSendToSlots.find(player);
    if (at != mSendToSlots.end())
        slot = at->second;
    return slot;
}

// in fact the last slot that ever told a time: the sums aren't compared
// (docs/BUGS.md)
unsigned char NESynchronousServer::GetSlowestClientCPU()
{
    std::map<unsigned char, NEPlayerTiming *>::iterator at;
    unsigned char slot = knessPlayerSlotNotAvailable;
#ifdef PORT
    U32 most = 0;
#endif
    for (at = mMessageManager->mTimings.begin(); at != mMessageManager->mTimings.end(); ++at) {
        U32 sum = 0;
        for (U32 i = 0; i < NEPlayerTiming::kPhysicsTickTimes; i++)
            sum += at->second->mPhysicsTickTimes[i];
#ifdef PORT
        if (sum > most) {
            most = sum;
            slot = at->first;
        }
#else
        if (sum > 0)
            slot = at->first;
#endif
    }
    return slot;
}

// When all have told a tick's checksum they're compared. Of two players the
// client is out of sync, of more those that aren't with the majority.
void NESynchronousServer::LogChecksumResponse(NEMWorldDatabaseChecksumResponse *response)
{
    std::multimap<U32, unsigned char>::iterator at;
    std::map<U32, U32>::iterator countAt;
    std::map<U32, U32> counts;
    U32 serversChecksum = 0;
    U32 most = 0;
    U32 mostChecksum = 0;
    U32 value = 0;
    U32 count = 0;
    unsigned char players = mNumHumanPlayers;
    mChecksumsLock->Enter();
    U32 tick = response->GetCommunicationsTick();
    U32 checksum = response->GetWorldDatabaseChecksum();
    unsigned char slot = response->GetOriginatingSlot();
    if (tick > 0 && players > 1) {
        std::map<U32, std::multimap<U32, unsigned char> >::iterator tickAt = mChecksums.find(tick);
        if (tickAt == mChecksums.end()) {
            mChecksums[tick].insert(std::make_pair(checksum, slot));
        } else {
            mChecksums[tick].insert(std::make_pair(checksum, slot));
            if (mChecksums[tick].size() == players) {
                for (at = mChecksums[tick].begin(); at != mChecksums[tick].end(); ++at) {
                    value = at->first;
                    count = counts[value];
                    counts[value] = count + 1;
                }
                if (counts.size() != 1) {
                    for (at = mChecksums[tick].begin(); at != mChecksums[tick].end(); ++at)
                        ;
                    if (mNumHumanPlayers == 2) {
                        for (at = mChecksums[tick].begin(); at != mChecksums[tick].end(); ++at) {
                            if (at->second != kNESlotServer)
                                mOutOfSyncSlots.push_back(at->second);
                        }
                    } else {
                        for (at = mChecksums[tick].begin(); at != mChecksums[tick].end(); ++at) {
                            if (at->second == kNESlotServer) {
                                serversChecksum = at->first;
                                break;
                            }
                        }
                        for (countAt = counts.begin(); countAt != counts.end(); ++countAt) {
                            if (countAt->second > most ||
                                (countAt->second == most && countAt->first == serversChecksum)) {
                                mostChecksum = countAt->first;
                                most = countAt->second;
                            }
                        }
                        for (at = mChecksums[tick].begin(); at != mChecksums[tick].end(); ++at) {
                            if (at->first != mostChecksum)
                                mOutOfSyncSlots.push_back(at->second);
                        }
                        if (mOutOfSyncSlots.size() > 1)
                            std::sort(mOutOfSyncSlots.begin(), mOutOfSyncSlots.end(),
                                      NESlotComesFirst(kNESlotServer));
                    }
                    mIsOOS = true;
                }
                mChecksums.erase(mChecksums.begin(), tickAt);
            }
        }
    }
    mChecksumsLock->Leave();
}

S32 NESynchronousServer::LogResponse(NEMessage *message)
{
    return mMessageManager->LogResponse(message);
}

void NESynchronousServer::PauseGame()
{
    mPauseUnpauseLock->Enter();
    NEMPauseGame *message = new NEMPauseGame(mCurrentCommunicationsTick);
    if (message != NULL) {
        message->SetOriginatingSlot(kNESlotServer);
        SendToAllAndWait(message, kWaitTime, kWaitRetries);
        message->Dereference();
    }
    mPauseUnpauseLock->Leave();
}

// An input keeps the originating slot that its sender wrote in it
void NESynchronousServer::ProcessCommunicationsTickResponse(NEMCommunicationsTickResponse *response)
{
#ifdef PORT
    // Asked again, a client sends the same answer again, with the same inputs
    bool isRepeated = mMessageManager->HasAnswered(response);
#endif
    for (U32 i = 0; i < response->GetNumberOfPlayerInputs(); i++) {
        NEMessage *message;
#ifdef PORT
        if (isRepeated)
            break;
#endif
        if (response->GetPlayerInput(i, message) == keseOK) {
            message->Reference();
#ifdef PORT
            message->SetOriginatingSlot(response->GetOriginatingSlot());
#endif
            mRecordPlayback->Process(message);
        }
    }
    mMessageManager->LogTimes(response->GetOriginatingSlot(), response->GetLastCommunicationsTickProcessed(),
                              response->GetAveragePhysicsTickTime());
    mMessageManager->LogResponse(response);
    response->Dereference();
}

S32 NESynchronousServer::ProcessLocalUserInput(NEMessage *message, unsigned char slot)
{
    if ((!mIsMultiplayerSession || !mIsGamePaused || message->GetCanSendWhilePaused() == true) &&
        message->GetIsAvailableToSend() == true) {
        message->SetOriginatingSlot(kNESlotServer);
        message->SetForSpecificSlot(slot);
        BeforeInput(message);
        mRecordPlayback->Process(message);
    } else {
        message->Dereference();
    }
    return keseOK;
}

S32 NESynchronousServer::ProcessLocalUserInput2(NEMessage *message)
{
    if (IsLoading() && message->GetType() != 0x7c && message->GetType() != 0x91) {
        message->Dereference();
    } else if (mGameState == kGamePaused && mIsMultiplayerSession && !message->GetIsAvailableToSend()) {
        message->Dereference();
    } else {
        message->SetOriginatingSlot(kNESlotServer);
        if (AcceptInput(message)) {
            mIncomingPlayerInputsLock->Enter();
            mIncomingPlayerInputs.push_back(message);
            mIncomingPlayerInputsLock->Leave();
        }
    }
    return keseOK;
}

void NESynchronousServer::ProcessPendingPlayerInputs()
{
    unsigned char buffer[kReceiveBufferSize];
    U32 received;
    U32 slot;
    if (mServer->ReceiveFrom(sizeof(buffer), buffer, received, slot) == keseOK) {
#ifdef PORT
        NEMessage *message = NEPacket::ConvertToMessage(buffer, received);
#else
        NEMessage *message = NEMessage::ConvertMemoryToMessage(buffer);
#endif
        if (message != NULL) {
            message->SetOriginatingSlot((unsigned char)slot);
            mRecordPlayback->Process(message);
        }
    }
}

void NESynchronousServer::ProcessPendingPlayerInputs2(NEMessage *inMessage)
{
    VERIFY(953, inMessage != NULL);
    switch (inMessage->GetType()) {
    case kNEMAddPlayerResponse:
    case kNEMStartGameResponse:
    case kNEMStopGameResponse:
        inMessage->Dereference();
        break;
    case kNEMClientConnectionRequest:
        if (mGameState == kGameWaiting) {
            mMessageManager->RegisterSlot(inMessage->GetOriginatingSlot());
            HandleMessage(inMessage);
        }
        break;
    case kNEMClientDisconnectionNotification:
        HandleMessage(inMessage);
        break;
    case kNEMCommunicationsTickResponse:
        ProcessCommunicationsTickResponse((NEMCommunicationsTickResponse *)inMessage);
        break;
    case kNEMPlayerConnectionCheckResponse:
        HandleMessage(inMessage);
        inMessage->Dereference();
        break;
    case kNEMWorldDatabaseChecksumResponse:
        LogChecksumResponse((NEMWorldDatabaseChecksumResponse *)inMessage);
        inMessage->Dereference();
        break;
    case kNEMPauseGameResponse:
    case kNEMUnPauseGameResponse:
        mMessageManager->LogResponse(inMessage);
        inMessage->Dereference();
        break;
    case kNEMClientReconnectionRequest:
        mSendCommunicationsTickLock->Enter();
        if (mReconnected < mReconnectsExpected && mGameState == kGameWaiting) {
            mMessageManager->RegisterSlot(inMessage->GetOriginatingSlot());
            U32 tick = ((NEMClientReconnectionRequest *)inMessage)->GetCurrentCT();
            if (tick < mLowestRestartCT) {
                mLowestRestartCT = tick;
                mRestartCT = tick;
            }
            U32 updateTime = GetNumberOfCTsProcessedInPhysics();     // not used
            GetCurrentCommunicationsTick();
            SendMessageTo(inMessage->GetOriginatingSlot(),
                          new NEMClientReconnectionRequestResponse(keseOK, inMessage->GetOriginatingSlot(),
                                                                   GetCurrentCommunicationsTick()),
                          true);
            HandleMessage(inMessage);
            inMessage->Dereference();
            mReconnected++;
            if (mReconnected == mReconnectsExpected) {
                mNumHumanPlayers = (unsigned char)(mReconnected + 1);
                mResumeMigratedGame->Set();
            }
        } else {
            inMessage->Dereference();
        }
        mSendCommunicationsTickLock->Leave();
        break;
    default:
        if (AcceptInput(inMessage)) {
            mIncomingPlayerInputsLock->Enter();
            mIncomingPlayerInputs.push_back(inMessage);
            mIncomingPlayerInputsLock->Leave();
        }
        break;
    }
}

void NESynchronousServer::RecordPlaybackCallback(NEMessage *message, void *inThisPointer)
{
    VERIFY(1099, inThisPointer != NULL);
    if (message->GetOriginatingSlot() == kNESlotServer)
        ((NESynchronousServer *)inThisPointer)->ProcessLocalUserInput2(message);
    else
        ((NESynchronousServer *)inThisPointer)->ProcessPendingPlayerInputs2(message);
}

void NESynchronousServer::RegisterSlot(unsigned char slot)
{
    mMessageManager->RegisterSlot(slot);
}

void NESynchronousServer::RemovePlayer(unsigned char slot, bool)
{
    for (unsigned char i = 0; i < mMaxPlayers; i++) {
        if (IsPlayerThere(i) && slot == GetPlayerSlot(i)) {
            NEMRemovePlayer *message = new NEMRemovePlayer(i, false, false, false);
            if (message != NULL)
                ProcessLocalUserInput(message, kNESlotAll);
        }
    }
}

void NESynchronousServer::RemovePlayerFromGameInProgress(unsigned char slot, bool wasBooted, bool isOOS,
                                                         bool isExiting)
{
    unsigned char player = kNESlotServer;
    if (slot != kNESlotServer) {
        for (player = 1; player < mMaxPlayers; player++) {
            GetPlayerSlot(player);
            if (IsPlayerThere(player) && GetPlayerSlot(player) == slot)
                goto found;
        }
        return;
found:
        if (player != kNESlotServer && wasBooted == true) {
            UnregisterSlot(slot);
            mNumHumanPlayers--;
        }
    }
    NEMRemovePlayer *message = new NEMRemovePlayer(player, wasBooted, isOOS, isExiting);
    if (message != NULL)
        ProcessLocalUserInput(message, kNESlotAll);
}

S32 NESynchronousServer::SearchForGame(bool start)
{
    UString service("EEService");
    UString game("Anything");
    return mProtocol->SearchForGame(game, service, start);
}

void NESynchronousServer::SendCommunicationsTick(bool generateChecksum, bool tune)
{
    unsigned char physicsTicks;
    mSendCommunicationsTickLock->Enter();
    mSendToAllLock->Enter();
    if (mIsOOS || !tune || TuneServer() == true) {
        if (!mProcessingSendToAllAndWait && mSendToAllAndWaitQueue.size() > 0) {
            mSendToAllAndWaitQueue.front().mMessage->SetSendToAllAndWaitMessageID(mCurrentCommunicationsTick);
            mMessageManager->SendToAllAndWait(mSendToAllAndWaitQueue.front().mMessage,
                                              mSendToAllAndWaitQueue.front().mWaitTime,
                                              mSendToAllAndWaitQueue.front().mRetries);
            mSendToAllAndWaitQueue.front().mMessage->GetMessageLabel();
            mSendToAllAndWaitQueue.front().mMessage->Dereference();
            mSendToAllAndWaitQueue.erase(mSendToAllAndWaitQueue.begin());
            mProcessingSendToAllAndWait = true;
        }
        if (mGameState != kGameRunning) {
            if (mGameState == kGamePaused || mProcessingSendToAllAndWait == true)
                physicsTicks = 0;
            else
                physicsTicks = 0xff;
            if (mIsPinging == true && TMGetTime() - mLastPingTime > kPingPeriod) {
                mLastPingTime = TMGetTime();
                NEMPlayerConnectionCheck *check = new NEMPlayerConnectionCheck(mLastPingTime);
                ProcessLocalUserInput(check, kNESlotAll);
            }
        } else if (!mIsOOS && !mProcessingSendToAllAndWait && !(IsWaiting() && mIsMultiplayerSession == true)) {
            mCurrentPhysicsTick += mPTsPerCT;
            physicsTicks = mPTsPerCT;
        } else {
            physicsTicks = 0;
        }
        NEMCommunicationsTick *message =
            new NEMCommunicationsTick(mCurrentCommunicationsTick, physicsTicks, mPTsPerSecond,
                                      ((generateChecksum && physicsTicks > 0) || mIsOOS) && mIsMultiplayerSession,
                                      mIsOOS);
        if (message != NULL) {
            U32 size = message->ExportSize();
            if (!mProcessingSendToAllAndWait) {
                mIncomingPlayerInputsLock->Enter();
                while (mIncomingPlayerInputs.size() > 0) {
                    NEMessage *input = mIncomingPlayerInputs.front();
                    if (input->ExportSize() + size + kTickSizeMargin >= MOST_IN_TICK)
                        break;
                    mIncomingPlayerInputs.pop_front();
                    message->AddPlayerInput(input);
                    size += input->ExportSize();
                }
                mIncomingPlayerInputsLock->Leave();
            }
            message->SetOriginatingSlot(kNESlotServer);
            mLastCTMessageID = mMessageManager->SendToAll(message, true);
            mCurrentCommunicationsTick++;
            message->Dereference();
            if (mIsOOS) {
                BeforePause();
                for (U32 i = 0; i < mOutOfSyncSlots.size(); i++)
                    RemovePlayerFromGameInProgress(mOutOfSyncSlots[i], true, true, false);
                mNumHumanPlayers = mNumHumanPlayers - mOutOfSyncSlots.size();
                mIsOOS = false;
                mOutOfSyncSlots.clear();
            }
        }
    } else {
        NEMServerIsAlive *message = new NEMServerIsAlive;
        message->SetOriginatingSlot(kNESlotServer);
        mMessageManager->SendToAll(message, false);
        message->Dereference();
    }
    mSendToAllLock->Leave();
    mSendCommunicationsTickLock->Leave();
}

S32 NESynchronousServer::SendMessageTo(unsigned char slot, NEMessage *message, bool isGuaranteed)
{
    return mMessageManager->SendTo(message, slot, isGuaranteed);
}

S32 NESynchronousServer::SendMessageToAll(NEMessage *message, bool isGuaranteed)
{
    return mMessageManager->SendToAll(message, isGuaranteed);
}

U32 NESynchronousServer::SendToAllAndWait(NEMessage *message, U32 waitTime, U32 retries)
{
    mSendToAllLock->Enter();
    message->GetMessageLabel();
    message->Reference();
    NEPendingMessage pending;
    pending.mMessage = message;
    pending.mWaitTime = waitTime;
    pending.mRetries = retries;
    mSendToAllAndWaitQueue.push_back(pending);
    mSendToAllLock->Leave();
    return 0;
}

void NESynchronousServer::SetMessageManagerLowestCTs(U32 tick)
{
    mMessageManager->SetLowestCTs(tick);
}

void NESynchronousServer::SetMessageManagerCurrentMessageNumber(U32 number)
{
    mMessageManager->mNextMessageNumber = number;
}

void NESynchronousServer::StartThreads()
{
    if (mGameWasPublished == true) {
        VERIFY(1579, TSScheduler::CreateThread(this->mMainThread, NESynchronousServer::Main, this) == keseOK);
        VERIFY(1580, TSScheduler::CreateThread(this->mSendThread, NESynchronousServer::Send, this) == keseOK);
        VERIFY(1581, TSScheduler::CreateThread(this->mXferThread, NESynchronousServer::Xfer, this) == keseOK);
        mMainThread->SetPriority(THREAD_PRIORITY_TIME_CRITICAL);
        mSendThread->SetPriority(THREAD_PRIORITY_TIME_CRITICAL);
        mMainThreadStartedEvent->Wait(INFINITE);
        mSendThreadStartedEvent->Wait(INFINITE);
        mXferThreadStartedEvent->Wait(INFINITE);
        mMainThread->SetName(UString("CommMain"));
        mSendThread->SetName(UString("CommSend"));
        mXferThread->SetName(UString("CommXfer"));
    }
}

void NESynchronousServer::StopThreads()
{
    if (mGameWasPublished == true) {
        mSendThreadExitEvent->Set();
        mSendThreadFinishedEvent->Wait(INFINITE);
        mMainThreadExitEvent->Set();
        mMainThreadFinishedEvent->Wait(INFINITE);
        mXferThreadExitEvent->Set();
        mXferThreadFinishedEvent->Wait(INFINITE);
    }
}

// as many physics ticks a second as the slowest machine can do
bool NESynchronousServer::TuneForSlowCPU()
{
    GetCurrentCommunicationsTick();
    mMessageManager->GetLowestCTProcessed();
    unsigned short time = mMessageManager->GetSlowestPhysicsTickTime();
    if (time == 0)
        time = 1;
    mPTsPerSecond = (unsigned char)(S32)(1000.0f / (time * mPTRateTuning));
#ifdef PORT
    // the original cuts 300, for a fast machine, to a byte first and has 44
    if (mHasFineTicks && 1000.0f / (time * mPTRateTuning) > mMaxPTsPerSecond)
        mPTsPerSecond = (unsigned char)min(mMaxPTsPerSecond + 1, 255u);     // over it, as below
#endif
    if (mPTsPerSecond > mMaxPTsPerSecond) {
        mPTsPerSecond = (unsigned char)mMaxPTsPerSecond;
        if (mSlowCPUCount < 1)
            mSlowCPUCount = 0;
        else
            mSlowCPUCount--;
    } else if (mPTsPerSecond <= mMinPTsPerSecond) {
        mPTsPerSecond = (unsigned char)mMinPTsPerSecond;
        mSlowCPUCount += 2;
    }
    if (mSlowCPUCount >= 15) {
        mSlowCPUCount = 0;
        if (GetSlowestClientCPU() != knessPlayerSlotNotAvailable)
            mLaggers.push_back(GetSlowestClientCPU());
    }
    UpdatePTsPerCT();
    return true;
}

// The next tick waits until everyone has answered the last one: false while
// someone hasn't. The interval follows the slowest one's response time.
bool NESynchronousServer::TuneForSlowNetwork()
{
    bool canSend = true;
    bool hasLaggers = false;
    unsigned char slot;
    if (mSendInterval < 500)
        mSendIntervalStepDown = 10;
    else if (mSendInterval < 1000)
        mSendIntervalStepDown = 20;
    else
        mSendIntervalStepDown = 100;
    switch (mTuningState) {
    case kTuningAlwaysSlow:
        mTuningState = kTuningNewTick;
        if (mLateRounds < 2 && mGameState != kGameWaiting && mGameState != kGameClosed) {
            mLaggingIsSerious = true;
        } else {
            BootTheSlowestResponder();
            SetSendInterval(mOriginalSendInterval);
            mLateRounds = 0;
        }
        canSend = false;
        break;
    case kTuningGivenUp:
        mTuningState = kTuningNewTick;
        if (mLateRounds < 2 && mGameState != kGameWaiting && mGameState != kGameClosed) {
            mLaggingIsSerious = true;
        } else {
            BootAllLaggers(mLastCTMessageID);
            SetSendInterval(mOriginalSendInterval);
            SetSendInterval(mOriginalSendInterval);
            mLateRounds = 0;
        }
        canSend = false;
        break;
    case kTuningVeryLate:
        if (mMessageManager->CountUnanswered(mLastCTMessageID) > 0) {
            if (mResendCount % 3 == 0) {
                mLaggingIsSerious = true;
                mMessageManager->Resend(mLastCTMessageID);
            }
            mResendCount++;
            canSend = false;
            if (mResendCount >= 11) {
                mResendCount = 0;
                mTuningState = kTuningGivenUp;
            }
            if (mSendInterval + mSendIntervalStepUp <= mMaxSendInterval) {
                mTimesAtMaxInterval++;
                SetSendInterval(mMaxSendInterval);
                UpdatePTsPerCT();
            }
            goto report;
        } else {
            mResendCount = 0;
            mTuningState = kTuningNewTick;
            mLateRounds = 0;
        }
        break;
    case kTuningLate:
        if (mMessageManager->CountUnanswered(mLastCTMessageID) > 0) {
            mMessageManager->Resend(mLastCTMessageID);
            mResendCount++;
            canSend = false;
            mTuningState = kTuningVeryLate;
        } else {
            mResendCount = 0;
            mTuningState = kTuningNewTick;
            mLateRounds = 0;
        }
        break;
    case kTuningNewTick:
        mTuningState = kTuningWaiting;
        if (++mLateRounds == 2) {
            canSend = false;
            break;
        }
    case kTuningWaiting:
        if (mMessageManager->CountUnanswered(mLastCTMessageID) > 0) {
            canSend = false;
            mUnansweredCount++;
            mLateCount++;
            if (mUnansweredCount >= 2) {
                mUnansweredCount = 0;
                mTuningState = kTuningLate;
            }
        } else {
            mUnansweredCount = 0;
            mSlowestResponseTime = mMessageManager->GetSlowestResponseTime();
            if (mSlowestResponseTime > mSendInterval) {
                if (mSlowestResponseTime + mSendIntervalStepUp > mMaxSendInterval) {
                    if (mTimesAtMaxInterval >= 20) {
                        mTuningState = kTuningAlwaysSlow;
                        mTimesAtMaxInterval = 0;
                    } else {
                        mTimesAtMaxInterval++;
                        SetSendInterval(mMaxSendInterval);
                        UpdatePTsPerCT();
                        hasLaggers = true;
                    }
                } else {
                    SetSendInterval(mSlowestResponseTime + mSendIntervalStepUp);
                    UpdatePTsPerCT();
                }
            } else if (mLateCount >= 10) {
                if (mSendInterval + mSendIntervalStepUp > mMaxSendInterval) {
                    mTuningState = kTuningAlwaysSlow;
                } else {
                    SetSendInterval(mSendInterval + mSendIntervalStepUp);
                    UpdatePTsPerCT();
                    hasLaggers = true;
                }
            } else if (mSendInterval - mSendIntervalStepDown > kIntervalNotReduced) {
                if (mTimesAtMaxInterval > 0)
                    mTimesAtMaxInterval--;
                SetSendInterval(mSendInterval - mSendIntervalStepDown);
                UpdatePTsPerCT();
            }
            mLateCount = 0;
            if (!hasLaggers)
                break;
report:
            slot = mMessageManager->GetFirstUnanswered(mLastCTMessageID);
            if (slot != knessPlayerSlotNotAvailable)
                mLaggers.push_back(slot);
            while ((slot = mMessageManager->GetNextUnanswered(slot, mLastCTMessageID)) !=
                   knessPlayerSlotNotAvailable)
                mLaggers.push_back(slot);
        }
        break;
    }
    return canSend;
}

bool NESynchronousServer::TuneServer()
{
    bool canSend = TuneForSlowNetwork();
    if (!canSend)
        mMessageManager->mIsWaitingForAll = true;
    if (mGameState == kGameRunning) {
        if (canSend == true)
            canSend = TuneForSlowCPU();
        else
            TuneForSlowCPU();
    }
    if (mLaggers.size() != 0) {
        OnLaggers(mLaggers, mLaggingIsSerious);
        mLaggersWereReported = true;
        mLaggers.clear();
        mLaggingIsSerious = false;
    } else if (mLaggersWereReported) {
        OnLaggers(mLaggers, mLaggingIsSerious);
        mLaggersWereReported = false;
        mLaggingIsSerious = false;
    }
    return canSend;
}

void NESynchronousServer::UnregisterSlot(unsigned char slot)
{
    if (slot != kNESlotServer && slot != kNESlotAll)
        mMessageManager->UnregisterSlot(slot);
}

void NESynchronousServer::UnpauseGame()
{
    mPauseUnpauseLock->Enter();
    NEMUnPauseGame *message = new NEMUnPauseGame(mCurrentCommunicationsTick);
    if (message != NULL) {
        message->SetOriginatingSlot(kNESlotServer);
        SendToAllAndWait(message, kWaitTime, kWaitRetries);
        message->Dereference();
    }
    mPauseUnpauseLock->Leave();
}

S32 NESynchronousServer::XferFileToClient(FSFileSpec &file, U32 fileID, unsigned char slot, U32 &xferID,
                                          bool isUnknown)
{
    S32 result = mMessageManager->QueueXfer(file, fileID, slot, xferID, isUnknown);
    if (result == keseOK)
        mXferStuffWaitingToGoEvent->Set();
    return result;
}

// What Main waits for besides its events
enum {
    kWaitingForNothing = 0,
    kWaitingForResponses = 1,
    kWaitingForReconnects = 2
};

U32 NESynchronousServer::Main(void *inServerObject)
{
    NESynchronousServer *server = (NESynchronousServer *)inServerObject;
    U32 oldSendInterval = INFINITE;
    bool isExiting = false;
    U32 waitEnd = 0;
    bool checkNow = false;
    U32 waitingFor = kWaitingForNothing;
    U32 retries = 0;
    VERIFY(2198, inServerObject != NULL);
    server->mMainThreadStartedEvent->Set();
    UMSetFloatingPointPrecision(_PC_53);
    void *events[11];
    events[0] = *server->mStartGameEvent;
    events[1] = *server->mPauseGameEvent;
    events[2] = *server->mStopGameEvent;
    events[3] = *server->mMainThreadExitEvent;
    events[4] = *server->mInputAvailableEvent;
    events[5] = *server->mWaitForResponseEvent;
    events[6] = *server->mWaitForReconnectsEvent;
    events[7] = *server->mXferInputAvailableEvent;
    events[8] = *server->mXferAcceptEvent;
    events[9] = *server->mResumeMigratedGame;
    events[10] = *server->mUnpauseGameEvent;
    server->mGameState = kGameWaiting;
    server->SetSendInterval(server->mOriginalSendInterval);
    U32 timeout = INFINITE;
    do {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        U32 which = WaitForMultipleObjects(11, events, FALSE, timeout);
        switch (which) {
        case WAIT_OBJECT_0:
            server->mStartGameEvent->Clear();
            server->mGameState = kGameRunning;
            server->SetSendInterval(server->mOriginalSendInterval);
            if (waitingFor == kWaitingForReconnects) {
                timeout = INFINITE;
                waitingFor = kWaitingForNothing;
            }
            break;
        case WAIT_OBJECT_0 + 1:
            server->mPauseGameEvent->Clear();
            if (waitingFor != kWaitingForReconnects && server->mGameState == kGameRunning) {
                server->mGameState = kGamePaused;
                server->mIsGamePaused = true;
            }
            break;
        case WAIT_OBJECT_0 + 2:
            server->mStopGameEvent->Clear();
            if (waitingFor != kWaitingForReconnects) {
                NEMStopGame *message = new NEMStopGame;
                if (message != NULL) {
                    message->SetOriginatingSlot(kNESlotServer);
                    server->mMessageManager->SendToAll(message, true);
                    message->Dereference();
                    server->mGameState = kGameWaiting;
                    server->SetSendInterval(INFINITE);
                }
            }
            break;
        case WAIT_OBJECT_0 + 3:
            server->mMainThreadExitEvent->Clear();
            if (waitingFor != kWaitingForReconnects)
                isExiting = true;
            break;
        case WAIT_OBJECT_0 + 4:
            server->mInputAvailableEvent->Clear();
            server->ProcessPendingPlayerInputs();
            if (waitingFor == kWaitingForResponses)
                checkNow = true;
            if (waitingFor == kWaitingForReconnects && TMGetTime() > waitEnd)
                server->OnReconnectTimeout();
            break;
        case WAIT_OBJECT_0 + 5:
            server->mWaitForResponseEvent->Clear();
            oldSendInterval = server->mSendInterval;
            if (server->mIsMultiplayerSession)
                server->SetSendInterval(kWaitTime);
            timeout = oldSendInterval;
            waitEnd = TMGetTime() + server->mWaitTime;
            retries = 0;
            waitingFor = kWaitingForResponses;
            break;
        case WAIT_OBJECT_0 + 6:
            server->mWaitForReconnectsEvent->Clear();
            timeout = 1000;
            waitEnd = TMGetTime() + kReconnectTime;
            waitingFor = kWaitingForReconnects;
            break;
        case WAIT_OBJECT_0 + 7:
            server->mXferInputAvailableEvent->Clear();
            break;
        case WAIT_OBJECT_0 + 8: {
            server->mXferAcceptEvent->Clear();
            NEConnection *connection;
            server->mProtocol->AcceptForXfer(server->mServer, connection);
            break;
        }
        case WAIT_OBJECT_0 + 9: {
            server->mResumeMigratedGame->Clear();
            server->mReconnectsExpected = 0;
            U32 now = TMGetTime();
            if (now < waitEnd && waitEnd - now > 3500)
                waitEnd = now + 3000;
            break;
        }
        case WAIT_OBJECT_0 + 10:
            server->mUnpauseGameEvent->Clear();
            if (waitingFor != kWaitingForReconnects && server->mGameState == kGamePaused) {
                server->mIsGamePaused = false;
                server->mGameState = kGameRunning;
            }
            break;
        case WAIT_TIMEOUT:
            checkNow = true;
            break;
        case WAIT_FAILED:
            GetLastError();
            VERIFY(2249, "::WaitForMultipleObjects failed" != NULL);
            break;
        }
        if (checkNow == true) {
            switch (waitingFor) {
            case kWaitingForResponses:
                if (server->mMessageManager->CountUnanswered(server->mWaitMessageID) == 0) {
                    server->mSendToAllLock->Enter();
                    switch (server->mWaitMessageType) {
                    case kNEMPauseGame:
                        if (server->mGameState != kGamePaused)
                            server->mPauseGameEvent->Set();
                        break;
                    case kNEMUnPauseGame:
                        if (server->mGameState == kGamePaused)
                            server->mUnpauseGameEvent->Set();
                        break;
                    }
                    server->mProcessingSendToAllAndWait = false;
                    server->SetSendInterval(oldSendInterval);
                    server->mSendToAllLock->Leave();
                    timeout = INFINITE;
                    waitingFor = kWaitingForNothing;
                } else if (TMGetTime() > waitEnd) {
                    retries++;
                    if (retries >= server->mWaitRetries) {
                        server->BootAllLaggers(server->mWaitMessageID);
                        server->SetSendInterval(server->mOriginalSendInterval);
                        timeout = INFINITE;
                    } else {
                        server->mMessageManager->Resend(server->mWaitMessageID);
                        waitEnd = TMGetTime() + server->mWaitTime;
                    }
                }
                break;
            case kWaitingForReconnects:
                if (TMGetTime() > waitEnd)
                    server->OnReconnectTimeout();
                break;
            }
            checkNow = false;
        }
    } while (!isExiting);
    server->GetCurrentCommunicationsTick();
    server->mMainThreadFinishedEvent->Set();
    return 0;
}

U32 NESynchronousServer::Send(void *inServerObject)
{
    static U32 sStartTime = TMGetTime();        // never read
    NESynchronousServer *server = (NESynchronousServer *)inServerObject;
    VERIFY(2642, inServerObject != NULL);
    S32 timeout;
    S32 interval;
    interval = server->mSendInterval;
    timeout = interval;
    if (timeout != INFINITE) {
        timeout = interval - kSendAhead;
        if (timeout < 0)
            timeout = 1;
    }
    U32 lastTime = TMGetTime();
    server->mSendThreadStartedEvent->Set();
    UMSetFloatingPointPrecision(_PC_53);
    void *events[3];
    events[0] = *server->mChangeSendIntervalEvent;
    events[1] = *server->mSendThreadExitEvent;
    events[2] = *server->mSendThreadForceCTEvent;
    for (;;) {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        U32 which = WaitForMultipleObjects(3, events, FALSE, timeout);
        U32 now = TMGetTime();
        S32 left = lastTime - now + interval;
        switch (which) {
        case WAIT_FAILED:
            GetLastError();
            break;
        case WAIT_TIMEOUT:
            if (server->mCurrentCommunicationsTick >= server->mNextChecksumCT) {
                server->SendCommunicationsTick(true, true);
                server->mNextChecksumCT += server->mChecksumStep;
            } else {
                server->SendCommunicationsTick(false, true);
            }
            timeout = INFINITE;
            if (interval != INFINITE) {
                timeout = left + interval - kSendAhead;
                if (timeout < 0)
                    timeout = 1;
            }
            lastTime = now + left;
            break;
        case WAIT_OBJECT_0 + 2:
            server->mSendThreadForceCTEvent->Clear();
            server->SendCommunicationsTick(false, true);
            server->mMessageManager->mIsWaitingForAll = false;
            timeout = interval;
            if (timeout == INFINITE) {
                timeout = INFINITE;
            } else {
                timeout = interval - kSendAhead;
                if (timeout < 0)
                    timeout = 1;
            }
            lastTime = now;
            break;
        case WAIT_OBJECT_0:
            server->mChangeSendIntervalEvent->Clear();
            interval = server->mSendInterval;
            timeout = interval;
            if (timeout != INFINITE) {
                timeout = interval - kSendAhead;
                if (timeout < 0)
                    timeout = 1;
            }
            lastTime = now;
            break;
        case WAIT_OBJECT_0 + 1:
            server->mSendThreadExitEvent->Clear();
            server->mSendThreadFinishedEvent->Set();
            return 0;
        }
    }
}

U32 NESynchronousServer::Xfer(void *inServerObject)
{
    NESynchronousServer *server = (NESynchronousServer *)inServerObject;
    bool isExiting = false;
    bool isAnyLeft = false;
    VERIFY(2819, inServerObject != NULL);
    U32 timeout = INFINITE;
    server->mXferThreadStartedEvent->Set();
    UMSetFloatingPointPrecision(_PC_53);
    void *events[2];
    events[0] = *server->mXferThreadExitEvent;
    events[1] = *server->mXferStuffWaitingToGoEvent;
    do {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        switch (WaitForMultipleObjects(2, events, FALSE, timeout)) {
        case WAIT_OBJECT_0:
            server->mXferThreadExitEvent->Clear();
            isExiting = true;
            break;
        case WAIT_OBJECT_0 + 1:
            server->mXferStuffWaitingToGoEvent->Clear();
            isAnyLeft = true;
#ifdef PORT
            timeout = 1;                // the transport lets nobody send more than there is room for
#else
            timeout = 500;
#endif
            break;
        case WAIT_TIMEOUT:
            if (isAnyLeft) {
                isAnyLeft = server->mMessageManager->ProcessXfers();
                if (!isAnyLeft)
                    timeout = INFINITE;
            }
            Sleep(1);
            break;
        case WAIT_FAILED:
            GetLastError();
            break;
        }
    } while (!isExiting);
    server->mXferThreadFinishedEvent->Set();
    return 0;
}
