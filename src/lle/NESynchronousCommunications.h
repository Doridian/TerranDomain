// NESynchronousCommunications: an end of the lockstep, what the client and the
// server have in common (lle's exports). ee's classes derive from those two.
#ifndef LLE_NESYNCHRONOUSCOMMUNICATIONS_H
#define LLE_NESYNCHRONOUSCOMMUNICATIONS_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "TSLocks.h"

class NEMessage;

// Communications ticks that aren't one
enum {
    kNoTickYet = 0xffffffff,        // the next one is taken whatever its number
    kNotConnected = 0xfffffffe      // ticks aren't answered
};

// The names of the pure functions are ours, after what ee's classes do in them:
// nothing exports them.
class LLE_API NESynchronousCommunications {
public:
    NESynchronousCommunications(U32 numberOfCTsProcessed = 0);
    virtual ~NESynchronousCommunications();

    virtual void DrawDebugInfo(unsigned char slot, U32, bool, bool) = 0;
    virtual U32 GetCurrentCommunicationsTick() const = 0;
    virtual bool IsClient() = 0;
    virtual bool IsServer() = 0;
    // both take the caller's reference. A guaranteed input arrives, one that
    // isn't is sent once
    virtual S32 ProcessGuaranteedLocalUserInput(NEMessage *message, unsigned char slot) = 0;
    virtual S32 ProcessLocalUserInput(NEMessage *message, unsigned char slot) = 0;
    virtual S32 SearchForGame(bool start) = 0;
    virtual void SetCurrentCommunicationsTick(U32 tick) = 0;

    U32 GetAverageTimeBetweenPhysicsTicks() { return mAverageTimeBetweenPhysicsTicks; }
    void SetAverageTimeBetweenPhysicsTicks(U32 time) { mAverageTimeBetweenPhysicsTicks = time; }
    U32 GetAveragePhysicsUpdateTime() { return mAveragePhysicsUpdateTime; }
    void SetAveragePhysicsUpdateTime(U32 time) { mAveragePhysicsUpdateTime = time; }

    unsigned char GetNumHumanPlayers() const { return mNumHumanPlayers; }
    void SetNumHumanPlayers(unsigned char players) { mNumHumanPlayers = players; }
    U32 GetPlayerNumber() { return mPlayerNumber; }
    void SetPlayerNumber(U32 player) { mPlayerNumber = player; }

    U32 GetLastTickReceived() { return mLastTickReceived; }
    void SetLastTickReceived(U32 tick) { mLastTickReceived = tick; }
    // how far the simulation is: what the server hears in each answer
    U32 GetNumberOfCTsProcessedInPhysics() { return mNumberOfCTsProcessedInPhysics; }
    void SetNumberOfCTsProcessedInPhysics(U32 ticks) { mNumberOfCTsProcessedInPhysics = ticks; }
    void IncrementNumberOfCTsProcessedInPhysics() { mNumberOfCTsProcessedInPhysics++; }

    bool GetIsGamePaused() { return mIsGamePaused; }
    bool GetIsMultiplayerSession() { return mIsMultiplayerSession; }
    void SetIsMultiplayerSession(bool isMultiplayer) { mIsMultiplayerSession = isMultiplayer; }

    // since the call before
    U32 GetCurrentReceiveBytesPerSec();
    U32 GetCurrentSendBytesPerSec();

    void LockDebugInfo() { mDebugInfoLock->Enter(); }
    void UnlockDebugInfo() { mDebugInfoLock->Leave(); }

protected:
    friend class NEMessageManager;

    void SetIsGamePaused(bool isPaused) { mIsGamePaused = isPaused; }

    U32 mLastTickReceived;
    TSCriticalSection *mDebugInfoLock;
    U32 mPlayerNumber;
    // the game's thread sets these, the communications' threads read them
    volatile U32 mNumberOfCTsProcessedInPhysics;
    volatile U32 mAveragePhysicsUpdateTime;     // milliseconds, both
    U32 mAverageTimeBetweenPhysicsTicks;
    U32 mLastBytesReceived;
    U32 mLastBytesReceivedTime;
    U32 mLastBytesSent;
    U32 mLastBytesSentTime;
    unsigned char mNumHumanPlayers;
    bool mIsGamePaused;
    bool mIsMultiplayerSession;
};

ASSERT_SIZE(NESynchronousCommunications, 0x30);

#endif
