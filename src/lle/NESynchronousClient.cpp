#include "NESynchronousClient.h"

#include "../common/Fixes.h"
#include "ErrorSystem.h"
#include "NEPacket.h"
#include "FSFileSpec.h"
#include "NELagLossSimulator.h"
#include "NEMessages.h"
#include "NERecordPlayback.h"
#include "TMTimer.h"
#include "TSScheduler.h"
#include "TSThread.h"
#include "UMath.h"
#include "UString.h"

#include <float.h>
#include <string.h>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("Network Engine\\NESynchronousClient.cpp"), line, #condition)

// milliseconds
enum {
    kThrottlePeriod = 1000,
    kThrottleMaximum = 10,              // inputs in a period
    kConnectionRequestTimeout = 10000,
    kConnectionRetryTimeout = 5000,
    kSilenceStep = 10000,
    kSilenceMaximum = 75000             // then the server is lost
};

#ifdef PORT
enum { kReceiveBufferSize = NEPacket::kLargest };
#else
enum { kReceiveBufferSize = 0x240 };
#endif

#ifdef PORT
// The server adds it to a tick only if the tick has room for it (its kTickSizeMargin)
enum { kLargestInput = NEPacket::kLargest - 100 };

// A name in the game's folder, and nothing that leads out of it
static bool IsPlainFileName(const char *name, U32 size)
{
    if ((S32)size <= 0 || memchr(name, 0, size) == NULL || name[0] == 0 || name[0] == '.')
        return false;
    for (; *name != 0; name++) {
        if ((unsigned char)*name < ' ' || strchr("/\\:*?\"<>|", *name) != NULL)
            return false;
    }
    return true;
}
#endif

NESynchronousClient::NESynchronousClient()
{
    VERIFY(37, NEProtocol::GetCount() > 0);
    S32 theResult = NEProtocol::GetProtocol(0, mProtocol);
    VERIFY(39, theResult == keseOK);
    mMySendToSlot = knessPlayerSlotNotAvailable;
    mCurrentCommunicationsTick = 0;
    mCurrentPhysicsTick = 0;
    mConnection = NULL;
    mXferConnection = NULL;
    mThrottleStart = 0;
    mThrottledInputs = 0;
    mLastSendToAllAndWaitMessageID = 0;
    mLastResponse = NULL;
    mMaxNumConnectionTrys = 1;
    mNumConnectionTrys = 0;
    mStartConnectMessage = NULL;
    VERIFY(56, TSScheduler::CreateEvent(this->mIncomingMessageAvailableEvent) == keseOK);
    VERIFY(57, TSScheduler::CreateEvent(this->mMainThreadExitEvent) == keseOK);
    VERIFY(58, TSScheduler::CreateEvent(this->mMainThreadStartedEvent) == keseOK);
    VERIFY(59, TSScheduler::CreateEvent(this->mMainThreadFinishedEvent) == keseOK);
    VERIFY(60, TSScheduler::CreateEvent(this->mMainThreadStartConnectEvent) == keseOK);
    VERIFY(61, TSScheduler::CreateEvent(this->mMainThreadEndConnectEvent) == keseOK);
    VERIFY(62, TSScheduler::CreateEvent(this->mIncomingPacketAvailableEvent) == keseOK);
    VERIFY(63, TSScheduler::CreateEvent(this->mXferIncomingAvailableEvent) == keseOK);
    VERIFY(64, TSScheduler::CreateEvent(this->mReceiveThreadCanGoEvent) == keseOK);
    VERIFY(65, TSScheduler::CreateEvent(this->mReceiveThreadExitEvent) == keseOK);
    VERIFY(66, TSScheduler::CreateEvent(this->mReceiveThreadStartedEvent) == keseOK);
    VERIFY(67, TSScheduler::CreateEvent(this->mReceiveThreadFinishedEvent) == keseOK);
    VERIFY(70, TSScheduler::CreateCriticalSection(this->mIncomingMessagesLock) == keseOK);
    VERIFY(71, TSScheduler::CreateCriticalSection(this->mOutgoingMessagesLock) == keseOK);
    mLagLossSimulator = new NELagLossSimulator(LagReceiveLossCallback, LagSendLossCallback, this);
    VERIFY(75, this->mLagLossSimulator != NULL);
    mLagLossSimulator->DisableLag();
    mLagLossSimulator->DisableReceiveLoss();
    mLagLossSimulator->DisableSendLoss();
    mRecordPlayback = new NERecordPlayback(RecordPlaybackCallback, this);
    VERIFY(82, this->mRecordPlayback != NULL);
    mRecordPlayback->PassMode();
    mReceiveThreadCanGoEvent->Set();
}

NESynchronousClient::~NESynchronousClient()
{
    if (mLastResponse != NULL)
        mLastResponse->Dereference();
#ifdef PORT
    // The original leaves them open, and their plug-in's thread sets events that are deleted below (docs/BUGS.md, lle:10052461)
    if (mXferConnection != NULL)
        mXferConnection->Close();
    if (mConnection != NULL)
        mConnection->Close();
#endif
    SearchForGame(false);
    TSScheduler::DestroyThread(mReceiveThread);
    TSScheduler::DestroyThread(mMainThread);
    delete mRecordPlayback;
    delete mLagLossSimulator;
    TSScheduler::DestroyEvent(mIncomingMessageAvailableEvent);
    TSScheduler::DestroyEvent(mMainThreadExitEvent);
    TSScheduler::DestroyEvent(mMainThreadStartedEvent);
    TSScheduler::DestroyEvent(mMainThreadFinishedEvent);
    TSScheduler::DestroyEvent(mMainThreadStartConnectEvent);
    TSScheduler::DestroyEvent(mMainThreadEndConnectEvent);
    TSScheduler::DestroyEvent(mIncomingPacketAvailableEvent);
    TSScheduler::DestroyEvent(mXferIncomingAvailableEvent);
    TSScheduler::DestroyEvent(mReceiveThreadCanGoEvent);
    TSScheduler::DestroyEvent(mReceiveThreadExitEvent);
    TSScheduler::DestroyEvent(mReceiveThreadStartedEvent);
    TSScheduler::DestroyEvent(mReceiveThreadFinishedEvent);
    TSScheduler::DestroyCriticalSection(mIncomingMessagesLock);
    TSScheduler::DestroyCriticalSection(mOutgoingMessagesLock);
}

S32 NESynchronousClient::Connect(const UString &address, const UString &service, const UWideString &name)
{
    return mProtocol->Connect(address, service, name, kProtocolDatagrams, mIncomingPacketAvailableEvent,
                              mConnection, GetConnectArgument());
}

// says that it isn't open even when it worked
S32 NESynchronousClient::ConnectForXfer()
{
#ifdef PORT
    mIsXferNew = true;
#endif
    if (mConnection != NULL)
        mProtocol->ConnectForXfer((const NEConnection *&)mConnection, kProtocolStream, mXferIncomingAvailableEvent, mXferConnection);
    return kErrorNotOpen;
}

S32 NESynchronousClient::Disconnect()
{
    S32 result = kErrorNotRunning;
    if (mConnection != NULL) {
        result = mConnection->Close();
        mConnection = NULL;
    }
    DisconnectFromXfer();
    return result;
}

S32 NESynchronousClient::DisconnectFromXfer()
{
    S32 result = kErrorNotRunning;
    if (mXferConnection != NULL) {
        result = mXferConnection->Close();
        mXferConnection = NULL;
    }
    return result;
}

S32 NESynchronousClient::GetDetectedGame(U32 index, UString &address, UString &service, UWideString &name)
{
    return mProtocol->GetDetectedGame(index, address, service, name);
}

void NESynchronousClient::LagReceiveLossCallback(NEMessage *message, void *inThisPointer)
{
    VERIFY(258, inThisPointer != NULL);
    ((NESynchronousClient *)inThisPointer)->mRecordPlayback->Process(message);
}

S32 NESynchronousClient::LagSendLossCallback(NEMessage *message, void *inThisPointer)
{
    NESynchronousClient *client = (NESynchronousClient *)inThisPointer;
    unsigned char *thePayload = NULL;
    U32 thePayloadSize;
    S32 result = keseOK;
    VERIFY(283, inThisPointer != NULL);
    if (client->mRecordPlayback->GetMode() == knerpmPlaying) {
        message->Dereference();
        return keseOK;
    }
    message->ExportMessage(&thePayload, thePayloadSize);
    VERIFY(295, thePayload != NULL && thePayloadSize > 0);
    if (client->mConnection != NULL)
        result = client->mConnection->Send(thePayload, thePayloadSize);
    delete thePayload;
    message->Dereference();
    return result;
}

U32 NESynchronousClient::Main(void *inClientObject)
{
    NESynchronousClient *client = (NESynchronousClient *)inClientObject;
    U32 timeToWait = INFINITE;
    bool isRunning = true;
    VERIFY(340, inClientObject != NULL);
    client->mMainThreadStartedEvent->Set();
    UMSetFloatingPointPrecision(_PC_53);
    void *events[4];
    events[0] = *client->mIncomingMessageAvailableEvent;
    events[1] = *client->mMainThreadExitEvent;
    events[2] = *client->mMainThreadStartConnectEvent;
    events[3] = *client->mMainThreadEndConnectEvent;
    while (isRunning) {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        switch (WaitForMultipleObjects(4, events, FALSE, timeToWait)) {
        case WAIT_OBJECT_0:
            client->mIncomingMessageAvailableEvent->Clear();
            client->mIncomingMessagesLock->Enter();
            while (client->mIncomingMessages.size() > 0) {
                NEMessage *message = client->mIncomingMessages.front();
                client->mIncomingMessages.pop_front();
                if (client->mConnection == NULL)
                    message->Dereference();
                else
                    client->mLagLossSimulator->Process(message);
            }
            client->mIncomingMessagesLock->Leave();
            client->mReceiveThreadCanGoEvent->Set();
            break;
        case WAIT_OBJECT_0 + 1:
            client->mMainThreadExitEvent->Clear();
            isRunning = false;
            break;
        case WAIT_OBJECT_0 + 2:
            client->mMainThreadStartConnectEvent->Clear();
            timeToWait = kConnectionRequestTimeout;
            break;
        case WAIT_OBJECT_0 + 3:
            client->mMainThreadEndConnectEvent->Clear();
            client->OnConnect(kConnectEnded);
            timeToWait = INFINITE;
            break;
        case WAIT_TIMEOUT:
            client->mNumConnectionTrys++;
            if (client->mNumConnectionTrys < client->mMaxNumConnectionTrys) {
                client->mStartConnectMessage->Reference();
                timeToWait = kConnectionRetryTimeout;
                client->ProcessLocalUserInput(client->mStartConnectMessage, kNESlotAll);
            } else {
                client->mMaxNumConnectionTrys = 1;
                client->mNumConnectionTrys = 0;
                client->mStartConnectMessage->Dereference();
                client->mStartConnectMessage = NULL;
                timeToWait = INFINITE;
                client->OnConnect(kConnectFailed);
            }
            break;
        case WAIT_FAILED:
            GetLastError();
            break;
        }
    }
    client->mMainThreadFinishedEvent->Set();
    return 0;
}

S32 NESynchronousClient::ProcessGuaranteedLocalUserInput(NEMessage *message, unsigned char slot)
{
    return ProcessUserInputMessage(message, slot, true);
}

S32 NESynchronousClient::ProcessLocalUserInput(NEMessage *message, unsigned char slot)
{
    return ProcessUserInputMessage(message, slot, false);
}

S32 NESynchronousClient::ProcessUserInputMessage(NEMessage *message, unsigned char slot, bool isGuaranteed)
{
    S32 result = kErrorNotSent;
    U32 now = TMGetTime();
    bool isThrottled = false;
    if (now - mThrottleStart > kThrottlePeriod) {
        mThrottledInputs = 0;
        mThrottleStart = now;
#ifdef PORT
    } else if (IsFixed(kFixMessagesPassTheThrottle) && !message->GetCountsTowardsPlayerInputThrottle()) {
        // one that doesn't count isn't held back either
#endif
    } else if (mThrottledInputs < kThrottleMaximum && message->GetCountsTowardsPlayerInputThrottle()) {
        mThrottledInputs++;
    } else {
        isThrottled = true;
    }
    if (isThrottled) {
        message->GetMessageLabel();
        message->Dereference();
    } else {
        message->SetForSpecificSlot(slot);
        if ((!IsMigrating() || message->GetType() == kNEMClientReconnectionRequest)
            && (!mIsGamePaused || !mIsMultiplayerSession || message->GetCanSendWhilePaused() == true
                || message->GetType() == kNEMClientRequestPause
                || message->GetType() == kNEMClientReconnectionRequest
                || message->GetType() == kNEMClientDisconnectionNotification)
            && message->GetIsAvailableToSend() == true) {
            message->SetOriginatingSlot(mMySendToSlot);
            BeforeSending(message);
            if (!isGuaranteed) {
                result = SendAMessage(message);
            } else {
                mOutgoingMessagesLock->Enter();
                mOutgoingMessages.push_back(message);
                mOutgoingMessagesLock->Leave();
                result = keseOK;
            }
        } else {
            message->Dereference();
        }
    }
    return result;
}

void NESynchronousClient::ProcessCommunicationsTickMessage(NEMCommunicationsTick *message)
{
    U32 tick = message->GetCurrentCommunicationsTick();
    if (mLastTickReceived != kNotConnected) {
        NEMCommunicationsTickResponse *response;
        if (tick > mLastTickReceived || mLastTickReceived == kNoTickYet) {
            mCurrentCommunicationsTick++;
            mLastTickReceived = tick;
            HandleMessage(message);
            response = new NEMCommunicationsTickResponse(GetNumberOfCTsProcessedInPhysics(), tick,
                                                         GetAveragePhysicsUpdateTime());
            mOutgoingMessagesLock->Enter();
            if (!IsMigrating()) {
                // what doesn't fit waits for the next one
#ifdef PORT
                // The original goes by their count only, and an answer that the server's buffer doesn't hold is lost
                U32 size = response->ExportSize();
#endif
                while (mOutgoingMessages.size() > 0) {
#ifdef PORT
                    U32 inputSize = mOutgoingMessages.front()->ExportSize();
                    if (inputSize > kLargestInput) {        // it fits in no tick either
                        mOutgoingMessages.front()->Dereference();
                        mOutgoingMessages.pop_front();
                        continue;
                    }
                    if (size + inputSize > NEPacket::kLargest)
                        break;
                    size += inputSize;
#endif
                    if (response->AddPlayerInput(mOutgoingMessages.front()) != keseOK)
                        break;
                    mOutgoingMessages.pop_front();
                }
            }
            mOutgoingMessagesLock->Leave();
            if (mLastResponse != NULL)
                mLastResponse->Dereference();
            mLastResponse = response;
            mLastResponse->Reference();
        } else if (mLastResponse != NULL && tick == mLastResponse->GetServersCommunicationTick()) {
            response = mLastResponse;
            response->Reference();
        } else {
            response = new NEMCommunicationsTickResponse(GetNumberOfCTsProcessedInPhysics(), tick,
                                                         GetAveragePhysicsUpdateTime());
        }
        response->SetOriginatingSlot(mMySendToSlot);
        SendAMessage(response);
    }
    message->Dereference();
}

// the pauses' and the end's messages aren't given back
void NESynchronousClient::ProcessMessage(NEMessage *message)
{
    switch (message->GetType()) {
    case kNEMClientConnectionRequestResponse: {
        NEMClientConnectionRequestResponse *response = (NEMClientConnectionRequestResponse *)message;
        unsigned char slot = response->GetSendToSlot();
        if (slot != knessPlayerSlotNotAvailable) {
            mMySendToSlot = slot;
            ConnectForXfer();
        }
        mLastTickReceived = kNotConnected;
        mMainThreadEndConnectEvent->Set();
        HandleMessage(response);
        if (response->GetError() == 1)
            mLastTickReceived = response->GetCurrentCT() - 1;
        break;
    }
    case kNEMCommunicationsTick:
        ProcessCommunicationsTickMessage((NEMCommunicationsTick *)message);
        break;
    case kNEMStartGame: {
        U32 started = OnStartGame(((NEMStartGame *)message)->GetOffsetStartTime());
        SendAMessage(new NEMStartGameResponse(started));
        HandleMessage(message);
        break;
    }
    case kNEMStopGame:
        OnStopGame();
        SendAMessage(new NEMStopGameResponse());
        break;
    case kNEMPauseGame: {
        NEMPauseGameResponse *response = new NEMPauseGameResponse(((NEMPauseGame *)message)->GetUniqueID());
        response->SetOriginatingSlot(GetMySendToSlot());
        SendAMessage(response);
        mIsGamePaused = true;
        break;
    }
    case kNEMUnPauseGame: {
        NEMUnPauseGameResponse *response =
            new NEMUnPauseGameResponse(((NEMUnPauseGame *)message)->GetUniqueID());
        response->SetOriginatingSlot(GetMySendToSlot());
        SendAMessage(response);
        mIsGamePaused = false;
        break;
    }
    case kNEMClientReconnectionRequestResponse: {
        NEMClientReconnectionRequestResponse *response = (NEMClientReconnectionRequestResponse *)message;
        if (response->GetNewSendToSlot() != knessPlayerSlotNotAvailable)
            mMySendToSlot = response->GetNewSendToSlot();
        HandleMessage(response);
        mLastTickReceived = response->GetCurrentCT() - 1;
        break;
    }
    case kNEMServerIsAlive:
        message->Dereference();
        break;
    case kNEMWorldDatabaseChecksum:
        HandleMessage(message);
        break;
    default:
        HandleMessage(message);
        break;
    }
}

U32 NESynchronousClient::Receive(void *inClientObject)
{
    NESynchronousClient *client = (NESynchronousClient *)inClientObject;
    bool isExiting = false;
    bool isSilent = false;
    unsigned char *xferBuffer = NULL;
    U32 xferReceived = 0;
    FSFileSpec *file = NULL;
    U32 lastPacketTime = 0;
    U32 silence = 0;
    U32 timeToWait = kSilenceStep;
    VERIFY(892, inClientObject != NULL);
    client->mReceiveThreadStartedEvent->Set();
    UMSetFloatingPointPrecision(_PC_53);
    void *events[3];
    events[0] = *client->mIncomingPacketAvailableEvent;
    events[1] = *client->mReceiveThreadExitEvent;
    events[2] = *client->mXferIncomingAvailableEvent;
    do {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        TMGetTime();
        switch (WaitForMultipleObjects(3, events, FALSE, timeToWait)) {
        case WAIT_OBJECT_0: {
            client->mIncomingPacketAvailableEvent->Clear();
            client->mReceiveThreadCanGoEvent->Wait(INFINITE);
            client->mReceiveThreadCanGoEvent->Clear();
            U32 messages = 0;
            if (client->mConnection != NULL) {
                S32 result;
                do {
                    unsigned char packet[kReceiveBufferSize];
                    U32 size;
                    result = client->mConnection->Receive(sizeof(packet), packet, size);
                    if (result == keseOK) {
#ifdef PORT
                        NEMessage *message = NEPacket::ConvertToMessage(packet, size);
#else
                        NEMessage *message = NEMessage::ConvertMemoryToMessage(packet);
#endif
                        if (message != NULL) {
                            client->mIncomingMessagesLock->Enter();
                            client->mIncomingMessages.push_back(message);
                            client->mIncomingMessagesLock->Leave();
                            messages++;
                        }
                    }
                } while (result == keseOK);
            }
            if (messages > 0) {
                client->mIncomingMessageAvailableEvent->Set();
                timeToWait = kSilenceStep;
                lastPacketTime = TMGetTime();
                silence = 0;
            } else {
                if (TMGetTime() - lastPacketTime < kSilenceStep)
                    timeToWait = lastPacketTime - TMGetTime() + kSilenceStep;
                else
                    isSilent = true;
                client->mReceiveThreadCanGoEvent->Set();
            }
            break;
        }
        case WAIT_OBJECT_0 + 1:
            timeToWait = kSilenceStep;
            silence = 0;
            client->mReceiveThreadExitEvent->Clear();
            isExiting = true;
            break;
        case WAIT_OBJECT_0 + 2: {
            U32 received;
            timeToWait = kSilenceStep;
            silence = 0;
            client->mXferIncomingAvailableEvent->Clear();
#ifdef PORT
            if (client->mIsXferNew.exchange(false) && xferReceived != 0) {
                delete[] xferBuffer;            // the rest of this piece went with the last connection
                xferReceived = 0;
            }
#endif
            if (xferReceived == 0)
                xferBuffer = new unsigned char[NEMXferMessage::StaticExportSize()];
            U32 missing = NEMXferMessage::StaticExportSize() - xferReceived;
            client->mProtocol->XferReceive(missing, xferBuffer + xferReceived, received);
            xferReceived += received;
            if (xferReceived > NEMXferMessage::StaticExportSize()) {
                VERIFY(1030, "NESynchronousClient::Receive() - too much xfer data" == NULL);
            } else if (xferReceived == NEMXferMessage::StaticExportSize()) {
                U32 xferID;
                NEMXferMessage *message = new NEMXferMessage(xferBuffer);
                delete[] xferBuffer;
                xferReceived = 0;
                switch (message->GetID()) {
                case kXferHeader: {
                    unsigned char *data = message->GetData();
                    U32 fileID;
                    memcpy(&xferID, data, sizeof(xferID));
                    data += sizeof(xferID);
                    memcpy(&fileID, data, sizeof(fileID));
                    data += sizeof(fileID);
#ifdef PORT
                    if (file != NULL) {                     // the last one never came to its end
                        file->Close();
                        file->Delete();
                        delete file;
                        file = NULL;
                    }
                    if (IsPlainFileName((const char *)data, message->GetDataSize() - sizeof(xferID) - sizeof(fileID)))
#endif
                    file = client->OpenIncomingFile(UWideString((char *)data), fileID);
                    if (file == NULL) {
                        unsigned char slot = client->GetUISlotNumber();
                        unsigned char percent = 100;
                        unsigned char status = kXferAborted;
                        client->ProcessLocalUserInput(new NEMXferStatus(slot, percent, xferID, status),
                                                      kNESlotServer);
                    }
                    break;
                }
                case kXferData:
                    if (file != NULL) {
                        file->Write(message->GetData(), message->GetDataSize(), received);
                    } else {
                        xferID = 0xffff;
                        unsigned char slot = client->GetUISlotNumber();
                        unsigned char percent = 100;
                        unsigned char status = kXferAborted;
                        client->ProcessLocalUserInput(new NEMXferStatus(slot, percent, xferID, status),
                                                      kNESlotServer);
                    }
                    break;
                case kXferEnd:
                    if (file != NULL) {
                        file->Close();
                        delete file;
                        file = NULL;
                    }
                    break;
                case kXferAborted:
                    if (file != NULL) {
                        file->Close();
                        file->Delete();
                        delete file;
                        file = NULL;
                    }
                    break;
                }
                message->Dereference();
            }
            break;
        }
        case WAIT_TIMEOUT:
            isSilent = true;
            break;
        case WAIT_FAILED:
            timeToWait = kSilenceStep;
            silence = 0;
            GetLastError();
            break;
        }
        if (isSilent == true) {
            silence += kSilenceStep;
            if (silence >= kSilenceMaximum) {
                if (client->mConnection != NULL && client->mCurrentCommunicationsTick != 0
                    && !client->IsSilenceExpected()) {
                    TMGetTime();
                    client->ClearIncomingMessages();
                    client->OnServerLost();
                }
                silence = 0;
            } else {
                client->OnSilence(kSilenceMaximum - silence);
            }
            isSilent = false;
            timeToWait = kSilenceStep;
            lastPacketTime = TMGetTime();
        }
    } while (!isExiting);
    client->mReceiveThreadFinishedEvent->Set();
    return 0;
}

// drops a message to all that came again
void NESynchronousClient::RecordPlaybackCallback(NEMessage *message, void *inThisPointer)
{
    NESynchronousClient *client = (NESynchronousClient *)inThisPointer;
    VERIFY(1163, inThisPointer != NULL);
    U32 id;
    if (!message->GetSendToAllAndWaitMessageID(id)) {
        client->ProcessMessage(message);
    } else if (id > client->mLastSendToAllAndWaitMessageID) {
        client->mLastSendToAllAndWaitMessageID = id;
        client->ProcessMessage(message);
    } else {
#ifdef PORT
        client->AnswerAgain(message);           // it came again because the first answer was lost
#endif
        message->Dereference();
    }
}

#ifdef PORT
void NESynchronousClient::AnswerAgain(NEMessage *message)
{
    NEMessage *response = NULL;

    if (message->GetType() == kNEMPauseGame)
        response = new NEMPauseGameResponse(((NEMPauseGame *)message)->GetUniqueID());
    else if (message->GetType() == kNEMUnPauseGame)
        response = new NEMUnPauseGameResponse(((NEMUnPauseGame *)message)->GetUniqueID());
    if (response != NULL) {
        response->SetOriginatingSlot(GetMySendToSlot());
        SendAMessage(response);
    }
}
#endif

S32 NESynchronousClient::SearchForGame(bool start)
{
    UString service("EEService");
    UString game("Anything");
    return mProtocol->SearchForGame(game, service, start);
}

S32 NESynchronousClient::SendAMessage(NEMessage *message)
{
    return mLagLossSimulator->Send(message);
}

void NESynchronousClient::StartThreads()
{
    VERIFY(1237, TSScheduler::CreateThread(this->mMainThread, NESynchronousClient::Main, this) == keseOK);
    VERIFY(1238, TSScheduler::CreateThread(this->mReceiveThread, NESynchronousClient::Receive, this) == keseOK);
    mMainThread->SetPriority(THREAD_PRIORITY_TIME_CRITICAL);
    mReceiveThread->SetPriority(THREAD_PRIORITY_TIME_CRITICAL);
    mMainThreadStartedEvent->Wait(INFINITE);
    mReceiveThreadStartedEvent->Wait(INFINITE);
    mMainThread->SetName(UString("CommMain"));
    mReceiveThread->SetName(UString("CommRecv"));
}

void NESynchronousClient::StopThreads()
{
    mReceiveThreadExitEvent->Set();
    mReceiveThreadFinishedEvent->Wait(INFINITE);
    mMainThreadExitEvent->Set();
    mMainThreadFinishedEvent->Wait(INFINITE);
}
