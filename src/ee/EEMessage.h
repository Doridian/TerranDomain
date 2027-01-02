// EEMessage: the base of the game's own messages (EEMessages.h), sent over the
// engine's (lle's NEMessage). "Communications\EEMessage.cpp" has them all.
#ifndef EE_EEMESSAGE_H
#define EE_EEMESSAGE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/NEMessage.h"

// The type, a message's second byte. The names are the classes'. 0x45 and 0x69 aren't used.
enum EEMessageType {
    kEEMEdictProposal = 0x41,
    kEEMEdictVote,
    kEEMNewEdictEnacted,
    kEEMPayTribute,
    kEEMEdictPreProposal = 0x46,
    kEEMEdictPreProposalResponse,
    kEEMSelectUnit,
    kEEMAddUnitToSelectedGroup,
    kEEMRemoveUnitFromSelectedGroup,
    kEEMUnselectAllUnits,
    kEEMAttackUnit,
    kEEMPathTo,
    kEEMSelectUnits,
    kEEMAddUnitsToSelectedGroup,
    kEEMAddAndRemoveUnitsFromSelectedGroup,
    kEEMGatherResource,
    kEEMResearchTechnology,
    kEEMRemoveTechnology,
    kEEMSetWaterLevel,
    kEEMMakeWorldVisible,
    kEEMBuildUnit,
    kEEMRepairUnit,
    kEEMHaltSelectedGroup,
    kEEMBuildWall,
    kEEMChat,
    kEEMFullPlayerInformation,
    kEEMKillUnit,
    kEEMStartLoading,
    kEEMStartLoadingResponse,
    kEEMGameSpeed,
    kEEMGameOptions,
    kEEMDropoffResource,
    kEEMToggleDayNight,
    kEEMSnapToDaylight,
    kEEMLoadOrSaveGame,
    kEEMToggleCollisionDetection,
    kEEMSetRallyGoal,
    kEEMLoadTransport,
    kEEMUnloadTransport,
    kEEMPlayerSlotInfo = 0x6a,
    kEEMHackANewUnit,
    kEEMIncrementEpic,
    kEEMRecordFrames,
    kEEMCameraLocationInfo,
    kEEMZoomInfo,
    kEEMAttackPlayers,
    kEEMLoadUnitData,
    kEEMAddPatrolPoint,
    kEEMPatrol,
    kEEMSelectPatrolGroup,
    kEEMCastCalamity,
    kEEMAlwaysAddUnitToSelectedGroup,
    kEEMImproveUnit,
    kEEMChangeFormation,
    kEEMExplore,
    kEEMUpdatePingStat,
    kEEMLoadGarrison,
    kEEMMigrationSlotInfo,
    kEEMInGameChat,
    kEEMCivUpgradesRequested,
    kEEMCivUpgradesPurchased,
    kEEMSetAirportCommand,
    kEEMReplantFarms,
    kEEMSavedGroupAddSelection,
    kEEMSavedGroupCreate,
    kEEMSavedGroupSelect,
    kEEMCheatCode,
    kEEMBuildGate,
    kEEMClearAirportCommands,
    kEEMEnterShiftMode,
    kEEMExitShiftMode,
    kEEMStopActiveGroup,
    kEEMRemoveImprovement,
    kEEMLockUnlock,
    kEEMChangeSelectedUnitCollisionSphere,
    kEEMIncrementRallyTimer,
    kEEMSmartFarmers,
    kEEMReturnToBase,
    kEEMGameRestarting,
    kEEMHealUnit,
    kEEMSavedGroupClear,
    kEEMLoadPercent,
    kEEMImmediateCargoUnload,
    kEEMSelectTheseUnits,
    kEEMLoadMainScreen,
    kEEMLoadMainScreenResponse,
    kEEMSetDiplomaticStance,
    kEEMLoadOrSaveGameResponse,
    kEEMAddRemoveResources,
    kEEMSendFlare,
    kEEMEndCinematic,
    kEEMSetUnitBehavior,
    kEEMAttackGround,
    kEEMScrambleAircraft,
    kEEMSelectPlayerChatType,
    kEEMSelectCustomPlayerForChat,
    kEEMResign,
    kEEMDisband,
    kEEMSelfDestruct,
    kEEMReportStatistics,
    kEEMCivTimerExpired,
    kEEMLagStatus,
    kEEMFullGameOptions,
    kEEMPlayerInformation,
#ifdef PORT
    kEEMEndDialog,              // the port's own
    kEEMGoFanatic,              // The Art of Conquest's: aoc/PowerMessages.h
    kEEMJITManufacturing,
    kEEMExchangeResources,
#endif
};

class EEMessage : public NEMessage {
public:
    EEMessage(unsigned char type = kNEMUnknown, bool isExecutedAlways = false)
        : NEMessage(type), mIsExecutedAlways(isExecutedAlways) {}
    virtual ~EEMessage() {}

    virtual bool GetIsAvailableToSend() const { return !DAT_008cfa04 || mIsExecutedAlways; }

    static bool DAT_008cfa04;

    void FUN_004b18c5();        // executes one that has to do with a selection: it's the player's from now on
    void FUN_004b1a29();        // executes an order, if it was given for the selection that the player has here

    static void FUN_004b18a8();                                 // registers all types, unused ones too
    static NEMessage *FUN_004b1b31(unsigned char *inMemory);    // makes one out of its bytes

    // For a player's order: the serial of his last change of selection. Whoever
    // executes it with another selection than the sender saw drops it.
    unsigned char mSelectionSerial;
    // it changes the selection itself, or has nothing to do with it. Not in the payload
    bool mIsExecutedAlways;
};

ASSERT_SIZE(EEMessage, 0x10);

#endif
