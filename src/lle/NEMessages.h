// The engine's own messages (lle's exports), each with what it's for, as far as
// the client and the server (NESynchronousClient, NESynchronousServer) show it.
// The payload's order is in ExportMessage, which isn't always the fields'.
#ifndef LLE_NEMESSAGES_H
#define LLE_NEMESSAGES_H

#include "NEMessage.h"
#include "UWideString.h"

#include <string.h>
#include <vector>

// A player joined, to all.
class LLE_API NEMAddPlayer : public NEMessage {
public:
    NEMAddPlayer(unsigned char &playerIndex, const UWideString &playerName)
        : NEMessage(kNEMAddPlayer), mPlayerName(playerName), mPlayerIndex(playerIndex) {}
    NEMAddPlayer(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMAddPlayer() {}

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Add Player"; }

    unsigned char GetPlayerIndex() const { return mPlayerIndex; }
    const UWideString &GetPlayerName() const { return mPlayerName; }

private:
    UWideString mPlayerName;
    unsigned char mPlayerIndex;
};

ASSERT_SIZE(NEMAddPlayer, 0x24);

class LLE_API NEMAddPlayerResponse : public NEMessage {
public:
    NEMAddPlayerResponse()
        : NEMessage(kNEMAddPlayerResponse) {}
    NEMAddPlayerResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Add Player Response"; }
};

ASSERT_SIZE(NEMAddPlayerResponse, 0xc);

// A client wants to join.
class LLE_API NEMClientConnectionRequest : public NEMessage {
public:
    NEMClientConnectionRequest(const UWideString &playerName, const UWideString &version, U32 binaryChecksum,
                               bool isBehindFirewall)
        : NEMessage(kNEMClientConnectionRequest), mPlayerName(playerName)
    {
        mVersion = version;
        mBinaryChecksum = binaryChecksum;
        mIsBehindFirewall = isBehindFirewall;
    }
    NEMClientConnectionRequest(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMClientConnectionRequest() {}

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Connection Request"; }

    const UWideString &GetVersion() const { return mVersion; }
    const UWideString &GetPlayerName() const { return mPlayerName; }
    bool GetIsBehindFirewall() const { return mIsBehindFirewall; }
    U32 GetBinaryChecksum() const { return mBinaryChecksum; }

private:
    UWideString mPlayerName;
    UWideString mVersion;
    U32 mBinaryChecksum;        // of the game's executable
    bool mIsBehindFirewall;
};

ASSERT_SIZE(NEMClientConnectionRequest, 0x3c);

class LLE_API NEMClientConnectionRequestResponse : public NEMessage {
public:
    NEMClientConnectionRequestResponse(S32 error, const UWideString &version, unsigned char sendToSlot,
                                       U32 currentCT, unsigned char uiSlotNumber)
        : NEMessage(kNEMClientConnectionRequestResponse), mError(error)
    {
        mVersion = version;
        mUISlotNumber = uiSlotNumber;
        mSendToSlot = sendToSlot;
        mCurrentCT = currentCT;
    }
    NEMClientConnectionRequestResponse(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMClientConnectionRequestResponse() {}

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Connection Request Response"; }

    const UWideString &GetVersion() const { return mVersion; }
    U32 GetCurrentCT() const { return mCurrentCT; }
    unsigned char GetSendToSlot() const { return mSendToSlot; }
    S32 GetError() const { return mError; }
    unsigned char GetUISlotNumber() { return mUISlotNumber; }

private:
    S32 mError;                 // keseOK: the client is in
    UWideString mVersion;
    U32 mCurrentCT;
    unsigned char mUISlotNumber;
    unsigned char mSendToSlot;  // the client's from now on
};

ASSERT_SIZE(NEMClientConnectionRequestResponse, 0x2c);

// A client leaves.
class LLE_API NEMClientDisconnectionNotification : public NEMessage {
public:
    NEMClientDisconnectionNotification(bool isExiting)
        : NEMessage(kNEMClientDisconnectionNotification), mIsExiting(isExiting) {}
    NEMClientDisconnectionNotification(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Disconnection Notification"; }

    bool GetIsExiting() const { return mIsExiting; }

private:
    bool mIsExiting;
};

ASSERT_SIZE(NEMClientDisconnectionNotification, 0x10);

class LLE_API NEMClientDisconnectionNotificationResponse : public NEMessage {
public:
    NEMClientDisconnectionNotificationResponse(S32 error)
        : NEMessage(kNEMClientDisconnectionNotificationResponse), mError(error) {}
    NEMClientDisconnectionNotificationResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Disconnection Notification Response"; }

    S32 GetError() const { return mError; }

private:
    S32 mError;
};

ASSERT_SIZE(NEMClientDisconnectionNotificationResponse, 0x10);

// A client looks for a new server, after the old one went away.
class LLE_API NEMClientReconnectionRequest : public NEMessage {
public:
    NEMClientReconnectionRequest(U32 currentCT, U32 playerNumber)
        : NEMessage(kNEMClientReconnectionRequest), mCurrentCT(currentCT), mPlayerNumber(playerNumber) {}
    NEMClientReconnectionRequest(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMClientReconnectionRequest() {}

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Reconnection Request"; }

    U32 GetCurrentCT() const { return mCurrentCT; }
    U32 GetPlayerNumber() const { return mPlayerNumber; }

private:
    U32 mCurrentCT;
    U32 mPlayerNumber;
};

ASSERT_SIZE(NEMClientReconnectionRequest, 0x14);

class LLE_API NEMClientReconnectionRequestResponse : public NEMessage {
public:
    NEMClientReconnectionRequestResponse(S32 error, unsigned char newSendToSlot, U32 currentCT)
        : NEMessage(kNEMClientReconnectionRequestResponse), mError(error), mCurrentCT(currentCT),
          mNewSendToSlot(newSendToSlot) {}
    NEMClientReconnectionRequestResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Reconnection Request Response"; }

    unsigned char GetNewSendToSlot() const { return mNewSendToSlot; }
    S32 GetError() const { return mError; }
    U32 GetCurrentCT() const { return mCurrentCT; }

private:
    S32 mError;
    U32 mCurrentCT;
    unsigned char mNewSendToSlot;
};

ASSERT_SIZE(NEMClientReconnectionRequestResponse, 0x18);

// A client asks the server to pause.
class LLE_API NEMClientRequestPause : public NEMessage {
public:
    NEMClientRequestPause()
        : NEMessage(kNEMClientRequestPause) {}
    NEMClientRequestPause(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Client Request Pause"; }
};

ASSERT_SIZE(NEMClientRequestPause, 0xc);

// What the players did, as messages: the part that a communications tick and
// the answer to it have in common. Its own export is not a message's: no header.
class LLE_API NEMPlayerInput : public NEMessage {
public:
    NEMPlayerInput(unsigned char type = kNEMUnknown) : NEMessage(type) {}
    NEMPlayerInput(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMPlayerInput();

    // at most 255, as the payload has a byte for the number. Takes a reference over
    S32 AddPlayerInput(NEMessage *message);
    S32 GetPlayerInput(U32 index, NEMessage *&message);
    U32 GetNumberOfPlayerInputs() const { return mPlayerInputs.size(); }

protected:
    // writes to *payload, which has to be there
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);

private:
    std::vector<NEMessage *> mPlayerInputs;
};

ASSERT_SIZE(NEMPlayerInput, 0x1c);

// What the server sends at every step of the lockstep.
class LLE_API NEMCommunicationsTick : public NEMPlayerInput {
public:
    NEMCommunicationsTick(U32 &currentCommunicationsTick, unsigned char &physicsTicksToPerform,
                          unsigned char physicsTicksPerSecond, bool generateChecksum, bool dumpTheWorld)
        : NEMPlayerInput(kNEMCommunicationsTick), mCurrentCommunicationsTick(currentCommunicationsTick),
          mPhysicsTicksPerSecond(physicsTicksPerSecond), mPhysicsTicksToPerform(physicsTicksToPerform),
          mGenerateChecksum(generateChecksum), mDumpTheWorld(dumpTheWorld) {}
    NEMCommunicationsTick(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMCommunicationsTick();

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Communications Tick"; }

    U32 &GetCurrentCommunicationsTick() { return mCurrentCommunicationsTick; }
    bool GetDumpTheWorld() { return mDumpTheWorld; }
    bool GetGenerateChecksum() { return mGenerateChecksum; }
    unsigned char &GetPhysicsTicksPerSecond() { return mPhysicsTicksPerSecond; }
    unsigned char GetPhysicsTicksToPerform() const { return mPhysicsTicksToPerform; }

private:
    U32 mCurrentCommunicationsTick;
    unsigned char mPhysicsTicksPerSecond;
    unsigned char mPhysicsTicksToPerform; // 0xff before the game runs
    bool mGenerateChecksum;     // the physics answers with one
    bool mDumpTheWorld;         // the machines are out of sync
};

ASSERT_SIZE(NEMCommunicationsTick, 0x24);

// A client's answer to it, with its own input.
class LLE_API NEMCommunicationsTickResponse : public NEMPlayerInput {
public:
    NEMCommunicationsTickResponse(U32 lastCommunicationsTickProcessed, U32 serversCommunicationTick,
                                  unsigned short averagePhysicsTickTime)
        : NEMPlayerInput(kNEMCommunicationsTickResponse),
          mLastCommunicationsTickProcessed(lastCommunicationsTickProcessed),
          mServersCommunicationTick(serversCommunicationTick), mAveragePhysicsTickTime(averagePhysicsTickTime) {}
    NEMCommunicationsTickResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Communications Tick Response"; }

    U32 GetServersCommunicationTick() const { return mServersCommunicationTick; }
    U32 GetLastCommunicationsTickProcessed() const { return mLastCommunicationsTickProcessed; }
    unsigned short GetAveragePhysicsTickTime() const { return mAveragePhysicsTickTime; }

private:
    U32 mLastCommunicationsTickProcessed;
    U32 mServersCommunicationTick; // the one answered
    unsigned short mAveragePhysicsTickTime; // in ms
};

ASSERT_SIZE(NEMCommunicationsTickResponse, 0x28);

class LLE_API NEMPauseGame : public NEMessage {
public:
    NEMPauseGame(U32 uniqueID)
        : NEMessage(kNEMPauseGame), mUniqueID(uniqueID) {}
    NEMPauseGame(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetSendToAllAndWaitMessageID(U32 &id) const
    {
        id = mSendToAllAndWaitMessageID;
        return true;
    }
    virtual void SetSendToAllAndWaitMessageID(U32 id) { mSendToAllAndWaitMessageID = id; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Pause Game"; }

    U32 GetUniqueID() const { return mUniqueID; }

private:
    U32 mSendToAllAndWaitMessageID;
    U32 mUniqueID;
};

ASSERT_SIZE(NEMPauseGame, 0x14);

class LLE_API NEMPauseGameResponse : public NEMessage {
public:
    NEMPauseGameResponse(U32 uniqueID)
        : NEMessage(kNEMPauseGameResponse), mUniqueID(uniqueID) {}
    NEMPauseGameResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Pause Game Response"; }

    U32 GetUniqueID() const { return mUniqueID; }

private:
    U32 mUniqueID;              // the PauseGame's
};

ASSERT_SIZE(NEMPauseGameResponse, 0x10);

// A communications tick for the physics thread, which makes of it so many ticks.
class LLE_API NEMPhysicsTick : public NEMessage {
public:
    NEMPhysicsTick(unsigned char &physicsTicksToPerform, U32 &numberOfPlayerInputs,
                   unsigned char &physicsTicksPerSecond, bool generateChecksum, bool dumpTheWorld)
        : NEMessage(kNEMPhysicsTick), mNumberOfPlayerInputs(numberOfPlayerInputs),
          mPhysicsTicksToPerform(physicsTicksToPerform), mPhysicsTicksPerSecond(physicsTicksPerSecond),
          mGenerateChecksum(generateChecksum), mDumpTheWorld(dumpTheWorld) {}
    NEMPhysicsTick(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Physics Tick"; }

    bool GetDumpTheWorld() { return mDumpTheWorld; }
    unsigned char GetPhysicsTicksPerSecond() const { return mPhysicsTicksPerSecond; }
    bool GetGenerateChecksum() { return mGenerateChecksum; }
    unsigned char GetPhysicsTicksToPerform() const { return mPhysicsTicksToPerform; }
    U32 GetNumberOfPlayerInputs() const { return mNumberOfPlayerInputs; }

private:
    U32 mNumberOfPlayerInputs;  // the messages after this one that belong to it
    unsigned char mPhysicsTicksToPerform;
    unsigned char mPhysicsTicksPerSecond; // not in the payload
    bool mGenerateChecksum;
    bool mDumpTheWorld;
};

ASSERT_SIZE(NEMPhysicsTick, 0x14);

// A ping.
class LLE_API NEMPlayerConnectionCheck : public NEMessage {
public:
    NEMPlayerConnectionCheck(U32 pingTimeStart)
        : NEMessage(kNEMPlayerConnectionCheck), mPingTimeStart(pingTimeStart) {}
    NEMPlayerConnectionCheck(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Player Connection Check"; }

    U32 GetPingTimeStart() { return mPingTimeStart; }

private:
    U32 mPingTimeStart;         // the sender's clock
};

ASSERT_SIZE(NEMPlayerConnectionCheck, 0x10);

class LLE_API NEMPlayerConnectionCheckResponse : public NEMessage {
public:
    NEMPlayerConnectionCheckResponse(U32 pingTimeStart)
        : NEMessage(kNEMPlayerConnectionCheckResponse), mPingTimeStart(pingTimeStart) {}
    NEMPlayerConnectionCheckResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Player Connection Check Response"; }

    U32 GetPingTimeStart() { return mPingTimeStart; }

private:
    U32 mPingTimeStart;         // the check's
};

ASSERT_SIZE(NEMPlayerConnectionCheckResponse, 0x10);

class LLE_API NEMRemovePlayer : public NEMessage {
public:
    NEMRemovePlayer(unsigned char &playerIndex, bool wasBooted, bool playerIsOOS, bool gameIsExiting)
        : NEMessage(kNEMRemovePlayer), mPlayerIndex(playerIndex), mPlayerIsOOS(playerIsOOS),
          mGameIsExiting(gameIsExiting), mWasBooted(wasBooted) {}
    NEMRemovePlayer(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Remove Player"; }

    bool GetGameIsExiting() const { return mGameIsExiting; }
    unsigned char GetPlayerIndex() const { return mPlayerIndex; }
    bool GetPlayerIsOOS() const { return mPlayerIsOOS; }
    bool GetWasBooted() const { return mWasBooted; }

private:
    unsigned char mPlayerIndex;
    bool mPlayerIsOOS;          // out of sync
    bool mGameIsExiting;
    bool mWasBooted;
};

ASSERT_SIZE(NEMRemovePlayer, 0x10);

class LLE_API NEMServerIsAlive : public NEMessage {
public:
    NEMServerIsAlive()
        : NEMessage(kNEMServerIsAlive) {}
    NEMServerIsAlive(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Server Is Alive"; }
};

ASSERT_SIZE(NEMServerIsAlive, 0xc);

class LLE_API NEMStartGame : public NEMessage {
public:
    NEMStartGame(U32 &offsetStartTime)
        : NEMessage(kNEMStartGame), mOffsetStartTime(offsetStartTime) {}
    NEMStartGame(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Start Game"; }

    U32 GetOffsetStartTime() const { return mOffsetStartTime; }

private:
    U32 mOffsetStartTime;
};

ASSERT_SIZE(NEMStartGame, 0x10);

class LLE_API NEMStartGameResponse : public NEMessage {
public:
    NEMStartGameResponse(U32 &applicationTimeAtStart)
        : NEMessage(kNEMStartGameResponse), mApplicationTimeAtStart(applicationTimeAtStart) {}
    NEMStartGameResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Start Game Response"; }

    U32 GetApplicationTimeAtStart() const { return mApplicationTimeAtStart; }

private:
    U32 mApplicationTimeAtStart;
};

ASSERT_SIZE(NEMStartGameResponse, 0x10);

class LLE_API NEMStopGame : public NEMessage {
public:
    NEMStopGame()
        : NEMessage(kNEMStopGame) {}
    NEMStopGame(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Stop Game"; }
};

ASSERT_SIZE(NEMStopGame, 0xc);

class LLE_API NEMStopGameResponse : public NEMessage {
public:
    NEMStopGameResponse()
        : NEMessage(kNEMStopGameResponse) {}
    NEMStopGameResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Stop Game Response"; }
};

ASSERT_SIZE(NEMStopGameResponse, 0xc);

class LLE_API NEMUnPauseGame : public NEMessage {
public:
    NEMUnPauseGame(U32 uniqueID)
        : NEMessage(kNEMUnPauseGame), mUniqueID(uniqueID) {}
    NEMUnPauseGame(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetSendToAllAndWaitMessageID(U32 &id) const
    {
        id = mSendToAllAndWaitMessageID;
        return true;
    }
    virtual void SetSendToAllAndWaitMessageID(U32 id) { mSendToAllAndWaitMessageID = id; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Un-Pause Game"; }

    U32 GetUniqueID() const { return mUniqueID; }

private:
    U32 mSendToAllAndWaitMessageID;
    U32 mUniqueID;
};

ASSERT_SIZE(NEMUnPauseGame, 0x14);

class LLE_API NEMUnPauseGameResponse : public NEMessage {
public:
    NEMUnPauseGameResponse(U32 uniqueID)
        : NEMessage(kNEMUnPauseGameResponse), mUniqueID(uniqueID) {}
    NEMUnPauseGameResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Un-Pause Game Response"; }

    U32 GetUniqueID() const { return mUniqueID; }

private:
    U32 mUniqueID;              // the UnPauseGame's
};

ASSERT_SIZE(NEMUnPauseGameResponse, 0x10);

class LLE_API NEMWorldDatabaseChecksum : public NEMessage {
public:
    NEMWorldDatabaseChecksum(U32 &physicsTickTrigger, bool dumpWorld)
        : NEMessage(kNEMWorldDatabaseChecksum), mPhysicsTickTrigger(physicsTickTrigger), mDumpWorld(dumpWorld) {}
    NEMWorldDatabaseChecksum(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "World Database Checksum"; }

    bool GetDumpWorld() { return mDumpWorld; }
    U32 GetPhysicsTickTrigger() const { return mPhysicsTickTrigger; }

private:
    U32 mPhysicsTickTrigger;
    bool mDumpWorld;
};

ASSERT_SIZE(NEMWorldDatabaseChecksum, 0x14);

// A machine's checksum of its simulation, before a communications tick.
class LLE_API NEMWorldDatabaseChecksumResponse : public NEMessage {
public:
    NEMWorldDatabaseChecksumResponse(U32 &communicationsTick, U32 &worldDatabaseChecksum)
        : NEMessage(kNEMWorldDatabaseChecksumResponse), mCommunicationsTick(communicationsTick),
          mWorldDatabaseChecksum(worldDatabaseChecksum) {}
    NEMWorldDatabaseChecksumResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "World Database Checksum Response"; }

    U32 &GetCommunicationsTick() { return mCommunicationsTick; }
    U32 GetWorldDatabaseChecksum() const { return mWorldDatabaseChecksum; }

private:
    U32 mCommunicationsTick;
    U32 mWorldDatabaseChecksum;
};

ASSERT_SIZE(NEMWorldDatabaseChecksumResponse, 0x14);

// What a NEMXferMessage is, and a NEMXferStatus says about a file
enum {
    kXferHeader = 0,        // the transfer's ID, the file's, its name
    kXferData = 1,
    kXferEnd = 2,
    kXferAborted = 3
};

// A piece of a file. The payload always has all of mData.
class LLE_API NEMXferMessage : public NEMessage {
public:
    NEMXferMessage(unsigned char &id, unsigned char *data, U32 &dataSize)
        : NEMessage(kNEMXferMessage), mDataSize(dataSize), mID(id)
    {
        memset(mData, 0, sizeof(mData));
#ifdef PORT
        if (mDataSize > sizeof(mData))
            mDataSize = sizeof(mData);
        if (mDataSize > 0)
            memcpy(mData, data, mDataSize);
#else
        if (dataSize > 0)
            memcpy(mData, data, dataSize);
#endif
    }
    NEMXferMessage(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Xfer Message"; }

    unsigned char *GetData() const { return (unsigned char *)mData; }
    U32 GetDataSize() const { return mDataSize; }
    unsigned char GetID() const { return mID; }
    static U32 StaticExportSize();

private:
    unsigned char mData[1024];
    U32 mDataSize;              // of mData, unchecked
    unsigned char mID;          // which piece, or a status (NESynchronousServer::Xfer)
};

ASSERT_SIZE(NEMXferMessage, 0x414);

class LLE_API NEMXferStatus : public NEMessage {
public:
    NEMXferStatus(unsigned char &clientSlot, unsigned char &percentDone, U32 &xferID, unsigned char &statusID)
        : NEMessage(kNEMXferStatus), mXferID(xferID), mStatusID(statusID), mClientSlot(clientSlot),
          mPercentDone(percentDone) {}
    NEMXferStatus(unsigned char *payload) { ImportMessage(payload); }
    virtual ~NEMXferStatus() {}

    virtual bool GetCountsTowardsPlayerInputThrottle() const { return false; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Xfer Status"; }

    unsigned char GetClientSlot() const { return mClientSlot; }
    unsigned char GetPercentDone() const { return mPercentDone; }
    unsigned char GetStatusID() const { return mStatusID; }
    U32 GetXferID() const { return mXferID; }

private:
    U32 mXferID;
    unsigned char mStatusID;
    unsigned char mClientSlot;
    unsigned char mPercentDone;
};

ASSERT_SIZE(NEMXferStatus, 0x14);

#endif
