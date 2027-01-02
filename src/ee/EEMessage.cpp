#define U2DPOINT_INLINE
#include "CivilizationBuilder.h"
#include "../common/Fixes.h"
#include "EEMessages.h"

#include <windows.h>

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/ISMouse.h"
#include "../lle/TSLocks.h"
#include "../lle/NEMessages.h"
#include "../lle/NERecordPlayback.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/TSThread.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEAAddChatMessage.h"
#include "EEActiveGroup.h"
#include "EEAirTrafficControl.h"
#include "EESelectedGroup.h"
#include "EECalamityManager.h"
#include "EEClient.h"
#include "EECheatCodes.h"
#include "EEComplexUnit.h"
#include "EEDataPreLoading.h"
#include "EEDoppelganger.h"
#include "EEEffect.h"
#include "EEEffectManager.h"
#include "EEFormation.h"
#include "EEGameOptions.h"
#include "EEGraphicEffect.h"
#include "EEGraphics.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEMouse.h"
#include "EEPPatrolGroup.h"
#include "EEPlayer.h"
#include "EEPlayerOrders.h"
#include "EESavedGroup.h"
#include "EEServer.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EETile.h"
#include "EETown.h"
#include "EEUCGate.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGCastCalamity.h"
#include "EEUGExplore.h"
#include "EEUGGather.h"
#include "EEUGHealUnit.h"
#include "EEUGLoadGarrison.h"
#include "EEUGLoadTransport.h"
#include "EEUGLocation.h"
#ifdef PORT
#include "../common/Edition.h"
#endif
#include "EEUGPatrol.h"
#include "EEUCTransport.h"
#include "EEUGUnloadTransport.h"
#include "EEUIEProcessTimerExpired.h"
#include "EEUIFMGMainGroup.h"
#include "EEUIFMainGame.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitBehavior.h"
#include "../lle/NEPacket.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "Points.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "SavedGames.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#include <algorithm>
#include <map>
#include <string.h>
#ifdef PORT
#include "../../port/OrderChecks.h"
#ifdef PORT
#include "../aoc/PowerMessages.h"
#include "../aoc/Calamities.h"
#include "../aoc/Paratroopers.h"
#include "../aoc/Powers.h"
#endif
#endif

const S32 kTechnology1074 = 1074;       // the heroes
const S32 kTechnology1916 = 1916;       // a calamity that every one of the selection casts

const U32 kUnitClass2a = 0x2a;          // a farm
const U32 kUnitClass34 = 0x34;          // a granary
const U32 kUnitClass2ba = 0x2ba;        // the later one
const U32 kUnitClass42 = 0x42;          // an airport
const U32 kUnitClassdf = 0xdf;          // a point of a patrol

extern S32 DAT_00912d60;    // what the units' labels show, for tests: 9 is the inner sphere, 10 the outer

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Communications\\EEMessage.cpp", line, #condition)

// a field to and from the payload, at theLocation
#define EXPORT(field) \
    memcpy(*payload + theLocation, &field, sizeof(field)); \
    theLocation += sizeof(field)
#define IMPORT(field) \
    memcpy(&field, inPayloadPointer + theLocation, sizeof(field)); \
    theLocation += sizeof(field)

inline GE2DPoint TileToPoint(const U2DPoint<S32> &tile)
{
    float x = (KEPT)tile.GetX();
    float y = (KEPT)tile.GetY();
    return GE2DPoint(x, y);
}

// the players that have loaded, of those EEMLoadMainScreenResponse waits for
bool EEMessage::DAT_008cfa04;
static unsigned char DAT_008cfa05;
static UWideString DAT_008cf9f0;                // nothing uses it

// An order's effect is shown where the units go. Only some of a group have one: those at its front in a line, and in a
// circle twenty of them. It's by the last order of the queue, for an aircraft or an airport of the queue whose last
// order is the newest.
void FUN_004b12a2(EEGroup *group, EEUnit *target, U32 player, U32 effect, U32 queue)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    U32 newest = 0;
    U32 index = queue;
    U32 id;
    U32 shownCount = 0;
    bool isShown = false;
    U32 kind = group->mFormation->mKind;
    if (DAT_0091984c->GetIsGamePaused())
        return;
    EEGraphicEffect *attack = EEGraphicEffect::FUN_00404c83(kEffectAttack);
    EEGraphicEffect *move = EEGraphicEffect::FUN_00404c83(kEffectMove);
    EEGraphicEffect *patrol = EEGraphicEffect::FUN_00404c83(kEffectPatrol);
    U32 step = UMCeil(group->FUN_0055d82a() * 0.05f);
    if (step == 0)
        step = 1;
    if (kind == kFormationLongLine || kind == kFormationLooseLine || kind == kFormationStaggeredLine
        || kind == kFormationDeepWedge || kind == kFormationShallowWedge)
        kind = kFormationLongLine;
    U32 i;
    for (i = 0; i < group->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = group->FUN_0055d81b(i);
        if ((kind == kFormationShortLine && (U32)unit->mUnknown298 < 15)
            || (kind == kFormationLongLine && (U32)unit->mUnknown298 < 20)
            || ((kind == kFormationInwardCircle || kind == kFormationOutwardCircle) && i % step == 0)) {
            if (unit->mClass->mField_224 == 15 || unit->mClass->mIndex == kUnitAirport) {
                for (U32 j = 0; j < unit->FUN_004446d3(); j++) {
                    if (unit->GetGoalQueue(j).mGoals.size() != 0) {
                        EEUnitGoal *goal = unit->GetGoalQueue(j).mGoals.back();
                        if (goal != NULL && newest <= goal->FUN_004a8a2c()) {
                            newest = goal->FUN_004a8a2c();
                            index = j;
                        }
                    }
                }
            } else
                index = queue;
            EEUnitGoal *goal = index < unit->FUN_004446d3() && unit->GetGoalQueue(index).mGoals.size() != 0
                                   ? unit->GetGoalQueue(index).mGoals.back() : NULL;
            if (goal != NULL) {
                if (effect == kEffectMove && dynamic_cast<EEUGLocation *>(goal) != NULL) {
                    goal->FUN_0060aaf0(location);
                    if (EEWorld::DAT_00918300.GetMap()->GetTile((U32)location.GetX(), (U32)location.GetY()) != NULL) {
                        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
                        unit->mClass->FUN_00608392(ground);
                        if (ground.GetZ() < 0.0f)
                            ground.SetZ(0.0f);
                        EEWorld::DAT_00918300.mEffects->FUN_004fb6d4(unit, ground, move, &id, index);
                        EEWorld::DAT_00918300.mEffects->FUN_004fbe3e(id)->SetForPlayer(player);
                        isShown = true;
                    }
                } else if (effect == kEffectAttack && dynamic_cast<EEUGAttackUnit *>(goal) != NULL)
                    break;
                else if (effect == kEffectAttack && dynamic_cast<EEUGAttackGround *>(goal) != NULL) {
                    goal->FUN_0060aaf0(ground);
                    EEWorld::DAT_00918300.mEffects->FUN_004fb6d4(NULL, ground, attack, &id, index);
                    EEWorld::DAT_00918300.mEffects->FUN_004fbe3e(id)->SetForPlayer(player);
                    return;
                } else if (effect == kEffectUnload) {
                    goal->FUN_0060aaf0(ground);
                    if (goal->mKind == kGoalUnloadTransport) {
                        EEUGUnloadTransport *unload = dynamic_cast<EEUGUnloadTransport *>(goal);
                        if (unload != NULL && unload->mTransport != NULL
                            && unload->mTransport->mClass->mClassType == kClassFortress)
                            unload->mTransport->FUN_00616b0c(ground);
                    }
                    EEWorld::DAT_00918300.mEffects->FUN_004fb6d4(unit, ground, move, &id, index);
                    shownCount++;
                    EEWorld::DAT_00918300.mEffects->FUN_004fbe3e(id)->SetForPlayer(player);
                    isShown = true;
                    if (shownCount == 10)
                        return;
                } else {
                    if (target != NULL) {
                        if (dynamic_cast<EEUGBuildRepair *>(goal) != NULL || dynamic_cast<EEUGGather *>(goal) != NULL
                            || dynamic_cast<EEUGLoadGarrison *>(goal) != NULL)
                            break;
                        EEWorld::DAT_00918300.mEffects->FUN_004fae07(target, patrol, &id, false, 0, index);
                    } else {
                        goal->FUN_0060aaf0(ground);
                        EEWorld::DAT_00918300.mEffects->FUN_004fb6d4(NULL, ground, patrol, &id, index);
                    }
                    EEWorld::DAT_00918300.mEffects->FUN_004fbe3e(id)->SetForPlayer(player);
                    isShown = true;
                    break;
                }
            } else
                isShown = true;             // so that a group without orders isn't searched again below
        }
    }
    if (!isShown) {
        for (i = 0; i < group->FUN_0055d82a(); i++) {
            EEComplexUnit *unit = group->FUN_0055d81b(i);
            EEUnitGoal *goal = NULL;
            if (index < unit->FUN_004446d3()) {
                EEGoalQueueContainer &goals = unit->mGoalQueues[index];
                goal = goals.mGoals.size() > 0 ? goals.mGoals.back() : NULL;
            }
            if (goal != NULL && effect != kEffectMove
                && ((effect == kEffectAttack && dynamic_cast<EEUGLocation *>(goal) != NULL)
                    || (effect == kEffectPatrol && dynamic_cast<EEUGLocation *>(goal) != NULL))) {
                goal->FUN_0060aaf0(location);
                EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
                unit->mClass->FUN_00608392(ground);
                EEWorld::DAT_00918300.mEffects->FUN_004fb6d4(unit, ground, move, &id, index);
                EEWorld::DAT_00918300.mEffects->FUN_004fbe3e(id)->SetForPlayer(player);
                return;
            }
        }
    }
}

void EEMessage::FUN_004b18a8()
{
    for (S32 i = kEEMEdictProposal; i < 0xfe; i++)
        sConstructors[i] = FUN_004b1b31;
}

void EEMessage::FUN_004b18c5()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    if (player) {
        if (DAT_0091984c->IsServer()) {
            static_cast<EEServer *>(DAT_0091984c)->mFastSelectionLock->Enter();
            if (player->mPlayerNumber
                == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mPlayerNumber) {
                Execute();
                if (mSelectionSerial == static_cast<EEServer *>(DAT_0091984c)->mOwnSelectionSerial) {
                    player->mPredictedSelection->FUN_005f92ff(player->mSelection);
                    player->FUN_0055bb7c(player->mUnknown9d8);
                }
            } else {
                Execute();
            }
            static_cast<EEServer *>(DAT_0091984c)->SetSelectionSerial(player->mPlayerNumber, mSelectionSerial);
            static_cast<EEServer *>(DAT_0091984c)->mFastSelectionLock->Leave();
        } else {
            static_cast<EEClient *>(DAT_0091984c)->mFastSelectionLock->Enter();
            if (player->mPlayerNumber
                == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mPlayerNumber) {
                EEWorld::DAT_00918300.mField_b9e = true;
                Execute();
                EEWorld::DAT_00918300.mField_b9e = false;
                if (mSelectionSerial == static_cast<EEClient *>(DAT_0091984c)->mOwnSelectionSerial) {
                    player->mPredictedSelection->FUN_005f92ff(player->mSelection);
                    player->FUN_0055bb7c(player->mUnknown9d8);
                }
            } else {
                Execute();
            }
            static_cast<EEClient *>(DAT_0091984c)->SetSelectionSerial(player->mPlayerNumber, mSelectionSerial);
            static_cast<EEClient *>(DAT_0091984c)->mFastSelectionLock->Leave();
        }
#ifdef PORT
        if (player->mIsInHurry) {               // it's for one selection only
            player->mIsInHurry = false;
            if (player == EEWorld::DAT_00918300.GetOwnPlayer())
                gUserInterfaceThread->FUN_00661fd4();
        }
#endif
    }
}

void EEMessage::FUN_004b1a29()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    if (player) {
        if (DAT_0091984c->IsServer()) {
            static_cast<EEServer *>(DAT_0091984c)->mFastSelectionLock->Enter();
            unsigned char serial = static_cast<EEServer *>(DAT_0091984c)->GetSelectionSerial(player->mPlayerNumber);
            GetMessageLabel();
            if (mSelectionSerial != serial && GetType() != kEEMGameRestarting) {
                player->FUN_0055c618();
                player->mPredictedSelection->FUN_005f92ff(player->mSelection);
            } else {
                Execute();
            }
            static_cast<EEServer *>(DAT_0091984c)->mFastSelectionLock->Leave();
        } else {
            static_cast<EEClient *>(DAT_0091984c)->mFastSelectionLock->Enter();
            unsigned char serial = static_cast<EEClient *>(DAT_0091984c)->GetSelectionSerial(player->mPlayerNumber);
            GetMessageLabel();
            if (mSelectionSerial != serial && GetType() != kEEMGameRestarting && GetType() != kEEMMigrationSlotInfo) {
                player->FUN_0055c618();
                player->mPredictedSelection->FUN_005f92ff(player->mSelection);
            } else {
                Execute();
            }
            static_cast<EEClient *>(DAT_0091984c)->mFastSelectionLock->Leave();
        }
    }
}

NEMessage *EEMessage::FUN_004b1b31(unsigned char *inMemory)
{
    unsigned char type = inMemory[1];
    NEMessage *message = NULL;
    VERIFY(787, inMemory != NULL);
    switch (type) {
    case kEEMAddAndRemoveUnitsFromSelectedGroup:
        message = new EEMAddAndRemoveUnitsFromSelectedGroup(inMemory);
        break;
    case kEEMAddPatrolPoint:
        message = new EEMAddPatrolPoint(inMemory);
        break;
    case kEEMAddRemoveResources:
        message = new EEMAddRemoveResources(inMemory);
        break;
    case kEEMAddUnitsToSelectedGroup:
        message = new EEMAddUnitsToSelectedGroup(inMemory);
        break;
    case kEEMAddUnitToSelectedGroup:
        message = new EEMAddUnitToSelectedGroup(inMemory);
        break;
    case kEEMAlwaysAddUnitToSelectedGroup:
        message = new EEMAlwaysAddUnitToSelectedGroup(inMemory);
        break;
    case kEEMAttackGround:
        message = new EEMAttackGround(inMemory);
        break;
    case kEEMAttackPlayers:
        message = new EEMAttackPlayers(inMemory);
        break;
    case kEEMAttackUnit:
        message = new EEMAttackUnit(inMemory);
        break;
    case kEEMBuildGate:
        message = new EEMBuildGate(inMemory);
        break;
    case kEEMBuildUnit:
        message = new EEMBuildUnit(inMemory);
        break;
    case kEEMBuildWall:
        message = new EEMBuildWall(inMemory);
        break;
    case kEEMCameraLocationInfo:
        message = new EEMCameraLocationInfo(inMemory);
        break;
    case kEEMCastCalamity:
        message = new EEMCastCalamity(inMemory);
        break;
    case kEEMChangeSelectedUnitCollisionSphere:
        message = new EEMChangeSelectedUnitCollisionSphere(inMemory);
        break;
    case kEEMChangeFormation:
        message = new EEMChangeFormation(inMemory);
        break;
    case kEEMChat:
        message = new EEMChat(inMemory);
        break;
    case kEEMCheatCode:
        message = new EEMCheatCode(inMemory);
        break;
    case kEEMCivTimerExpired:
        message = new EEMCivTimerExpired(inMemory);
        break;
    case kEEMCivUpgradesPurchased:
        message = new EEMCivUpgradesPurchased(inMemory);
        break;
    case kEEMCivUpgradesRequested:
        message = new EEMCivUpgradesRequested(inMemory);
        break;
    case kEEMClearAirportCommands:
        message = new EEMClearAirportCommands(inMemory);
        break;
    case kEEMDisband:
        message = new EEMDisband(inMemory);
        break;
    case kEEMDropoffResource:
        message = new EEMDropoffResource(inMemory);
        break;
    case kEEMEdictProposal:
        message = new EEMEdictProposal(inMemory);
        break;
    case kEEMEdictVote:
        message = new EEMEdictVote(inMemory);
        break;
    case kEEMEdictPreProposal:
        message = new EEMEdictPreProposal(inMemory);
        break;
    case kEEMEdictPreProposalResponse:
        message = new EEMEdictPreProposalResponse(inMemory);
        break;
    case kEEMEnterShiftMode:
        message = new EEMEnterShiftMode(inMemory);
        break;
    case kEEMExitShiftMode:
        message = new EEMExitShiftMode(inMemory);
        break;
    case kEEMExplore:
        message = new EEMExplore(inMemory);
        break;
    case kEEMFullGameOptions:
        message = new EEMFullGameOptions(inMemory);
        break;
    case kEEMGameOptions:
        message = new EEMGameOptions(inMemory);
        break;
    case kEEMGameRestarting:
        message = new EEMGameRestarting(inMemory);
        break;
    case kEEMGameSpeed:
        message = new EEMGameSpeed(inMemory);
        break;
    case kEEMGatherResource:
        message = new EEMGatherResource(inMemory);
        break;
    case kEEMHackANewUnit:
        message = new EEMHackANewUnit(inMemory);
        break;
    case kEEMHaltSelectedGroup:
        message = new EEMHaltSelectedGroup(inMemory);
        break;
    case kEEMHealUnit:
        message = new EEMHealUnit(inMemory);
        break;
    case kEEMImmediateCargoUnload:
        message = new EEMImmediateCargoUnload(inMemory);
        break;
    case kEEMIncrementEpic:
        message = new EEMIncrementEpic(inMemory);
        break;
    case kEEMIncrementRallyTimer:
        message = new EEMIncrementRallyTimer(inMemory);
        break;
    case kEEMInGameChat:
        message = new EEMInGameChat(inMemory);
        break;
    case kEEMKillUnit:
        message = new EEMKillUnit(inMemory);
        break;
    case kEEMLagStatus:
        message = new EEMLagStatus(inMemory);
        break;
    case kEEMLoadMainScreen:
        message = new EEMLoadMainScreen(inMemory);
        break;
    case kEEMLoadMainScreenResponse:
        message = new EEMLoadMainScreenResponse(inMemory);
        break;
    case kEEMLoadOrSaveGame:
        message = new EEMLoadOrSaveGame(inMemory);
        break;
    case kEEMLoadOrSaveGameResponse:
        message = new EEMLoadOrSaveGameResponse(inMemory);
        break;
    case kEEMLoadPercent:
        message = new EEMLoadPercent(inMemory);
        break;
    case kEEMLoadUnitData:
        message = new EEMLoadUnitData(inMemory);
        break;
    case kEEMLoadGarrison:
        message = new EEMLoadGarrison(inMemory);
        break;
    case kEEMLoadTransport:
        message = new EEMLoadTransport(inMemory);
        break;
    case kEEMLockUnlock:
        message = new EEMLockUnlock(inMemory);
        break;
    case kEEMUnloadTransport:
        message = new EEMUnloadTransport(inMemory);
        break;
    case kEEMMakeWorldVisible:
        message = new EEMMakeWorldVisible(inMemory);
        break;
    case kEEMMigrationSlotInfo:
        message = new EEMMigrationSlotInfo(inMemory);
        break;
    case kEEMNewEdictEnacted:
        message = new EEMNewEdictEnacted(inMemory);
        break;
    case kEEMPathTo:
        message = new EEMPathTo(inMemory);
        break;
    case kEEMPatrol:
        message = new EEMPatrol(inMemory);
        break;
    case kEEMPayTribute:
        message = new EEMPayTribute(inMemory);
        break;
    case kEEMFullPlayerInformation:
        message = new EEMFullPlayerInformation(inMemory);
        break;
    case kEEMPlayerInformation:
        message = new EEMPlayerInformation(inMemory);
        break;
#ifdef PORT
    case kEEMGoFanatic:
        message = new EEMGoFanatic(inMemory);
        break;
    case kEEMJITManufacturing:
        message = new EEMJITManufacturing(inMemory);
        break;
    case kEEMExchangeResources:
        message = new EEMExchangeResources(inMemory);
        break;
    case kEEMEndDialog:
        message = new EEMEndDialog(inMemory);
        break;
#endif
    case kEEMPlayerSlotInfo:
        message = new EEMPlayerSlotInfo(inMemory);
        break;
    case kEEMRecordFrames:
        message = new EEMRecordFrames(inMemory);
        break;
    case kEEMRemoveUnitFromSelectedGroup:
        message = new EEMRemoveUnitFromSelectedGroup(inMemory);
        break;
    case kEEMRepairUnit:
        message = new EEMRepairUnit(inMemory);
        break;
    case kEEMReplantFarms:
        message = new EEMReplantFarms(inMemory);
        break;
    case kEEMRemoveTechnology:
        message = new EEMRemoveTechnology(inMemory);
        break;
    case kEEMRemoveImprovement:
        message = new EEMRemoveImprovement(inMemory);
        break;
    case kEEMResearchTechnology:
        message = new EEMResearchTechnology(inMemory);
        break;
    case kEEMReportStatistics:
        message = new EEMReportStatistics(inMemory);
        break;
    case kEEMResign:
        message = new EEMResign(inMemory);
        break;
    case kEEMReturnToBase:
        message = new EEMReturnToBase(inMemory);
        break;
    case kEEMSavedGroupAddSelection:
        message = new EEMSavedGroupAddSelection(inMemory);
        break;
    case kEEMSavedGroupClear:
        message = new EEMSavedGroupClear(inMemory);
        break;
    case kEEMSavedGroupCreate:
        message = new EEMSavedGroupCreate(inMemory);
        break;
    case kEEMSavedGroupSelect:
        message = new EEMSavedGroupSelect(inMemory);
        break;
    case kEEMScrambleAircraft:
        message = new EEMScrambleAircraft(inMemory);
        break;
    case kEEMSelectCustomPlayerForChat:
        message = new EEMSelectCustomPlayerForChat(inMemory);
        break;
    case kEEMSelectPatrolGroup:
        message = new EEMSelectPatrolGroup(inMemory);
        break;
    case kEEMSelectPlayerChatType:
        message = new EEMSelectPlayerChatType(inMemory);
        break;
    case kEEMSelectTheseUnits:
        message = new EEMSelectTheseUnits(inMemory);
        break;
    case kEEMSelectUnit:
        message = new EEMSelectUnit(inMemory);
        break;
    case kEEMSelectUnits:
        message = new EEMSelectUnits(inMemory);
        break;
    case kEEMSelfDestruct:
        message = new EEMSelfDestruct(inMemory);
        break;
    case kEEMSendFlare:
        message = new EEMSendFlare(inMemory);
        break;
    case kEEMSetAirportCommand:
        message = new EEMSetAirportCommand(inMemory);
        break;
    case kEEMSetDiplomaticStance:
        message = new EEMSetDiplomaticStance(inMemory);
        break;
    case kEEMSetRallyGoal:
        message = new EEMSetRallyGoal(inMemory);
        break;
    case kEEMSetWaterLevel:
        message = new EEMSetWaterLevel(inMemory);
        break;
    case kEEMSmartFarmers:
        message = new EEMSmartFarmers(inMemory);
        break;
    case kEEMStartLoading:
        message = new EEMStartLoading(inMemory);
        break;
    case kEEMStartLoadingResponse:
        message = new EEMStartLoadingResponse(inMemory);
        break;
    case kEEMStopActiveGroup:
        message = new EEMStopActiveGroup(inMemory);
        break;
    case kEEMSnapToDaylight:
        message = new EEMSnapToDaylight(inMemory);
        break;
    case kEEMToggleCollisionDetection:
        message = new EEMToggleCollisionDetection(inMemory);
        break;
    case kEEMToggleDayNight:
        message = new EEMToggleDayNight(inMemory);
        break;
    case kEEMUnselectAllUnits:
        message = new EEMUnselectAllUnits(inMemory);
        break;
    case kEEMUpdatePingStat:
        message = new EEMUpdatePingStat(inMemory);
        break;
    case kEEMImproveUnit:
        message = new EEMImproveUnit(inMemory);
        break;
    case kEEMZoomInfo:
        message = new EEMZoomInfo(inMemory);
        break;
    case kEEMSetUnitBehavior:
        message = new EEMSetUnitBehavior(inMemory);
        break;
    default:
#ifdef PORT
        if (NEPacket::IsReading()) {
            NEPacket::Refuse();
            break;
        }
#endif
        VERIFY(1205, "Undefined message type" == NULL);
        break;
    }
    return message;
}

void EEMAddPatrolPoint::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *first = selection->FUN_004039d7();

    if (first != NULL) {
        if (first->mClass->mIndex == kUnitClassdf) {
#ifdef PORT
            if (first->mUnknown1c4 == NULL && IsFixed(kFixFlagsOfNoPatrolAreLeftAlone))
                return;
#endif
            first->mUnknown1c4->FUN_005528d3(mPoint, player->mPlayerNumber, first);
        } else {
            EEUGPatrol *current = dynamic_cast<EEUGPatrol *>(first->GetCurrentGoal());
            if (current != NULL) {
                current->mPatrolGroup->FUN_00552616(mPoint, player->mPlayerNumber);
            } else {
                for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
                    EEActiveGroup *group = new EEActiveGroup(player);
                    group->FUN_005dd18b(selection, 0, (EEActiveGroupKind)kind);
                    if (group->FUN_0055d82a() > 0) {
                        player->AddActiveGroup(group);
                        group->FUN_005dee09();
                        group->FUN_005de44a();
                        EEUGPatrol *goal = new EEUGPatrol(true);
                        goal->mPatrolGroup->FUN_00552616(mPoint, player->mPlayerNumber);
                        player->FUN_005545c9(goal->mPatrolGroup);
                        group->FUN_004c00c2();
                        group->FUN_005dd436(goal, false);
                        group->mUnknown6c = 8013;
                        group->FUN_005dd463();
                        if (group->FUN_0055d82a() > 0)
                            player->FUN_00558f45(
                                group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
                    } else {
                        group->Dereference();
                    }
                }
            }
        }
    } else {
        EEPPatrolGroup *patrol = new EEPPatrolGroup;
        patrol->FUN_00552616(mPoint, player->mPlayerNumber);
        player->FUN_005545c9(patrol);
        patrol->Dereference();
    }
}

void EEMAddPatrolPoint::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPoint);
        VERIFY(1401, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMAddPatrolPoint::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPoint);
}

char *EEMAddPatrolPoint::GetMessageLabel() const
{
    return "Add Patrol Point";
}

void EEMAddPatrolPoint::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1450, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPoint);
}

bool EEMAddPatrolPoint::IsResponse(NEMessage *message)
{
    return false;
}

void EEMAddRemoveResources::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);

    if (mIsAdding)
        player->FUN_0042f783(mResource, mAmount);
    else if (mAmount > 0 && mAmount <= (U32)player->mResources[mResource])
        player->FUN_0055be18(mResource, mAmount);
}

void EEMAddRemoveResources::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mAmount);
        EXPORT(mPlayer);
        EXPORT(mResource);
        EXPORT(mIsAdding);
        VERIFY(1521, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMAddRemoveResources::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mAmount) + sizeof(mPlayer)
          + sizeof(mResource) + sizeof(mIsAdding);
}

void EEMAddRemoveResources::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1531, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mAmount);
    IMPORT(mPlayer);
    IMPORT(mResource);
    IMPORT(mIsAdding);
}

bool EEMAddRemoveResources::IsResponse(NEMessage *message)
{
    return false;
}

void EEMAddUnitToSelectedGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (unit != NULL) {
        bool isTwice = (DAT_0091984c->IsClient() && static_cast<EEClient *>(DAT_0091984c)->mUnknownf4)
            || (DAT_0091984c->IsServer() && static_cast<EEServer *>(DAT_0091984c)->mUnknown34a);
        if (player->mSelection->FUN_005f6507(unit->GetComplexUnit()))
            player->FUN_005598b4(mUnitID);
        else
            player->FUN_0055480e(mUnitID, true);
        if (isTwice) {
            if (player->mSelection->FUN_005f6507(unit->GetComplexUnit()))
                player->FUN_005598b4(mUnitID);
            else
                player->FUN_0055480e(mUnitID, true);
        }
    }
}

void EEMAddUnitToSelectedGroup::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(1660, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMAddUnitToSelectedGroup::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMAddUnitToSelectedGroup::GetMessageLabel() const
{
    return "Add Unit To Selected Group";
}

void EEMAddUnitToSelectedGroup::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1709, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMAddUnitToSelectedGroup::IsResponse(NEMessage *message)
{
    return false;
}

void EEMAlwaysAddUnitToSelectedGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (EEWorld::DAT_00918300.FUN_0053b889(mUnitID) != NULL)
        player->FUN_0055480e(mUnitID, true);
}

char *EEMAlwaysAddUnitToSelectedGroup::GetMessageLabel() const
{
    return "Always Add Units To Selected Group";
}

void EEMAttackGround::Execute()
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *unit = selection->FUN_004039d7();
    U32 number = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mPlayerNumber;

    if (unit != NULL) {
        location.SetX(mX);
        location.SetY(mY);
        location.SetZ(EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(location.GetX(), location.GetY()));
        if (location.GetZ() < 0.0f)
            location.SetZ(0.0f);
        for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
            EEActiveGroup *group = new EEActiveGroup(player);
            group->FUN_005dd18b(selection, 0, (EEActiveGroupKind)kind);
            if (group->FUN_0055d82a() > 0) {
                player->AddActiveGroup(group);
                group->FUN_005de7cb();
                unit = group->FUN_0055d82a() > 0
                    ? group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)) : NULL;
                if (unit != NULL) {
                    group->FUN_004c00c2();
                    group->FUN_005dd436(new EEUGAttackGround(location, true), false);
                    group->mUnknown6c = kStateAttackLocation;
                    group->FUN_005dd463();
                    FUN_004b12a2(group, NULL, number, kEffectAttack, 0);
                    player->FUN_00558f45(unit);
                }
            } else {
                group->Dereference();
            }
        }
    }
}

void EEMAttackGround::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mX);
        EXPORT(mY);
        VERIFY(1919, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMAttackGround::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mX) + sizeof(mY);
}

void EEMAttackGround::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(1955, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mX);
    IMPORT(mY);
}

bool EEMAttackGround::IsResponse(NEMessage *message)
{
    return false;
}

void EEMAttackPlayers::Execute()
{
    FUN_005346e4(mPlayer, mField_14);
}

void EEMAttackPlayers::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mField_14);
        VERIFY(2034, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMAttackPlayers::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mField_14);
}

void EEMAttackPlayers::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2070, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mField_14);
}

bool EEMAttackPlayers::IsResponse(NEMessage *message)
{
    return false;
}

void EEMAttackUnit::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *target = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(mUnitID);
    EEComplexUnit *unit = selection->FUN_004039d7();
    U32 number = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mPlayerNumber;

    if (unit != NULL && target != NULL && target->mHitPoints > 0) {
        for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
            EEActiveGroup *group = new EEActiveGroup(player);
            group->FUN_005dd18b(selection, 1, (EEActiveGroupKind)kind);
            group->mUnknownb5 = mIsQueued;
            if (group->FUN_0055d82a() > 0) {
                player->AddActiveGroup(group);
                group->FUN_005de545(target, target->mTileX, target->mTileY);
                unit = group->FUN_0055d82a() > 0
                    ? group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)) : NULL;
                if (unit != NULL) {
                    group->FUN_004c00c2();
#ifdef PORT
                    EEUGAttackUnit *attack = new EEUGAttackUnit(selection->FUN_004039d7(), target, true);
                    attack->mConquest40 = mIsConversion;
                    group->FUN_005dd436(attack, mIsQueued);
#else
                    group->FUN_005dd436(new EEUGAttackUnit(selection->FUN_004039d7(), target, true), mIsQueued);
#endif
                    group->mUnknown6c = kStateAttackEnemyUnit;
                    group->FUN_005dd463();
                    FUN_004b12a2(group, target, number, kEffectAttack, 0);
                    player->FUN_00558f45(unit);
                }
            } else {
                group->Dereference();
            }
        }
    }
}

void EEMAttackUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mIsQueued);
#ifdef PORT
        if (IsConquest()) {
            EXPORT(mIsConversion);
        }
#endif
        VERIFY(2204, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMAttackUnit::ExportSize()
{
#ifdef PORT
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mIsQueued)
           + (IsConquest() ? sizeof(mIsConversion) : 0);
#else
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mIsQueued);
#endif
}

char *EEMAttackUnit::GetMessageLabel() const
{
    return "Attack Unit";
}

void EEMAttackUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2254, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mIsQueued);
#ifdef PORT
    if (IsConquest()) {
        IMPORT(mIsConversion);
    }
#endif
}

bool EEMAttackUnit::IsResponse(NEMessage *message)
{
    return false;
}

void EEMBuildGate::Execute()
{
    Class_00409914 point;
    point.x = (S32)mPoint.GetX();
    point.y = (S32)mPoint.GetY();
    FUN_006022e3(point, mPlayer, mTechnology, mDirection);
}

void EEMBuildGate::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPoint);
        EXPORT(mTechnology);
        EXPORT(mDirection);
        EXPORT(mPlayer);
        VERIFY(2341, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMBuildGate::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPoint) + sizeof(mTechnology)
          + sizeof(mDirection) + sizeof(mPlayer);
}

char *EEMBuildGate::GetMessageLabel() const
{
    return "Build Gate";
}

void EEMBuildGate::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2393, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPoint);
    IMPORT(mTechnology);
    IMPORT(mDirection);
    IMPORT(mPlayer);
}

bool EEMBuildGate::IsResponse(NEMessage *message)
{
    return false;
}

// The order of the farms around a new granary, from where the first builder is.
struct Nearer_004c16c5 {
    Nearer_004c16c5(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(EEComplexUnit *left, EEComplexUnit *right) const
    {
        bool result;
        if (left->GetUnknown340()) {
            if (right->GetUnknown340())
                result = mTile.DistanceToSquared(left->GetTilePoint()) < mTile.DistanceToSquared(right->GetTilePoint());
            else
                result = true;
        } else if (right->GetUnknown340()) {
            result = false;
        } else if (left->GetUnknown338()) {
            if (right->GetUnknown338())
                result = mTile.DistanceToSquared(left->GetTilePoint()) < mTile.DistanceToSquared(right->GetTilePoint());
            else
                result = true;
        } else if (right->GetUnknown338()) {
            result = false;
        } else {
            result = mTile.DistanceToSquared(left->GetTilePoint()) < mTile.DistanceToSquared(right->GetTilePoint());
        }
        return result;
    }

    U2DPoint<S32> mTile;
};

void EEMBuildUnit::Execute()
{
    std::vector<EEComplexUnit *> farms;
    std::vector<EEUnit *> gone;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    S32 distance = 1;
    EEComplexUnit *farm;

    if (selection->FUN_004039d7() != NULL) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 0, kActiveAll);
        player->AddActiveGroup(group);
        group->FUN_005de807();
        if (group->FUN_004039d7() != NULL) {
            U32 unitClass = player->GetTechTree()->FUN_004019a1(mTechnology)->mData->mObject;
            if ((!player->GetTechTree()->FUN_004019a1(kTechnology1074)->FUN_005befcb(unitClass) || player->mUnknownb18 == 0)
                && player->FUN_0055574d(mTechnology, 32, 1, 1, 3, 0)
                && FUN_00638d2a(player, unitClass, (S32)mPoint.GetX(), (S32)mPoint.GetY(), false, true)) {
                EEUnit *building = FUN_0062ef8a(player, unitClass, (S32)mPoint.GetX(), (S32)mPoint.GetY());
                if (unitClass == kUnitClass34 || unitClass == kUnitClass2ba) {
                    do {
                        farm = FUN_0062fc5f(building->GetComplexUnit(), true, &distance);
                        if (farm != NULL)
                            farms.push_back(farm);
                    } while (farm != NULL);
                    if (farms.size() > 0)
                        std::sort(farms.begin(), farms.end(), Nearer_004c16c5(group->FUN_004039d7()->FUN_00409823()));
                }
                for (U32 i = 0, j = 0; i < group->FUN_0055d82a(); i++, j++) {
                    U32 count = group->FUN_0055d82a();
                    EEComplexUnit *unit = group->FUN_0055d81b(i);
                    if (mIsQueued) {
                        unit->FUN_005e8b19((EEComplexUnit *)building);
                        EEUnitGoal *goal = unit->GetCurrentGoal();
                        if (goal != NULL && goal->mKind != kGoalBuildRepair)
                            unit->EnterState(kStateIdle);
                    } else {
                        unit->FUN_005e8a3b((EEComplexUnit *)building);
                    }
                    if (unitClass == kUnitClass34 || unitClass == kUnitClass2ba) {
                        if (j < farms.size())
                            unit->FUN_005e8b19(farms[j]);
                        else if (farms.size() > 0)
                            unit->FUN_005e8b19(farms[gPhysicsThread->FUN_005531c2(0, farms.size() - 1)]);
                    }
                    if (group->FUN_0055d82a() != count) {
                        i--;
                        gone.push_back(unit);
                    }
                }
                for (U32 k = 0; k < gone.size(); k++)
                    group->FUN_005db455(gone[k]->GetComplexUnit(), true);
                if (group->FUN_0055d82a() > 0)
                    player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
            }
        }
    }
}

void EEMBuildUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPoint);
        EXPORT(mTechnology);
        EXPORT(mIsQueued);
        VERIFY(2689, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMBuildUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPoint) + sizeof(mTechnology)
          + sizeof(mIsQueued);
}

char *EEMBuildUnit::GetMessageLabel() const
{
    return "Build Unit";
}

void EEMBuildUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2740, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPoint);
    IMPORT(mTechnology);
    IMPORT(mIsQueued);
}

bool EEMBuildUnit::IsResponse(NEMessage *message)
{
    return false;
}

void EEMBuildWall::Execute()
{
    std::vector<EEUnit *> parts;
    EEPlayer *player = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[mPlayer];
    EESelectedGroup *selection = player->mSelection;

    if (selection->FUN_004039d7() != NULL) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 0, kActiveAll);
        player->AddActiveGroup(group);
        group->FUN_005de807();
        if (group->FUN_004039d7() != NULL) {
            EEUnitClass *unitClass
                = EEUnitClass::DAT_009418a0[player->GetTechTree()->FUN_004019a1(mTechnology)->mData->mObject];
            FUN_00629ddb(mStart, mEnd, unitClass, player, true, false, parts);
            if (group->FUN_0055d82a() > 0)
                player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
        }
        if (parts.size() > 0)
            FUN_00629859(group, parts);
    }
}

void EEMBuildWall::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mStart);
        EXPORT(mEnd);
        EXPORT(mTechnology);
        EXPORT(mPlayer);
        VERIFY(2872, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMBuildWall::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mStart) + sizeof(mEnd)
          + sizeof(mTechnology) + sizeof(mPlayer);
}

char *EEMBuildWall::GetMessageLabel() const
{
    return "Build Wall";
}

void EEMBuildWall::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(2924, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mStart);
    IMPORT(mEnd);
    IMPORT(mTechnology);
    IMPORT(mPlayer);
}

bool EEMBuildWall::IsResponse(NEMessage *message)
{
    return false;
}

void EEMCameraLocationInfo::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mLocation);
        VERIFY(3021, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMCameraLocationInfo::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mLocation);
}

void EEMCameraLocationInfo::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(3068, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mLocation);
}

bool EEMCameraLocationInfo::IsResponse(NEMessage *message)
{
    return false;
}

#ifdef PORT
#define CAST_TARGET (IsConquest() ? target : NULL)
#else
#define CAST_TARGET NULL
#endif
void EEMCastCalamity::Execute()
{
    EEUnit *target = NULL;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EETechTreeNode *node;
    EECalamityClass *calamity;
    bool isCast = false;
    U32 id = mUnitID;
    EEComplexUnit *source = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));

#ifdef PORT
    node = player->GetTechTree()->FUN_004019a1(mTechnology);        // one that isn't there can't be cast
    if (node == NULL || EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc()) == NULL)
        return;
#endif
    if (source != NULL && source->mHitPoints > 0) {
        EEActiveGroup *group = new EEActiveGroup(source->GetPlayer());
        if (mTargetID != kNoUnit)
            target = EEWorld::DAT_00918300.GetUnit(mTargetID);
#ifdef PORT
        if (calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc()),
            calamity->mClassEnum == kCalamitySpecialAttack) {
            CastSpecialAttack(player, source, target, mX, mY, mTechnology);
            group->Dereference();
            return;
        }
        // all do it where there are protected places, not only the first that can
        if (mTechnology == kTechnology1916 || (IsConquest() && calamity->mField_d1)) {
            node = player->GetTechTree()->FUN_004019a1(mTechnology);
#else
        if (mTechnology == kTechnology1916) {
            node = player->GetTechTree()->FUN_004019a1(kTechnology1916);
#endif
            if (node != NULL) {
                calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
                for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
                    EEComplexUnit *unit = selection->FUN_0055d81b(i);
                    if (unit->mHitPoints > 0 && node->FUN_005befcb(unit->mClass->mIndex)
                        && calamity->FUN_004a8952(unit, location, mX, mY, true, CAST_TARGET) == 0) {
                        unit->FUN_005f05bd(new EEUGCastCalamity(unit, target, mX, mY, mTechnology, true), false, 0);
                        unit->EnterState(kStatePrepareToMove);
                        group->FUN_005db455(unit, true);
                    }
                }
            }
        } else {
            node = player->GetTechTree()->FUN_004019a1(mTechnology);
            if (node != NULL) {
                calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
                U32 count = selection->FUN_0055d82a();
                for (U32 i = 0; i < count && !isCast; i++) {
                    EEComplexUnit *unit = selection->FUN_0055d81b(i);
                    S32 error = calamity->FUN_004a8952(unit, location, mX, mY, true, target);
                    if (unit->mHitPoints > 0 && error == 0 && node->FUN_005befcb(unit->mClass->mIndex)
                        && unit->GetPower() >= calamity->FUN_004a8a22()) {
                        unit->FUN_005f05bd(new EEUGCastCalamity(unit, target, mX, mY, mTechnology, true), false, 0);
#ifdef PORT
                        // a capitol doesn't go anywhere
                        unit->EnterState(CastsAtOnce(unit, mTechnology) ? kStateCalamityPreCast : kStatePrepareToMove);
#else
                        unit->EnterState(kStatePrepareToMove);
#endif
                        group->FUN_005db455(unit, true);
                        isCast = true;
                    }
                }
            }
        }
        if (group != NULL)
            player->AddActiveGroup(group);
    }
}

void EEMCastCalamity::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mTargetID);
        EXPORT(mX);
        EXPORT(mY);
        EXPORT(mTechnology);
        VERIFY(3273, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMCastCalamity::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mTargetID) + sizeof(mX)
          + sizeof(mY) + sizeof(mTechnology);
}

void EEMCastCalamity::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(3311, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mTargetID);
    IMPORT(mX);
    IMPORT(mY);
    IMPORT(mTechnology);
}

bool EEMCastCalamity::IsResponse(NEMessage *message)
{
    return false;
}

void EEMChangeFormation::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEFormation *formation = EEFormation::FUN_004d7cfc((EEFormationKind)mFormation);

#ifdef PORT
    if (formation == NULL && IsFixed(kFixUnitsGoneAreLeftOut))
        return;
#endif
    formation->mUnknown5c = mField_14;
    selection->FUN_005f707b(formation);
    if (selection->mSavedGroup != NULL)
        selection->mSavedGroup->FUN_005f707b(formation);
    formation->Dereference();
}

void EEMChangeFormation::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mFormation);
        EXPORT(mField_14);
        VERIFY(3412, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMChangeFormation::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mFormation) + sizeof(mField_14);
}

char *EEMChangeFormation::GetMessageLabel() const
{
    return "ChangeFormation";
}

void EEMChangeFormation::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(3462, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mFormation);
}

bool EEMChangeFormation::IsResponse(NEMessage *message)
{
    return false;
}

void EEMChangeSelectedUnitCollisionSphere::Execute()
{
    std::vector<EEUnit *> units;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection != NULL) {
        EEComplexUnit *first = selection->FUN_004039d7();
        if (first != NULL) {
            if (first->mClass->mTerrain & kUnitOnWater) {
                for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
                    if (EEWorld::DAT_00918300.mPlayers[i] != NULL) {
                        for (EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.mPlayers[i]->mFirstUnit; unit != NULL;
                             unit = (EEUnit *)unit->mNext) {
                            if (unit->GetComplexUnit() != NULL && unit->mClass->mIndex == first->mClass->mIndex)
                                units.push_back(unit->GetComplexUnit());
                        }
                    }
                }
            }
            if (mIsGrowing) {
                switch (DAT_00912d60) {
                case 9:
                    first->mClass->mInnerCollisionSphere += 0.05f;
                    break;
                case 10:
                    first->mClass->mOuterCollisionSphere += 0.05f;
                    break;
                default:
                    return;
                }
            } else {
                switch (DAT_00912d60) {
                case 9:
                    first->mClass->mInnerCollisionSphere -= 0.05f;
                    break;
                case 10:
                    first->mClass->mOuterCollisionSphere -= 0.05f;
                    break;
                default:
                    return;
                }
            }
            first->mUnknown244 = first->mClass->GetInnerCollisionSphere();
        }
    }
}

void EEMChangeSelectedUnitCollisionSphere::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mIsGrowing);
        VERIFY(3600, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMChangeSelectedUnitCollisionSphere::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mIsGrowing);
}

char *EEMChangeSelectedUnitCollisionSphere::GetMessageLabel() const
{
    return "ChangeSelectedUnitCollisionSphere";
}

void EEMChangeSelectedUnitCollisionSphere::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(3649, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mIsGrowing);
}

bool EEMChangeSelectedUnitCollisionSphere::IsResponse(NEMessage *message)
{
    return false;
}

void EEMChat::Execute()
{
    if (DAT_0091984c && mText.GetLength() > 0) {
        unsigned char slot;
        if (DAT_0091984c->IsClient() == true)
            slot = static_cast<EEClient *>(DAT_0091984c)->GetMySendToSlot();
        else
            slot = kNESlotServer;
        EEAAddChatMessage *action = new EEAAddChatMessage(mText, slot == GetOriginatingSlot());
        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
    }
}

void EEMChat::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_24);
        mText.Export(*payload + theLocation);
        theLocation += mText.GetExportSize();
        VERIFY(3733, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMChat::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_24) + mText.GetExportSize();
}

char *EEMChat::GetMessageLabel() const
{
    return "Chat";
}

void EEMChat::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(3777, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_24);
    mText.Import(inPayloadPointer + theLocation);
}

bool EEMChat::IsResponse(NEMessage *message)
{
    return false;
}

void EEMCheatCode::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    gCheatCodes->FUN_00520339(mCheat, player->mPlayerNumber, mArgument);
}

void EEMCheatCode::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mCheat);
        EXPORT(mArgument);
        VERIFY(3862, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMCheatCode::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mCheat) + sizeof(mArgument);
}

char *EEMCheatCode::GetMessageLabel() const
{
    return "Cheat Code";
}

void EEMCheatCode::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(3912, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mCheat);
    IMPORT(mArgument);
}

bool EEMCheatCode::IsResponse(NEMessage *message)
{
    return false;
}

// The time to build a civilization is over: the form is closed for those who still have it open.
void EEMCivTimerExpired::Execute()
{
    UWideString text;
    EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();
    if (!own->mUnknownb46 && !own->mUnknown467) {
        if (mIsWarning) {
            EESoundObject *sound = EESoundObject::FUN_00405a58(0x3a8);
            if (sound != NULL)
                sound->FUN_004d4a51();
            gResource->GetString(0x7c43, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);
        } else {
            EEUIEProcessTimerExpired *event = new EEUIEProcessTimerExpired();
            gUserInterfaceThread->FUN_00661cf8(event, NULL);
            event->Dereference();
            gResource->GetString(0x7c44, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);
            for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
                if (i != EEWorld::DAT_00918300.mOwnPlayer)
                    EEWorld::DAT_00918300.GetPlayer(i)->mUnknownb45 = true;
            }
        }
    }
}

S32 EEUIEProcessTimerExpired::ProcessEvent(UIForm *form, UIEntity *entity)
{
    return FUN_006677da();
}

void EEMCivTimerExpired::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mIsWarning);
        VERIFY(4046, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMCivTimerExpired::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mIsWarning);
}

char *EEMCivTimerExpired::GetMessageLabel() const
{
    return "Civ Timer Expired";
}

void EEMCivTimerExpired::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4095, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mIsWarning);
}

bool EEMCivTimerExpired::IsResponse(NEMessage *message)
{
    return false;
}

void EEMCivUpgrades::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    unsigned char numUpgrades = mUpgrades.size();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mNameStringID);
        EXPORT(numUpgrades);
        for (std::vector<unsigned short>::iterator i = mUpgrades.begin(); i != mUpgrades.end(); ++i) {
            unsigned short upgrade = *i;
            EXPORT(upgrade);
        }
        mName.Export(*payload + theLocation);
        theLocation += mName.GetExportSize();
        VERIFY(4200, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMCivUpgrades::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mNameStringID) + sizeof(unsigned char)
        + mUpgrades.size() * sizeof(unsigned short) + mName.GetExportSize();
}

void EEMCivUpgrades::ImportMessage(unsigned char *inPayloadPointer)
{
    unsigned char numUpgrades = 0;
    VERIFY(4220, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mNameStringID);
    IMPORT(numUpgrades);
    for (U32 i = 0; i < numUpgrades; i++) {
        unsigned short upgrade;
        IMPORT(upgrade);
        mUpgrades.push_back(upgrade);
    }
    mName.Import(inPayloadPointer + theLocation);
}

bool EEMCivUpgrades::IsResponse(NEMessage *message)
{
    return false;
}

void EEMCivUpgradesRequested::Execute()
{
    FUN_00668783(mPlayer, mName, mUpgrades);
}

char *EEMCivUpgradesRequested::GetMessageLabel() const
{
    return "Civilization Builder requesting upgrades from server";
}

char *EEMCivUpgradesPurchased::GetMessageLabel() const
{
    return "Civilization Builder upgrades validated and purchased from server";
}

void EEMCivUpgradesPurchased::Execute()
{
    UWideString name;
    U32 number = mPlayer;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    bool isAllowed = EEWorld::DAT_00918300.mOptions.FUN_00524ebb() ? !player->mUnknownb47 : true;

    if (isAllowed) {
        name = mName;
        if (mNameStringID != 0)
            gResource->GetString(mNameStringID, name);
        player->mUnknown468.FUN_00521eb4(name);
        player->mUnknown468.FUN_00521c9c(mUpgrades, number, true);
        player->mUnknownb47 = true;
        if (player != EEWorld::DAT_00918300.GetOwnPlayer()) {
            player->mUnknownb46 = true;
            player->mUnknownb45 = true;
        }
    }
}

void EEMClearAirportCommands::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection != NULL) {
        for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (unit->GetClass()->GetIndex() == 66) {
                unit->GetGoalQueue(0).FUN_005f5ac9();
                unit->GetGoalQueue(1).FUN_005f5ac9();
                unit->GetGoalQueue(2).FUN_005f5ac9();
                unit->GetGoalQueue(3).FUN_005f5ac9();
                unit->FUN_005efcf0(13000);
                unit->GetClass()->FUN_0061ad41(unit);
                unit->GetPlayer()->GetAirTrafficControl(unit->GetClass()->GetField_344())->FUN_00542bc2(unit, 0);
#ifdef PORT
            } else if (unit->GetClass()->HoldsPlanes() && unit->GetClass()->GetClassType() == kClassBuilding) {
                for (U32 queue = 0; queue < unit->mGoalQueues.size(); queue++)
                    unit->GetGoalQueue(queue).FUN_005f5ac9();
                unit->FUN_005efcf0(13000);
                unit->GetClass()->FUN_0061ad41(unit);
                unit->GetPlayer()->GetAirTrafficControl(unit->GetClass()->GetField_344())->FUN_00542bc2(unit, 0);
            } else if (unit->GetClass()->HoldsPlanes()) {
#else
            } else if (unit->GetClass()->GetIndex() == 126 || unit->GetClass()->GetIndex() == 127) {
#endif
                unit->mGoalQueues[0].FUN_005f5ac9();
                unit->mGoalQueues[1].FUN_005f5ac9();
                unit->FUN_005efcf0(13000);
                unit->GetClass()->FUN_0061ad41(unit);
                unit->GetPlayer()->GetAirTrafficControl(unit->GetClass()->GetField_344())->FUN_00542bc2(unit, 0);
            } else if (IsPlaneClass(unit->GetClass()->GetClassType())) {
                unit->GetGoalQueues()[1].FUN_005f5ac9();
            }
            unit->FUN_005efc7c();
            unit->FUN_005efc8e();
        }
    }
}

void EEMClearAirportCommands::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(4389, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMClearAirportCommands::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

char *EEMClearAirportCommands::GetMessageLabel() const
{
    return "Clear Airport Commands";
}

void EEMClearAirportCommands::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4407, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMClearAirportCommands::IsResponse(NEMessage *message)
{
    return false;
}

void EEMDisband::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection->FUN_004039d7() != NULL) {
        EESoundObject *sound = EESoundObject::FUN_00405a58(14);
        U32 count = selection->FUN_0055d82a();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (unit->mHitPoints > 0 && unit->mClass->mField_3ad) {
                S32 hitPoints = unit->mHitPoints;
                S32 most = unit->mUpgrade->GetHitPoints();
                player->FUN_005546f5(player->GetTechTree()->FUN_004019a1(unit->mClass->GetTech()), unit->mClass->GetIndex(),
                                     (KEPT)hitPoints / most * 0.75f);
                EEGraphicEffect *effect = EEGraphicEffect::FUN_00404c83(188);
                EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, effect, 0, 1, 0, 0);
                unit->FUN_00616c31(false, false, false);
            }
        }
        if (sound != NULL && player == EEWorld::DAT_00918300.GetOwnPlayer())
            sound->FUN_004d4a51();
    }
}

void EEMDisband::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(4513, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMDisband::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMDisband::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4524, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMDisband::IsResponse(NEMessage *message)
{
    return false;
}

void EEMDropoffResource::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *first = selection->FUN_004039d7();
    U32 id = mUnitID;
    EEComplexUnit *storage = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));

    if (first != NULL && storage != NULL) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 0, kActiveAll);
        player->AddActiveGroup(group);
        group->FUN_005deb70(storage->mTileX, storage->mTileY);
        if (group->FUN_0055d82a() > 0) {
            group->FUN_004c00c2();
            group->FUN_005dd436(new EEUGGather(NULL, storage, true), false);
            group->mUnknown6c = 4011;
            group->FUN_005dd463();
            if (group->FUN_0055d82a() > 0)
                player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
        }
    }
}

void EEMDropoffResource::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(4719, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMDropoffResource::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMDropoffResource::GetMessageLabel() const
{
    return "Dropoff Resource";
}

void EEMDropoffResource::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4768, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMDropoffResource::IsResponse(NEMessage *message)
{
    return false;
}

void EEMEdictPreProposal::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mEdict);
        VERIFY(4827, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMEdictPreProposal::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mEdict);
}

void EEMEdictPreProposal::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4837, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mEdict);
}

bool EEMEdictPreProposal::IsResponse(NEMessage *message)
{
    return false;
}

void EEMEdictPreProposalResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mEdict);
        EXPORT(mField_12);
        VERIFY(4896, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMEdictPreProposalResponse::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mEdict) + sizeof(mField_12);
}

void EEMEdictPreProposalResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4906, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mEdict);
    IMPORT(mField_12);
}

bool EEMEdictPreProposalResponse::IsResponse(NEMessage *message)
{
    return false;
}

void EEMEdictProposal::Execute()
{
    EEWorld::DAT_00918300.mVoting.FUN_0052cca1(mEdict, 15);
    gPhysicsThread->mField_84 = 0.0f;
}

void EEMEdictProposal::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mEdict);
        VERIFY(4964, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMEdictProposal::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mEdict);
}

void EEMEdictProposal::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(4974, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mEdict);
}

bool EEMEdictProposal::IsResponse(NEMessage *message)
{
    return false;
}

void EEMEdictVote::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mEdict);
        EXPORT(mField_12);
        EXPORT(mField_13);
        VERIFY(5043, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMEdictVote::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mEdict) + sizeof(mField_12)
          + sizeof(mField_13);
}

void EEMEdictVote::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(5053, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mEdict);
    IMPORT(mField_12);
    IMPORT(mField_13);
}

bool EEMEdictVote::IsResponse(NEMessage *message)
{
    return false;
}

void EEMEndCinematic::Execute()
{
    UWideString unused;
    EEWorld::DAT_00918300.mScenarioManager->FUN_005a18d0();
}

void EEMEndCinematic::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        VERIFY(5132, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMEndCinematic::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10);
}

char *EEMEndCinematic::GetMessageLabel() const
{
    return "End Cinematic";
}

void EEMEndCinematic::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(5181, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
}

bool EEMEndCinematic::IsResponse(NEMessage *message)
{
    return false;
}

void EEMEnterShiftMode::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->mUnknownb49 = true;
    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
        gMouse->mIsInShiftMode = true;
}

void EEMEnterShiftMode::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        VERIFY(5257, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMEnterShiftMode::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10);
}

char *EEMEnterShiftMode::GetMessageLabel() const
{
    return "Enter Shift Mode";
}

void EEMEnterShiftMode::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(5303, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
}

bool EEMEnterShiftMode::IsResponse(NEMessage *message)
{
    return false;
}

void EEMExitShiftMode::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->mUnknownb49 = false;
    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
        gMouse->mIsInShiftMode = false;
}

void EEMExitShiftMode::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        VERIFY(5383, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMExitShiftMode::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10);
}

char *EEMExitShiftMode::GetMessageLabel() const
{
    return "Exit Shift Mode";
}

void EEMExitShiftMode::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(5429, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
}

bool EEMExitShiftMode::IsResponse(NEMessage *message)
{
    return false;
}

void EEMExplore::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 1, (EEActiveGroupKind)kind);
        if (group->FUN_0055d82a() > 0) {
            player->AddActiveGroup(group);
            group->FUN_005dee09();
            group->FUN_004c00c2();
            group->FUN_005dd436(new EEUGExplore(false), false);
            group->mUnknown6c = 11002;
            group->FUN_005dd463();
            EEComplexUnit *unit = group->FUN_0055d82a() > 0
                ? group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)) : NULL;
            if (unit != NULL)
                player->FUN_00558f45(unit);
        } else {
            group->Dereference();
        }
    }
}

void EEMExplore::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(5485, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMExplore::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMExplore::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(5495, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMExplore::IsResponse(NEMessage *message)
{
    return false;
}

EEMFullGameOptions::EEMFullGameOptions(const EEGameOptions &options) : EEMessage(kEEMFullGameOptions)
{
    mMapType = options.mMapType;
    mGameSpeed = options.mGameSpeed;
    mGameType = options.mGameType;
    mMapSize = options.mMapSize;
    mStartingEpoch = options.mStartingEpoch;
    mEndingEpoch = options.mEndingEpoch;
    mGameVariant = options.mGameVariant;
    mStartingResources = options.mStartingResources;
    mGameUnitLimit = options.mGameUnitLimit;
    mWondersForVictory = options.mWondersForVictory;
    mDifficultyLevel = options.mDifficultyLevel;
    mVictoryAllowed = options.mVictoryAllowed;
    mLockTeams = options.mLockTeams;
    mLockSpeed = options.mLockSpeed;
    mRevealMap = options.mRevealMap;
    mCheatCodes = options.mCheatCodes;
    mRecordGame = options.mRecordGame;
    mAllowCustomCivs = options.mAllowCustomCivs;
    mField_53 = options.mField_407;
}

void EEMFullGameOptions::Execute()
{
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
    EEWorld::DAT_00918300.mUnknown51c.mGameType = mGameType;
    EEWorld::DAT_00918300.mUnknown51c.mMapType = mMapType;
    EEWorld::DAT_00918300.mUnknown51c.mMapSize = mMapSize;
    EEWorld::DAT_00918300.mUnknown51c.mStartingResources = mStartingResources;
    EEWorld::DAT_00918300.mUnknown51c.mStartingEpoch = mStartingEpoch;
    EEWorld::DAT_00918300.mUnknown51c.mEndingEpoch = mEndingEpoch;
    EEWorld::DAT_00918300.mUnknown51c.mGameUnitLimit = mGameUnitLimit;
    EEWorld::DAT_00918300.mUnknown51c.mWondersForVictory = mWondersForVictory;
    EEWorld::DAT_00918300.mUnknown51c.mGameVariant = mGameVariant;
    EEWorld::DAT_00918300.mUnknown51c.mDifficultyLevel = mDifficultyLevel;
    EEWorld::DAT_00918300.mUnknown51c.mGameSpeed = mGameSpeed;
    EEWorld::DAT_00918300.mUnknown51c.mRecordGame = mRecordGame;
    EEWorld::DAT_00918300.mUnknown51c.mAllowCustomCivs = mAllowCustomCivs;
    EEWorld::DAT_00918300.mUnknown51c.mRevealMap = mRevealMap;
    EEWorld::DAT_00918300.mUnknown51c.mLockTeams = mLockTeams;
    EEWorld::DAT_00918300.mUnknown51c.mLockSpeed = mLockSpeed;
    EEWorld::DAT_00918300.mUnknown51c.mCheatCodes = mCheatCodes;
    EEWorld::DAT_00918300.mUnknown51c.mVictoryAllowed = mVictoryAllowed;
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
    gUserInterfaceThread->FUN_00662004();
}

void EEMFullGameOptions::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mAllowCustomCivs);
        EXPORT(mField_53);
        EXPORT(mCheatCodes);
        EXPORT(mDifficultyLevel);
        EXPORT(mEndingEpoch);
        EXPORT(mGameSpeed);
        EXPORT(mGameType);
        EXPORT(mGameVariant);
        EXPORT(mLockSpeed);
        EXPORT(mLockTeams);
        EXPORT(mMapSize);
        EXPORT(mRecordGame);
        EXPORT(mStartingResources);
        EXPORT(mRevealMap);
        EXPORT(mStartingEpoch);
        EXPORT(mGameUnitLimit);
        EXPORT(mVictoryAllowed);
        EXPORT(mWondersForVictory);
        mMapType.Export(*payload + theLocation);
        theLocation += mMapType.GetExportSize();
        VERIFY(5750, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMFullGameOptions::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mAllowCustomCivs) + sizeof(mField_53)
          + sizeof(mCheatCodes) + sizeof(mDifficultyLevel) + sizeof(mEndingEpoch) + sizeof(mGameSpeed)
          + sizeof(mGameType) + sizeof(mGameVariant) + sizeof(mLockSpeed) + sizeof(mLockTeams)
          + sizeof(mMapSize) + sizeof(mRecordGame) + sizeof(mStartingResources) + sizeof(mRevealMap)
          + sizeof(mStartingEpoch) + sizeof(mGameUnitLimit) + sizeof(mVictoryAllowed)
          + sizeof(mWondersForVictory) + mMapType.GetExportSize();
}

char *EEMFullGameOptions::GetMessageLabel() const
{
    return "Full Game Options";
}

void EEMFullGameOptions::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(5815, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mAllowCustomCivs);
    IMPORT(mField_53);
    IMPORT(mCheatCodes);
    IMPORT(mDifficultyLevel);
    IMPORT(mEndingEpoch);
    IMPORT(mGameSpeed);
    IMPORT(mGameType);
    IMPORT(mGameVariant);
    IMPORT(mLockSpeed);
    IMPORT(mLockTeams);
    IMPORT(mMapSize);
    IMPORT(mRecordGame);
    IMPORT(mStartingResources);
    IMPORT(mRevealMap);
    IMPORT(mStartingEpoch);
    IMPORT(mGameUnitLimit);
    IMPORT(mVictoryAllowed);
    IMPORT(mWondersForVictory);
    mMapType.Import(inPayloadPointer + theLocation);
}

bool EEMFullGameOptions::IsResponse(NEMessage *message)
{
    return false;
}

void EEMGameOptions::Execute()
{
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
    switch (mOption) {
    case kGameOptionGameType:
        EEWorld::DAT_00918300.mUnknown51c.mGameType = mValue;
        break;
    case kGameOptionMapSize:
        EEWorld::DAT_00918300.mUnknown51c.mMapSize = mValue;
        break;
    case kGameOptionMapType:
        EEWorld::DAT_00918300.mUnknown51c.mMapType = mText;
        break;
    case kGameOptionStartingResources:
        EEWorld::DAT_00918300.mUnknown51c.mStartingResources = mValue;
        break;
    case kGameOptionStartingEpoch:
        EEWorld::DAT_00918300.mUnknown51c.mStartingEpoch = mValue;
        break;
    case kGameOptionEndingEpoch:
        EEWorld::DAT_00918300.mUnknown51c.mEndingEpoch = mValue;
        break;
    case kGameOptionGameUnitLimit:
        EEWorld::DAT_00918300.mUnknown51c.mGameUnitLimit = mValue;
        break;
    case kGameOptionWondersForVictory:
        EEWorld::DAT_00918300.mUnknown51c.mWondersForVictory = mValue;
        break;
    case kGameOptionGameVariant:
        EEWorld::DAT_00918300.mUnknown51c.mGameVariant = mValue;
        break;
    case kGameOptionDifficultyLevel:
        EEWorld::DAT_00918300.mUnknown51c.mDifficultyLevel = mValue;
        break;
    case kGameOptionGameSpeed:
        EEWorld::DAT_00918300.mUnknown51c.mGameSpeed = mValue;
        break;
    case kGameOptionRecordGame:
        EEWorld::DAT_00918300.mUnknown51c.mRecordGame = mValue > 0;
        break;
    case kGameOptionAllowCustomCivs:
        EEWorld::DAT_00918300.mUnknown51c.mAllowCustomCivs = mValue > 0;
        break;
    case kGameOptionRevealMap:
        EEWorld::DAT_00918300.mUnknown51c.mRevealMap = mValue > 0;
        break;
    case kGameOptionLockTeams:
        EEWorld::DAT_00918300.mUnknown51c.mLockTeams = mValue > 0;
        break;
    case kGameOptionLockSpeed:
        EEWorld::DAT_00918300.mUnknown51c.mLockSpeed = mValue > 0;
        break;
    case kGameOptionCheatCodes:
        EEWorld::DAT_00918300.mUnknown51c.mCheatCodes = mValue > 0;
        break;
    case kGameOptionVictoryAllowed:
        EEWorld::DAT_00918300.mUnknown51c.mVictoryAllowed = mValue > 0;
        break;
    }
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
    gUserInterfaceThread->FUN_00662004();
}

void EEMGameOptions::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mOption);
        EXPORT(mValue);
        mText.Export(*payload + theLocation);
        theLocation += mText.GetExportSize();
        VERIFY(6012, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMGameOptions::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mOption) + sizeof(mValue)
          + mText.GetExportSize();
}

void EEMGameOptions::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6062, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mOption);
    IMPORT(mValue);
    mText.Import(inPayloadPointer + theLocation);
}

bool EEMGameOptions::IsResponse(NEMessage *message)
{
    return false;
}

void EEMGameRestarting::Execute()
{
    if (DAT_0091984c) {
        if (DAT_0091984c->IsClient())
            static_cast<EEClient *>(DAT_0091984c)->mField_f5 = false;
        else
            static_cast<EEServer *>(DAT_0091984c)->mField_34b = false;
    }
}

#ifdef PORT
void EEMEndDialog::Execute()
{
    EEWorld::DAT_00918300.mScenarioManager->HasHeard(EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot()));
}
#endif

void EEMGameRestarting::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(6146, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMGameRestarting::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

char *EEMGameRestarting::GetMessageLabel() const
{
    return "Game Restarting";
}

void EEMGameRestarting::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6194, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMGameRestarting::IsResponse(NEMessage *message)
{
    return false;
}

void EEMGameSpeed::Execute()
{
    EEWorld::DAT_00918300.SetGameSpeed(mSpeed);
}

void EEMGameSpeed::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mSpeed);
        VERIFY(6271, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMGameSpeed::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mSpeed);
}

char *EEMGameSpeed::GetMessageLabel() const
{
    return "Game Speed";
}

void EEMGameSpeed::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6320, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mSpeed);
}

bool EEMGameSpeed::IsResponse(NEMessage *message)
{
    return false;
}

void EEMGatherResource::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *first = selection->FUN_004039d7();
    EEComplexUnit *resource = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(mUnitID);
    U32 number = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mPlayerNumber;

    if (resource != NULL && first != NULL && resource->mResourceAmount > 0) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 0, kActiveAll);
        player->AddActiveGroup(group);
        group->mUnknownb5 = mIsQueued;
        group->FUN_005de859(resource);
        if (group->FUN_0055d82a() != 0) {
            group->FUN_004c00c2();
            group->FUN_005dd436(new EEUGGather(resource, NULL, true), mIsQueued);
            group->mUnknown6c = kStateGatherResource;
            group->FUN_005dd463();
            FUN_004b12a2(group, resource, number, kEffectPatrol, 0);
            if (group->FUN_0055d82a() > 0)
                player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
        }
    }
}

void EEMGatherResource::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mIsQueued);
        VERIFY(6435, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMGatherResource::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mIsQueued);
}

char *EEMGatherResource::GetMessageLabel() const
{
    return "Gather Resource";
}

void EEMGatherResource::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6485, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mIsQueued);
}

bool EEMGatherResource::IsResponse(NEMessage *message)
{
    return false;
}

void EEMHackANewUnit::Execute()
{
    GETransformation location;
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    GE2DPoint at;
    at = mPoint;
    EEPlayer *sender = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    U32 number = mPlayer;
    EEWorld::DAT_00918300.GetMap()->FUN_004039ac((U32)mPoint.GetX(), (U32)mPoint.GetY());
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    if (mObject == kUnitClassCount)
        mObject = sender->mUnknowna2c;
    if (mObject == kUnitClassCount)
        return;
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[mObject];
    // the world's
    if ((unitClass != NULL && unitClass->mClassType == kClassAmbient) || unitClass->mClassType == kClassResource) {
        player = EEWorld::DAT_00918300.GetPlayer(0);
        number = 0;
    }
    if (unitClass == NULL)
        return;
    if (!unitClass->Slot54()) {
        point.SetX(at.GetX());
        point.SetY(at.GetY());
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(point, ground);
        location.SetOrientationYPR(3.1415927f, 0.0f, 0.0f);
        location.SetPosition(ground);
        EEUnit *unit = unitClass->FUN_0061eb9d(location, number, false, NULL);
        if (unit->mLink != NULL) {
            unit->mComplexUnit->SetReloadTime(0);
            unit->mComplexUnit->SetPower(unit->mComplexUnit->mUpgrade->mPower);
        }
        if (number == EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber
            && player->GetUpgrade(unitClass->mIndex)->mField_150 != NULL)
            gSoundManager->Play(player->GetUpgrade(unitClass->mIndex)->mField_150->GetSound(),
                                player->GetUpgrade(unitClass->mIndex)->mField_150->GetField_7c(), 0.0f, 1.0f, false,
                                NULL);
    } else {
        // a building needs all its corners on the map
        float half = (S32)player->GetUpgrade(unitClass->mIndex)->mField_e8 / 2;
        GE2DPoint corner1(at.GetX() + half, at.GetY() + half);
        if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac((U32)corner1.GetX(), (U32)corner1.GetY()) != NULL) {
            GE2DPoint corner2(at.GetX() - half, corner1.GetY());
            if (EEWorld::DAT_00918300.GetMap()->GetTile((U32)corner2.GetX(), (U32)corner2.GetY()) != NULL) {
                GE2DPoint corner3(corner1.GetX(), at.GetY() - half);
                if (EEWorld::DAT_00918300.GetMap()->GetTile((U32)corner3.GetX(), (U32)corner3.GetY()) != NULL) {
                    GE2DPoint corner4(corner2.GetX(), corner3.GetY());
                    U32 y = (U32)corner4.GetY();
                    U32 x = (U32)corner4.GetX();
                    if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL) {
                        EEUnit *unit = unitClass->FUN_0061ed60(x, y, number, false, NULL);
                        if (unit->mLink != NULL)
                            unit->mComplexUnit->FUN_005eff65(true, false, true);
                        if (number == EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber) {
                            EESoundObject *sound = unit->mUpgrade->mField_150;
                            if (sound != NULL)
                                gSoundManager->Play(sound->GetSound(), sound->GetField_7c(), 0.0f, 1.0f, false, NULL);
                        }
                    }
                }
            }
        }
    }
}

void EEMHackANewUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mObject);
        EXPORT(mPoint);
        EXPORT(mPlayer);
        VERIFY(6554, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMHackANewUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mObject) + sizeof(mPoint) + sizeof(mPlayer);
}

void EEMHackANewUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6564, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mObject);
    IMPORT(mPoint);
    IMPORT(mPlayer);
}

bool EEMHackANewUnit::IsResponse(NEMessage *message)
{
    return false;
}

void EEMHaltSelectedGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    U32 count = selection->FUN_0055d82a();

    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = selection->FUN_0055d81b(i);
        unit->FUN_005eae25(0);
        unit->FUN_005efcf0(5000);
        unit->mClass->FUN_0061ad41(unit);
    }
}

void EEMHaltSelectedGroup::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(6779, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMHaltSelectedGroup::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

char *EEMHaltSelectedGroup::GetMessageLabel() const
{
    return "Halt Selected Group";
}

void EEMHaltSelectedGroup::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6810, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMHaltSelectedGroup::IsResponse(NEMessage *message)
{
    return false;
}

void EEMHealUnit::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnit *target = EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (target != NULL) {
        EEComplexUnit *healee = target->GetComplexUnit();
        for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
            EEActiveGroup *group = new EEActiveGroup(player);
            group->FUN_005dd18b(selection, 1, (EEActiveGroupKind)kind);
            if (group->FUN_0055d82a() > 0) {
                player->AddActiveGroup(group);
                group->FUN_004c00c2();
                group->FUN_005dd436(new EEUGHealUnit(healee, true), false);
                group->mUnknown6c = kStateHealUnit;
                group->FUN_005dd463();
                if (group->FUN_0055d82a() > 0)
                    player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
            } else {
                group->Dereference();
            }
        }
    }
}

void EEMHealUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(6940, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMHealUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMHealUnit::GetMessageLabel() const
{
    return "Heal Unit";
}

void EEMHealUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(6971, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMHealUnit::IsResponse(NEMessage *message)
{
    return false;
}

void EEMImmediateCargoUnload::Execute()
{
    EEUnit *container = EEWorld::DAT_00918300.GetUnit(mUnitID);
    EEUnit *cargo = EEWorld::DAT_00918300.GetUnit(mCargoID);
    S32 text = 0;

    if (container != NULL && cargo != NULL && container->mHitPoints > 0 && container->GetComplexUnit()->FUN_0042e347() > 0
        && container->GetComplexUnit()->FUN_0044e4e0(cargo->GetComplexUnit())
        && !container->GetComplexUnit()->FUN_005eeeb8(cargo->GetComplexUnit())) {
        if (container->mClass->FUN_00404b37())
            text = dynamic_cast<EEUCTransport *>(container->GetClass())->FUN_006264e7();
        U2DPoint<S32> at;
        at.SetX(container->mTileX);
        at.SetY(container->mTileY);
        container->GetPlayer()->AddEvent(at, 2, container->GetPlayer(), text, false);
    }
}

void EEMImmediateCargoUnload::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mCargoID);
        EXPORT(mField_18);
        VERIFY(7040, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMImmediateCargoUnload::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mCargoID)
          + sizeof(mField_18);
}

void EEMImmediateCargoUnload::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7051, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mCargoID);
    IMPORT(mField_18);
}

bool EEMImmediateCargoUnload::IsResponse(NEMessage *message)
{
    return false;
}

// Everyone gets it, and it's here that it's decided who sees it: by whom the sender talks to.
void EEMInGameChat::Execute()
{
    UWideString prefix;
    EEPlayer *sender = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();
    if (sender != NULL && own != NULL) {
        if (own == sender
            || (sender->mUnknown464 != 0xff
                && (sender->mUnknown9e0 == 0 || (sender->mUnknown9e0 == 1 && sender->mIsEnemy[own->mPlayerNumber] == 0)
                    || (sender->mUnknown9e0 == 2 && sender->mIsEnemy[own->mPlayerNumber] != 0)
                    || (sender->mUnknown9e0 == 3 && sender->mUnknownb2c[own->mPlayerNumber])))) {
            if (!sender->mUnknown467 || own->mUnknown467) {
                switch (sender->mUnknown9e0) {
                case 0:
                    gResource->GetString(0x1c06, prefix);
                    break;
                case 1:
                    gResource->GetString(0x1c03, prefix);
                    break;
                case 2:
                    gResource->GetString(0x1c04, prefix);
                    break;
                case 3:
                    gResource->GetString(0x1c05, prefix);
                    break;
                default:
                    prefix = "";
                    break;
                }
                if (sender->mUnknown467)
                    gResource->GetString(0x1c22, prefix);
                if (prefix.GetLength() != 0)
                    prefix = prefix + " ";
                gUserInterfaceThread->FUN_00661e91(sender->mColor, sender->mName, prefix + mText,
                                                   DAT_00917bb0.GetField_10(25), 0);
                if (sender != own) {
                    EESoundObject *sound = EESoundObject::FUN_00405a58(0x3ae);
                    if (sound != NULL)
                        sound->FUN_004d4a51();
                }
            }
        }
        EEWorld::DAT_00918300.mScenarioManager->mChat = mText;
    }
}

void EEMInGameChat::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        mText.Export(*payload + theLocation);
        theLocation += mText.GetExportSize();
        VERIFY(7233, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMInGameChat::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + mText.GetExportSize();
}

char *EEMInGameChat::GetMessageLabel() const
{
    return "In Game Chat";
}

void EEMInGameChat::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7276, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    mText.Import(inPayloadPointer + theLocation);
}

bool EEMInGameChat::IsResponse(NEMessage *message)
{
    return false;
}

void EEMIncrementEpic::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(7328, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMIncrementEpic::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMIncrementEpic::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7338, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMIncrementEpic::IsResponse(NEMessage *message)
{
    return false;
}

void EEMIncrementEpic::Execute()
{
    EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mTechTree->FUN_005bc15d();
}

void EEMIncrementRallyTimer::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = selection->FUN_0055d81b(i);
        if (unit != NULL && unit->mClass->mIndex == 66) {
            EEGoalQueueContainer &queue = unit->mGoalQueues[mFlight];
            if (queue.mGoals.size() > 0)
                queue.FUN_005f5b43(60000);
        }
    }
}

void EEMIncrementRallyTimer::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mFlight);
        VERIFY(7426, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMIncrementRallyTimer::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mFlight);
}

char *EEMIncrementRallyTimer::GetMessageLabel() const
{
    return "Increment Rally Timer";
}

void EEMIncrementRallyTimer::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7472, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mFlight);
}

bool EEMIncrementRallyTimer::IsResponse(NEMessage *message)
{
    return false;
}

// whether killing it gives back a part of its cost: a unit that's still being built
bool FUN_004b7e84(EEComplexUnit *unit)
{
    EEComplexUnit *other = unit->GetComplexUnit();

    return other != NULL && other->mClass->Slot54() && other->mUnknown338 && !other->GetComplexUnit()->mUnknown340
        && other->mClass->mIndex != 698 && other->mClass->mIndex != 52;
}

void EEMKillUnit::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection != NULL) {
        if (!mIsWholeGroup) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(selection->FUN_004039d7());
            if (unit != NULL && (unit->mClass->mIndex == kUnitClassdf || unit->mHitPoints > 0) && unit->FUN_005ec2c3()) {
                if (FUN_004b7e84(unit)) {
                    EETechTreeNode *technology = unit->GetPlayer()->GetTechTree()->FUN_004019a1(unit->mClass->GetTech());
                    if (technology != NULL)
                        unit->GetPlayer()->FUN_005546f5(technology, 32, DAT_00917bb0.GetField_0(45));
                }
                unit->FUN_00616c31(true, false, false);
            }
        } else {
            U32 count = selection->FUN_0055d82a();
            for (U32 i = 0; i < count; i++) {
                EEComplexUnit *unit = selection->FUN_0055d81b(i);
                if (unit != NULL && (unit->mClass->mIndex == kUnitClassdf || unit->mHitPoints > 0) && unit->FUN_005ec2c3()) {
                    if (FUN_004b7e84(unit)) {
                        EETechTreeNode *technology = unit->GetPlayer()->GetTechTree()->FUN_004019a1(unit->mClass->GetTech());
                        if (technology != NULL)
                            unit->GetPlayer()->FUN_005546f5(technology, 32, DAT_00917bb0.GetField_0(45));
                    }
                    unit->FUN_00616c31(true, false, false);
                }
            }
        }
    }
}

void EEMKillUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mIsWholeGroup);
        VERIFY(7531, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMKillUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mIsWholeGroup);
}

void EEMKillUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7541, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mIsWholeGroup);
}

bool EEMKillUnit::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLagStatus::Execute()
{
    EEWorld::DAT_00918300.mField_b94 = mField_10;
    gUserInterfaceThread->FUN_00662019(mField_10, mField_12);
}

void EEMLagStatus::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        EXPORT(mField_12);
        VERIFY(7693, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLagStatus::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10) + sizeof(mField_12);
}

char *EEMLagStatus::GetMessageLabel() const
{
    return "Lag Status";
}

void EEMLagStatus::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7743, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
    IMPORT(mField_12);
}

bool EEMLagStatus::IsResponse(NEMessage *message)
{
    return false;
}

// The server's, when everyone has loaded: the game's form is shown, and the server gets to know that it is.
void EEMLoadMainScreen::Execute()
{
    if (mField_10) {
        gGraphicsThread->FUN_005104e3();
        while (gGraphicsThread->IsPaused())
            Sleep(1);
    } else {
        gGraphicsThread->FUN_005103fe();
        while (!gGraphicsThread->IsPaused())
            Sleep(1);
        if (EEWorld::DAT_00918300.mUnknownb97 == true) {
            gUIManager->SwapForm(gUIManager->mUnknown12c);
            gUIManager->mUnknown12c->mUnknown5e2 = false;
            gUIManager->mUnknown12c->mUnknown5e3 = false;
            gUIManager->mUnknown12c->FUN_0064fc01(0x11);
        } else
            gUIManager->SwapForm(gUIManager->mUnknown130);
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(1.0f);
        DAT_0091984c->ProcessLocalUserInput(
            new EEMLoadMainScreenResponse(EEWorld::DAT_00918300.GetOwnPlayer()->GetSlot(),
                                          EEWorld::DAT_00918300.mOwnPlayer),
            kNESlotServer);
    }
}

void EEMLoadMainScreen::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        VERIFY(7804, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadMainScreen::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10);
}

void EEMLoadMainScreen::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7814, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
}

bool EEMLoadMainScreen::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLoadMainScreenResponse::Execute()
{
    static std::vector<unsigned char> sSlots;
    U32 time;
    if (DAT_0091984c->IsServer()) {
        if (DAT_008cfa05 == 0)
            sSlots.clear();
        if (std::find(sSlots.begin(), sSlots.end(), mSlot) == sSlots.end()) {
            sSlots.push_back(mSlot);
            if (mPlayer != kNESlotAll)
                DAT_008cfa05++;
            if (DAT_008cfa05 == DAT_0091984c->GetNumHumanPlayers()
                                - static_cast<EEServer *>(DAT_0091984c)->mNumPlayersGone) {
                time = TMGetTime();
                NEMStartGame *message = new NEMStartGame(time);
                if (message) {
                    static_cast<EEServer *>(DAT_0091984c)->mLoadingState = 0;
                    DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
                    static_cast<EEServer *>(DAT_0091984c)->SetGameState(kGameStarting);
                    DAT_008cfa05 = 0;
                }
            }
        }
    }
}

void EEMLoadMainScreenResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mSlot);
        EXPORT(mPlayer);
        VERIFY(7914, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadMainScreenResponse::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mSlot) + sizeof(mPlayer);
}

void EEMLoadMainScreenResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(7924, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mSlot);
    IMPORT(mPlayer);
}

bool EEMLoadMainScreenResponse::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLoadOrSaveGame::Execute()
{
    S32 result;
    UWideString text;
    UWideString format;
    UString directory;
    if (mIsLoading && DAT_0091984c->IsServer() && !DAT_0091984c->GetIsMultiplayerSession()) {
        gResource->GetString(0x77c7, format);
        sprintf(text, format, (const char *)mFileName);
        gUserInterfaceThread->FUN_00661f79(text, 0);
        directory = "data\\";
        directory += "Saved Games\\";
        result = FUN_00540a15(UString((const char *)mFileName), 1, mField_1d, directory, true);
        EEMLoadOrSaveGameResponse *response = new EEMLoadOrSaveGameResponse(mField_14);
        response->SetOriginatingSlot(EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mUnknown464);
        static_cast<EEServer *>(DAT_0091984c)->LogResponse(response);
    } else {
        gPhysicsThread->FUN_00546f57(this);
        gResource->GetString(0x77c5, format);
        sprintf(text, format, (const char *)mFileName);
        gUserInterfaceThread->FUN_00661f79(text, 0);
        result = keseOK;
    }
    if (result != keseOK)
        gUIManager->FUN_0065c6a9(DAT_00919ae8, true, 0, 0, true);
}

void EEMLoadOrSaveGame::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mIsLoading);
        EXPORT(mField_1d);
        EXPORT(mField_14);
        EXPORT(mField_18);
        EXPORT(mIsAutoSave);
        EXPORT(mSendToAllAndWaitMessageID);
        mFileName.Export(*payload + theLocation);
        theLocation += mFileName.GetExportSize();
        VERIFY(8050, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadOrSaveGame::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mIsLoading) + sizeof(mField_1d)
          + sizeof(mField_14) + sizeof(mField_18) + sizeof(mIsAutoSave)
          + sizeof(mSendToAllAndWaitMessageID) + mFileName.GetExportSize();
}

void EEMLoadOrSaveGame::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8060, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mIsLoading);
    IMPORT(mField_1d);
    IMPORT(mField_14);
    IMPORT(mField_18);
    IMPORT(mIsAutoSave);
    IMPORT(mSendToAllAndWaitMessageID);
    mFileName.Import(inPayloadPointer + theLocation);
}

U32 EEMLoadOrSaveGame::FUN_004b890f()
{
    GE2DPoint position = gMouse->mPosition;
    UString pattern;
    UString autoSaves;
    UWideString unused1;
    UWideString unused2;
    UString directory;
    directory = "data\\";
    directory += "Saved Games\\";
    gISMouse->SetUseBufferedMovement(false);
    S32 result = FUN_00540aca(UString((const char *)mFileName), mField_18, mField_1d, directory);
    if (mIsAutoSave == true) {
        autoSaves = UString("data\\") + UString("Saved Games\\");
        pattern = UString("AutoSave") + UString("*") + DAT_00919728;
        FUN_0054062b(pattern, autoSaves, DAT_00918ea8.FUN_0049740f().mNumberOfAutoSaves);
    }
    if (DAT_0091984c->IsServer() && !mField_1d && result == keseOK)
        gUserInterfaceThread->FUN_00661db4(NULL);
    gISMouse->Refresh();
    gISMouse->SetUseBufferedMovement(true);
    gMouse->FUN_00510e5d();
    gMouse->SetPosition(position);
    if (result != keseOK)
        gUIManager->FUN_0065c6a9(DAT_00919ae8, true, 0, 0, true);
    return mField_14;
}

bool EEMLoadOrSaveGame::IsResponse(NEMessage *message)
{
    bool isResponse = false;
    if (message->GetType() == kEEMLoadOrSaveGameResponse
        && mField_14 == ((EEMLoadOrSaveGameResponse *)message)->mMessageID)
        isResponse = true;
    return isResponse;
}

void EEMLoadOrSaveGameResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mMessageID);
        VERIFY(8251, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadOrSaveGameResponse::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mMessageID);
}

void EEMLoadOrSaveGameResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8261, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mMessageID);
}

bool EEMLoadOrSaveGameResponse::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLoadPercent::Execute()
{
    if (mPercent > 100)
        mPercent = 100;
    gUserInterfaceThread->FUN_0066203d(mPlayer, mPercent);
}

void EEMLoadPercent::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mPercent);
        VERIFY(8324, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadPercent::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mPercent);
}

void EEMLoadPercent::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8334, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mPercent);
}

bool EEMLoadPercent::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLoadUnitData::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    U32 i;

    if (player->mUnknowna2c != mObject) {
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
            if (EEUnitClass::GetExists(player->mUnknowna2c))
                gDataPreLoadingThread->FUN_004ceef4(EEWorld::DAT_00918300.GetPlayer(i)->mPlayerNumber,
                                                    player->mUnknowna2c);
        player->FUN_0055bbe0(mObject);
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
            if (EEUnitClass::GetExists(player->mUnknowna2c))
                gDataPreLoadingThread->FUN_004ceebe(EEWorld::DAT_00918300.GetPlayer(i)->mPlayerNumber,
                                                    player->mUnknowna2c);
    }
}

void EEMLoadUnitData::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mObject);
        EXPORT(mField_14);
        VERIFY(8401, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadUnitData::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mObject) + sizeof(mField_14);
}

void EEMLoadUnitData::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8411, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mObject);
    IMPORT(mField_14);
}

bool EEMLoadUnitData::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLoadGarrison::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnit *target = EEWorld::DAT_00918300.GetUnit(mUnitID);
    std::vector<EEComplexUnit *> garrison;
    std::vector<EEComplexUnit *> others;
    EEComplexUnit *unit;

    if (target != NULL && target->mLink != NULL && target->mHitPoints > 0) {
        EEComplexUnit *building = target->GetComplexUnit();
        EEUnitGoal *goal = building->GetCurrentGoal();
        if (selection->FUN_004039d7() != NULL && building->GetClass()->mField_338 > 0) {
            U32 count = selection->FUN_0055d82a();
            for (U32 i = 0; i < count; i++) {
                unit = selection->FUN_0055d81b(i);
                if (unit != building && unit->mHitPoints > 0) {
                    if (unit->mClass->mField_381)
                        garrison.push_back(unit);
                    else
                        others.push_back(unit);
                }
            }
            if (garrison.size() > 0) {
                EEUGLoadGarrison *load;
                if (goal != NULL && goal->mKind == kGoalLoadGarrison) {
                    load = dynamic_cast<EEUGLoadGarrison *>(goal);
                    load->FUN_00613277(garrison);
                } else {
                    load = new EEUGLoadGarrison(building, garrison, false);
                    if (load->mIsValid) {
                        building->FUN_005f05bd(load, false, 0);
                        if (building->mUpgrade->GetSpeed() > 0.0f)
                            building->EnterState(kStatePrepareToMove);
                        else
                            building->EnterState(kStatePickedUpLoadableUnits);
                    }
                }
                if (load->mIsValid) {
                    for (std::vector<EEComplexUnit *>::iterator i = garrison.begin(); i != garrison.end(); ++i) {
                        unit = *i;
                        unit->FUN_005f05bd(load->FUN_0060a9cf(), false, 0);
                        unit->FUN_005efcf0(kStatePrepareToMove);
                    unit->mClass->FUN_0061ad41(unit);
                    }
                } else {
                    U2DPoint<S32> at;
                    at.SetX(target->mTileX);
                    at.SetY(target->mTileY);
                    player->AddEvent(at, 2, player, 31802, false);
                }
            }
            if (others.size() > 0) {
                for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
                    EEActiveGroup *group = new EEActiveGroup(player);
                    for (std::vector<EEComplexUnit *>::iterator i = others.begin(); i != others.end(); ++i) {
                        if (group->FUN_005dd2d8(*i, (EEActiveGroupKind)kind))
                            group->FUN_005db455(*i, true);
                    }
                    group->FUN_005dee09();
                    if (group->FUN_0055d82a() > 0) {
                        group->FUN_005dd436(new EEUGLocation(TileToPoint(building->GetTilePoint()), true, true, false, 0.0f, false, 0), false);
                        group->mUnknown6c = kStatePrepareToMove;
                        player->AddActiveGroup(group);
                        group->FUN_005dd463();
                    } else {
                        group->Dereference();
                    }
                }
            }
        }
    }
}

void EEMLoadGarrison::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mField_14);
        EXPORT(mField_18);
        VERIFY(8504, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadGarrison::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mField_14)
          + sizeof(mField_18);
}

void EEMLoadGarrison::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8514, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mField_14);
    IMPORT(mField_18);
}

bool EEMLoadGarrison::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLoadTransport::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnit *target = EEWorld::DAT_00918300.GetUnit(mUnitID);
    std::vector<EEComplexUnit *> passengers;
    std::vector<EEComplexUnit *> others;
    EEComplexUnit *unit;
    U2DPoint<S32> place;

    if (target != NULL && target->mLink != NULL && target->mHitPoints > 0) {
        EEComplexUnit *transport = target->GetComplexUnit();
        EEUnitGoal *goal = transport->GetUnknown1ec();
        if (selection->FUN_004039d7() != NULL && transport->mClass->FUN_00404b37()) {
            if (mPassengerID == kNoUnit) {
                U32 count = selection->FUN_0055d82a();
                for (U32 i = 0; i < count; i++) {
                    unit = selection->FUN_0055d81b(i);
                    if (unit != transport)
                        passengers.push_back(unit);
                }
            } else {
#ifdef PORT
                if (EEWorld::DAT_00918300.GetUnit(mPassengerID) == NULL && IsFixed(kFixUnitsGoneAreLeftOut))
                    return;
#endif
                passengers.push_back(EEWorld::DAT_00918300.GetUnit(mPassengerID)->GetComplexUnit());
            }
            dynamic_cast<EEUCTransport *>(transport->GetClass())->FUN_0060a1fe(&passengers, transport, &others);
            if (passengers.size() > 0) {
                EEUGLoadTransport *load;
                if (goal != NULL && goal->mKind == kGoalLoadTransport) {
                    load = dynamic_cast<EEUGLoadTransport *>(goal);
                    load->FUN_00613277(passengers);
                } else {
                    load = new EEUGLoadTransport(transport, passengers, true);
                    transport->FUN_005f05bd(load, false, 0);
                    if (transport->mUpgrade->GetSpeed() > 0.0f)
                        transport->FUN_005efcf0(kStatePrepareToMove);
                    else
                        transport->FUN_005efcf0(kStatePickedUpLoadableUnits);
                    transport->mClass->FUN_0061ad41(transport);
                }
                place = load->mLoadableUnitRendezvousTile;
                for (std::vector<EEComplexUnit *>::iterator i = passengers.begin(); i != passengers.end(); ++i) {
                    unit = *i;
                    unit->FUN_005f05bd(load->FUN_0060a9cf(), false, 0);
                    unit->FUN_005efcf0(kStatePrepareToMove);
                    unit->mClass->FUN_0061ad41(unit);
                }
            } else {
                place.SetX(transport->mTileX);
                place.SetY(transport->mTileY);
            }
            if (others.size() > 0) {
                for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
                    EEActiveGroup *group = new EEActiveGroup(player);
                    for (std::vector<EEComplexUnit *>::iterator i = others.begin(); i != others.end(); ++i) {
                        if (group->FUN_005dd2d8(*i, (EEActiveGroupKind)kind))
                            group->FUN_005db455(*i, true);
                    }
                    group->FUN_005dee09();
                    if (group->FUN_0055d82a() > 0) {
                        group->FUN_005dd436(new EEUGLocation(TileToPoint(place), true, true, false, 0.0f, false, 0), false);
                        group->mUnknown6c = kStatePrepareToMove;
                        player->AddActiveGroup(group);
                        group->FUN_005dd463();
                    } else {
                        group->Dereference();
                    }
                }
            }
            player->FUN_00558f45(transport);
        }
    }
}

void EEMLoadTransport::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mPassengerID);
        EXPORT(mField_18);
        VERIFY(8723, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLoadTransport::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mPassengerID)
          + sizeof(mField_18);
}

void EEMLoadTransport::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8733, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mPassengerID);
    IMPORT(mField_18);
}

bool EEMLoadTransport::IsResponse(NEMessage *message)
{
    return false;
}

void EEMLockUnlock::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection->FUN_004039d7() != NULL) {
        U32 count = selection->FUN_0055d82a();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            EEUCGate *gate = dynamic_cast<EEUCGate *>(unit->GetClass());
            unit->SetUnknown33c(mIsLocked);
            gate->FUN_006030fc(unit)->SetUnknown33c(mIsLocked);
            gate->FUN_00603123(unit)->SetUnknown33c(mIsLocked);
        }
    }
}

void EEMLockUnlock::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mIsLocked);
        VERIFY(8948, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMLockUnlock::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mIsLocked);
}

char *EEMLockUnlock::GetMessageLabel() const
{
    return "Lock Unlock";
}

void EEMLockUnlock::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(8972, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mIsLocked);
}

bool EEMLockUnlock::IsResponse(NEMessage *message)
{
    return false;
}

void EEMMakeWorldVisible::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(9051, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMMakeWorldVisible::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMMakeWorldVisible::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(9061, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMMakeWorldVisible::IsResponse(NEMessage *message)
{
    return false;
}

void EEMMakeWorldVisible::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->mUnknown465 = !player->mUnknown465;
    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
        DAT_009428a8->FUN_005150f2();
}

// The new host's: where a player is now, or that he hasn't come along.
void EEMMigrationSlotInfo::Execute()
{
    UWideString text;
    UWideString format;
    if (mSlot == 0xff) {
        if (EEWorld::DAT_00918300.GetPlayer(mPlayer)->mUnknown464 != 0xff
            && EEWorld::DAT_00918300.GetPlayer(mPlayer)->mUnknown464 != kNESlotServer) {
            gResource->GetString(0x7794, format);
            sprintf(text, format, (const char *)EEWorld::DAT_00918300.GetPlayer(mPlayer)->mName);
            gUserInterfaceThread->FUN_00661f79(text, 1);
        }
        if (!EEWorld::DAT_00918300.GetPlayer(mPlayer)->mUnknown467) {
            EEWorld::DAT_00918300.FUN_0052e2b7(0, mPlayer);
            EEWorld::DAT_00918300.GetPlayer(mPlayer)->FUN_0055bcea(2);
        }
    }
    EEWorld::DAT_00918300.GetPlayer(mPlayer)->mUnknown464 = mSlot;
    if (mPlayer == EEWorld::DAT_00918300.GetOwnPlayer()->mPlayerNumber
        && DAT_0091984c->IsClient()) {
        gResource->GetString(0x77aa, text);
        gUserInterfaceThread->FUN_00661f79(text, 0);
    }
}

void EEMMigrationSlotInfo::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mSlot);
        VERIFY(9187, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMMigrationSlotInfo::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mSlot);
}

void EEMMigrationSlotInfo::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(9203, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mSlot);
}

bool EEMMigrationSlotInfo::IsResponse(NEMessage *message)
{
    return false;
}

void EEMNewEdictEnacted::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mEdict);
        EXPORT(mField_12);
        EXPORT(mField_14);
        EXPORT(mField_16);
        VERIFY(9276, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMNewEdictEnacted::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mEdict) + sizeof(mField_12)
          + sizeof(mField_14) + sizeof(mField_16);
}

void EEMNewEdictEnacted::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(9286, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mEdict);
    IMPORT(mField_12);
    IMPORT(mField_14);
    IMPORT(mField_16);
}

bool EEMNewEdictEnacted::IsResponse(NEMessage *message)
{
    return false;
}

void EEMPathTo::Execute()
{
    GE3DLine line;
    GE3DPoint location;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    U32 number = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mPlayerNumber;
    S32 x = (S32)mX;
    S32 y = (S32)mY;
    EEComplexUnit *first = selection->FUN_004039d7();

    if (first != NULL) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
        if (tile == NULL) {
            tile = EEWorld::DAT_00918300.GetMap()->FUN_005185ca(GE3DPoint(x + 0.5f, y + 0.5f, 0.0f), x, y);
            mX = x + 0.5f;
            mY = y + 0.5f;
        }
        for (RTSTileUnit *other = tile->mFirstUnit; other != NULL; other = other->mNext) {
            if (((EEUnit *)other->mUnit)->mClass->mField_194 > 1
                && !((EEUnit *)other->mUnit)->FUN_006167c7(first->GetComplexUnit())) {
                first->FUN_0061680d((EEUnit *)other->mUnit, &x, &y);
                tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
                if (tile != NULL) {
                    mX = x + 0.5f;
                    mY = y + 0.5f;
                    break;
                }
                x = (S32)mX;
                y = (S32)mY;
                tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
            }
        }
        location.SetX(mX);
        location.SetY(mY);
        location.SetZ(tile->GetHeight() >= 0.0f ? tile->GetHeight() : 0.0f);
        for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
            EEActiveGroup *group = new EEActiveGroup(player);
            group->FUN_005dd18b(selection, 0, (EEActiveGroupKind)kind);
            if (group->FUN_0055d82a() > 0) {
                player->AddActiveGroup(group);
                group->FUN_005dee09();
                EEUGLocation *goal = new EEUGLocation(location, true, mIsForcedMove, mShouldFace, mYaw, false, 0);
                goal->mUseGroupMovement = mUseGroupMovement;
                group->FUN_005dd27c();
                group->FUN_004c00c2();
                group->FUN_005dd436(goal, mIsQueued);
                group->mUnknown6c = 8000;
                group->FUN_005dd463();
                if (group->FUN_0055d82a() > 0)
                    player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
                FUN_004b12a2(group, NULL, number, kEffectMove, 0);
            } else {
                group->Dereference();
            }
        }
    }
}

void EEMPathTo::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mYaw);
        EXPORT(mX);
        EXPORT(mY);
        EXPORT(mIsForcedMove);
        EXPORT(mShouldFace);
        EXPORT(mIsQueued);
        EXPORT(mUseGroupMovement);
        VERIFY(9480, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMPathTo::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mYaw) + sizeof(mX) + sizeof(mY)
          + sizeof(mIsForcedMove) + sizeof(mShouldFace) + sizeof(mIsQueued) + sizeof(mUseGroupMovement);
}

char *EEMPathTo::GetMessageLabel() const
{
    return "Path To";
}

void EEMPathTo::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(9535, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mYaw);
    IMPORT(mX);
    IMPORT(mY);
    IMPORT(mIsForcedMove);
    IMPORT(mShouldFace);
    IMPORT(mIsQueued);
    IMPORT(mUseGroupMovement);
}

bool EEMPathTo::IsResponse(NEMessage *message)
{
    return false;
}

void EEMPatrol::Execute()
{
    GE2DPoint point;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *first = selection->FUN_004039d7();
    U32 id = mUnitID;
    EEComplexUnit *start = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));
    U32 number = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mPlayerNumber;

    if (first != NULL && mUnitID == kNoUnit) {
        EETown *town = first->FUN_005ecb95();
        if (town != NULL && town->mPatrolGroup != NULL)
            start = town->mPatrolGroup->FUN_005526e3(first->GetTileX(), first->GetTileY());
    }
    if (start != NULL && first != NULL) {
        if (first->mClass->mIndex == kUnitClassdf) {
            EEPPatrolGroup *patrol = first->mUnknown1c4;
#ifdef PORT
            if (patrol == NULL && IsFixed(kFixFlagsOfNoPatrolAreLeftAlone))
                return;
#endif
            point.SetX((KEPT)start->mTileX);
            point.SetY((KEPT)start->mTileY);
            patrol->FUN_00552616(point, player->mPlayerNumber);
        } else {
            EEPPatrolGroup *patrol = start->mUnknown1c4;
            for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
                EEActiveGroup *group = new EEActiveGroup(player);
                group->FUN_005dd18b(selection, 0, (EEActiveGroupKind)kind);
                if (group->FUN_0055d82a() > 0) {
                    player->AddActiveGroup(group);
                    group->FUN_005dee09();
                    EEUGPatrol *goal = new EEUGPatrol(patrol, start, true);
                    group->FUN_004c00c2();
                    group->FUN_005dd436(goal, false);
                    group->mUnknown6c = 8013;
                    group->FUN_005dd463();
                    FUN_004b12a2(group, NULL, number, kEffectPatrol, 0);
                    if (group->FUN_0055d82a() > 0)
                        player->FUN_00558f45(
                            group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
                } else {
                    group->Dereference();
                }
            }
        }
    }
}

void EEMPatrol::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(9706, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMPatrol::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMPatrol::GetMessageLabel() const
{
    return "Patrol";
}

void EEMPatrol::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(9755, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMPatrol::IsResponse(NEMessage *message)
{
    return false;
}

void EEMPayTribute::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mResource2);
        EXPORT(mResource5);
        EXPORT(mResource6);
        EXPORT(mResource4);
        EXPORT(mResource3);
        EXPORT(mPlayer);
        VERIFY(9833, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMPayTribute::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mResource2) + sizeof(mResource5)
          + sizeof(mResource6) + sizeof(mResource4) + sizeof(mResource3) + sizeof(mPlayer);
}

void EEMPayTribute::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(9843, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mResource2);
    IMPORT(mResource5);
    IMPORT(mResource6);
    IMPORT(mResource4);
    IMPORT(mResource3);
    IMPORT(mPlayer);
}

bool EEMPayTribute::IsResponse(NEMessage *message)
{
    return false;
}

#ifdef PORT
// Takes a tribute's cost from who gives it, as far as he has it: how much is given
static U32 PayTribute(EEPlayer *player, S32 resource, U32 asked)
{
    S32 amount = PayableTribute(asked, player->mResources[resource], player->GetUnknowna38());

    player->FUN_0055be18(resource, TributeCost(amount, player->GetUnknowna38()));
    return amount;
}
#endif

void EEMPayTribute::Execute()
{
    char number[8];
    UWideString format;
    UWideString stone;
    UWideString gold;
    UWideString wood;
    UWideString food;
    UWideString iron;
    UWideString text(1024);
    UWideString space(" ");
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(mPlayer);
    EEPlayer *own;
    U32 amount;

#ifdef PORT
    if (IsFixed(kFixOrdersAreChecked)) {
        mResource2 = PayTribute(player, 2, mResource2);
        mResource3 = PayTribute(player, 3, mResource3);
        mResource4 = PayTribute(player, 4, mResource4);
        mResource5 = PayTribute(player, 5, mResource5);
        mResource6 = PayTribute(player, 6, mResource6);
    }
#endif
    amount = mResource2;
    if (amount > 0) {
        player->FUN_004c00d8(0, 2, amount);
        other->FUN_0042f783(2, amount);
        other->FUN_004c00d8(1, 2, amount);
    }
    amount = mResource5;
    if (amount > 0) {
        player->FUN_004c00d8(0, 5, amount);
        other->FUN_0042f783(5, amount);
        other->FUN_004c00d8(1, 5, amount);
    }
    amount = mResource6;
    if (amount > 0) {
        player->FUN_004c00d8(0, 6, amount);
        other->FUN_0042f783(6, amount);
        other->FUN_004c00d8(1, 6, amount);
    }
    amount = mResource4;
    if (amount > 0) {
        player->FUN_004c00d8(0, 4, amount);
        other->FUN_0042f783(4, amount);
        other->FUN_004c00d8(1, 4, amount);
    }
    amount = mResource3;
    if (amount > 0) {
        player->FUN_004c00d8(0, 3, amount);
        other->FUN_0042f783(3, amount);
        other->FUN_004c00d8(1, 3, amount);
    }
    gResource->GetString(0x75a6, stone);
    gResource->GetString(0x75a7, gold);
#ifdef PORT
    gResource->GetString(EEWorld::DAT_00918300.mUsesCarbon ? kCarbonName : 0x75a5, wood);
#else
    gResource->GetString(0x75a5, wood);
#endif
    gResource->GetString(0x75a4, food);
    gResource->GetString(0x75a8, iron);
    own = EEWorld::DAT_00918300.GetOwnPlayer();
    if (own == player) {
        gResource->GetString(0x7b72, format);
        sprintf(text, "%s %s ", (const char *)format, (const char *)other->mName);
    } else if (own == other) {
        gResource->GetString(0x7b70, format);
        sprintf(text, "%s %s ", (const char *)player->mName, (const char *)format);
    } else
        return;
    amount = mResource2;
    if (amount > 0) {
        itoa(amount, number, 10);
        text += number;
        text += space;
        text += (const char *)food;
        text += space;
    }
    amount = mResource3;
    if (amount > 0) {
        itoa(amount, number, 10);
        text += number;
        text += space;
        text += (const char *)wood;
        text += space;
    }
    amount = mResource4;
    if (amount > 0) {
        itoa(amount, number, 10);
        text += number;
        text += space;
        text += (const char *)stone;
        text += space;
    }
    amount = mResource5;
    if (amount > 0) {
        itoa(amount, number, 10);
        text += number;
        text += space;
        text += (const char *)gold;
        text += space;
    }
    amount = mResource6;
    if (amount > 0) {
        itoa(amount, number, 10);
        text += number;
        text += space;
        text += (const char *)iron;
        text += space;
    }
    gUserInterfaceThread->FUN_00661e91(player->mColor, player->mName, text, DAT_00917bb0.GetField_10(25), 0);
}

void EEMPlayerInformation::Execute()
{
    EEPlayerOptions options;
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
    options = EEWorld::DAT_00918300.mUnknown51c.mPlayers[mPlayer];
    switch (mOption) {
    case kPlayerOptionType:
        options.mType = mValue;
        break;
    case kPlayerOptionPing:
        options.mPing = mPing;
        break;
    case kPlayerOptionColor:
        options.mColor = mValue;
        break;
    case kPlayerOptionTeam:
        options.mTeam = mValue;
        break;
    case kPlayerOptionCivilization:
        options.mCivilization = mValue;
        break;
    case kPlayerOptionIsReady:
        options.mIsReady = mValue > 0;
        break;
    }
    EEWorld::DAT_00918300.mUnknown51c.mPlayers[mPlayer] = options;
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
    gUserInterfaceThread->FUN_00661fe9(mPlayer, mOption);
}

void EEMPlayerInformation::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mValue);
        EXPORT(mOption);
        EXPORT(mPing);
        EXPORT(mPlayer);
        VERIFY(10184, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMPlayerInformation::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mValue) + sizeof(mOption)
          + sizeof(mPing) + sizeof(mPlayer);
}

char *EEMPlayerInformation::GetMessageLabel() const
{
    return "Player Information";
}

void EEMPlayerInformation::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(10232, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mValue);
    IMPORT(mOption);
    IMPORT(mPing);
    IMPORT(mPlayer);
}

bool EEMPlayerInformation::IsResponse(NEMessage *message)
{
    return false;
}

void EEMFullPlayerInformation::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mType);
        EXPORT(mField_28);
        mName.Export(*payload + theLocation);
        theLocation += mName.GetExportSize();
        EXPORT(mPing);
        EXPORT(mColor);
        EXPORT(mTeam);
        EXPORT(mCivilization);
        EXPORT(mIsReady);
        EXPORT(mField_40);
        EXPORT(mField_42);
        VERIFY(10336, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMFullPlayerInformation::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mType)
          + sizeof(mField_28) + mName.GetExportSize() + sizeof(mPing) + sizeof(mColor)
          + sizeof(mTeam) + sizeof(mCivilization) + sizeof(mIsReady) + sizeof(mField_40)
          + sizeof(mField_42);
}

char *EEMFullPlayerInformation::GetMessageLabel() const
{
    return "Full Player Information";
}

void EEMFullPlayerInformation::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(10391, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mType);
    IMPORT(mField_28);
    theLocation += mName.Import(inPayloadPointer + theLocation);
    IMPORT(mPing);
    IMPORT(mColor);
    IMPORT(mTeam);
    IMPORT(mCivilization);
    IMPORT(mIsReady);
    IMPORT(mField_40);
    IMPORT(mField_42);
}

bool EEMFullPlayerInformation::IsResponse(NEMessage *message)
{
    return false;
}

void EEMPlayerSlotInfo::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mSlot);
        EXPORT(mIsBehindFirewall);
        mName.Export(*payload + theLocation);
        theLocation += mName.GetExportSize();
        VERIFY(10518, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMPlayerSlotInfo::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mSlot)
          + sizeof(mIsBehindFirewall) + mName.GetExportSize();
}

void EEMPlayerSlotInfo::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(10534, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mSlot);
    IMPORT(mIsBehindFirewall);
    mName.Import(inPayloadPointer + theLocation);
}

bool EEMPlayerSlotInfo::IsResponse(NEMessage *message)
{
    return false;
}

// Only while a recording is played, which ee never asks for (NERecordPlayback).
void EEMRecordFrames::Execute()
{
    if (((DAT_0091984c->IsClient() == true
          && static_cast<EEClient *>(DAT_0091984c)->GetRecordPlayback()->GetMode() == knerpmPlaying)
         || (DAT_0091984c->IsServer() == true
             && static_cast<EEServer *>(DAT_0091984c)->GetRecordPlayback()->GetMode() == knerpmPlaying))
        && GetOriginatingSlot() == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mUnknown464) {
        gGraphicsThread->FUN_00510492(mIsRecording);
        gPhysicsThread->SetUnknown69(mIsRecording);
        if (DAT_0091984c->IsClient()) {
            if (mIsRecording)
                static_cast<EEClient *>(DAT_0091984c)->GetRecordPlayback()->SetSlowPlayback();
            else
                static_cast<EEClient *>(DAT_0091984c)->GetRecordPlayback()->SetNormalPlayback();
        }
    }
}

void EEMRecordFrames::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mIsRecording);
        VERIFY(10628, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMRecordFrames::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mIsRecording);
}

void EEMRecordFrames::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(10663, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mIsRecording);
}

bool EEMRecordFrames::IsResponse(NEMessage *message)
{
    return false;
}

void EEMRemoveUnitFromSelectedGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->FUN_005598b4(mUnitID);
}

void EEMRemoveUnitFromSelectedGroup::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(10736, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMRemoveUnitFromSelectedGroup::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMRemoveUnitFromSelectedGroup::GetMessageLabel() const
{
    return "Remove Unit From Selected Group";
}

void EEMRemoveUnitFromSelectedGroup::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(10785, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMRemoveUnitFromSelectedGroup::IsResponse(NEMessage *message)
{
    return false;
}

void EEMRepairUnit::Execute()
{
    std::vector<EEUnit *> units;
    std::vector<EEUnit *> gone;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *target = (EEComplexUnit *)EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (selection->FUN_004039d7() != NULL && target != NULL) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 0, kActiveAll);
        player->AddActiveGroup(group);
        group->FUN_005deb70(target->mTileX, target->mTileY);
        if (group->FUN_0055d82a() > 0) {
            for (U32 i = 0; i < group->FUN_0055d82a(); i++)
                units.push_back(group->FUN_0055d81b(i));
            std::vector<EEUnit *>::iterator it = units.begin();
            while (it != units.end()) {
                EEComplexUnit *unit = (*it)->GetComplexUnit();
                if (mIsQueued) {
                    unit->FUN_005e8b19(target);
                    ++it;
                } else {
                    unit->FUN_005e8a3b(target);
                    unit->EnterState(kStateIdle);
                    gone.push_back(unit);
                    it = units.erase(it);
                }
            }
            for (U32 j = 0; j < gone.size(); j++)
                group->FUN_005db455(gone[j]->GetComplexUnit(), true);
            if (group->FUN_0055d82a() > 0)
                player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
        }
    }
}

void EEMRepairUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mIsQueued);
        VERIFY(10937, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMRepairUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mIsQueued);
}

char *EEMRepairUnit::GetMessageLabel() const
{
    return "Repair Unit";
}

void EEMRepairUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(10987, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mIsQueued);
}

bool EEMRepairUnit::IsResponse(NEMessage *message)
{
    return false;
}

void EEMReplantFarms::Execute()
{
    if (mUnitID == kNoUnit) {
        EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
        EESelectedGroup *selection = player->mSelection;
        if (selection->FUN_004039d7() != NULL) {
            U32 unitClass = selection->FUN_004039d7()->GetClass()->GetIndex();
            if (unitClass == kUnitClass2ba || unitClass == kUnitClass34) {
                U32 count = selection->FUN_0055d82a();
                for (U32 i = 0; i < count; i++) {
                    EEComplexUnit *unit = selection->FUN_0055d81b(i);
                    U32 index = unit->GetClass()->GetIndex();
                    if (index == kUnitClass2ba || index == kUnitClass34)
                        unit->GetClass()->FUN_0061efd9(unit, player);
                }
                gPhysicsThread->FUN_00545c8f();
            }
        }
    } else {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);
        if (unit != NULL && unit->mLink != NULL) {
            EEComplexUnit *granary = unit->GetComplexUnit();
            U32 index = granary->GetClass()->GetIndex();
            if (index == kUnitClass2ba || index == kUnitClass34) {
                granary->GetClass()->FUN_0061efd9(granary, granary->GetPlayer());
                gPhysicsThread->FUN_00545c8f();
            }
        }
    }
}

void EEMReplantFarms::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(11048, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMReplantFarms::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMReplantFarms::GetMessageLabel() const
{
    return "Replant Farms";
}

void EEMReplantFarms::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(11058, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMReplantFarms::IsResponse(NEMessage *message)
{
    return false;
}

void EEMReportStatistics::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (player != NULL) {
        player->mStatistics.FUN_0055dc0d(20, mField_10);
        player->mStatistics.FUN_0055dc0d(21, mField_14);
    }
}

void EEMReportStatistics::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        EXPORT(mField_14);
        VERIFY(11213, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMReportStatistics::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10) + sizeof(mField_14);
}

char *EEMReportStatistics::GetMessageLabel() const
{
    return "Report Statistics";
}

void EEMReportStatistics::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(11263, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
    IMPORT(mField_14);
}

bool EEMReportStatistics::IsResponse(NEMessage *message)
{
    return false;
}

void EEMResign::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(11322, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMResign::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

char *EEMResign::GetMessageLabel() const
{
    return "Resign";
}

void EEMResign::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(11332, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMResign::IsResponse(NEMessage *message)
{
    return false;
}

void EEMResign::Execute()
{
    GEColor color(1.0f, 1.0f, 1.0f);
    UWideString unused;
    UWideString text;
    UWideString format;
    UWideString name;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (!player->mUnknown467) {
        EEWorld::DAT_00918300.FUN_0052e2b7(false, player->mPlayerNumber);
        player->FUN_0055bcea(2);
        if (player != EEWorld::DAT_00918300.GetOwnPlayer()) {
            gResource->GetString(0x7c40, format);
            sprintf(text, (const char *)format, (const char *)player->mName);
            gResource->GetString(0x7c45, name);
            gUserInterfaceThread->FUN_00661e91(color, name, text, DAT_00917bb0.GetField_10(25) * 2, 0);
        }
    }
}

void EEMRemoveImprovement::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (unit != NULL && unit->mHitPoints > 0) {
        U32 unitClass = unit->mClass->mIndex;
        U32 count = selection->FUN_0055d82a();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *other = selection->FUN_0055d81b(i);
            U32 otherClass = other->mClass->mIndex;
            if (other->mHitPoints > 0 && otherClass == unitClass && other->GetComplexUnit() != NULL)
            {
                if (player->FUN_00556bb4(otherClass, mImprovement) == 0)
                    player->FUN_005596d5(otherClass, mImprovement, 0);
                else
                    player->FUN_005596d5(otherClass, mImprovement, 1);
            }
        }
    }
}

void EEMRemoveImprovement::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mImprovement);
        VERIFY(11487, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMRemoveImprovement::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mImprovement);
}

char *EEMRemoveImprovement::GetMessageLabel() const
{
    return "Remove Improvement";
}

void EEMRemoveImprovement::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(11518, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mImprovement);
}

bool EEMRemoveImprovement::IsResponse(NEMessage *message)
{
    return false;
}

void EEMRemoveTechnology::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);
    U32 times = mIsFive ? 5 : 1;

    if (unit != NULL && unit->mHitPoints > 0) {
        U32 unitClass = unit->mClass->mIndex;
        U32 count = selection->FUN_0055d82a();
        for (U32 i = 0; i < count; i++) {
            EEUnit *selected = selection->FUN_0055d81b(i);
            EEComplexUnit *other = selected->GetComplexUnit();
            if (selected->mHitPoints > 0 && selected->mClass->mIndex == unitClass && other != NULL) {
                if (mIsFive) {
                    for (U32 j = 0; j < times; j++)
                        other->FUN_005ef738(mTechnology, false);
                } else if (mField_18) {
                    other->FUN_005ef6a7();
                } else {
                    other->FUN_005ef738(mTechnology, false);
                }
                if (player == EEWorld::DAT_00918300.GetOwnPlayer())
                    gUserInterfaceThread->FUN_00661fd4();
            }
        }
    }
}

void EEMRemoveTechnology::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mTechnology);
        EXPORT(mField_18);
        EXPORT(mIsFive);
        VERIFY(11675, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMRemoveTechnology::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mTechnology)
          + sizeof(mField_18) + sizeof(mIsFive);
}

char *EEMRemoveTechnology::GetMessageLabel() const
{
    return "Remove Technology";
}

void EEMRemoveTechnology::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(11706, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mTechnology);
    IMPORT(mField_18);
    IMPORT(mIsFive);
}

bool EEMRemoveTechnology::IsResponse(NEMessage *message)
{
    return false;
}

void EEMResearchTechnology::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mTechnology);
        EXPORT(mIsFive);
        VERIFY(11891, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMResearchTechnology::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mTechnology)
          + sizeof(mIsFive);
}

char *EEMResearchTechnology::GetMessageLabel() const
{
    return "Research Technology";
}

void EEMResearchTechnology::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(11922, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mTechnology);
    IMPORT(mIsFive);
}

bool EEMResearchTechnology::IsResponse(NEMessage *message)
{
    return false;
}

void EEMResearchTechnology::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);
    EEUnit *best = NULL;
    U32 least = 10000;
    U32 times = mIsFive ? 5 : 1;
    bool isWonder = false;

    if (unit != NULL && unit->mHitPoints > 0) {
        EETechTree *tree = player->mTechTree;
        S32 index = unit->mClass->GetIndex();
        TechData_005bd8cf *data = tree->FUN_004019a1(mTechnology)->mData;
        // one of them does it, not all
        bool isOnce = data->mKind == 0 || data->mKind == 2 || data->mKind == 7 || data->mKind == 8;

        if (data->mObject > 0) {
            EEUnitClass *made = EEUnitClass::DAT_009418a0[data->mObject];

            if (made != NULL && made->mField_224 == 27)
                isWonder = true;
        }

        U32 count = selection->FUN_0055d82a();

        for (U32 i = 0; i < count; i++) {
            EEUnit *one = selection->FUN_0055d81b(i);
            EEComplexUnit *complexUnit = one->mComplexUnit;

            if (one->mHitPoints > 0 && (one->mClass->GetIndex() == index || one->mClass->FUN_00620ff4(index))
                && complexUnit != NULL && complexUnit->mUnknown340)
                for (U32 j = 0; j < times; j++) {
                    if (!isOnce && (!isWonder || EEWorld::DAT_00918300.mOptions.mField_409))
                        one->mComplexUnit->FUN_005e8908(mTechnology, mTechnology >= 0 && mTechnology < kEpochCount);
                    else {
                        S32 current = one->mComplexUnit->mUnknown25c;
                        U32 queued = one->mComplexUnit->FUN_0049290c() + current != kNoTechnology;

                        if (queued < least) {
                            least = queued;
                            best = one;
                        }
                    }
                }
        }
        if ((isOnce || (isWonder && !EEWorld::DAT_00918300.mOptions.mField_409)) && best != NULL)
            best->mComplexUnit->FUN_005e8908(mTechnology, mTechnology >= 0 && mTechnology < kEpochCount);
    }
}

void EEMReturnToBase::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *last = NULL;
    EEUnit *baseUnit = EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (baseUnit != NULL) {
        EEComplexUnit *base = baseUnit->GetComplexUnit();
        if (base != NULL) {
            for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
                EEComplexUnit *unit = selection->FUN_0055d81b(i);
                if (unit != NULL && IsPlaneClass(unit->mClass->mClassType) && unit->mFlightTime > 0) {
                    unit->FUN_005f0755(base);
                    if (!mField_14)
                        unit->SetFlightTime(0);
                    last = unit;
                }
            }
            if (last != NULL)
                player->FUN_00558f45(last);
        }
    }
}

void EEMReturnToBase::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mField_14);
        VERIFY(12051, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMReturnToBase::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mField_14);
}

char *EEMReturnToBase::GetMessageLabel() const
{
    return "Return To Base";
}

void EEMReturnToBase::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12101, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mField_14);
}

bool EEMReturnToBase::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSavedGroupAddSelection::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESavedGroup *group = player->mSavedGroups[mGroup];
    EESelectedGroup *selection = player->mSelection;

    for (U32 i = 0; i < group->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = group->FUN_0055d81b(i);
        if (unit != NULL && !selection->FUN_005f6507(unit))
            selection->FUN_005f62fd(unit);
    }
}

void EEMSavedGroupAddSelection::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mGroup);
        VERIFY(12199, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSavedGroupAddSelection::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mGroup);
}

char *EEMSavedGroupAddSelection::GetMessageLabel() const
{
    return "Add Selection To Saved Group";
}

void EEMSavedGroupAddSelection::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12245, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mGroup);
}

bool EEMSavedGroupAddSelection::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSavedGroupClear::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (player->mSavedGroups[mGroup] != NULL && player->mSavedGroups[mGroup]->FUN_0055d82a() > 0)
        player->FUN_00555c79(mGroup);
}

void EEMSavedGroupClear::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mGroup);
        VERIFY(12324, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSavedGroupClear::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mGroup);
}

char *EEMSavedGroupClear::GetMessageLabel() const
{
    return "Clear Saved Group";
}

void EEMSavedGroupClear::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12370, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mGroup);
}

bool EEMSavedGroupClear::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSavedGroupCreate::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (player->mSelection->FUN_0055d82a() > 0)
        player->mSavedGroups[mGroup]->FUN_005f9097(player->mSelection);
}

void EEMSavedGroupCreate::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mGroup);
        VERIFY(12443, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSavedGroupCreate::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mGroup);
}

char *EEMSavedGroupCreate::GetMessageLabel() const
{
    return "Create Saved Group";
}

void EEMSavedGroupCreate::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12489, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mGroup);
}

bool EEMSavedGroupCreate::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSavedGroupSelect::Execute()
{
    GE3DPoint where(0.0f, 0.0f, 0.0f);
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EEUIFMGMainGroup *panel = static_cast<EEUIFMGMainGroup *>(gUIManager->mUnknown12c->mGroups[kGroupMain]);
    unsigned char slot = GetOriginatingSlot();
    unsigned char ownSlot = EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown464;
    player->mSelection->FUN_005f93b0(player->mSavedGroups[mGroup], true);
    if (slot == ownSlot && EEWorld::DAT_00918300.mField_b9e == true) {
        gMouse->mPointer = 0;
#ifndef PORT                                    // the interface's thread does it with the next line: it may be using the panel now
        panel->FUN_00651a19(panel->FUN_006518bb());
#endif
        panel->Slot10();
        gUIManager->mUnknown12c->FUN_0064fc01(0);
        gUIManager->mUnknown12c->mUnknown5de = false;
        EEComplexUnit *unit = player->mPredictedSelection->FUN_004039d7();
        if (unit != NULL) {
            if (mIsCentering) {
                unit->FUN_00616b0c(where);
                EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
                EEWorld::DAT_00918300.mCamera.FUN_0051ec85(where, false, true);
                DAT_009428a8->FUN_00515611();
                DAT_009128cb = false;
            }
            if (EEWorld::DAT_00918300.mField_b9e)
                FUN_0053bb1d(player, unit->mUpgrade->FUN_006278dc((U32)-1));
        }
    }
}

void EEMSavedGroupSelect::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mGroup);
        EXPORT(mIsCentering);
        VERIFY(12614, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSavedGroupSelect::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mGroup) + sizeof(mIsCentering);
}

char *EEMSavedGroupSelect::GetMessageLabel() const
{
    return "Select Saved Group";
}

void EEMSavedGroupSelect::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12661, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mGroup);
    IMPORT(mIsCentering);
}

bool EEMSavedGroupSelect::IsResponse(NEMessage *message)
{
    return false;
}

void EEMScrambleAircraft::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mX);
        EXPORT(mY);
        EXPORT(mUnitID);
        VERIFY(12770, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMScrambleAircraft::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mX) + sizeof(mY) + sizeof(mUnitID);
}

void EEMScrambleAircraft::Execute()
{
    EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(mUnitID);
    if (unit != NULL && unit->mComplexUnit != NULL && IsPlaneClass(unit->mComplexUnit->mClass->mClassType)) {
        EEComplexUnit *aircraft = unit->mComplexUnit;
        EEUGLocation *goal = new EEUGLocation(GE2DPoint(mX, mY), false, false, false, 0.0f, false, 0);
        aircraft->FUN_005e9664(0);
        aircraft->FUN_005e9664(1);
        aircraft->FUN_004412d4(goal, 0);
        aircraft->FUN_004412d4(goal->FUN_0060a9cf(), 1);
        aircraft->mGoalQueues[1].FUN_005f5b43(1000);
    }
}

char *EEMScrambleAircraft::GetMessageLabel() const
{
    return "Scramble Aircraft";
}

void EEMScrambleAircraft::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12818, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mX);
    IMPORT(mY);
    IMPORT(mUnitID);
}

bool EEMScrambleAircraft::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSelectCustomPlayerForChat::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (player != NULL)
        player->mUnknownb2c[mPlayer] = mIsSelected;
}

void EEMSelectCustomPlayerForChat::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mIsSelected);
        VERIFY(12901, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelectCustomPlayerForChat::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mIsSelected);
}

char *EEMSelectCustomPlayerForChat::GetMessageLabel() const
{
    return "Select Custom Player For Chat";
}

void EEMSelectCustomPlayerForChat::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(12948, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mIsSelected);
}

bool EEMSelectCustomPlayerForChat::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSelectPatrolGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    U32 id = mUnitID;
    EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));

    if (unit != NULL)
        unit->mUnknown1c4->FUN_00552c5f(player, true);
}

void EEMSelectPatrolGroup::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(13036, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelectPatrolGroup::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMSelectPatrolGroup::GetMessageLabel() const
{
    return "Select Patrol Group";
}

void EEMSelectPatrolGroup::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13085, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMSelectPatrolGroup::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSelectPlayerChatType::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (player != NULL)
        player->mUnknown9e0 = mChatType;
}

void EEMSelectPlayerChatType::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mChatType);
        VERIFY(13159, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelectPlayerChatType::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mChatType);
}

char *EEMSelectPlayerChatType::GetMessageLabel() const
{
    return "Select Player Chat Type";
}

void EEMSelectPlayerChatType::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13205, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mChatType);
}

bool EEMSelectPlayerChatType::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSelectTheseUnits::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    selection->FUN_005f6dfc();
    for (std::vector<U32>::iterator id = mUnitIDs.begin(); id != mUnitIDs.end(); ++id) {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(*id);
#ifdef PORT
        if (unit == NULL && IsFixed(kFixUnitsGoneAreLeftOut))
            continue;
        if (unit != NULL && (unit->mPlayer != player || unit->mComplexUnit == NULL) && IsFixed(kFixOrdersAreChecked))
            continue;
#endif
        selection->FUN_005f62fd(unit->mComplexUnit);
    }
}

void EEMSelectTheseUnits::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    U32 numUnits = mUnitIDs.size();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(numUnits);
        for (U32 i = 0; i < numUnits; i++) {
            EXPORT(mUnitIDs[i]);
        }
        VERIFY(13305, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelectTheseUnits::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(U32) + mUnitIDs.size() * sizeof(U32);
}

char *EEMSelectTheseUnits::GetMessageLabel() const
{
    return "Select These Units";
}

void EEMSelectTheseUnits::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13358, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    U32 numUnits;
    IMPORT(numUnits);
#ifdef PORT
    if (numUnits > NEPacket::kLargest || !NEPacket::HasRoom(inPayloadPointer + theLocation, numUnits * sizeof(U32)))
        return;
#endif
    for (U32 i = 0; i < numUnits; i++) {
        U32 unitID;
        IMPORT(unitID);
        mUnitIDs.push_back(unitID);
    }
}

bool EEMSelectTheseUnits::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSelectUnit::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->FUN_0055b2e2(mUnitID, true, true);
}

void EEMSelectUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        VERIFY(13438, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelectUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID);
}

char *EEMSelectUnit::GetMessageLabel() const
{
    return "Select Unit";
}

void EEMSelectUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13487, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
}

bool EEMSelectUnit::IsResponse(NEMessage *message)
{
    return false;
}

EEMSelectUnits::EEMSelectUnits(const GERectangle &rectangle, U32 kinds, unsigned char type) : EEMessage(type, true)
{
    std::vector<U32> unitIDs;
    mRectangle = rectangle;
    mKinds = kinds;
    EEUnitPicker::DAT_009125d8.FUN_0050f589(
        mRectangle, EEWorld::DAT_00918300.GetOwnPlayer(), kinds, unitIDs);

    U32 player = EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mPlayerNumber;

    mPackedSize = FUN_004bd15a(unitIDs, player, mPacked);
    FUN_004bd2c4(mPacked, mPackedSize, mUnitIDs);
}

void EEMSelectUnits::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->FUN_0055b3fb(mUnitIDs);
}

unsigned char EEMSelectUnits::FUN_004bd15a(const std::vector<U32> &unitIDs, U32 player, unsigned char *packed)
{
    typedef std::map<U32, std::vector<U32> > Groups;
    Groups groups;
    Groups::iterator group;
    U32 remaining = kMaxPackedUnits;
    packed[0] = (unsigned char)player;
    unsigned char *start = packed + 1;
    unsigned char *to = start;
    U32 size = 1;
    U32 middle;
    U32 low;
    for (U32 i = 0; i < unitIDs.size(); i++) {
        middle = (unitIDs[i] >> 8) & 0xffff;
        low = unitIDs[i] & 0xff;
        groups[middle].push_back(low);
    }
    group = groups.begin();
    while (group != groups.end()) {
        if (remaining == 0)
            break;
        U32 count = group->second.size();
        if (count > 0) {
            if (count > remaining)
                count = remaining;
            middle = group->first;
            if (middle == 0) {
                *to++ = (unsigned char)count;
                size++;
            } else if (middle <= 0xff) {
                *to++ = (unsigned char)count + 0x40;
                *to++ = (unsigned char)middle;
                size += 2;
            } else {
                *to++ = (unsigned char)count + 0x80;
                *to++ = (unsigned char)(middle >> 8);
                *to++ = (unsigned char)middle;
                size += 3;
            }
            for (U32 j = 0; j < count; j++) {
                *to++ = (unsigned char)group->second[j];
                size++;
                remaining--;
            }
        }
        ++group;
    }
    if (to == start) {
        *to = 0xff;
        size++;
    }
    return (unsigned char)size;
}

void EEMSelectUnits::FUN_004bd2c4(const unsigned char *packed, unsigned char size, std::vector<U32> &unitIDs)
{
    U32 high = 0;
    U32 position = 1;
    unitIDs.clear();
#ifdef PORT
    if (size < 2)
        return;
#endif
    U32 player = packed[0] << 24;
    do {
        U32 kind = packed[position] >> 6;
        U32 count = packed[position] & 0x3f;
        switch (kind) {
        case 0:
            high = player;
            break;
        case 1:
            position++;
            high = (packed[position] << 8) | player;
            break;
        case 2: {
            position++;
            U32 middle = packed[position] << 8;
            position++;
            middle += packed[position];
            middle <<= 8;
            high = (middle & 0xffff00) | player;
            break;
        }
        case 3:
            count = 0;
            break;
        }
        position++;
        for (U32 i = 0; i < count; i++) {
#ifdef PORT
            if (position >= size)
                return;
#endif
            unitIDs.push_back(packed[position] | high);
            position++;
        }
#ifdef PORT
        if (position >= size)               // the original goes on past its end if it isn't met
            return;
#endif
    } while (position != size);
}

void EEMSelectUnits::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPackedSize);
        memcpy(*payload + theLocation, mPacked, mPackedSize);
        theLocation += mPackedSize;
        VERIFY(13599, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelectUnits::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPackedSize) + mPackedSize;
}

char *EEMSelectUnits::GetMessageLabel() const
{
    return "Select Units";
}

void EEMSelectUnits::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13650, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPackedSize);
    memcpy(mPacked, inPayloadPointer + theLocation, mPackedSize);
    theLocation += mPackedSize;
    FUN_004bd2c4(mPacked, mPackedSize, mUnitIDs);
}

bool EEMSelectUnits::IsResponse(NEMessage *message)
{
    return false;
}

void EEMAddUnitsToSelectedGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    player->FUN_00554887(mUnitIDs);
}

char *EEMAddUnitsToSelectedGroup::GetMessageLabel() const
{
    return "Add Units To Selected Group";
}

void EEMAddAndRemoveUnitsFromSelectedGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    bool isTwice = (DAT_0091984c->IsClient() && static_cast<EEClient *>(DAT_0091984c)->mUnknownf4)
        || (DAT_0091984c->IsServer() && static_cast<EEServer *>(DAT_0091984c)->mUnknown34a);

    player->FUN_00554640(mUnitIDs);
    if (isTwice)
        player->FUN_00554640(mUnitIDs);
}

char *EEMAddAndRemoveUnitsFromSelectedGroup::GetMessageLabel() const
{
    return "Remove Units From Selected Group";
}

void EEMSelfDestruct::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection->FUN_004039d7() != NULL) {
        U32 count = selection->FUN_0055d82a();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (unit->mHitPoints > 0 && unit->mClass->mField_384 != NULL)
                unit->FUN_00616c31(true, false, false);
        }
        player->FUN_00558f45(selection->FUN_004039d7());
    }
}

void EEMSelfDestruct::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(13716, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSelfDestruct::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMSelfDestruct::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13727, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMSelfDestruct::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSendFlare::Execute()
{
    std::vector<EEPlayer *> allies;
    U2DPoint<S32> where(0, 0);
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    allies = player->mAllies;
    where.SetX(mPoint.x);
    where.SetY(mPoint.y);
    player->AddEvent(where, 3, player, -1, true);
    for (std::vector<EEPlayer *>::iterator ally = allies.begin(); ally != allies.end(); ++ally) {
        (*ally)->AddEvent(where, 3, *ally, -1, true);
        (*ally)->FUN_0043d724(player, where);
    }
}

void EEMSendFlare::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPoint.x);
        EXPORT(mPoint.y);
        VERIFY(13812, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSendFlare::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPoint.x) + sizeof(mPoint.y);
}

void EEMSendFlare::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13822, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPoint.x);
    IMPORT(mPoint.y);
}

bool EEMSendFlare::IsResponse(NEMessage *message)
{
    return false;
}

#ifdef PORT
const U32 kParatroopersQueue = 4;              // an airport's goals for them, after those of three kinds of planes
#endif

void EEMSetAirportCommand::Execute()
{
    EEComplexUnit *first = NULL;
    EEUnitGoal *goal = NULL;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    S32 ammoType;

    if (player->mSelection != NULL)
        first = player->mSelection->FUN_004039d7();
    switch (mCommand) {
    case 8:
    case 14:
        ammoType = 12;
        break;
    case 9:
        ammoType = 0;
        break;
    case 10:
        ammoType = 0;
        break;
    case 12:
        ammoType = 0;
        break;
    case 13:
        ammoType = 0;
        break;
    default:
        ammoType = 0;
        break;
    }
    if (mTargetID != kNoUnit) {
        EEUnit *target = EEWorld::DAT_00918300.GetUnit(mTargetID);
        if (target != NULL) {
            S32 family;
            if (player != target->GetPlayer() && target->GetPlayer()->mIsEnemy[player->mPlayerNumber]
                && FUN_00631b64(target, player, true)
                && ((family = target->mClass->mFamily, target->mClass->FUN_00605664() && DAT_008d200c[family][ammoType] > 0.0f)
                    || mCommand == 15))
                goal = new EEUGAttackUnit(first != NULL ? first : target->GetComplexUnit(), target, true);
            else
                goal = new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0);
        }
    } else {
        goal = new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0);
    }

    EESelectedGroup *selection = player->mSelection;
    if (selection != NULL) {
        for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (unit->GetClass()->GetIndex() == kUnitClass42 && goal != NULL) {
                EEUGAttackUnit *attack = NULL;
                if (dynamic_cast<EEUGAttackUnit *>(goal) != NULL)
                    attack = dynamic_cast<EEUGAttackUnit *>(goal->FUN_0060a9cf());
                switch (mCommand) {
                case 9:
                case 13:
                    if (!mIsQueued)
                        unit->FUN_005e9664(2);
                    unit->FUN_004412d4(attack != NULL ? attack : goal->FUN_0060a9cf(), 2);
                    if (mCommand == 13) {
                        unit->GetGoalQueue(2).FUN_005f5dcf();
                        unit->GetGoalQueue(2).FUN_005f5b43(60000);
                    }
                    break;
                case 8:
                case 14:
                    if (!mIsQueued)
                        unit->FUN_005e9664(1);
                    unit->FUN_004412d4(attack != NULL ? attack : goal->FUN_0060a9cf(), 1);
                    if (mCommand == 14) {
                        unit->GetGoalQueue(1).FUN_005f5dcf();
                        unit->GetGoalQueue(1).FUN_005f5b43(60000);
                    }
                    break;
                case 10:
                case 12:
                    if (!mIsQueued)
                        unit->FUN_005e9664(3);
                    unit->FUN_004412d4(attack != NULL ? attack : goal->FUN_0060a9cf(), 3);
                    if (mCommand == 12) {
                        unit->GetGoalQueue(3).FUN_005f5dcf();
                        unit->GetGoalQueue(3).FUN_005f5b43(60000);
                    }
                    break;
                case 15:
                    if (!mIsQueued) {
                        unit->FUN_005e9664(3);
                        unit->FUN_005e9664(2);
                        unit->FUN_005e9664(1);
                    }
                    unit->FUN_004412d4(attack != NULL ? attack : goal->FUN_0060a9cf(), 3);
#ifdef PORT
                    if (IsConquest() && unit->FUN_004446d3() > kParatroopersQueue) {
                        if (!mIsQueued)
                            unit->FUN_005e9664(kParatroopersQueue);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), kParatroopersQueue);
                        unit->GetGoalQueue(kParatroopersQueue).FUN_005f5dcf();
                        unit->GetGoalQueue(kParatroopersQueue).FUN_005f5b43(60000);
                    }
#endif
#ifdef PORT                                     // the original puts the same one into all three, and each deletes it
                    if (IsFixed(kFixAirportsAttackWithAllPlanes)) {
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 2);
                        unit->FUN_004412d4(goal->FUN_0060a9cf(), 1);
                    } else
#endif
                    {
                    unit->FUN_004412d4(attack != NULL ? attack : goal->FUN_0060a9cf(), 2);
                    unit->FUN_004412d4(attack != NULL ? attack : goal->FUN_0060a9cf(), 1);
                    }
                    unit->GetGoalQueue(3).FUN_005f5dcf();
                    unit->GetGoalQueue(3).FUN_005f5b43(60000);
                    unit->GetGoalQueue(2).FUN_005f5dcf();
                    unit->GetGoalQueue(2).FUN_005f5b43(60000);
                    unit->GetGoalQueue(1).FUN_005f5dcf();
                    unit->GetGoalQueue(1).FUN_005f5b43(60000);
                    break;
#ifdef PORT
                case 20:                        // the paratroopers', always a place
                    if (!IsConquest() || unit->FUN_004446d3() <= kParatroopersQueue)
                        break;
                    if (!mIsQueued)
                        unit->FUN_005e9664(kParatroopersQueue);
                    unit->FUN_004412d4(new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0), kParatroopersQueue);
                    break;
#endif
                }
            }
        }
    }
    delete goal;
}

void EEMSetAirportCommand::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPoint);
        EXPORT(mCommand);
        EXPORT(mTargetID);
        EXPORT(mIsQueued);
        VERIFY(13919, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSetAirportCommand::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPoint) + sizeof(mCommand)
          + sizeof(mTargetID) + sizeof(mIsQueued);
}

void EEMSetAirportCommand::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(13929, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPoint);
    IMPORT(mCommand);
    IMPORT(mTargetID);
    IMPORT(mIsQueued);
}

bool EEMSetAirportCommand::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSetDiplomaticStance::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mStance);
        VERIFY(14200, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSetDiplomaticStance::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mStance);
}

void EEMSetDiplomaticStance::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(14210, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mStance);
}

bool EEMSetDiplomaticStance::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSetDiplomaticStance::Execute()
{
    UWideString enemy;
    UWideString ally;
    UWideString format;
    UWideString text(1024);
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    EEWorld::DAT_00918300.FUN_0052d5d7(player->mPlayerNumber, mPlayer, mStance);
    gResource->GetString(0x734a, enemy);
    gResource->GetString(0x7349, ally);
    gResource->GetString(0x7b71, format);
    sprintf(text, "%s %s %s", (const char *)player->mName, (const char *)format,
            (const char *)(mStance == 0 ? ally : enemy));
    gUserInterfaceThread->FUN_00661e91(player->mColor, player->mName, text, DAT_00917bb0.GetField_10(25), 0);
}

#ifdef PORT
const U32 kNavyYard = 65;
#endif

void EEMSetRallyGoal::Execute()
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEUnitGoal *> goals;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EEUnitGoal *goal = NULL;
    EEUnit *effectTarget = NULL;
    U32 effect = 0;
    U32 number = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->mPlayerNumber;
    bool isItself = false;
    EEUnit *building = EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (building != NULL) {
        EEComplexUnit *source = building->GetComplexUnit();
        if (mTargetID != kNoUnit) {
            EEUnit *target = EEWorld::DAT_00918300.GetUnit(mTargetID);
            if (target != NULL) {
                if (target->mResourceAmount > 0
                    && ((target->mClass->mClassType != 6 && target->mClass->mClassType != 22) || target->mHitPoints <= 0)
                    && (target->mClass->mFamily == 18 || target->mLink == NULL
                        || (target->GetComplexUnit()->mUnknown340 && target->GetPlayer() == source->GetPlayer()))) {
                    goal = new EEUGGather(target, NULL, true);
                    goals.push_back(goal);
                    effect = kEffectPatrol;
                    effectTarget = target;
                } else if (target->mPlayer != (RTSPlayer *)source->GetPlayer()
                           && target->GetPlayer()->mIsEnemy[source->GetPlayer()->mPlayerNumber]) {
                    bool isKnown = FUN_00631b64(target, source->GetPlayer(), true);
                    if (!isKnown) {
                        for (U32 i = 0; i < ((EETile *)target->GetTile())->FUN_00404c70() && !isKnown; i++)
                            isKnown = ((EETile *)target->GetTile())->GetDoppelganger(i)->GetUnit() == target;
                    }
                    if (isKnown && EEUUGetIsUnitClassTargetable(target->mClass)
                        && (!IsPlaneClass(source->mClass->mClassType) || source->FUN_004c02a3(target->mClass))) {
                        goal = new EEUGAttackUnit(source, target, true);
                        goals.push_back(goal);
                        effect = kEffectAttack;
                        effectTarget = target;
                    } else {
                        goal = new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0);
                        goals.push_back(goal);
                        effect = kEffectMove;
                    }
                } else if (target->GetPlayer() == source->GetPlayer()) {
                    if (target->mClass->mIndex == kUnitClass2a) {
                        goal = new EEUGBuildRepair(target->GetPlayer(), target, true);
                        goals.push_back(goal);
                        effect = kEffectPatrol;
                        effectTarget = target;
                    } else if (target->mClass->Slot54() && target->mHitPoints < target->mUpgrade->mHitPoints) {
                        goal = new EEUGBuildRepair(target->GetPlayer(), target, true);
                        goals.push_back(goal);
                        effect = kEffectPatrol;
                        effectTarget = target;
                    } else if (target->mClass->mIndex == kUnitClassdf) {
                        goal = new EEUGPatrol(target->GetComplexUnit()->GetPatrolGroup(), target->GetComplexUnit(), true);
                        goals.push_back(goal);
                        effect = kEffectPatrol;
                        effectTarget = target;
                    } else if (target->mClass->mField_338 > 0 && target->mLink != NULL && target->mHitPoints > 0) {
                        EEComplexUnit *garrison = target->GetComplexUnit();
                        EEUnitGoal *current = garrison->GetCurrentGoal();
                        if (current != NULL && current->mKind == kGoalLoadGarrison) {
                            goal = current->FUN_0060a9cf();
                            goals.push_back(goal);
                            effect = kEffectPatrol;
                            effectTarget = target;
                        } else {
                            units.clear();
                            EEUGLoadGarrison *load = new EEUGLoadGarrison(garrison, units, true);
                            if (load->mIsValid) {
                                garrison->FUN_005f05bd(load, false, 0);
                                if (garrison->mUpgrade->GetSpeed() > 0.0f)
                                    garrison->EnterState(kStatePrepareToMove);
                                else
                                    garrison->EnterState(kStatePickedUpLoadableUnits);
                                goal = load->FUN_0060a9cf();
                                goals.push_back(goal);
                                effect = kEffectPatrol;
                                effectTarget = target;
                            } else {
                                delete load;
                                goal = NULL;
                            }
                        }
                    } else if (target == source) {
                        goals.clear();
                        isItself = true;
                        effect = kEffectPatrol;
                        effectTarget = target;
                    } else {
                        goal = new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0);
                        goals.push_back(goal);
                        effect = kEffectMove;
                    }
                } else {
                    goal = new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0);
                    goals.push_back(goal);
                    effect = kEffectMove;
                }
            }
        } else {
            goal = new EEUGLocation(mPoint, true, true, false, 0.0f, false, 0);
            goals.push_back(goal);
            effect = kEffectMove;
        }
        if (goals.size() > 0 || isItself) {
            U32 index = source->mClass->mIndex;
            EESelectedGroup *selection = source->GetPlayer()->mSelection;
            if (selection != NULL) {
                for (U32 i = 0; i < selection->FUN_0055d82a(); i++) {
                    EEComplexUnit *unit = selection->FUN_0055d81b(i);
                    if (unit->mClass->mIndex == index || unit->mClass->FUN_00620f6b(index)) {
                        std::vector<EEUnitGoal *>::iterator it;
                        if (index == kUnitClass42) {
                            if (!mIsQueued) {
                                unit->FUN_005e9664(3);
                                unit->FUN_005e9664(2);
                                unit->FUN_005e9664(1);
#ifdef PORT
                                if (IsConquest())
                                    unit->FUN_005e9664(4);
#endif
                            }
                            for (it = goals.begin(); it != goals.end(); ++it) {
                                unit->FUN_004412d4((*it)->FUN_0060a9cf(), 3);
                                unit->FUN_004412d4((*it)->FUN_0060a9cf(), 2);
                                unit->FUN_004412d4((*it)->FUN_0060a9cf(), 1);
                            }
#ifdef PORT
                            if (IsConquest())
                                for (it = goals.begin(); it != goals.end(); ++it)
                                    unit->FUN_004412d4((*it)->FUN_0060a9cf(), 4);
                        } else if (IsConquest() && index == kNavyYard) {
                            if (!mIsQueued)
                                {
                                unit->FUN_005e9664(0);
                                unit->FUN_005e9664(1);
                                unit->FUN_005e9664(2);
                            }
                            for (it = goals.begin(); it != goals.end(); ++it)
                                for (S32 queue = 0; queue < 3; queue++)
                                    unit->FUN_004412d4((*it)->FUN_0060a9cf(), queue);
#endif
                        } else if (IsPlaneClass(unit->mClass->mClassType)) {
                            if (!mIsQueued) {
                                unit->FUN_005e9664(0);
                                unit->FUN_005e9664(1);
                            }
                            for (it = goals.begin(); it != goals.end(); ++it) {
                                if ((*it)->mKind == kGoalAttackUnit) {
                                    EEUGAttackUnit *attack = (EEUGAttackUnit *)*it;
                                    unit->FUN_004412d4(attack->FUN_0060a9cf(), 0);
                                    unit->FUN_004412d4(attack->FUN_0060a9cf(), 1);
                                } else {
                                    unit->FUN_004412d4((*it)->FUN_0060a9cf(), 0);
                                    unit->FUN_004412d4((*it)->FUN_0060a9cf(), 1);
                                }
                            }
                            if (goals.size() > 0) {
                                if (unit->GetState() == kStateIdle)
                                    unit->FUN_005efcf0(kStateTakeoff);
                                else
                                    unit->FUN_005efcf0(kStatePrepareToMove);
                                unit->mClass->FUN_0061ad41(unit);
                            }
                        } else {
                            if (!mIsQueued || isItself)
                                unit->FUN_005e9664(1);
                            for (it = goals.begin(); it != goals.end(); ++it)
                                unit->FUN_004412d4((*it)->FUN_0060a9cf(), 1);
                        }
                    }
                }
                if (effect != 0) {
                    FUN_004b12a2(selection, effectTarget, number, effect, 1);
#ifdef PORT
                    if (selection->FUN_004039d7() != NULL || !IsFixed(kFixRallyPointWithoutSelection))
#endif
                    player->FUN_00558f45(selection->FUN_004039d7());
                }
            }
            delete goal;
        }
    }
}

void EEMSetRallyGoal::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPoint);
        EXPORT(mTargetID);
        EXPORT(mUnitID);
        EXPORT(mIsQueued);
        VERIFY(14307, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSetRallyGoal::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPoint) + sizeof(mTargetID)
          + sizeof(mUnitID) + sizeof(mIsQueued);
}

void EEMSetRallyGoal::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(14317, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPoint);
    IMPORT(mTargetID);
    IMPORT(mUnitID);
    IMPORT(mIsQueued);
}

bool EEMSetRallyGoal::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSetWaterLevel::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        VERIFY(14697, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSetWaterLevel::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10);
}

void EEMSetWaterLevel::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(14707, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
}

bool EEMSetWaterLevel::IsResponse(NEMessage *message)
{
    return false;
}

// The order of the farms: those that are being built last, those that nobody
// works on (?) after the others, and the nearest last of its kind. Not compiled
// with optimization in the original.
struct Farther_004be721 {
    Farther_004be721(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(EEComplexUnit *left, EEComplexUnit *right) const { return IsBefore(left, right); }
    bool IsBefore(EEComplexUnit *left, EEComplexUnit *right) const;     // (our name)

    U2DPoint<S32> mTile;
};

#pragma optimize("", off)
bool Farther_004be721::IsBefore(EEComplexUnit *left, EEComplexUnit *right) const
{
    bool result = false;

    if (left->GetUnknown340()) {
        if (right->GetUnknown340())
            result = mTile.DistanceToSquared(left->GetTilePoint()) > mTile.DistanceToSquared(right->GetTilePoint());
        else
            result = false;
    } else if (right->GetUnknown340()) {
        result = true;
    } else if (left->GetUnknown338()) {
        if (right->GetUnknown338())
            result = mTile.DistanceToSquared(left->GetTilePoint()) > mTile.DistanceToSquared(right->GetTilePoint());
        else
            result = false;
    } else if (right->GetUnknown338()) {
        result = true;
    } else {
        result = mTile.DistanceToSquared(left->GetTilePoint()) > mTile.DistanceToSquared(right->GetTilePoint());
    }
    return result;
}
#pragma optimize("", on)

void EEMSmartFarmers::Execute()
{
    std::vector<EEComplexUnit *> farms;
    std::vector<EEComplexUnit *> granaries;
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEComplexUnit *first = selection->FUN_004039d7();
    U32 id = mUnitID;
    EEComplexUnit *granary = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));
    S32 distance = 1;
    EEComplexUnit *farm;

    if (first != NULL && granary != NULL) {
        EEActiveGroup *group = new EEActiveGroup(player);
        group->FUN_005dd18b(selection, 0, kActiveAll);
        group->FUN_005de807();
        S32 count = group->FUN_0055d82a();
        if (count > 0) {
            do {
                farm = FUN_0062fc5f(granary, true, &distance);
                if (farm != NULL)
                    farms.push_back(farm);
            } while (farm != NULL);
            for (S32 i = 0; i < count; i++) {
                EEComplexUnit *unit = group->FUN_0055d81b(i);
                EEUGGather *gather = dynamic_cast<EEUGGather *>(unit->GetUnknown1ec());
                if (!(gather != NULL && gather->mResourceTarget != NULL && gather->mResourceTarget->mClass->mIndex == kUnitClass2a)) {
                    farm = NULL;
                } else {
                    farm = gather->mResourceTarget->mComplexUnit;
                    granaries.clear();
                    if (FUN_0062fb49(farm, granaries)) {
                        if (std::find(granaries.begin(), granaries.end(), granary) != granaries.end()
                            && granary->FUN_005e911a(unit, unit->mResource)) {
                            unit->FUN_005f007a(NULL);
                            unit->EnterState(kStateMoveToStorage);
                            continue;
                        }
                    } else {
                        farm = NULL;
                    }
                }
                if (farm == NULL && farms.size() > 0) {
                    std::sort(farms.begin(), farms.end(), Farther_004be721(unit->FUN_00409823()));
                    farm = farms.back();
                    farms.pop_back();
                }
                if (farm != NULL) {
                    FUN_00629ce5(farm, unit);
                } else if (unit->mResourceAmount > 0 && granary->FUN_005e911a(unit, unit->mResource)) {
                    unit->FUN_005f05bd(new EEUGGather(NULL, granary, true), false, 0);
                    unit->EnterState(kStateMoveToStorage);
                } else {
                    unit->FUN_005f05bd(new EEUGLocation(GE2DPoint((KEPT)granary->GetTileX(), (KEPT)granary->GetTileY()), true, true, false,
                                                        0.0f, false, 0), false, 0);
                    unit->EnterState(kStatePrepareToMove);
                }
            }
            if (group->FUN_0055d82a() > 0)
                player->FUN_00558f45(group->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, group->FUN_0055d82a() - 1)));
        }
        if (group != NULL) {
            player->AddActiveGroup(group);
            group->FUN_005dd2aa();
        }
    }
}

void EEMSmartFarmers::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mIsQueued);
        VERIFY(15019, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSmartFarmers::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mIsQueued);
}

char *EEMSmartFarmers::GetMessageLabel() const
{
    return "Smart Farmers";
}

void EEMSmartFarmers::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15069, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mIsQueued);
}

bool EEMSmartFarmers::IsResponse(NEMessage *message)
{
    return false;
}

void EEMStartLoading::Execute()
{
    FSFileSpec unusedFile;
    UString unusedName;
    EEWorld::DAT_00918300.mUnknown51c.mLock->ReadLock();
    EEWorld::DAT_00918300.mUnknown51c.FUN_00525521();
    EEWorld::DAT_00918300.mUnknown51c.mLock->ReadUnlock();
    gPhysicsThread->mRandom.SetSeed(mSeed);
    gUserInterfaceThread->mSeed = mSeed;
    DAT_0091984c->SetNumHumanPlayers(mNumHumanPlayers);
    DAT_0091984c->SetIsMultiplayerSession(mNumHumanPlayers > 1);
    gUserInterfaceThread->FUN_00661c8e();
}

void EEMStartLoading::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mNumHumanPlayers);
        EXPORT(mSeed);
        VERIFY(15136, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMStartLoading::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mNumHumanPlayers) + sizeof(mSeed);
}

void EEMStartLoading::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15146, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mNumHumanPlayers);
    IMPORT(mSeed);
}

bool EEMStartLoading::IsResponse(NEMessage *message)
{
    return false;
}

void EEMStartLoadingResponse::Execute()
{
    static std::vector<unsigned char> sSlots;
    if (DAT_0091984c->IsServer()) {
        NESynchronousServer *base = static_cast<NESynchronousServer *>(DAT_0091984c);
        EEServer *server = static_cast<EEServer *>(DAT_0091984c);
        unsigned char responses = server->mNumStartLoadingResponses;
        if (responses == 0) {
            sSlots.clear();
            base->ClearSendToSlotArray();
        }
        if (std::find(sSlots.begin(), sSlots.end(), mSlot) == sSlots.end()) {
            sSlots.push_back(mSlot);
            server->mNumStartLoadingResponses = responses + 1;
            if (mPlayer != kNESlotAll)
                base->SetSendToSlotForPlayer(mPlayer, server->FUN_004c37c4(mField_12));
            if (responses + 1 == base->GetNumHumanPlayers()) {
                server->FUN_004c483a();
                server->mLoadingState = 2;
                DAT_0091984c->ProcessLocalUserInput(new EEMLoadMainScreen(false), kNESlotAll);
            }
        }
    }
}

void EEMStartLoadingResponse::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mSlot);
        EXPORT(mPlayer);
        EXPORT(mField_12);
        VERIFY(15237, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMStartLoadingResponse::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mSlot) + sizeof(mPlayer) + sizeof(mField_12);
}

void EEMStartLoadingResponse::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15247, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mSlot);
    IMPORT(mPlayer);
    IMPORT(mField_12);
}

bool EEMStartLoadingResponse::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSnapToDaylight::Execute()
{
    gPhysicsThread->mThread->Post(0x503, NULL, NULL, true);
}

void EEMSnapToDaylight::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(15360, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSnapToDaylight::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMSnapToDaylight::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15370, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMSnapToDaylight::IsResponse(NEMessage *message)
{
    return false;
}

void EEMStopActiveGroup::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;

    if (selection->FUN_004039d7() != NULL) {
        U32 count = selection->FUN_0055d82a();
        for (U32 i = 0; i < count; i++) {
            EEComplexUnit *unit = selection->FUN_0055d81b(i);
            if (unit->mHitPoints > 0) {
                if (IsPlaneClass(unit->mClass->mClassType)) {
                    unit->FUN_005e95d2();
                    unit->FUN_005e9664(0);
                    unit->FUN_005eae25(0);
                    U32 state = unit->GetState();
                    if (state == 1006) {
                        unit->FUN_005f05bd(new EEUGLocation((KEPT)unit->GetTileX(), (KEPT)unit->GetTileY(), 0.0f, false, true, false, 0.0f, false, 0), false, 0);
                        unit->FUN_005efcf0(8000);
                    } else {
                    switch (state) {
                    case 1000:
                    case 1002:
                    case 1003:
                    case 1004:
                    case 1005:
                    case 1007:
                    case 1008:
                    case 1009:
                    case 1010:
                    case 1011:
                    case 1012:
                    case 1013:
                    case 1014:
                    case 1015:
                    case 1016:
                    case 1017:
                    case 1018:
                    case 1019:
                    case 1020:
                    case 1021:
                    case 1022:
                        break;
                    default:
                        unit->FUN_005f05bd(new EEUGLocation((KEPT)unit->GetTileX(), (KEPT)unit->GetTileY(), 0.0f, false, true, false, 0.0f, false, 0), false, 0);
                        unit->FUN_005efcf0(8000);
                        break;
                    }
                    }
                    unit->mClass->FUN_0061ad41(unit);
                } else {
                    unit->FUN_005f0c73();
                }
            }
        }
    }
}

void EEMStopActiveGroup::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(15421, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMStopActiveGroup::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

char *EEMStopActiveGroup::GetMessageLabel() const
{
    return "Stop Active Group";
}

void EEMStopActiveGroup::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15445, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMStopActiveGroup::IsResponse(NEMessage *message)
{
    return false;
}

void EEMToggleCollisionDetection::Execute()
{
    if (mField_14 < 0) {
        if (mField_10 > 0)
            DAT_008abc80 = mField_10;
        else
            EEWorld::DAT_00918300.mField_b7c = (EEWorld::DAT_00918300.mField_b7c + 1) % 16;
    }
}

void EEMToggleCollisionDetection::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        EXPORT(mField_14);
        VERIFY(15578, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMToggleCollisionDetection::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10) + sizeof(mField_14);
}

void EEMToggleCollisionDetection::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15588, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
    IMPORT(mField_14);
}

bool EEMToggleCollisionDetection::IsResponse(NEMessage *message)
{
    return false;
}

void EEMToggleDayNight::Execute()
{
    gPhysicsThread->mThread->Post(0x502, NULL, NULL, true);
}

void EEMToggleDayNight::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(15655, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMToggleDayNight::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMToggleDayNight::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15665, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMToggleDayNight::IsResponse(NEMessage *message)
{
    return false;
}

#ifdef PORT
#define CARRIES_OTHERS(unit) ((unit)->mClass->FUN_00404b37() || IsParatrooperPlane((unit)->mClass))
#else
#define CARRIES_OTHERS(unit) (unit)->mClass->FUN_00404b37()
#endif
void EEMUnloadTransport::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    bool hasCargo = false;

    if (selection->FUN_004039d7() != NULL) {
        for (U32 kind = kActiveInAir; kind < kActiveKindCount; kind++) {
            EEActiveGroup *group = new EEActiveGroup(player);
            group->FUN_005dd18b(selection, 1, (EEActiveGroupKind)kind);
            if (group->FUN_0055d82a() > 0) {
                player->AddActiveGroup(group);
                group->FUN_005dee6a(mX, mY);
                EEComplexUnit *unit = group->FUN_004039d7();
                if (unit != NULL) {
                    EEUGUnloadTransport *unload = new EEUGUnloadTransport(unit->GetComplexUnit(), GetX(), GetY(), false);
                    U32 count = group->FUN_0055d82a();
                    for (U32 i = 0; i < count && !hasCargo; i++) {
                        unit = group->FUN_0055d81b(i);
                        if (CARRIES_OTHERS(unit) && unit->GetComplexUnit()->FUN_0042e347() > 0)
                            hasCargo = true;
                        else
                            hasCargo = false;
                    }
                    if (hasCargo)
                        unload->FUN_00615f99(unit->GetComplexUnit());
                    if (hasCargo && unload->FUN_00615cbc()) {
                        group->FUN_004c00c2();
                        group->FUN_005dd436(unload, false);
                        group->mUnknown6c = kStateUnloadTransport;
                        group->FUN_005dd463();
                    } else {
                        delete unload;
                        if (CARRIES_OTHERS(unit) && unit->GetComplexUnit()->FUN_0042e347() > 0)
{
                            U2DPoint<S32> to;
                            to.SetX(mX);
                            to.SetY(mY);
                            player->AddEvent(to, 2, player, 31803, false);
                        }
                        group->FUN_004c00c2();
                        group->FUN_005dd436(new EEUGLocation((KEPT)GetX(), (KEPT)GetY(), 0.0f, false, true, false, 0.0f, false, 0), false);
                        group->mUnknown6c = kStatePrepareToMove;
                        group->FUN_005dd463();
                        FUN_004b12a2(group, NULL, player->mPlayerNumber, kEffectMove, 0);
                    }
                    player->FUN_00558f45(unit);
                }
            } else {
                group->Dereference();
            }
        }
    }
}

void EEMUnloadTransport::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mField_10);
        EXPORT(mX);
        EXPORT(mY);
        VERIFY(15729, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMUnloadTransport::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mField_10) + sizeof(mX) + sizeof(mY);
}

void EEMUnloadTransport::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15740, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mField_10);
    IMPORT(mX);
    IMPORT(mY);
}

bool EEMUnloadTransport::IsResponse(NEMessage *message)
{
    return false;
}

void EEMUnselectAllUnits::Execute()
{
    EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot())->FUN_0055c618();
}

void EEMUnselectAllUnits::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        VERIFY(15920, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMUnselectAllUnits::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

char *EEMUnselectAllUnits::GetMessageLabel() const
{
    return "Unselect All Units";
}

void EEMUnselectAllUnits::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(15968, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
}

bool EEMUnselectAllUnits::IsResponse(NEMessage *message)
{
    return false;
}

void EEMUpdatePingStat::Execute()
{
    EEPlayerOptions options;
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
    options = EEWorld::DAT_00918300.mUnknown51c.mPlayers[mPlayer];
    options.mPing = mPing;
    EEWorld::DAT_00918300.mUnknown51c.mPlayers[mPlayer] = options;
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
    gUserInterfaceThread->FUN_00661fe9(mPlayer, kPlayerOptionPing);
}

void EEMUpdatePingStat::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mPlayer);
        EXPORT(mPing);
        VERIFY(16069, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMUpdatePingStat::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mPlayer) + sizeof(mPing);
}

char *EEMUpdatePingStat::GetMessageLabel() const
{
    return "Update Ping Stat";
}

void EEMUpdatePingStat::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(16119, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mPlayer);
    IMPORT(mPing);
}

bool EEMUpdatePingStat::IsResponse(NEMessage *message)
{
    return false;
}

void EEMImproveUnit::Execute()
{
    UWideString text;
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);

    if (unit != NULL && unit->mHitPoints > 0) {
        EEPlayer *player = unit->GetPlayer();
        if (player->FUN_00555575(unit->mClass->GetIndex(), mImprovement, &text)) {
            player->FUN_005544d8(unit->mClass->mIndex, mImprovement, false, false);
        } else {
            if (player == EEWorld::DAT_00918300.GetOwnPlayer()) {
                U32 sound = EESoundObject::FUN_00405a58(520)->mSound;
                gSoundManager->Play(sound, 1.0f, 0.0f, 1.0f, 0, NULL);
            }
            if (text.GetLength() > 0 && player == EEWorld::DAT_00918300.GetOwnPlayer())
                gUserInterfaceThread->FUN_00661f79(text, 0);
        }
    }
}

void EEMImproveUnit::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mUnitID);
        EXPORT(mImprovement);
        VERIFY(16232, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMImproveUnit::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mUnitID) + sizeof(mImprovement);
}

void EEMImproveUnit::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(16267, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mUnitID);
    IMPORT(mImprovement);
}

bool EEMImproveUnit::IsResponse(NEMessage *message)
{
    return false;
}

// As EEMRecordFrames: a recording has the camera's, too.
void EEMZoomInfo::Execute()
{
    if (((DAT_0091984c->IsClient() == true
          && static_cast<EEClient *>(DAT_0091984c)->GetRecordPlayback()->GetMode() == knerpmPlaying)
         || (DAT_0091984c->IsServer() == true
             && static_cast<EEServer *>(DAT_0091984c)->GetRecordPlayback()->GetMode() == knerpmPlaying))
        && GetOriginatingSlot() == EEWorld::DAT_00918300.mPlayers[EEWorld::DAT_00918300.mOwnPlayer]->mUnknown464)
        EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(mZoom);
}

void EEMZoomInfo::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mZoom);
        VERIFY(16345, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMZoomInfo::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mZoom);
}

void EEMZoomInfo::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(16379, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mZoom);
}

bool EEMZoomInfo::IsResponse(NEMessage *message)
{
    return false;
}

void EEMSetUnitBehavior::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());
    EESelectedGroup *selection = player->mSelection;
    EEUnitBehavior *behavior = EEUnitBehavior::DAT_008d2040[mBehavior];

    for (U32 i = 0; i < selection->FUN_0055d82a(); i++)
        if (selection->FUN_0055d81b(i)->mClass->mUnknown621)
            selection->FUN_0055d81b(i)->SetBehavior(behavior);
}

void EEMSetUnitBehavior::ExportMessage(unsigned char **payload, U32 &size)
{
    U32 theMessageSize = ExportSize();
    *payload = new unsigned char[theMessageSize];
    if (*payload != NULL) {
        U32 theLocation = ExportHeader(*payload);
        EXPORT(mSelectionSerial);
        EXPORT(mBehavior);
        VERIFY(16463, theLocation == theMessageSize);
        size = theMessageSize;
    }
}

U32 EEMSetUnitBehavior::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial) + sizeof(mBehavior);
}

void EEMSetUnitBehavior::ImportMessage(unsigned char *inPayloadPointer)
{
    VERIFY(16498, inPayloadPointer != NULL);
    U32 theLocation = ImportHeader(inPayloadPointer);
    IMPORT(mSelectionSerial);
    IMPORT(mBehavior);
}

bool EEMSetUnitBehavior::IsResponse(NEMessage *message)
{
    return false;
}

