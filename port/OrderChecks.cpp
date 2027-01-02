#include <math.h>
#include <vector>

#include "OrderChecks.h"

#include "../src/lle/GETerrainMesh.h"
#include "../src/lle/NEMessages.h"
#include "../src/lle/U2DPoint.h"
#include "../src/ee/EEButtonObject.h"
#include "../src/ee/EECalamityManager.h"
#include "../src/ee/EECheatCodes.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEFormation.h"
#include "../src/ee/EEGameOptions.h"
#include "../src/ee/EEMap.h"
#include "../src/ee/EEMessages.h"
#include "../src/ee/EEPlayer.h"
#include "../src/ee/EESelectedGroup.h"
#include "../src/ee/EEServer.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EETile.h"
#include "../src/ee/EEUCBuilding.h"
#include "../src/ee/EEUCGate.h"
#include "../src/ee/EEUCUpgradeTable.h"
#include "../src/aoc/PowerMessages.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEUnitClassUpgrade.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/EEWorldTable.h"
#include "../src/ee/EmpireEarth.h"
#include "../src/ee/UnitFunctions.h"

#define WORLD EEWorld::DAT_00918300

enum {
    kFirstResource = 2, kLastResource = 6,
    kChatTypes = 4,
    kColors = 16, kTeams = 4, kCitizenBonuses = 20,     // the lobby's lists
    kBlankButton = 11,                                  // dbtechtree.button: what no menu offers
    kGameSpeedLimits = 43                               // a row of the world's table
};
static const U32 kMostTribute = 99999;                  // the dialog's
static const float kFarthest = 16384.0f;                // from the map, for a place that needn't be on it

// Who may send a message (docs/NETWORK.md, "From")
enum Sender {
    kFromNobody,                // from the host, from the editor, or from nobody any more
    kFromPlayers,
    kFromCheaters,              // from players, if the game allows cheats
    kFromLobby                  // from who is only joining or loading, too
};

static Sender GetSenderOf(unsigned char type)
{
    switch (type) {
    case kEEMPayTribute:
    case kEEMSelectUnit:
    case kEEMAddUnitToSelectedGroup:
    case kEEMRemoveUnitFromSelectedGroup:
    case kEEMUnselectAllUnits:
    case kEEMAttackUnit:
    case kEEMPathTo:
    case kEEMSelectUnits:
    case kEEMAddUnitsToSelectedGroup:
    case kEEMAddAndRemoveUnitsFromSelectedGroup:
    case kEEMGatherResource:
    case kEEMResearchTechnology:
    case kEEMRemoveTechnology:
    case kEEMBuildUnit:
    case kEEMRepairUnit:
    case kEEMHaltSelectedGroup:
    case kEEMBuildWall:
    case kEEMKillUnit:
    case kEEMGameSpeed:
    case kEEMDropoffResource:
    case kEEMSetRallyGoal:
    case kEEMLoadTransport:
    case kEEMUnloadTransport:
    case kEEMAddPatrolPoint:
    case kEEMPatrol:
    case kEEMSelectPatrolGroup:
    case kEEMCastCalamity:
    case kEEMAlwaysAddUnitToSelectedGroup:
    case kEEMImproveUnit:
    case kEEMChangeFormation:
    case kEEMExplore:
    case kEEMLoadGarrison:
    case kEEMInGameChat:
    case kEEMCivUpgradesRequested:
    case kEEMSetAirportCommand:
    case kEEMReplantFarms:
    case kEEMSavedGroupAddSelection:
    case kEEMSavedGroupCreate:
    case kEEMSavedGroupSelect:
    case kEEMCheatCode:                     // looks itself whether there are cheats
    case kEEMBuildGate:
    case kEEMClearAirportCommands:
    case kEEMEnterShiftMode:
    case kEEMExitShiftMode:
    case kEEMStopActiveGroup:
    case kEEMRemoveImprovement:
    case kEEMLockUnlock:
    case kEEMIncrementRallyTimer:
    case kEEMSmartFarmers:
    case kEEMReturnToBase:
    case kEEMHealUnit:
    case kEEMSavedGroupClear:
    case kEEMImmediateCargoUnload:
    case kEEMSelectTheseUnits:
    case kEEMSetDiplomaticStance:
    case kEEMSendFlare:
    case kEEMEndCinematic:                  // Escape, for anybody
    case kEEMEndDialog:
    case kEEMGoFanatic:                     // these three do nothing without the power
    case kEEMJITManufacturing:
    case kEEMExchangeResources:
    case kEEMSetUnitBehavior:
    case kEEMAttackGround:
    case kEEMScrambleAircraft:
    case kEEMSelectPlayerChatType:
    case kEEMSelectCustomPlayerForChat:
    case kEEMResign:
    case kEEMDisband:
    case kEEMSelfDestruct:
    case kEEMReportStatistics:
        return kFromPlayers;
    case kEEMMakeWorldVisible:
    case kEEMHackANewUnit:
    case kEEMLoadUnitData:
    case kEEMAddRemoveResources:
        return kFromCheaters;
    case kEEMChat:
    case kEEMStartLoadingResponse:
    case kEEMLoadMainScreenResponse:
    case kEEMLoadOrSaveGameResponse:
    case kEEMLoadPercent:
    case kEEMPlayerInformation:
    case kNEMXferStatus:
    case kNEMClientRequestPause:
        return kFromLobby;
    }
    return kFromNobody;
}

template <class T> static const T &As(const NEMessage &message) { return static_cast<const T &>(message); }

static bool IsStance(S32 stance) { return stance == 0 || stance == 1; }

static bool IsAnyPlayer(S32 number)
{
    return number > 0 && number < (S32)WORLD.mPlayerCount && WORLD.GetPlayer(number) != NULL;
}

static bool IsClass(S32 index) { return index >= 0 && EEUnitClass::GetExists(index); }

// 3 and 4 are the game's own: the panel has no button for them, and gives up when it is to show one
static bool IsBehaviorOfPanel(S32 behavior) { return behavior == 0 || behavior == 1 || behavior == 2 || behavior == 5; }

// The numbers in a message that the game uses as indexes, as far as they can be told from the message alone
static bool AreNumbersValid(const NEMessage &message)
{
    switch (message.GetType()) {
    case kEEMSavedGroupAddSelection:
        return As<EEMSavedGroupAddSelection>(message).mGroup < kSavedGroupCount;
    case kEEMSavedGroupCreate:
        return As<EEMSavedGroupCreate>(message).mGroup < kSavedGroupCount;
    case kEEMSavedGroupSelect:
        return As<EEMSavedGroupSelect>(message).mGroup < kSavedGroupCount;
    case kEEMSavedGroupClear:
        return As<EEMSavedGroupClear>(message).mGroup < kSavedGroupCount;
    case kEEMChangeFormation:
        return (U32)As<EEMChangeFormation>(message).mFormation < kFormationCount;
    case kEEMSetUnitBehavior:
        return IsBehaviorOfPanel(As<EEMSetUnitBehavior>(message).mBehavior);
    case kEEMSelectPlayerChatType:
        return (U32)As<EEMSelectPlayerChatType>(message).mChatType < kChatTypes;
    case kEEMSelectCustomPlayerForChat:
        return (U32)As<EEMSelectCustomPlayerForChat>(message).mPlayer < kPlayerCount;
    case kEEMLoadPercent:
        return (U32)As<EEMLoadPercent>(message).mPlayer < kPlayerCount;
    case kEEMSetDiplomaticStance: {
        const EEMSetDiplomaticStance &order = As<EEMSetDiplomaticStance>(message);
        return (U32)order.mPlayer < kPlayerCount && IsStance(order.mStance);
    }
    case kEEMAddRemoveResources: {
        S32 resource = As<EEMAddRemoveResources>(message).mResource;
        return resource >= kFirstResource && resource <= kLastResource;
    }
    case kEEMExchangeResources: {
        S32 resource = As<EEMExchangeResources>(message).mResource;
        return resource >= kFirstResource && resource <= kLastResource;
    }
    case kEEMPayTribute: {
        const EEMPayTribute &order = As<EEMPayTribute>(message);
        return order.mPlayer < kPlayerCount && order.mResource2 <= kMostTribute && order.mResource3 <= kMostTribute
            && order.mResource4 <= kMostTribute && order.mResource5 <= kMostTribute && order.mResource6 <= kMostTribute;
    }
    case kEEMImproveUnit:
        return (U32)As<EEMImproveUnit>(message).mImprovement < kUpgradeCount;
    case kEEMRemoveImprovement:
        return (U32)As<EEMRemoveImprovement>(message).mImprovement < kUpgradeCount;
    }
    return true;
}

// The player a message names, if it has to be the sender; 0 if it names none
static U32 GetNamedSender(const NEMessage &message)
{
    switch (message.GetType()) {
    case kEEMBuildWall:
        return As<EEMBuildWall>(message).mPlayer;
    case kEEMBuildGate:
        return As<EEMBuildGate>(message).mPlayer;
    case kEEMCivUpgradesRequested:
        return As<EEMCivUpgradesRequested>(message).mPlayer;
    case kEEMAddRemoveResources:
        return As<EEMAddRemoveResources>(message).mPlayer;
    }
    return 0;
}

static bool HasNamedSender(unsigned char type)
{
    return type == kEEMBuildWall || type == kEEMBuildGate || type == kEEMCivUpgradesRequested
        || type == kEEMAddRemoveResources;
}

// A guest's setting in the lobby
static bool IsSettingAllowed(const EEMPlayerInformation &information, U32 place)
{
    if (information.mPlayer != place)
        return false;
    switch (information.mOption) {
    case kPlayerOptionType:
        return information.mValue == kPlayerTypeHuman || information.mValue == kPlayerTypeObserver;
    case kPlayerOptionColor:
        return information.mValue < kColors;
    case kPlayerOptionTeam:
        return information.mValue <= kTeams;
    case kPlayerOptionCivilization:
        return information.mValue <= kCitizenBonuses;
    case kPlayerOptionIsReady:
        return true;
    }
    return false;                                       // the ping is for the host to say
}

bool IsMessageAllowed(const NEMessage &message, unsigned char slot)
{
    unsigned char type = message.GetType();
    Sender from = GetSenderOf(type);

    if (from == kFromNobody || (from == kFromCheaters && !WORLD.mUnknownb9a) || !AreNumbersValid(message))
        return false;
    if (from != kFromLobby) {
        // without one, IsOrderAllowed says no
        EEPlayer *sender = WORLD.FUN_0052e6ef(slot);
        return sender == NULL || !HasNamedSender(type) || GetNamedSender(message) == sender->mPlayerNumber;
    }

    EEServer &server = *static_cast<EEServer *>(DAT_0091984c);
    U32 place = server.FUN_004c37f7(slot);
    bool hasPlace = place < kNumPlayerOptions && server.FUN_004c37c4((unsigned char)place) == slot;

    switch (type) {
    case kEEMStartLoadingResponse: {
        const EEMStartLoadingResponse &response = As<EEMStartLoadingResponse>(message);
        // the place is always 0
        return response.mSlot == slot && response.mPlayer > 0 && response.mPlayer < kPlayerCount
            && response.mField_12 < kNumPlayerOptions;
    }
    case kEEMLoadMainScreenResponse: {
        const EEMLoadMainScreenResponse &response = As<EEMLoadMainScreenResponse>(message);
        return response.mSlot == slot && response.mPlayer > 0 && response.mPlayer < kPlayerCount;
    }
    case kEEMPlayerInformation:
        return hasPlace && IsSettingAllowed(As<EEMPlayerInformation>(message), place);
    case kNEMXferStatus:
        return hasPlace && As<NEMXferStatus>(message).GetClientSlot() == place;
    }
    return true;
}

// -- For every copy

static bool IsOnMap(S32 x, S32 y) { return x >= 0 && y >= 0 && WORLD.GetMap()->GetTile(x, y) != NULL; }

static bool IsNear(float x, float y) { return fabsf(x) <= kFarthest && fabsf(y) <= kFarthest; }   // no NaN, either

static bool IsOnMap(const GE2DPoint &point)
{
    // -0.5 would be cut to 0
    return IsNear(point.GetX(), point.GetY()) && point.GetX() >= 0.0f && point.GetY() >= 0.0f
        && IsOnMap((S32)point.GetX(), (S32)point.GetY());
}

// All corners of the tiles from the first to before the end
static bool IsGroundThere(S32 left, S32 bottom, S32 right, S32 top)
{
    const GETerrainMesh &mesh = WORLD.GetMap()->GetTerrainMesh();

    for (S32 x = left; x <= right; x++)
        for (S32 y = bottom; y <= top; y++)
            if (x < 0 || y < 0 || !mesh.GetIsValidPoint(x, y))
                return false;
    for (S32 x = left; x < right; x++)
        for (S32 y = bottom; y < top; y++)
            if (!IsOnMap(x, y))
                return false;
    return true;
}

static bool IsBuilding(EEUnitClass &unitClass)
{
    return unitClass.Slot54() || unitClass.mClassType == kClassNavalBuilding;
}

// Whether all of a building is on the map, as the mouse asks for; its place is the corner with the smallest numbers
static bool IsBuildingOnMap(EEUnitClass &unitClass, S32 x, S32 y)
{
    S32 size = unitClass.mField_194;
    S32 left = x, right = x + size, bottom = y, top = y + size;

    // as FUN_00635629: the airport has four parts in a row
    if (unitClass.mIndex == kUnitAirport)
        switch (dynamic_cast<EEUCBuilding &>(unitClass).FUN_00600e64(x, y)) {
        case 0:
            top = y + size * 4;
            break;
        case 1:
            bottom = y - size * 3;
            break;
        case 2:
            right = x + size * 4;
            break;
        default:
            left = x - size * 3;
            break;
        }
    return IsGroundThere(left, bottom, right, top);
}

static EETechTreeNode *GetTechnology(EEPlayer &player, S32 id) { return player.GetTechTree()->FUN_004019a1(id); }

// The unit or building that a technology makes; NULL for none
static EEUnitClass *GetMade(EETechTreeNode *technology)
{
    return technology != NULL && IsClass(technology->GetMadeObject())
        ? EEUnitClass::DAT_009418a0[technology->GetMadeObject()] : NULL;
}

static EEUnit *GetUnit(U32 id) { return WORLD.GetUnit(id); }

static bool IsOwn(EEUnit *unit, EEPlayer &player) { return unit->GetPlayer() == &player; }

// A unit that is gone is the game's to see. One that's there has to be the sender's
static bool IsOwnOrGone(U32 id, EEPlayer &player)
{
    EEUnit *unit = GetUnit(id);
    return unit == NULL || IsOwn(unit, player);
}

static bool IsComplexOrGone(U32 id)
{
    EEUnit *unit = GetUnit(id);
    return unit == NULL || unit->GetComplexUnit() != NULL;
}

static bool AreAllComplex(const std::vector<U32> &ids, EEPlayer &player)
{
    for (size_t i = 0; i < ids.size(); i++) {
        EEUnit *unit = (EEUnit *)player.FUN_0055fafb(ids[i]);
        if (unit != NULL && unit->GetComplexUnit() == NULL)
            return false;
    }
    return true;
}

static bool IsGateAllowed(const EEMBuildGate &order, EEPlayer &sender)
{
    EEUnitClass *made = GetMade(GetTechnology(sender, order.mTechnology));
    if (made == NULL || made->mClassType != kClassGate || order.mDirection < kGateAlongX || order.mDirection > kGateUpwards
        || !IsOnMap(order.mPoint))
        return false;

    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    U32 walls = 0;
    FUN_00602b38(U2DPoint<S32>((S32)order.mPoint.GetX(), (S32)order.mPoint.GetY()), order.mDirection, tiles);
    FUN_0063646b(tiles, units);
    for (size_t i = 0; i < units.size() && walls < kGateParts; i++)
        if (units[i]->mClass->mIsInSet9) {
            if (!IsOwn(units[i], sender) || units[i]->GetComplexUnit() == NULL)
                return false;
            walls++;
        }
    return walls == kGateParts;
}

static bool IsNewUnitAllowed(const EEMHackANewUnit &order, EEPlayer &sender)
{
    S32 index = order.mObject == kUnitClassCount ? (S32)sender.mUnknowna2c : order.mObject;
    if (index == kUnitClassCount)
        return true;                                    // none is chosen, and none is made
    // the world is a player, too: trees and animals are its
    if (!IsClass(index) || (order.mPlayer != 0 && !IsAnyPlayer(order.mPlayer)) || !IsOnMap(order.mPoint))
        return false;

    EEUnitClass &unitClass = *EEUnitClass::DAT_009418a0[index];
    if (!IsBuilding(unitClass))
        return true;
    float half = 0.0f;
    if (unitClass.Slot54())                             // the point is its middle
        half = (S32)WORLD.GetPlayer(order.mPlayer)->GetUpgrade(index)->GetField_e8() / 2;
    float x = order.mPoint.GetX() - half, y = order.mPoint.GetY() - half;
    return x >= 0.0f && y >= 0.0f && IsBuildingOnMap(unitClass, (S32)x, (S32)y);
}

static bool AreGates(EESelectedGroup &selection)
{
    for (U32 i = 0; i < selection.FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection.FUN_0055d81b(i);
        if (unit->mClass->mClassType != kClassGate)
            return false;
        // the last of its parts, and the two that open
        while (unit->mUnknown1d0 != NULL)
            unit = unit->mUnknown1d0;
        for (U32 part = 0; part < 3; part++) {
            unit = unit->mUnknown1cc;
            if (unit == NULL)
                return false;
        }
    }
    return true;
}

static bool HasFlight(EESelectedGroup &selection, U32 flight)
{
    for (U32 i = 0; i < selection.FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection.FUN_0055d81b(i);
        if (unit != NULL && unit->mClass->mIndex == kUnitAirport && flight >= unit->FUN_004446d3())
            return false;
    }
    return true;
}

static bool IsPatrolAllowed(U32 id, EESelectedGroup &selection)
{
    EEComplexUnit *first = selection.FUN_004039d7();
    EEUnit *flag = id == kNoUnit ? NULL : GetUnit(id);

    // a flag that is selected only takes the other's place
    return flag == NULL || first == NULL || first->mClass->mIndex == kUnitPathPoint || flag->GetComplexUnit() == NULL
        || flag->GetComplexUnit()->mUnknown1c4 != NULL;
}

static bool IsRallyGoalAllowed(const EEMSetRallyGoal &order, EEPlayer &sender)
{
    EEUnit *building = GetUnit(order.mUnitID);
    if (building == NULL)
        return true;
    if (!IsOwn(building, sender) || building->GetComplexUnit() == NULL)
        return false;
    if (!IsNear(order.mPoint.GetX(), order.mPoint.GetY()))
        return false;
    EEUnit *target = order.mTargetID == kNoUnit ? NULL : GetUnit(order.mTargetID);
    return target == NULL || target->GetTile() != NULL || IsOwn(target, sender);      // one inside of another has no tile
}

static bool IsSpeedAllowed(float speed)
{
    static const float kRounding = 0.001f;

    if (!isfinite(speed))
        return false;
    if (speed == WORLD.GetGameSpeed())
        return true;
    return !WORLD.mOptions.mLockSpeed && speed >= DAT_00917bb0.GetField_0(kGameSpeedLimits) - kRounding
        && speed <= DAT_00917bb0.GetField_4(kGameSpeedLimits) + kRounding;
}

// Some aren't for a game with several players
static bool IsCheatAllowed(U32 cheat)
{
    std::map<U32, bool>::const_iterator found = gCheatCodes->mIsForOneOnly.find(cheat);
    return !DAT_0091984c->GetIsMultiplayerSession() || (found != gCheatCodes->mIsForOneOnly.end() && !found->second);
}

bool IsOrderAllowed(const EEMessage &order)
{
    unsigned char type = order.GetType();
    Sender from = GetSenderOf(type);

    // what the host's machine and the editor send stays theirs: IsMessageAllowed has kept it from everyone else
    if (from == kFromNobody || from == kFromLobby)
        return true;
    if (from == kFromCheaters && !WORLD.mUnknownb9a && DAT_0091984c->GetIsMultiplayerSession())
        return false;
    if (!AreNumbersValid(order))
        return false;
    if (type == kEEMEndCinematic)
        return true;

    EEPlayer *player = WORLD.FUN_0052e6ef(order.GetOriginatingSlot());
    if (player == NULL)
        return false;
    // who is out of the game, or only watches, has these left (EEMessage::GetIsAvailableToSend)
    if (player->mUnknown467 && !order.mIsExecutedAlways)
        return false;
    if (HasNamedSender(type) && GetNamedSender(order) != player->mPlayerNumber)
        return false;

    EEPlayer &sender = *player;
    EESelectedGroup &selection = *sender.mSelection;

    switch (type) {
    case kEEMPayTribute: {
        U32 to = As<EEMPayTribute>(order).mPlayer;      // PayTribute itself looks how much there is
        return IsAnyPlayer(to) && to != sender.mPlayerNumber;
    }
    case kEEMSetDiplomaticStance: {
        S32 other = As<EEMSetDiplomaticStance>(order).mPlayer;
        return IsAnyPlayer(other) && other != (S32)sender.mPlayerNumber && !WORLD.GetLockTeams();
    }
    case kEEMGameSpeed:
        return IsSpeedAllowed(As<EEMGameSpeed>(order).mSpeed);
    case kEEMCheatCode:
        return IsCheatAllowed(As<EEMCheatCode>(order).mCheat);
    case kEEMLoadUnitData:
        return As<EEMLoadUnitData>(order).mObject == kUnitClassCount || IsClass(As<EEMLoadUnitData>(order).mObject);
    case kEEMHackANewUnit:
        return IsNewUnitAllowed(As<EEMHackANewUnit>(order), sender);

    case kEEMSelectUnits:
    case kEEMAddUnitsToSelectedGroup:
    case kEEMAddAndRemoveUnitsFromSelectedGroup:
        return AreAllComplex(As<EEMSelectUnits>(order).mUnitIDs, sender);
    case kEEMSelectPatrolGroup: {
        EEUnit *flag = GetUnit(As<EEMSelectPatrolGroup>(order).mUnitID);
        return flag == NULL || flag->GetComplexUnit() == NULL || flag->GetComplexUnit()->mUnknown1c4 != NULL;
    }
    case kEEMPatrol:
        return IsPatrolAllowed(As<EEMPatrol>(order).mUnitID, selection);
    case kEEMLockUnlock:
        return AreGates(selection);
    case kEEMIncrementRallyTimer:
        return HasFlight(selection, As<EEMIncrementRallyTimer>(order).mFlight);

    case kEEMResearchTechnology: {
        const EEMResearchTechnology &research = As<EEMResearchTechnology>(order);
        EETechTreeNode *technology = GetTechnology(sender, research.mTechnology);
        return technology != NULL && technology->GetMadeObject() < kUnitClassCount && IsOwnOrGone(research.mUnitID, sender);
    }
    case kEEMRemoveTechnology:
        return IsOwnOrGone(As<EEMRemoveTechnology>(order).mUnitID, sender);
    case kEEMReplantFarms: {
        // each machine sends it for every new granary, whoever has it: the owner's is enough, and any for a computer's
        EEUnit *granary = GetUnit(As<EEMReplantFarms>(order).mUnitID);
        return granary == NULL || IsOwn(granary, sender) || granary->GetPlayer()->mUnknown464 == kNESlotAll;
    }
    case kEEMImproveUnit:
        return IsOwnOrGone(As<EEMImproveUnit>(order).mUnitID, sender);
    case kEEMRemoveImprovement:
        return IsOwnOrGone(As<EEMRemoveImprovement>(order).mUnitID, sender);
    case kEEMScrambleAircraft: {
        const EEMScrambleAircraft &scramble = As<EEMScrambleAircraft>(order);
        return IsOwnOrGone(scramble.mUnitID, sender) && IsOnMap(scramble.mX, scramble.mY);
    }
    case kEEMImmediateCargoUnload: {
        const EEMImmediateCargoUnload &unload = As<EEMImmediateCargoUnload>(order);
        return IsOwnOrGone(unload.mUnitID, sender) && IsComplexOrGone(unload.mUnitID) && IsComplexOrGone(unload.mCargoID);
    }
    case kEEMLoadTransport: {
        U32 passenger = As<EEMLoadTransport>(order).mPassengerID;
        return passenger == kNoUnit || (IsOwnOrGone(passenger, sender) && IsComplexOrGone(passenger));
    }
    case kEEMRepairUnit:
        return IsComplexOrGone(As<EEMRepairUnit>(order).mUnitID);
    case kEEMHealUnit:
        return IsComplexOrGone(As<EEMHealUnit>(order).mUnitID);
    case kEEMSetRallyGoal:
        return IsRallyGoalAllowed(As<EEMSetRallyGoal>(order), sender);
    case kEEMCastCalamity: {
        const EEMCastCalamity &cast = As<EEMCastCalamity>(order);
        EETechTreeNode *technology = GetTechnology(sender, cast.mTechnology);
        return technology != NULL && EECalamityManager::Instance()->FUN_004a8fb7(technology->GetField_cc()) != NULL
            && IsOwnOrGone(cast.mUnitID, sender);
    }

    case kEEMBuildUnit: {
        const EEMBuildUnit &build = As<EEMBuildUnit>(order);
        EETechTreeNode *technology = GetTechnology(sender, build.mTechnology);
        EEUnitClass *made = GetMade(technology);
        return made != NULL && technology->mButton != NULL && technology->mButton != EEButtonObject::FUN_005bb037(kBlankButton)
            && IsBuilding(*made) && IsOnMap(build.mPoint)
            && IsBuildingOnMap(*made, (S32)build.mPoint.GetX(), (S32)build.mPoint.GetY());
    }
    case kEEMBuildWall: {
        const EEMBuildWall &build = As<EEMBuildWall>(order);
        EETechTreeNode *technology = GetTechnology(sender, build.mTechnology);
        return GetMade(technology) != NULL && technology->mData->mKind == kTechWall && IsOnMap(build.mStart)
            && IsOnMap(build.mEnd);
    }
    case kEEMBuildGate:
        return IsGateAllowed(As<EEMBuildGate>(order), sender);

    case kEEMPathTo: {
        const EEMPathTo &path = As<EEMPathTo>(order);   // from outside of the map it takes the nearest tile
        return IsNear(path.mX, path.mY) && (!path.mShouldFace || isfinite(path.mYaw));
    }
    case kEEMAttackGround:
        return IsOnMap(GE2DPoint(As<EEMAttackGround>(order).mX, As<EEMAttackGround>(order).mY));
    case kEEMAddPatrolPoint:
        return IsOnMap(As<EEMAddPatrolPoint>(order).mPoint);
    case kEEMSetAirportCommand:
        return IsNear(As<EEMSetAirportCommand>(order).mPoint.GetX(), As<EEMSetAirportCommand>(order).mPoint.GetY());
    case kEEMSendFlare:
        return IsOnMap(As<EEMSendFlare>(order).mPoint.x, As<EEMSendFlare>(order).mPoint.y);
    }
    return true;
}

// -- A tribute

S32 TributeCost(S32 amount, float tax) { return amount + (S32)(tax * amount); }

S32 PayableTribute(S32 amount, S32 available, float tax)
{
    if (TributeCost(amount, tax) <= available)
        return amount;
    amount = available > 0 ? (S32)(available / (1.0f + tax)) : 0;
    while (amount > 0 && TributeCost(amount, tax) > available)
        amount--;
    return amount;
}
