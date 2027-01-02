// The game's own messages: orders of players, what the server tells and what the
// lobby sets. The order of the payload is in ExportMessage (docs/NETWORK.md has it
// for all of them); it isn't always the fields'. Who may send one and whether what it says
// can be is checked by nobody in the original; the port has port/OrderChecks.cpp.
#ifndef EE_EEMESSAGES_H
#define EE_EEMESSAGES_H

#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/U2DPoint.h"
#include "../lle/UWideString.h"
#include "EEGameOptions.h"
#include "EEMessage.h"
#include "Points.h"

#include <vector>

const U32 kNoUnit = 0xffffffff;     // where a unit's id would be

// A new patrol point for the player: into the group of flags that is selected, for the selected
// units, or a new group. Nothing sends it.
class EEMAddPatrolPoint : public EEMessage {
public:
    EEMAddPatrolPoint(const GE2DPoint &point) : EEMessage(kEEMAddPatrolPoint), mPoint(point) {}
    EEMAddPatrolPoint(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    GE2DPoint mPoint;
};

ASSERT_SIZE(EEMAddPatrolPoint, 0x18);

// Gives a player a resource or takes it, if there's that much.
class EEMAddRemoveResources : public EEMessage {
public:
    EEMAddRemoveResources(S32 player, S32 resource, U32 amount, bool isAdding)
        : EEMessage(kEEMAddRemoveResources), mPlayer(player), mResource(resource), mAmount(amount),
          mIsAdding(isAdding) {}
    EEMAddRemoveResources(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Add Remove Resources"; }

    U32 mAmount;
    S32 mPlayer;
    S32 mResource;
    bool mIsAdding;
};

ASSERT_SIZE(EEMAddRemoveResources, 0x20);

// Into the selection, or out of it if the unit is in it.
class EEMAddUnitToSelectedGroup : public EEMessage {
public:
    EEMAddUnitToSelectedGroup(U32 unitID) : EEMessage(kEEMAddUnitToSelectedGroup, true)
    {
        mUnitID = unitID;
    }
    EEMAddUnitToSelectedGroup(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
};

ASSERT_SIZE(EEMAddUnitToSelectedGroup, 0x14);

// Into the selection.
class EEMAlwaysAddUnitToSelectedGroup : public EEMAddUnitToSelectedGroup {
public:
    EEMAlwaysAddUnitToSelectedGroup(U32 unitID) : EEMAddUnitToSelectedGroup(unitID)
    {
        mType = kEEMAlwaysAddUnitToSelectedGroup;
    }
    EEMAlwaysAddUnitToSelectedGroup(unsigned char *payload) : EEMAddUnitToSelectedGroup(payload) {}

    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

// The selected units fire at a point.
class EEMAttackGround : public EEMessage {
public:
    EEMAttackGround(float x, float y) : EEMessage(kEEMAttackGround), mX(x), mY(y) {}
    EEMAttackGround(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Attack Ground"; }

    float mX;
    float mY;
};

ASSERT_SIZE(EEMAttackGround, 0x18);

// Tells every computer player to attack a player.
class EEMAttackPlayers : public EEMessage {
public:
    EEMAttackPlayers(S32 player, bool unknown14)
        : EEMessage(kEEMAttackPlayers), mPlayer(player), mField_14(unknown14) {}
    EEMAttackPlayers(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Attack Players"; }

    S32 mPlayer;
    bool mField_14;
};

ASSERT_SIZE(EEMAttackPlayers, 0x18);

// The selected units attack one.
class EEMAttackUnit : public EEMessage {
public:
    EEMAttackUnit(U32 unitID, bool isQueued) : EEMessage(kEEMAttackUnit)
    {
        mUnitID = unitID;
        mIsQueued = isQueued;
    }
#ifdef PORT
    bool mIsConversion = false;                 // The Art of Conquest's crusaders convert it, and don't fight
#endif
    EEMAttackUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
    bool mIsQueued;
};

ASSERT_SIZE(EEMAttackUnit, 0x18);

// A wall's five parts around a point become a gate.
class EEMBuildGate : public EEMessage {
public:
    EEMBuildGate(const GE2DPoint &point, S32 technology, S32 direction, S32 player) : EEMessage(kEEMBuildGate)
    {
        mPoint = point;
        mTechnology = technology;
        mDirection = direction;
        mPlayer = player;
    }
    EEMBuildGate(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    GE2DPoint mPoint;
    S32 mTechnology;
    S32 mDirection;                 // 1 to 4: how it stands
    S32 mPlayer;
};

ASSERT_SIZE(EEMBuildGate, 0x24);

// The selected citizens build something.
class EEMBuildUnit : public EEMessage {
public:
    EEMBuildUnit(const GE2DPoint &point, S32 technology, bool isQueued) : EEMessage(kEEMBuildUnit)
    {
        mPoint = point;
        mTechnology = technology;
        mIsQueued = isQueued;
    }
    EEMBuildUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    GE2DPoint mPoint;
    S32 mTechnology;
    bool mIsQueued;
};

ASSERT_SIZE(EEMBuildUnit, 0x20);

// The selected citizens of a player build a wall.
class EEMBuildWall : public EEMessage {
public:
    EEMBuildWall(const GE2DPoint &start, const GE2DPoint &end, S32 technology, S32 player) : EEMessage(kEEMBuildWall)
    {
        mStart = start;
        mEnd = end;
        mTechnology = technology;
        mPlayer = player;
    }
    EEMBuildWall(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    GE2DPoint mStart;
    GE2DPoint mEnd;
    S32 mTechnology;
    S32 mPlayer;
};

ASSERT_SIZE(EEMBuildWall, 0x28);

// Does nothing, and nothing sends it.
class EEMCameraLocationInfo : public EEMessage {
public:
    EEMCameraLocationInfo(const GE3DPoint &location)
        : EEMessage(kEEMCameraLocationInfo), mLocation(location) {}
    EEMCameraLocationInfo(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Camera Location"; }

    GE3DPoint mLocation;
};

ASSERT_SIZE(EEMCameraLocationInfo, 0x1c);

// A priest or prophet does something.
class EEMCastCalamity : public EEMessage {
public:
    EEMCastCalamity(U32 unitID, U32 targetID, S32 x, S32 y, S32 technology) : EEMessage(kEEMCastCalamity)
    {
        mUnitID = unitID;
        mTargetID = targetID;
        mX = x;
        mY = y;
        mTechnology = technology;
    }
    EEMCastCalamity(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Cast Calamity"; }

    U32 mUnitID;
    U32 mTargetID;                  // kNoUnit if it's a place
    S32 mX;
    S32 mY;
    S32 mTechnology;
};

ASSERT_SIZE(EEMCastCalamity, 0x24);

class EEMChangeFormation : public EEMessage {
public:
    EEMChangeFormation(S32 formation, bool unknown14)
        : EEMessage(kEEMChangeFormation), mFormation(formation) { mField_14 = unknown14; }
    EEMChangeFormation(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mFormation;                 // 0 to 7, EEF's classes
    bool mField_14;                 // the import leaves it out
};

ASSERT_SIZE(EEMChangeFormation, 0x18);

// The developers': makes all units of the selected one's kind bigger or smaller.
class EEMChangeSelectedUnitCollisionSphere : public EEMessage {
public:
    EEMChangeSelectedUnitCollisionSphere(bool isGrowing)
        : EEMessage(kEEMChangeSelectedUnitCollisionSphere), mIsGrowing(isGrowing) {}
    EEMChangeSelectedUnitCollisionSphere(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    bool mIsGrowing;
};

ASSERT_SIZE(EEMChangeSelectedUnitCollisionSphere, 0x14);

// In the lobby.
class EEMChat : public EEMessage {
public:
    EEMChat(const unsigned char &unknown24, const UWideString &text) : EEMessage(kEEMChat), mField_24(unknown24)
    {
        mText = text;
    }
    EEMChat(unsigned char *payload) { ImportMessage(payload); }
    virtual ~EEMChat() {}

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    UWideString mText;
    unsigned char mField_24;
};

ASSERT_SIZE(EEMChat, 0x28);

class EEMCheatCode : public EEMessage {
public:
    EEMCheatCode(S32 cheat, S32 argument) : EEMessage(kEEMCheatCode), mCheat(cheat), mArgument(argument) {}
    EEMCheatCode(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mCheat;
    S32 mArgument;
};

ASSERT_SIZE(EEMCheatCode, 0x18);

// The time to choose a civilization.
class EEMCivTimerExpired : public EEMessage {
public:
    EEMCivTimerExpired(bool isWarning) : EEMessage(kEEMCivTimerExpired)
    {
        mIsWarning = isWarning;
    }
    EEMCivTimerExpired(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    bool mIsWarning;                // it isn't over yet
};

ASSERT_SIZE(EEMCivTimerExpired, 0x14);

// What a player buys for his civilization: the part the two have in common.
class EEMCivUpgrades : public EEMessage {
public:
    EEMCivUpgrades() : mPlayer(0) {}
    EEMCivUpgrades(unsigned char type, const unsigned char &player, const std::vector<unsigned short> &upgrades,
                   const UWideString &name, S32 nameStringID)
        : EEMessage(type, type == kEEMCivUpgradesPurchased), mName(name), mUpgrades(upgrades),
          mNameStringID(nameStringID), mPlayer(player) {}

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void FUN_004c06ff(const UWideString &name) { mName = name; }

    UWideString mName;
    std::vector<unsigned short> mUpgrades;
    S32 mNameStringID;
    unsigned char mPlayer;
};

// To the server.
class EEMCivUpgradesRequested : public EEMCivUpgrades {
public:
    EEMCivUpgradesRequested(const unsigned char &player, const std::vector<unsigned short> &upgrades,
                            const UWideString &name, S32 nameStringID)
        : EEMCivUpgrades(kEEMCivUpgradesRequested, player, upgrades, name, nameStringID) {}
    EEMCivUpgradesRequested(unsigned char *payload) { ImportMessage(payload); }
    virtual ~EEMCivUpgradesRequested() {}

    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

// The server's: checked and paid for.
class EEMCivUpgradesPurchased : public EEMCivUpgrades {
public:
    EEMCivUpgradesPurchased(const unsigned char &player, const std::vector<unsigned short> &upgrades,
                            const UWideString &name, S32 nameStringID)
        : EEMCivUpgrades(kEEMCivUpgradesPurchased, player, upgrades, name, nameStringID) {}
    EEMCivUpgradesPurchased(unsigned char *payload) { ImportMessage(payload); }
    virtual ~EEMCivUpgradesPurchased() {}

    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

// The selected airports, carriers and aircraft forget their orders.
class EEMClearAirportCommands : public EEMessage {
public:
    EEMClearAirportCommands() : EEMessage(kEEMClearAirportCommands) {}
    EEMClearAirportCommands(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

ASSERT_SIZE(EEMClearAirportCommands, 0x10);

// The selected units go, and give back part of their price.
class EEMDisband : public EEMessage {
public:
    EEMDisband() : EEMessage(kEEMDisband) {}
    EEMDisband(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Disband"; }
};

ASSERT_SIZE(EEMDisband, 0x10);

// The selected citizens bring what they have to a building.
class EEMDropoffResource : public EEMessage {
public:
    EEMDropoffResource(U32 unitID) : EEMessage(kEEMDropoffResource)
    {
        mUnitID = unitID;
    }
    EEMDropoffResource(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
};

ASSERT_SIZE(EEMDropoffResource, 0x14);

// The edicts were left out of the game.
class EEMEdictPreProposal : public EEMessage {
public:
    EEMEdictPreProposal(unsigned short edict) : EEMessage(kEEMEdictPreProposal), mEdict(edict) {}
    EEMEdictPreProposal(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Edict Pre-Proposal"; }

    unsigned short mEdict;
};

ASSERT_SIZE(EEMEdictPreProposal, 0x14);

class EEMEdictPreProposalResponse : public EEMessage {
public:
    EEMEdictPreProposalResponse(unsigned short edict, unsigned short unknown12)
        : EEMessage(kEEMEdictPreProposalResponse), mEdict(edict), mField_12(unknown12) {}
    EEMEdictPreProposalResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Edict Pre-Proposal Response"; }

    unsigned short mEdict;
    unsigned short mField_12;
};

ASSERT_SIZE(EEMEdictPreProposalResponse, 0x14);

class EEMEdictProposal : public EEMessage {
public:
    EEMEdictProposal(unsigned short edict) : EEMessage(kEEMEdictProposal), mEdict(edict) {}
    EEMEdictProposal(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Edict Proposal"; }

    unsigned short mEdict;
};

ASSERT_SIZE(EEMEdictProposal, 0x14);

class EEMEdictVote : public EEMessage {
public:
    EEMEdictVote(unsigned short edict, unsigned char unknown12, unsigned char unknown13)
        : EEMessage(kEEMEdictVote), mEdict(edict), mField_12(unknown12), mField_13(unknown13) {}
    EEMEdictVote(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Edict Vote"; }

    unsigned short mEdict;
    unsigned char mField_12;
    unsigned char mField_13;
};

ASSERT_SIZE(EEMEdictVote, 0x14);

// Nothing makes one of its bytes: the factory doesn't know its type.
class EEMEndCinematic : public EEMessage {
public:
    EEMEndCinematic(float unknown10) : EEMessage(kEEMEndCinematic), mField_10(unknown10) {}
    EEMEndCinematic(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    float mField_10;
};

ASSERT_SIZE(EEMEndCinematic, 0x14);

// The player holds the key that queues orders.
class EEMEnterShiftMode : public EEMessage {
public:
    EEMEnterShiftMode(S32 unknown10) : EEMessage(kEEMEnterShiftMode)
    {
        mField_10 = unknown10;
    }
    EEMEnterShiftMode(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mField_10;
};

ASSERT_SIZE(EEMEnterShiftMode, 0x14);

class EEMExitShiftMode : public EEMessage {
public:
    EEMExitShiftMode(S32 unknown10) : EEMessage(kEEMExitShiftMode)
    {
        mField_10 = unknown10;
    }
    EEMExitShiftMode(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mField_10;
};

ASSERT_SIZE(EEMExitShiftMode, 0x14);

// The selected units explore.
class EEMExplore : public EEMessage {
public:
    EEMExplore() : EEMessage(kEEMExplore) {}
    EEMExplore(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Explore"; }
};

ASSERT_SIZE(EEMExplore, 0x10);

// All of the lobby's settings.
class EEMFullGameOptions : public EEMessage {
public:
    EEMFullGameOptions(const EEGameOptions &options);
    EEMFullGameOptions(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    UWideString mMapType;
    U32 mGameSpeed;
    U32 mGameType;
    U32 mMapSize;
    S32 mStartingEpoch;
    S32 mEndingEpoch;
    U32 mGameVariant;
    U32 mStartingResources;
    U32 mGameUnitLimit;
    U32 mWondersForVictory;
    U32 mDifficultyLevel;
    bool mVictoryAllowed;
    bool mLockTeams;
    bool mLockSpeed;
    bool mRevealMap;
    bool mCheatCodes;
    bool mRecordGame;
    bool mAllowCustomCivs;
    bool mField_53;
};

ASSERT_SIZE(EEMFullGameOptions, 0x54);

// One of the lobby's settings.
class EEMGameOptions : public EEMessage {
public:
    EEMGameOptions(U32 option, U32 value, const UWideString &text) : EEMessage(kEEMGameOptions)
    {
        mOption = option;
        mValue = value;
        mText = text;
    }
    EEMGameOptions(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Game Options"; }

    U32 mOption;                    // an EEGameOption
    UWideString mText;
    U32 mValue;
};

ASSERT_SIZE(EEMGameOptions, 0x2c);

class EEMGameRestarting : public EEMessage {
public:
    EEMGameRestarting() : EEMessage(kEEMGameRestarting, true) {}
    EEMGameRestarting(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

ASSERT_SIZE(EEMGameRestarting, 0x10);

#ifdef PORT
// Our own: the sender has heard a line of a scenario. Lines are only on the machine of who hears them, and last by its clock,
// but the scenario waits for them everywhere (docs/BUGS.md, ee:005a1ed2)
class EEMEndDialog : public EEMGameRestarting {
public:
    EEMEndDialog() { mType = kEEMEndDialog; }
    EEMEndDialog(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return false; }
    virtual void Execute();
    virtual char *GetMessageLabel() const { return (char *)"End Dialog"; }
};
#endif

class EEMGameSpeed : public EEMessage {
public:
    EEMGameSpeed(float speed) : EEMessage(kEEMGameSpeed), mSpeed(speed) {}
    EEMGameSpeed(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    float mSpeed;
};

ASSERT_SIZE(EEMGameSpeed, 0x14);

// The selected units gather.
class EEMGatherResource : public EEMessage {
public:
    EEMGatherResource(U32 unitID, bool isQueued) : EEMessage(kEEMGatherResource)
    {
        mIsQueued = isQueued;
        mUnitID = unitID;
    }
    EEMGatherResource(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
    bool mIsQueued;
};

ASSERT_SIZE(EEMGatherResource, 0x18);

// The developers' and the editor's: a unit out of nothing, for any player.
class EEMHackANewUnit : public EEMessage {
public:
    EEMHackANewUnit(const S32 &object, const GE2DPoint &point, unsigned char player)
        : EEMessage(kEEMHackANewUnit), mObject(object), mPoint(point), mPlayer(player) {}
    EEMHackANewUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Hack A New Unit"; }

    S32 mObject;                    // kUnitClassCount for the one of EEMLoadUnitData
    GE2DPoint mPoint;
    unsigned char mPlayer;
};

ASSERT_SIZE(EEMHackANewUnit, 0x20);

class EEMHaltSelectedGroup : public EEMessage {
public:
    EEMHaltSelectedGroup() : EEMessage(kEEMHaltSelectedGroup) {}
    EEMHaltSelectedGroup(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

ASSERT_SIZE(EEMHaltSelectedGroup, 0x10);

class EEMHealUnit : public EEMessage {
public:
    EEMHealUnit(U32 unitID) : EEMessage(kEEMHealUnit)
    {
        mUnitID = unitID;
    }
    EEMHealUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
};

ASSERT_SIZE(EEMHealUnit, 0x14);

// One out of a transport or building, at once.
class EEMImmediateCargoUnload : public EEMessage {
public:
    EEMImmediateCargoUnload(U32 unitID, U32 cargoID, bool unknown18)
        : EEMessage(kEEMImmediateCargoUnload), mUnitID(unitID), mCargoID(cargoID), mField_18(unknown18) {}
    EEMImmediateCargoUnload(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Immediate Cargo Unload"; }

    U32 mUnitID;
    U32 mCargoID;
    bool mField_18;
};

ASSERT_SIZE(EEMImmediateCargoUnload, 0x1c);

// To whom is the player's setting: EEMSelectPlayerChatType.
class EEMInGameChat : public EEMessage {
public:
    EEMInGameChat(const UWideString &text) : EEMessage(kEEMInGameChat, true)
    {
        mText = text;
    }
    EEMInGameChat(unsigned char *payload) { ImportMessage(payload); }
    virtual ~EEMInGameChat() {}

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    UWideString mText;
};

ASSERT_SIZE(EEMInGameChat, 0x24);

// The developers': the next epoch.
class EEMIncrementEpic : public EEMessage {
public:
    EEMIncrementEpic() : EEMessage(kEEMIncrementEpic) {}
    EEMIncrementEpic(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Increment Epic"; }
};

ASSERT_SIZE(EEMIncrementEpic, 0x10);

// The selected airports' flights start a minute later.
class EEMIncrementRallyTimer : public EEMessage {
public:
    EEMIncrementRallyTimer(unsigned char flight) : EEMessage(kEEMIncrementRallyTimer), mFlight(flight) {}
    EEMIncrementRallyTimer(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    unsigned char mFlight;
};

ASSERT_SIZE(EEMIncrementRallyTimer, 0x14);

// Deletes the first of the selected units, or all.
class EEMKillUnit : public EEMessage {
public:
    EEMKillUnit(bool isWholeGroup) : EEMessage(kEEMKillUnit), mIsWholeGroup(isWholeGroup) {}
    EEMKillUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Delete Unit"; }

    bool mIsWholeGroup;
};

ASSERT_SIZE(EEMKillUnit, 0x14);

// The server's: players who are waited for.
class EEMLagStatus : public EEMessage {
public:
    EEMLagStatus(unsigned short unknown10, bool unknown12) : EEMessage(kEEMLagStatus, true)
    {
        mField_10 = unknown10;
        mField_12 = unknown12;
    }
    EEMLagStatus(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    unsigned short mField_10;
    bool mField_12;
};

ASSERT_SIZE(EEMLagStatus, 0x14);

// The server's: everyone has loaded. Or back to the loading screen.
class EEMLoadMainScreen : public EEMessage {
public:
    EEMLoadMainScreen(bool unknown10) : EEMessage(kEEMLoadMainScreen, true), mField_10(unknown10) {}
    EEMLoadMainScreen(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load Main Screen"; }

    bool mField_10;
};

ASSERT_SIZE(EEMLoadMainScreen, 0x14);

class EEMLoadMainScreenResponse : public EEMessage {
public:
    EEMLoadMainScreenResponse(unsigned char slot, U32 player)
        : EEMessage(kEEMLoadMainScreenResponse, true), mSlot(slot), mPlayer((unsigned char)player) {}
    EEMLoadMainScreenResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load Main Screen Response"; }

    unsigned char mSlot;
    unsigned char mPlayer;
};

ASSERT_SIZE(EEMLoadMainScreenResponse, 0x14);

// The server's: everyone saves the game, or loads one.
class EEMLoadOrSaveGame : public EEMessage {
public:
    EEMLoadOrSaveGame(const UWideString &fileName, S32 unknown18, bool isLoading, bool unknown1d, U32 unknown14,
                      bool isAutoSave)
        : EEMessage(kEEMLoadOrSaveGame, true), mIsLoading(isLoading), mField_1d(unknown1d)
    {
        mFileName = fileName;
        mField_18 = unknown18;
        mIsAutoSave = isAutoSave;
        mField_14 = unknown14;
    }
    EEMLoadOrSaveGame(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual bool GetSendToAllAndWaitMessageID(U32 &id) const { id = mSendToAllAndWaitMessageID; return true; }
    virtual void SetSendToAllAndWaitMessageID(U32 id) { mSendToAllAndWaitMessageID = id; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load or Save"; }

    U32 FUN_004b890f();             // does it: the message's id

    U32 mSendToAllAndWaitMessageID;
    U32 mField_14;
    S32 mField_18;
    bool mIsLoading;
    bool mField_1d;
    bool mIsAutoSave;               // the oldest ones are deleted then
    UWideString mFileName;
};

ASSERT_SIZE(EEMLoadOrSaveGame, 0x34);

class EEMLoadOrSaveGameResponse : public EEMessage {
public:
    EEMLoadOrSaveGameResponse(U32 messageID)
        : EEMessage(kEEMLoadOrSaveGameResponse, true), mMessageID(messageID) {}
    EEMLoadOrSaveGameResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Load or Save Repsponse"; }

    U32 mMessageID;
};

ASSERT_SIZE(EEMLoadOrSaveGameResponse, 0x14);

// How far a player has loaded.
class EEMLoadPercent : public EEMessage {
public:
    EEMLoadPercent(S32 player, U32 percent)
        : EEMessage(kEEMLoadPercent), mPlayer(player), mPercent(percent) {}
    EEMLoadPercent(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load Percent"; }

    U32 mPercent;
    S32 mPlayer;
};

ASSERT_SIZE(EEMLoadPercent, 0x18);

// For EEMHackANewUnit: loads an object's models.
class EEMLoadUnitData : public EEMessage {
public:
    EEMLoadUnitData(S32 object, bool unknown14)
        : EEMessage(kEEMLoadUnitData), mObject(object), mField_14(unknown14) {}
    EEMLoadUnitData(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load Unit Data"; }

    S32 mObject;
    bool mField_14;
};

ASSERT_SIZE(EEMLoadUnitData, 0x18);

// The selected units go into a building.
class EEMLoadGarrison : public EEMessage {
public:
    EEMLoadGarrison(U32 unitID, S32 unknown14, bool unknown18)
        : EEMessage(kEEMLoadGarrison), mUnitID(unitID), mField_14(unknown14), mField_18(unknown18) {}
    EEMLoadGarrison(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load Unit(s) Into Garrison"; }

    U32 mUnitID;
    S32 mField_14;
    bool mField_18;
};

ASSERT_SIZE(EEMLoadGarrison, 0x1c);

// The selected units, or one, go into a transport.
class EEMLoadTransport : public EEMessage {
public:
    EEMLoadTransport(U32 unitID, U32 passengerID, bool unknown18)
        : EEMessage(kEEMLoadTransport), mUnitID(unitID), mPassengerID(passengerID), mField_18(unknown18) {}
    EEMLoadTransport(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Load Unit(s) Into Transport"; }

    U32 mUnitID;
    U32 mPassengerID;               // kNoUnit for the selected ones
    bool mField_18;
};

ASSERT_SIZE(EEMLoadTransport, 0x1c);

// The selected gates.
class EEMLockUnlock : public EEMessage {
public:
    EEMLockUnlock(bool isLocked) : EEMessage(kEEMLockUnlock), mIsLocked(isLocked) {}
    EEMLockUnlock(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    bool mIsLocked;
};

ASSERT_SIZE(EEMLockUnlock, 0x14);

// A cheat: all of the map, and back.
class EEMMakeWorldVisible : public EEMessage {
public:
    EEMMakeWorldVisible() : EEMessage(kEEMMakeWorldVisible) {}
    EEMMakeWorldVisible(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Make World Visible"; }
};

ASSERT_SIZE(EEMMakeWorldVisible, 0x10);

// After the host was lost: a player's new slot.
class EEMMigrationSlotInfo : public EEMessage {
public:
    EEMMigrationSlotInfo(unsigned char player, unsigned char slot)
        : EEMessage(kEEMMigrationSlotInfo, true), mPlayer(player), mSlot(slot) {}
    EEMMigrationSlotInfo(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Migration Slot Info"; }

    unsigned char mPlayer;
    unsigned char mSlot;            // 0xff if he's gone
};

ASSERT_SIZE(EEMMigrationSlotInfo, 0x14);

class EEMNewEdictEnacted : public EEMessage {
public:
    EEMNewEdictEnacted(const unsigned short &edict, const unsigned short &unknown12, const unsigned short &unknown14,
                       bool unknown16)
        : EEMessage(kEEMNewEdictEnacted), mEdict(edict), mField_12(unknown12), mField_14(unknown14),
          mField_16(unknown16) {}
    EEMNewEdictEnacted(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "New Edict Enabled"; }

    unsigned short mEdict;
    unsigned short mField_12;
    unsigned short mField_14;
    bool mField_16;
};

ASSERT_SIZE(EEMNewEdictEnacted, 0x18);

// The selected units go somewhere.
class EEMPathTo : public EEMessage {
public:
    EEMPathTo(float x, float y, bool isForcedMove, bool shouldFace, float yaw, bool isQueued, bool useGroupMovement)
        : EEMessage(kEEMPathTo)
    {
        mX = x;
        mY = y;
        mIsForcedMove = isForcedMove;
        mShouldFace = shouldFace;
        mYaw = yaw;
        mIsQueued = isQueued;
        mUseGroupMovement = useGroupMovement;
    }
    EEMPathTo(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    float mYaw;
    float mX;
    float mY;
    bool mIsForcedMove;
    bool mShouldFace;
    bool mIsQueued;
    bool mUseGroupMovement;
};

ASSERT_SIZE(EEMPathTo, 0x20);

// The selected units patrol along a flag's route.
class EEMPatrol : public EEMessage {
public:
    EEMPatrol(U32 unitID) : EEMessage(kEEMPatrol)
    {
        mUnitID = unitID;
    }
    EEMPatrol(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;                    // kNoUnit for the route that the first has
};

ASSERT_SIZE(EEMPatrol, 0x14);

// One player's resources for another.
class EEMPayTribute : public EEMessage {
public:
    EEMPayTribute(unsigned char player, U32 resource2, U32 resource3, U32 resource5, U32 resource4, U32 resource6)
        : EEMessage(kEEMPayTribute), mPlayer(player), mResource2(resource2), mResource3(resource3),
          mResource5(resource5), mResource4(resource4), mResource6(resource6) {}
    EEMPayTribute(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Pay Tribute"; }

    U32 mResource2;
    U32 mResource5;
    U32 mResource6;
    U32 mResource4;
    U32 mResource3;
    unsigned char mPlayer;
};

ASSERT_SIZE(EEMPayTribute, 0x28);

// A player's setting in the lobby.
class EEMPlayerInformation : public EEMessage {
public:
    EEMPlayerInformation(U32 option, U32 player, U32 value, float ping) : EEMessage(kEEMPlayerInformation)
    {
        mPing = ping;
        mValue = value;
        mOption = option;
        mPlayer = player;
    }
    EEMPlayerInformation(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mOption;                    // an EEPlayerOption
    float mPing;            // for kPlayerOptionPing
    U32 mPlayer;
    U32 mValue;                     // for the others
};

ASSERT_SIZE(EEMPlayerInformation, 0x20);

// All of a player's settings, for one who joins.
class EEMFullPlayerInformation : public EEMessage {
public:
    EEMFullPlayerInformation(const EEPlayerOptions &options) : EEMessage(kEEMFullPlayerInformation)
    {
        mPlayer = options.mPlayer;
        mType = options.mType;
        mName = options.mName;
        mPing = options.mPing;
        mColor = options.mColor;
        mTeam = options.mTeam;
        mCivilization = options.mCivilization;
        mIsReady = options.mIsReady;
        mField_40 = options.mField_34;
        mField_28 = options.mField_4;
        mField_42 = options.mField_36;
    }
    EEMFullPlayerInformation(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const;

    KEPT GetPing() const { return mPing; }

    UWideString mName;
    U32 mType;
    U32 mField_28;
    float mPing;
    U32 mPlayer;
    U32 mColor;
    U32 mTeam;
    U32 mCivilization;
    bool mField_40;
    bool mIsReady;
    bool mField_42;
};

ASSERT_SIZE(EEMFullPlayerInformation, 0x44);

class EEMPlayerSlotInfo : public EEMessage {
public:
    EEMPlayerSlotInfo(unsigned char slot, unsigned char player, const UWideString &name,
                      unsigned char isBehindFirewall)
        : EEMessage(kEEMPlayerSlotInfo, true), mSlot(slot), mPlayer(player), mName(name),
          mIsBehindFirewall(isBehindFirewall) {}
    EEMPlayerSlotInfo(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Player Slot Info"; }

    UWideString mName;
    unsigned char mPlayer;
    unsigned char mSlot;
    unsigned char mIsBehindFirewall;
};

ASSERT_SIZE(EEMPlayerSlotInfo, 0x28);

// The developers'.
class EEMRecordFrames : public EEMessage {
public:
    EEMRecordFrames(bool isRecording) : EEMessage(kEEMRecordFrames), mIsRecording(isRecording) {}
    EEMRecordFrames(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Record Frames"; }

    bool mIsRecording;
};

ASSERT_SIZE(EEMRecordFrames, 0x14);

class EEMRemoveUnitFromSelectedGroup : public EEMessage {
public:
    EEMRemoveUnitFromSelectedGroup(U32 unitID) : EEMessage(kEEMRemoveUnitFromSelectedGroup, true)
    {
        mUnitID = unitID;
    }
    EEMRemoveUnitFromSelectedGroup(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
};

ASSERT_SIZE(EEMRemoveUnitFromSelectedGroup, 0x14);

class EEMRepairUnit : public EEMessage {
public:
    EEMRepairUnit(U32 unitID, bool isQueued) : EEMessage(kEEMRepairUnit)
    {
        mUnitID = unitID;
        mIsQueued = isQueued;
    }
    EEMRepairUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
    bool mIsQueued;
};

ASSERT_SIZE(EEMRepairUnit, 0x18);

class EEMReplantFarms : public EEMessage {
public:
    EEMReplantFarms(U32 unitID) : EEMessage(kEEMReplantFarms), mUnitID(unitID) {}
    EEMReplantFarms(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;                    // kNoUnit for the selected ones
};

ASSERT_SIZE(EEMReplantFarms, 0x14);

// Two of the numbers for the screen after the game that only the player's own machine knows.
class EEMReportStatistics : public EEMessage {
public:
    EEMReportStatistics(S32 unknown10, S32 unknown14) : EEMessage(kEEMReportStatistics)
    {
        mField_10 = unknown10;
        mField_14 = unknown14;
    }
    EEMReportStatistics(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mField_10;
    S32 mField_14;
};

ASSERT_SIZE(EEMReportStatistics, 0x18);

class EEMResign : public EEMessage {
public:
    EEMResign() : EEMessage(kEEMResign, true) {}
    EEMResign(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

ASSERT_SIZE(EEMResign, 0x10);

// Takes an improvement that's still to be paid from a kind of units.
class EEMRemoveImprovement : public EEMessage {
public:
    EEMRemoveImprovement(U32 unitID, S32 improvement) : EEMessage(kEEMRemoveImprovement)
    {
        mUnitID = unitID;
        mImprovement = improvement;
    }
    EEMRemoveImprovement(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
    S32 mImprovement;
};

ASSERT_SIZE(EEMRemoveImprovement, 0x18);

// Takes something off the queue of the selected buildings.
class EEMRemoveTechnology : public EEMessage {
public:
    EEMRemoveTechnology(U32 unitID, S32 technology, bool unknown18, bool isFive) : EEMessage(kEEMRemoveTechnology)
    {
        mUnitID = unitID;
        mTechnology = technology;
        mField_18 = unknown18;
        mIsFive = isFive;
    }
    EEMRemoveTechnology(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;                    // one of them, for its kind
    S32 mTechnology;
    bool mField_18;
    bool mIsFive;                   // five of them
};

ASSERT_SIZE(EEMRemoveTechnology, 0x1c);

// The selected buildings research or make something.
class EEMResearchTechnology : public EEMessage {
public:
    EEMResearchTechnology(U32 unitID, S32 technology, bool isFive)
        : EEMessage(kEEMResearchTechnology)
    {
        mUnitID = unitID;
        mTechnology = technology;
        mIsFive = isFive;
    }
    EEMResearchTechnology(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;                    // one of them, for its kind
    S32 mTechnology;
    bool mIsFive;                   // five of them
};

ASSERT_SIZE(EEMResearchTechnology, 0x1c);

// The selected aircraft land.
class EEMReturnToBase : public EEMessage {
public:
    EEMReturnToBase(U32 unitID, bool unknown14) : EEMessage(kEEMReturnToBase)
    {
        mUnitID = unitID;
        mField_14 = unknown14;
    }
    EEMReturnToBase(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
    bool mField_14;
};

ASSERT_SIZE(EEMReturnToBase, 0x18);

// Adds a group's units to the selection.
class EEMSavedGroupAddSelection : public EEMessage {
public:
    EEMSavedGroupAddSelection(unsigned char group)
        : EEMessage(kEEMSavedGroupAddSelection, true), mGroup(group) {}
    EEMSavedGroupAddSelection(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    unsigned char mGroup;
};

ASSERT_SIZE(EEMSavedGroupAddSelection, 0x14);

class EEMSavedGroupClear : public EEMessage {
public:
    EEMSavedGroupClear(unsigned char group) : EEMessage(kEEMSavedGroupClear), mGroup(group) {}
    EEMSavedGroupClear(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    unsigned char mGroup;
};

ASSERT_SIZE(EEMSavedGroupClear, 0x14);

class EEMSavedGroupCreate : public EEMessage {
public:
    EEMSavedGroupCreate(unsigned char group) : EEMessage(kEEMSavedGroupCreate), mGroup(group) {}
    EEMSavedGroupCreate(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    unsigned char mGroup;
};

ASSERT_SIZE(EEMSavedGroupCreate, 0x14);

class EEMSavedGroupSelect : public EEMessage {
public:
    EEMSavedGroupSelect(unsigned char group, bool isCentering)
        : EEMessage(kEEMSavedGroupSelect, true), mGroup(group), mIsCentering(isCentering) {}
    EEMSavedGroupSelect(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    unsigned char mGroup;
    bool mIsCentering;              // the view too
};

ASSERT_SIZE(EEMSavedGroupSelect, 0x14);

// An aircraft flies to a place at once.
class EEMScrambleAircraft : public EEMessage {
public:
    EEMScrambleAircraft(U32 unitID, S32 x, S32 y) : EEMessage(kEEMScrambleAircraft)
    {
        mUnitID = unitID;
        mX = x;
        mY = y;
    }
    EEMScrambleAircraft(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mX;
    S32 mY;
    U32 mUnitID;
};

ASSERT_SIZE(EEMScrambleAircraft, 0x1c);

class EEMSelectCustomPlayerForChat : public EEMessage {
public:
    EEMSelectCustomPlayerForChat(S32 player, bool isSelected) : EEMessage(kEEMSelectCustomPlayerForChat)
    {
        mPlayer = player;
        mIsSelected = isSelected;
    }
    EEMSelectCustomPlayerForChat(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mPlayer;
    bool mIsSelected;
};

ASSERT_SIZE(EEMSelectCustomPlayerForChat, 0x18);

class EEMSelectPatrolGroup : public EEMessage {
public:
    EEMSelectPatrolGroup(U32 unitID) : EEMessage(kEEMSelectPatrolGroup)
    {
        mUnitID = unitID;
    }
    EEMSelectPatrolGroup(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
};

ASSERT_SIZE(EEMSelectPatrolGroup, 0x14);

class EEMSelectPlayerChatType : public EEMessage {
public:
    EEMSelectPlayerChatType(S32 chatType) : EEMessage(kEEMSelectPlayerChatType)
    {
        mChatType = chatType;
    }
    EEMSelectPlayerChatType(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    S32 mChatType;                  // 0 to 3
};

ASSERT_SIZE(EEMSelectPlayerChatType, 0x14);

// Selects units.
class EEMSelectTheseUnits : public EEMessage {
public:
    EEMSelectTheseUnits(const std::vector<U32> &unitIDs)
        : EEMessage(kEEMSelectTheseUnits, true)
    {
        for (U32 i = 0; i < unitIDs.size(); i++)
            mUnitIDs.push_back(unitIDs[i]);
    }
    EEMSelectTheseUnits(unsigned char *payload) { ImportMessage(payload); }
    virtual ~EEMSelectTheseUnits() {}

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    std::vector<U32> mUnitIDs;
};

ASSERT_SIZE(EEMSelectTheseUnits, 0x20);

class EEMSelectUnit : public EEMessage {
public:
    EEMSelectUnit(U32 unitID) : EEMessage(kEEMSelectUnit, true)
    {
        mUnitID = unitID;
    }
    EEMSelectUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
};

ASSERT_SIZE(EEMSelectUnit, 0x14);

const U32 kMaxPackedUnits = 63;     // of one selection

// Selects the units in a rectangle of the view, or in a list. It goes over the
// network as a list, packed.
class EEMSelectUnits : public EEMessage {
public:
    EEMSelectUnits(const GERectangle &rectangle, U32 kinds, unsigned char type);
    EEMSelectUnits(unsigned char *payload) { ImportMessage(payload); }
    virtual ~EEMSelectUnits() {}

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    static unsigned char FUN_004bd15a(const std::vector<U32> &unitIDs, U32 player, unsigned char *packed);
    static void FUN_004bd2c4(const unsigned char *packed, unsigned char size, std::vector<U32> &unitIDs);

    std::vector<U32> mUnitIDs;
    GERectangle mRectangle;         // of the view
    U32 mKinds;                     // which units the picker takes
    unsigned char mPacked[256];
    unsigned char mPackedSize;
};

ASSERT_SIZE(EEMSelectUnits, 0x138);

class EEMAddUnitsToSelectedGroup : public EEMSelectUnits {
public:
    EEMAddUnitsToSelectedGroup(const GERectangle &rectangle, U32 kinds)
        : EEMSelectUnits(rectangle, kinds, kEEMAddUnitsToSelectedGroup) {}
    EEMAddUnitsToSelectedGroup(unsigned char *payload) : EEMSelectUnits(payload) {}

    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

// Each into the selection, or out of it if it's in.
class EEMAddAndRemoveUnitsFromSelectedGroup : public EEMSelectUnits {
public:
    EEMAddAndRemoveUnitsFromSelectedGroup(const GERectangle &rectangle, U32 kinds)
        : EEMSelectUnits(rectangle, kinds, kEEMAddAndRemoveUnitsFromSelectedGroup) {}
    EEMAddAndRemoveUnitsFromSelectedGroup(unsigned char *payload) : EEMSelectUnits(payload) {}

    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

class EEMSelfDestruct : public EEMessage {
public:
    EEMSelfDestruct() : EEMessage(kEEMSelfDestruct) {}
    EEMSelfDestruct(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Self Destruct"; }
};

ASSERT_SIZE(EEMSelfDestruct, 0x10);

// For the player's allies.
class EEMSendFlare : public EEMessage {
public:
    // The two points are one in the original: its compiler copied this one's as a plain struct
    EEMSendFlare(const U2DPoint<S32> &point)
        : EEMessage(kEEMSendFlare), mPoint(reinterpret_cast<const Class_00409914 &>(point)) {}
    EEMSendFlare(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Send Flare"; }

    Class_00409914 mPoint;
};

ASSERT_SIZE(EEMSendFlare, 0x18);

// The flights of the selected airports get an order.
class EEMSetAirportCommand : public EEMessage {
public:
    EEMSetAirportCommand(S32 command, const GE2DPoint &point, U32 targetID, bool isQueued)
        : EEMessage(kEEMSetAirportCommand), mCommand(command), mPoint(point), mTargetID(targetID),
          mIsQueued(isQueued) {}
    EEMSetAirportCommand(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Set Airport Command"; }

    GE2DPoint mPoint;
    S32 mCommand;
    U32 mTargetID;                  // kNoUnit if it's a place
    bool mIsQueued;
};

ASSERT_SIZE(EEMSetAirportCommand, 0x24);

class EEMSetDiplomaticStance : public EEMessage {
public:
    EEMSetDiplomaticStance(S32 player, S32 stance)
        : EEMessage(kEEMSetDiplomaticStance), mPlayer(player), mStance(stance) {}
    EEMSetDiplomaticStance(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Set Diplomatic Stance"; }

    S32 mPlayer;
    S32 mStance;                    // 0 for allies
};

ASSERT_SIZE(EEMSetDiplomaticStance, 0x18);

// What the units that a building makes will do.
class EEMSetRallyGoal : public EEMessage {
public:
    EEMSetRallyGoal(U32 unitID, const GE2DPoint &point, U32 targetID, bool isQueued)
        : EEMessage(kEEMSetRallyGoal), mPoint(point), mTargetID(targetID), mUnitID(unitID), mIsQueued(isQueued) {}
    EEMSetRallyGoal(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Set Rally Goal"; }

    GE2DPoint mPoint;
    U32 mTargetID;                  // kNoUnit if it's a place
    U32 mUnitID;
    bool mIsQueued;
};

ASSERT_SIZE(EEMSetRallyGoal, 0x24);

// Does nothing, and nothing sends it.
class EEMSetWaterLevel : public EEMessage {
public:
    EEMSetWaterLevel(unsigned char unknown10) : EEMessage(kEEMSetWaterLevel), mField_10(unknown10) {}
    EEMSetWaterLevel(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute() {}
    virtual char *GetMessageLabel() const { return "Set Water Level"; }

    unsigned char mField_10;
};

ASSERT_SIZE(EEMSetWaterLevel, 0x14);

// The selected citizens spread over the farms around a building.
class EEMSmartFarmers : public EEMessage {
public:
    EEMSmartFarmers(U32 unitID, bool isQueued) : EEMessage(kEEMSmartFarmers)
    {
        mIsQueued = isQueued;
        mUnitID = unitID;
    }
    EEMSmartFarmers(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    U32 mUnitID;
    bool mIsQueued;
};

ASSERT_SIZE(EEMSmartFarmers, 0x18);

// The host's: the game's settings are final.
class EEMStartLoading : public EEMessage {
public:
    EEMStartLoading(unsigned char numHumanPlayers, U32 seed)
        : EEMessage(kEEMStartLoading), mNumHumanPlayers(numHumanPlayers), mSeed(seed) {}
    EEMStartLoading(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Start Loading"; }

    unsigned char mNumHumanPlayers;
    U32 mSeed;
};

ASSERT_SIZE(EEMStartLoading, 0x18);

class EEMStartLoadingResponse : public EEMessage {
public:
    EEMStartLoadingResponse(unsigned char slot, unsigned char player, unsigned char unknown12)
        : EEMessage(kEEMStartLoadingResponse, true), mSlot(slot), mPlayer(player), mField_12(unknown12) {}
    EEMStartLoadingResponse(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Start Loading Response"; }

    unsigned char mSlot;
    unsigned char mPlayer;
    unsigned char mField_12;
};

ASSERT_SIZE(EEMStartLoadingResponse, 0x14);

// The developers'.
class EEMSnapToDaylight : public EEMessage {
public:
    EEMSnapToDaylight() : EEMessage(kEEMSnapToDaylight) {}
    EEMSnapToDaylight(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Snap to Daylight"; }
};

ASSERT_SIZE(EEMSnapToDaylight, 0x10);

class EEMStopActiveGroup : public EEMessage {
public:
    EEMStopActiveGroup() : EEMessage(kEEMStopActiveGroup) {}
    EEMStopActiveGroup(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

ASSERT_SIZE(EEMStopActiveGroup, 0x10);

// The developers'.
class EEMToggleCollisionDetection : public EEMessage {
public:
    EEMToggleCollisionDetection(S32 unknown10, S32 unknown14)
        : EEMessage(kEEMToggleCollisionDetection), mField_10(unknown10), mField_14(unknown14) {}
    EEMToggleCollisionDetection(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Toggle Collision Detection"; }

    S32 mField_10;
    S32 mField_14;
};

ASSERT_SIZE(EEMToggleCollisionDetection, 0x18);

// The developers'.
class EEMToggleDayNight : public EEMessage {
public:
    EEMToggleDayNight() : EEMessage(kEEMToggleDayNight) {}
    EEMToggleDayNight(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Toggle Day/Night"; }
};

ASSERT_SIZE(EEMToggleDayNight, 0x10);

// The selected transports unload at a place.
class EEMUnloadTransport : public EEMessage {
public:
    EEMUnloadTransport(S32 unknown10, S32 x, S32 y)
        : EEMessage(kEEMUnloadTransport), mField_10(unknown10), mX(x), mY(y) {}
    EEMUnloadTransport(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Unload Unit(s) From Transport"; }

    S32 GetX() const { return mX; }
    S32 GetY() const { return mY; }

    S32 mField_10;
    S32 mX;
    S32 mY;
};

ASSERT_SIZE(EEMUnloadTransport, 0x1c);

class EEMUnselectAllUnits : public EEMessage {
public:
    EEMUnselectAllUnits() : EEMessage(kEEMUnselectAllUnits, true) {}
    EEMUnselectAllUnits(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
};

ASSERT_SIZE(EEMUnselectAllUnits, 0x10);

// A player's ping, for the lobby.
class EEMUpdatePingStat : public EEMessage {
public:
    EEMUpdatePingStat(unsigned char player, float ping)
        : EEMessage(kEEMUpdatePingStat), mPlayer(player), mPing(ping) {}
    EEMUpdatePingStat(unsigned char *payload) { ImportMessage(payload); }

    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const;

    float mPing;
    unsigned char mPlayer;
};

ASSERT_SIZE(EEMUpdatePingStat, 0x18);

// Pays an improvement for a unit's kind.
class EEMImproveUnit : public EEMessage {
public:
    EEMImproveUnit(U32 unitID, S32 improvement) : EEMessage(kEEMImproveUnit)
    {
        mUnitID = unitID;
        mImprovement = improvement;
    }
    EEMImproveUnit(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Upgrade Unit"; }

    U32 mUnitID;
    S32 mImprovement;
};

ASSERT_SIZE(EEMImproveUnit, 0x18);

// The developers', while they record.
class EEMZoomInfo : public EEMessage {
public:
    EEMZoomInfo(float zoom) : EEMessage(kEEMZoomInfo), mZoom(zoom) {}
    EEMZoomInfo(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Zoom Info"; }

    float mZoom;
};

ASSERT_SIZE(EEMZoomInfo, 0x14);

class EEMSetUnitBehavior : public EEMessage {
public:
    EEMSetUnitBehavior(S32 behavior) : EEMessage(kEEMSetUnitBehavior) { mBehavior = behavior; }
    EEMSetUnitBehavior(unsigned char *payload) { ImportMessage(payload); }

    virtual void ExportMessage(unsigned char **payload, U32 &size);
    virtual U32 ExportSize();
    virtual void ImportMessage(unsigned char *payload);
    virtual bool IsResponse(NEMessage *message);
    virtual void Execute();
    virtual char *GetMessageLabel() const { return "Set Unit Behavior"; }

    S32 mBehavior;                  // a row of dbunitbehavior
};

ASSERT_SIZE(EEMSetUnitBehavior, 0x14);

#endif
