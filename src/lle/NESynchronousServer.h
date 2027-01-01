// NESynchronousServer: the host's end of the lockstep (lle's exports). Every
// send interval it sends all players a communications tick with the inputs that
// came since the last one, and answers how fast the simulation may run from
// how the players keep up. ee's class derives from it.
//
// Three threads: Main receives and keeps the game's state, Send sends the
// ticks, Xfer sends files. NEMessageManager keeps what was sent, to send it
// again.
#ifndef LLE_NESYNCHRONOUSSERVER_H
#define LLE_NESYNCHRONOUSSERVER_H

#include "NEMessage.h"
#include "NEProtocol.h"
#include "NESynchronousCommunications.h"
#include "UWideString.h"

#include <deque>
#include <map>
#include <vector>

class FSFileSpec;
class NEMCommunicationsTickResponse;
class NEMessageManager;
class NEMWorldDatabaseChecksumResponse;
class NERecordPlayback;
class TSThread;

// The names of the fields are ours: nothing in lle uses them, and nothing in ee.
struct NECDIPlayer {
    U32 mUnused[7];             // a node of the map has room for these
};

struct LLE_API NECDIServer {
    NECDIServer()
        : mUnused0(0), mUnused1(0), mUnused2(0), mUnused3(0), mUnused4(0), mUnused5(0), mUnused6(0), mUnused7(0),
          mUnused8(0), mUnused9(0), mUnused10(0), mUnused11(0), mUnused12(0)
    {
    }

    std::map<unsigned char, NECDIPlayer> mPlayers;      // the key's type is a guess
    U32 mUnused0;
    U32 mUnused1;
    U32 mUnused2;
    U32 mUnused3;
    U32 mUnused4;
    U32 mUnused5;
    U32 mUnused6;
    U32 mUnused7;
    U32 mUnused8;
    U32 mUnused9;
    U32 mUnused10;
    U32 mUnused11;
    U32 mUnused12;
};

// The game's states; the names are ours
enum {
    kGameWaiting = 0,           // for players
    kGameClosed = 1,            // to new ones
    kGameStarting = 2,          // NEMStartGame is on its way (ee:004b844a)
    kGameRunning = 3,
    kGamePaused = 4
};

// What a transfer has come to
enum {
    kXferStarted = 0,
    kXferRunning = 1,
    kXferDone = 2,
    kXferWasAborted = 3,
    kXferReadFailed = 4
};

// A message for SendToAllAndWait, until its turn
struct NEPendingMessage {
    NEMessage *mMessage;
    U32 mWaitTime;              // milliseconds, until it's sent again
    U32 mRetries;
    U32 mUnused;                // our name: never set
};

// (our name) one slot before all others, which stay equal
struct NESlotComesFirst {
    NESlotComesFirst(unsigned char slot) : mSlot(slot) {}
    bool operator()(unsigned char a, unsigned char b) const { return a == mSlot && b != mSlot; }

    unsigned char mSlot;
};

// The names of the pure functions are ours.
class LLE_API NESynchronousServer : public NESynchronousCommunications {
public:
    // publishes the game; GetGameWasPublished says whether that worked
    NESynchronousServer(unsigned char inMaxPlayers, U32 sendInterval, unsigned char physicsTicksPerCT,
                        U32 maxPhysicsTicksPerSecond, U32 minPhysicsTicksPerSecond, float physicsTickRateTuning,
                        U32 maxSendInterval, U32 sendIntervalStepUp, U32 sendIntervalStepDown, U32 currentCT,
                        U32 currentPhysicsTick, UNCHANGED UWideString &name, bool publish, bool, U32);
    virtual ~NESynchronousServer();

    virtual U32 GetCurrentCommunicationsTick() const { return mCurrentCommunicationsTick; }
    virtual S32 ProcessGuaranteedLocalUserInput(NEMessage *message, unsigned char slot)
    {
        return ProcessLocalUserInput(message, slot);
    }
    virtual S32 ProcessLocalUserInput(NEMessage *message, unsigned char slot);
    virtual S32 SearchForGame(bool start);
    virtual void SetCurrentCommunicationsTick(U32 tick) { mCurrentCommunicationsTick = tick; }

    virtual void BootPlayer(unsigned char slot, bool wasBooted, bool) = 0;
    virtual bool IsWaiting() = 0;               // no physics then, with other players there
    virtual bool IsLoading() = 0;               // hardly any of the host's inputs pass then
    virtual void BeforePause() = 0;
    virtual void OnReconnectTimeout() = 0;
    virtual void OnXferStatus(unsigned char &slot, unsigned char &percentDone, U32 &xferID,
                              unsigned char &status) = 0;
    virtual void StartThreads();
    virtual void StopThreads();
    virtual void Unknown17(U32) = 0;            // lle calls none of 17, 18, 19 and 21
    virtual void Unknown18() = 0;
    virtual unsigned char GetFirstFreePlayer() = 0;
    virtual bool Unknown20() = 0;
    virtual UWideString *GetPlayerName(unsigned char player) = 0;
    virtual unsigned char GetPlayerSlot(unsigned char player) = 0;
    virtual bool AcceptInput(NEMessage *message) = 0;       // takes it if not
    virtual void BeforeInput(NEMessage *message) = 0;
    virtual bool IsPlayerThere(unsigned char player) = 0;
    virtual void OnLaggers(std::vector<unsigned char> &slots, bool isSerious) = 0;
    virtual void HandleMessage(NEMessage *message) = 0;

    void AllowNewPlayers(bool allow)
    {
        if (allow == true)
            mGameState = kGameWaiting;
        if (allow == false)
            mGameState = kGameClosed;
        mProtocol->AllowNewConnections(mServer, allow);
    }
    S32 GetClientAddress(U32 slot, UWideString &address)
    {
        return mProtocol->GetClientAddress(mServer, slot, address);
    }
    void ResetClientConnection(U32 slot) { mProtocol->ResetClientConnection(mServer, slot); }
    void ResetXfer() { mProtocol->ResetXfer(mServer); }
    S32 XferFileToClient(FSFileSpec &file, U32 fileID, unsigned char slot, U32 &xferID, bool);
    void AbortXfer(U32 xferID);

    // which slot of the plug-in's a player has
    void ClearSendToSlotArray() { mSendToSlots.clear(); }
    unsigned char GetSendToSlotForPlayer(unsigned char player);
    void SetSendToSlotForPlayer(unsigned char player, unsigned char slot)
    {
        mSendToSlots.insert(std::pair<const unsigned char, unsigned char>(player, slot));
    }

    const NECDIServer &GetDebugInfo() const { return mDebugInfo; }
    U32 GetCurrentPhysicsTick() const { return mCurrentPhysicsTick; }
    void SetCurrentPhysicsTick(U32 &tick) { mCurrentPhysicsTick = tick; }
    unsigned char GetGameState() const { return mGameState; }
    void SetGameState(unsigned char state) { mGameState = state; }
    bool GetGameWasPublished() const { return mGameWasPublished; }
    bool GetIsOOS() const { return mIsOOS; }
    NERecordPlayback *GetRecordPlayback() const { return mRecordPlayback; }
    U32 GetLastCTMessageID() const { return mLastCTMessageID; }
    void SetLastCTMessageID(U32 id) { mLastCTMessageID = id; }
    U32 GetMaxPlayers() const { return mMaxPlayers; }
    unsigned char GetNumberOfPlayers() const { return mNumberOfPlayers; }
    bool GetProcessingSendToAllAndWait() const { return mProcessingSendToAllAndWait; }
    U32 GetPTsPerCT() const { return mPTsPerCT; }
    U32 GetRestartCT() const { return mRestartCT; }
    void SetRestartCT(U32 tick) { mRestartCT = tick; }
    U32 GetSendInterval() const { return mSendInterval; }
#ifdef PORT
    bool GetIsWaitingForSomebody() const { return mTuningState > 1; }
    static void SetMaxTickSize(U32 size) { sMaxTickSize = size; }
#endif
    void SetSendInterval(U32 interval)
    {
        mSendInterval = interval;
        mChangeSendIntervalEvent->Set();
    }
    void SetLoadParams(U32 physicsTick) { mCurrentPhysicsTick = physicsTick; }
    void SetTempOutOfSynchPTs(unsigned char ticks) { mTempOutOfSynchPTs = ticks; }

    void LockSendCommunicationsTick() { mSendCommunicationsTickLock->Enter(); }
    void UnlockSendCommunicationsTick() { mSendCommunicationsTickLock->Leave(); }

    void StartGame() { mStartGameEvent->Set(); }
    void StopGame() { mStopGameEvent->Set(); }
    void PauseGame();
    void UnpauseGame();
    void ResumeMigratedGame() { mResumeMigratedGame->Set(); }
    void StartPing() { mIsPinging = true; }
    void StopPing() { mIsPinging = false; }
    void StartWaitingForReconnects(U32 clients)
    {
        mReconnectsExpected = clients;
        mWaitForReconnectsEvent->Set();
    }
    // ends the threads Send and Main and waits for them
    void SendExitMessage()
    {
        mSendThreadExitEvent->Set();
        mSendThreadFinishedEvent->Wait(INFINITE);
        mMainThreadExitEvent->Set();
        mMainThreadFinishedEvent->Wait(INFINITE);
    }

    void RegisterSlot(unsigned char slot);
    void RemovePlayerFromGameInProgress(unsigned char slot, bool wasBooted, bool isOOS, bool isExiting);
    void LogChecksumResponse(NEMWorldDatabaseChecksumResponse *response);
    S32 LogResponse(NEMessage *message);
    // queues the message, with a reference of its own. Send sends it in the
    // next tick's place and again until all have answered
    U32 SendToAllAndWait(NEMessage *message, U32 waitTime, U32 retries);
    U32 GetMessageManagerCurrentMessageNumber();
    void SetMessageManagerCurrentMessageNumber(U32 number);
    void SetMessageManagerLowestCTs(U32 tick);

#ifdef PORT
    // as many ticks a second as are meant where the machines are fast: TuneForSlowCPU
    void SetHasFineTicks(bool hasFineTicks) { mHasFineTicks = hasFineTicks; }
#endif

protected:
    friend class NEMessageManager;

    void ForceNextCT() { mSendThreadForceCTEvent->Set(); }
    S32 BroadcastMessage(NEMessage *message);       // once, to every player there
    S32 SendMessageTo(unsigned char slot, NEMessage *message, bool isGuaranteed);
    S32 SendMessageToAll(NEMessage *message, bool isGuaranteed);
    void UnregisterSlot(unsigned char slot);

private:
    static U32 Main(void *inServerObject);
    static U32 Send(void *inServerObject);
    static U32 Xfer(void *inServerObject);
    static void RecordPlaybackCallback(NEMessage *message, void *inThisPointer);

    U32 GetApplicationStartTime() const { return mApplicationStartTime; }
    U32 GetGameStartTime() const { return mGameStartTime; }
    void BootAllLaggers(U32 messageID);
    void BootTheSlowestClientCPU();
    void BootTheSlowestResponder();
    unsigned char GetSlowestClientCPU();
    void ProcessCommunicationsTickResponse(NEMCommunicationsTickResponse *response);
    S32 ProcessLocalUserInput2(NEMessage *message);
    void ProcessPendingPlayerInputs();
    void ProcessPendingPlayerInputs2(NEMessage *inMessage);
    void RemovePlayer(unsigned char slot, bool);
    void SendCommunicationsTick(bool generateChecksum, bool tune);
    // these three: may the next tick go out?
    bool TuneForSlowCPU();
    bool TuneForSlowNetwork();
    bool TuneServer();

    // our name: as many physics ticks as go into a send interval
    // (VC6 has to be told: the original has it in every place)
    __forceinline void UpdatePTsPerCT()
    {
        U32 ticks = (U32)(mPTsPerSecond / (1000.0f / mSendInterval));
        if (ticks < 0xff)
            mPTsPerCT = (unsigned char)ticks;
        else
            mPTsPerCT = 0xfe;
    }

#ifdef PORT
    static U32 sMaxTickSize;
#endif
    NECDIServer mDebugInfo;
    UWideString mName;
    std::deque<NEMessage *> mIncomingPlayerInputs;      // for the next tick
    std::vector<NEPendingMessage> mSendToAllAndWaitQueue;
    std::map<unsigned char, unsigned char> mSendToSlots;
    // the slots by checksum, by communications tick
    std::map<U32, std::multimap<U32, unsigned char> > mChecksums;
    std::vector<unsigned char> mOutOfSyncSlots;
    std::vector<unsigned char> mLaggers;
    NEMessageManager *mMessageManager;
    NEProtocol *mProtocol;
    NEServer *mServer;
    TSThread *mMainThread;
    TSThread *mSendThread;
    TSThread *mXferThread;
    TSEvent *mChangeSendIntervalEvent;
    TSEvent *mInputAvailableEvent;
    TSEvent *mXferInputAvailableEvent;
    TSEvent *mXferAcceptEvent;
    TSEvent *mXferStuffWaitingToGoEvent;
    TSEvent *mXferThreadStartedEvent;
    TSEvent *mXferThreadExitEvent;
    TSEvent *mXferThreadFinishedEvent;
    TSEvent *mMainThreadExitEvent;
    TSEvent *mMainThreadStartedEvent;
    TSEvent *mMainThreadFinishedEvent;
    TSEvent *mPauseGameEvent;
    TSEvent *mUnpauseGameEvent;
    TSEvent *mResumeMigratedGame;
    TSEvent *mSendThreadExitEvent;
    TSEvent *mSendThreadStartedEvent;
    TSEvent *mSendThreadFinishedEvent;
    TSEvent *mSendThreadForceCTEvent;
    TSEvent *mStartGameEvent;
    TSEvent *mStopGameEvent;
    TSEvent *mWaitForResponseEvent;
    TSEvent *mWaitForReconnectsEvent;
    TSEvent *mStartPingEvent;                   // these two aren't used
    TSEvent *mStopPingEvent;
    TSCriticalSection *mChecksumsLock;
    TSCriticalSection *mIncomingPlayerInputsLock;
    TSCriticalSection *mPauseUnpauseLock;
    TSCriticalSection *mSendToAllLock;
    TSCriticalSection *mSendCommunicationsTickLock;
    NERecordPlayback *mRecordPlayback;
    float mPTRateTuning;        // of a physics tick's time, what the simulation may take
    unsigned char mGameState;
    U32 mCurrentPhysicsTick;
    U32 mUnused17c;             // 100, and never read
    U32 mChecksumStep;          // communications ticks from one checksum to the next
    U32 mNextChecksumCT;
    U32 mRestartCT;             // where a game goes on with a new host
    U32 mApplicationStartTime;
    U32 mCurrentCommunicationsTick;
    U32 mGameStartTime;
    U32 mSendInterval;          // milliseconds, INFINITE for no ticks
    U32 mOriginalSendInterval;
    U32 mLastCTMessageID;
    U32 mLastPingTime;
    U32 mWaitMessageID;         // these four of the message that waits for its answers
    U32 mWaitTime;
    U32 mWaitRetries;
    U32 mMaxPTsPerSecond;
    U32 mMinPTsPerSecond;
    U32 mSlowCPUCount;
    U32 mReconnectsExpected;
    U32 mMaxSendInterval;
    U32 mSendIntervalStepUp;
    U32 mSendIntervalStepDown;
    U32 mUnused1d0;             // 1, and never read
    U32 mTuningState;
    U32 mUnansweredCount;       // intervals that an answer's late
    U32 mResendCount;
    U32 mLateRounds;
    U32 mTimesAtMaxInterval;
    U32 mSlowestResponseTime;
    U32 mLateCount;
    U32 mReconnected;
    U32 mLowestRestartCT;
    unsigned char mWaitMessageType;
    unsigned char mPTsPerCT;
    unsigned char mOriginalPTsPerCT;
    unsigned char mPTsPerSecond;
    unsigned char mMaxPlayers;
    unsigned char mNumberOfPlayers;
    unsigned char mTempOutOfSynchPTs;
    bool mPublish;
    bool mUnused200;            // false, and never read
    bool mGameWasPublished;
    bool mIsPinging;
    bool mIsOOS;
    bool mLaggersWereReported;
    bool mUnused205;            // true, and never read
    bool mProcessingSendToAllAndWait;
    bool mLaggingIsSerious;
#ifdef PORT
    bool mHasFineTicks;
#endif
};

ASSERT_SIZE(NECDIPlayer, 0x1c);
ASSERT_SIZE(NECDIServer, 0x40);
ASSERT_SIZE(NESynchronousServer, 0x208);

#endif
