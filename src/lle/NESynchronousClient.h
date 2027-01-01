// NESynchronousClient: a player's end of the lockstep (lle's exports). It takes
// the server's communications ticks in order, answers each with the player's
// inputs since the last one, and gives them to the class derived from it (ee's).
//
// Two threads: Receive empties the connection into a queue, and takes files;
// Main hands the queue on through the lag simulator and the recorder.
#ifndef LLE_NESYNCHRONOUSCLIENT_H
#define LLE_NESYNCHRONOUSCLIENT_H

#ifdef PORT
#include <atomic>
#endif

#include "NEMessage.h"
#include "NEProtocol.h"
#include "NESynchronousCommunications.h"

#include <deque>

class FSFileSpec;
class NELagLossSimulator;
class NEMCommunicationsTick;
class NEMCommunicationsTickResponse;
class NERecordPlayback;
class TSThread;
class UString;
class UWideString;

struct LLE_API NECDIClient {
    NECDIClient() : mUnused(0) {}

    U32 mUnused;        // our name: nothing in lle reads it
};

// What OnConnect gets
enum {
    kConnectFailed = 0,
    kConnectStarted = 1,
    kConnectEnded = 2           // there was an answer, good or bad
};

// The names of the pure functions are ours.
class LLE_API NESynchronousClient : public NESynchronousCommunications {
public:
    NESynchronousClient();
    virtual ~NESynchronousClient();

    virtual U32 GetCurrentCommunicationsTick() const { return mCurrentCommunicationsTick; }
    virtual S32 ProcessGuaranteedLocalUserInput(NEMessage *message, unsigned char slot);
    virtual S32 ProcessLocalUserInput(NEMessage *message, unsigned char slot);
    virtual S32 SearchForGame(bool start);
    virtual void SetCurrentCommunicationsTick(U32 tick) { mCurrentCommunicationsTick = tick; }

    // a file that the server sends, open for writing; NULL to refuse it
    virtual FSFileSpec *OpenIncomingFile(const UWideString &name, U32 fileID) = 0;
    // while the game looks for a new host, only its messages go out
    virtual bool IsMigrating() = 0;
    virtual U32 GetConnectArgument() = 0;       // Connect's last, for the plug-in
    virtual unsigned char GetUISlotNumber() = 0;
    virtual void StartThreads();
    virtual void StopThreads();
    virtual bool IsSilenceExpected() = 0;       // else a silent server is lost
    virtual void OnConnect(U32 status) = 0;
    // these two take the message, SendAMessage's after it was the client's
    virtual void HandleMessage(NEMessage *message) = 0;
    virtual void BeforeSending(NEMessage *message) = 0;
    virtual void OnServerLost() = 0;
    virtual U32 OnStartGame(U32 offsetStartTime) = 0;       // returns the time here
#ifdef PORT
    virtual void AnswerAgain(NEMessage *message);           // a message to all that was carried out before
#endif
    virtual void OnStopGame() = 0;
    virtual void OnSilence(U32 millisecondsLeft) = 0;

    // both answers come later; Connect's to OnConnect
    S32 Connect(const UString &address, const UString &service, const UWideString &name);
    S32 ConnectForXfer();
    S32 Disconnect();
    S32 DisconnectFromXfer();
    NEConnection *GetConnection() const { return mConnection; }
    // the request, which is repeated until SendEndConnectMessage or an answer
    void SendStartConnectMessage(NEMessage *message)
    {
        mMainThreadStartConnectEvent->Set();
        OnConnect(kConnectStarted);
        mStartConnectMessage = message;
        message->Reference();
    }
    void SendEndConnectMessage() { mMainThreadEndConnectEvent->Set(); }
    U32 GetNumConnectionTrys() const { return mNumConnectionTrys; }
    void SetMaxNumConnectionTrys(U32 trys) { mMaxNumConnectionTrys = trys; }

    U32 GetDetectedGameCount() const { return mProtocol->GetDetectedGameCount(); }
    S32 GetDetectedGame(U32 index, UString &address, UString &service, UWideString &name);

    U32 GetCurrentPhysicsTick() const { return mCurrentPhysicsTick; }
    void SetCurrentPhysicsTick(U32 &tick) { mCurrentPhysicsTick = tick; }
    unsigned char GetMySendToSlot() const { return mMySendToSlot; }
    void SetMySendToSlot(unsigned char slot) { mMySendToSlot = slot; }

    const NECDIClient &GetDebugInfo() const { return mDebugInfo; }
    NELagLossSimulator *GetLagLossSimulator() const { return mLagLossSimulator; }
    NERecordPlayback *GetRecordPlayback() const { return mRecordPlayback; }

    void ClearIncomingMessages()
    {
        mIncomingMessagesLock->Enter();
        while (mIncomingMessages.size() > 0) {
            NEMessage *message = mIncomingMessages.front();
            mIncomingMessages.pop_front();
            message->Dereference();
        }
        mIncomingMessagesLock->Leave();
    }
    // ends both threads and waits for them
    void SendExitMessage()
    {
        mReceiveThreadExitEvent->Set();
        mReceiveThreadFinishedEvent->Wait(INFINITE);
        mMainThreadExitEvent->Set();
        mMainThreadFinishedEvent->Wait(INFINITE);
    }
    S32 XferReceive(U32 size, unsigned char *data, U32 &received)
    {
        return mProtocol->XferReceive(size, data, received);
    }

    friend class EEPMultiplayerHelper;           // ee's, which saves mCurrentPhysicsTick

private:
    static void LagReceiveLossCallback(NEMessage *message, void *inThisPointer);
    static S32 LagSendLossCallback(NEMessage *message, void *inThisPointer);
    static void RecordPlaybackCallback(NEMessage *message, void *inThisPointer);
    static U32 Main(void *inClientObject);
    static U32 Receive(void *inClientObject);

    S32 ProcessUserInputMessage(NEMessage *message, unsigned char slot, bool isGuaranteed);
    void ProcessCommunicationsTickMessage(NEMCommunicationsTick *message);
    void ProcessMessage(NEMessage *message);
    S32 SendAMessage(NEMessage *message);       // takes it

    NECDIClient mDebugInfo;
    std::deque<NEMessage *> mOutgoingMessages;      // guaranteed ones, for the next answer
    std::deque<NEMessage *> mIncomingMessages;
    // to the last tick: a tick that comes again gets the same answer
    NEMCommunicationsTickResponse *mLastResponse;
    NEProtocol *mProtocol;
    NEConnection *mConnection;
    NEConnection *mXferConnection;
#ifdef PORT
    std::atomic<bool> mIsXferNew { false };     // the connection for files was made since the last piece
#endif
    NEMessage *mStartConnectMessage;
    TSThread *mMainThread;
    TSEvent *mIncomingMessageAvailableEvent;
    TSEvent *mMainThreadExitEvent;
    TSEvent *mMainThreadStartedEvent;
    TSEvent *mMainThreadFinishedEvent;
    TSEvent *mMainThreadStartConnectEvent;
    TSEvent *mMainThreadEndConnectEvent;
    TSThread *mReceiveThread;
    TSEvent *mIncomingPacketAvailableEvent;
    TSEvent *mXferIncomingAvailableEvent;
    TSEvent *mReceiveThreadCanGoEvent;      // Main has emptied the queue
    TSEvent *mReceiveThreadExitEvent;
    TSEvent *mReceiveThreadStartedEvent;
    TSEvent *mReceiveThreadFinishedEvent;
    TSCriticalSection *mIncomingMessagesLock;
    TSCriticalSection *mOutgoingMessagesLock;
    NELagLossSimulator *mLagLossSimulator;
    NERecordPlayback *mRecordPlayback;
    U32 mUnused;                            // our name: never set

protected:
    U32 mCurrentPhysicsTick;                // ee's class adds to it

private:
    U32 mCurrentCommunicationsTick;
    U32 mThrottleStart;                     // of the second that mThrottledInputs counts
    U32 mThrottledInputs;
    U32 mLastSendToAllAndWaitMessageID;     // older ones came again and are dropped
    U32 mMaxNumConnectionTrys;
    U32 mNumConnectionTrys;
    unsigned char mMySendToSlot;            // which the server gave us
};

ASSERT_SIZE(NESynchronousClient, 0xdc);

#endif
