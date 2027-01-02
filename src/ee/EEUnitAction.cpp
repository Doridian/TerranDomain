#include "EEUnitAction.h"

#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "EEUnitTrigger.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"

#include <stdlib.h>
#include <string.h>

std::map<UString, EEUnitActionMap *> EEUnitAction::DAT_00941878;
std::map<UString, U32> EEUnitAction::DAT_00941868;
std::map<U32, UString> EEUnitAction::DAT_00941858;
std::map<UString, U32> EEUnitTrigger::DAT_00941848;
std::map<U32, UString> EEUnitTrigger::DAT_00941838;

// Takes the next token, up to one of the delimiters that isn't between quotes.
// False without any
static bool FUN_00617ad1(const char *delimiters, char *&text, UString &token)
{
    bool isQuoted = false;

    token = "";
    while (*text != 0) {
        if (strchr(delimiters, *text) != NULL && !isQuoted) {
            text++;
            break;
        }
        if (*text == '"')
            isQuoted = !isQuoted;
        token.Copy(text, 0, 1, token.GetLength());
        text++;
    }
    return token.GetLength() > 0;
}

// Takes comments out of a script, makes one space of all white space between two
// words, and puts a comma behind the last condition of anyof() and allof()
static void FUN_00617b42(char *text)
{
    char *copy = _strdup(text);
    bool isComment = false;
    char spaces = 0;
    bool isList = false;
    char *from = copy;
    char *to = text;

    while (*from != 0) {
        if (isComment) {
            if (*from == '\n')
                isComment = false;
        } else if (*from == '/') {
            isComment = true;
        } else if (*from != '\r' && *from != '\n' && *from != ' ' && *from != '\t') {
            if (strncmp(from, "anyof(", 6) == 0 || strncmp(from, "allof(", 6) == 0)
                isList = true;
            if (*from == ')' && isList) {
                *to++ = ',';
                isList = false;
            }
            *to++ = *from++;
            spaces = 0;
            continue;
        } else if (spaces == 0 && to != text) {
            *to++ = ' ';
            spaces++;
        }
        from++;
    }
    *to = *from;
    free(copy);
}

EEUnitTrigger::~EEUnitTrigger()
{
}

void EEUnitTrigger::FUN_00617c34(const char *name, U32 condition)
{
    std::pair<UString, U32> byName;
    std::pair<U32, UString> byNumber;

    byName.first = UString(name);
    byName.second = condition;
    DAT_00941848.insert(byName);
    byNumber.first = condition;
    byNumber.second = UString(name);
    DAT_00941838.insert(byNumber);
}

void EEUnitTrigger::FUN_00617cfc()
{
    FUN_00617c34("AirplaneAvailableToLaunch", kTriggerAirplaneAvailableToLaunch);
    FUN_00617c34("AirtrafficControllerMoved", kTriggerAirtrafficControllerMoved);
    FUN_00617c34("AlwaysTrue", kTriggerAlwaysTrue);
    FUN_00617c34("AirportDestroyed", kTriggerAirportDestroyed);
    FUN_00617c34("AmIUnderAttack", kTriggerAmIUnderAttack);
    FUN_00617c34("ArrivedAtBuilding", kTriggerArrivedAtBuilding);
    FUN_00617c34("ArrivedAtLocation", kTriggerArrivedAtLocation);
    FUN_00617c34("ArrivedAtMoveWaypoint", kTriggerArrivedAtMoveWaypoint);
    FUN_00617c34("ArrivedAtPatrolPoint", kTriggerArrivedAtPatrolPoint);
    FUN_00617c34("ArrivedAtResource", kTriggerArrivedAtResource);
    FUN_00617c34("ArrivedAtSafeLocation", kTriggerArrivedAtSafeLocation);
    FUN_00617c34("ArrivedAtStorage", kTriggerArrivedAtStorage);
    FUN_00617c34("ArrivedAtTownCenter", kTriggerArrivedAtTownCenter);
    FUN_00617c34("ArrivedAtUnexploredArea", kTriggerArrivedAtUnexploredArea);
    FUN_00617c34("ArrivedAtUnit", kTriggerArrivedAtUnit);
    FUN_00617c34("AttackerIsLegalConversionTarget", kTriggerAttackerIsLegalConversionTarget);
    FUN_00617c34("AttackMoveEnabled", kTriggerAttackMoveEnabled);
    FUN_00617c34("AttackerIsNotBuilding", kTriggerAttackerIsNotBuilding);
    FUN_00617c34("AttackerIsRangedUnit", kTriggerAttackerIsRangedUnit);
    FUN_00617c34("AttackerIsReachable", kTriggerAttackerIsReachable);
    FUN_00617c34("AtMaximumVelocity", kTriggerAtMaximumVelocity);
    FUN_00617c34("AtZeroVelocity", kTriggerAtZeroVelocity);
    FUN_00617c34("BlockedByWall", kTriggerBlockedByWall);
    FUN_00617c34("BoardedTransport", kTriggerBoardedTransport);
    FUN_00617c34("BuildSiteClear", kTriggerBuildSiteClear);
    FUN_00617c34("BuildSiteInRange", kTriggerBuildSiteInRange);
    FUN_00617c34("BuildSiteNotInRange", kTriggerBuildSiteNotInRange);
    FUN_00617c34("BuildSiteValid", kTriggerBuildSiteValid);
    FUN_00617c34("BuildSiteVisible", kTriggerBuildSiteVisible);
    FUN_00617c34("BuildingBuilt", kTriggerBuildingBuilt);
    FUN_00617c34("BuildingDestroyed", kTriggerBuildingDestroyed);
    FUN_00617c34("BuildingInBuildQueue", kTriggerBuildingInBuildQueue);
    FUN_00617c34("BuildingInWeaponRange", kTriggerBuildingInWeaponRange);
    FUN_00617c34("BuildingNotInWeaponRange", kTriggerBuildingNotInWeaponRange);
    FUN_00617c34("BuildingNotPaidFor", kTriggerBuildingNotPaidFor);
    FUN_00617c34("BuildingRepaired", kTriggerBuildingRepaired);
    FUN_00617c34("BuildQueueEmpty", kTriggerBuildQueueEmpty);
    FUN_00617c34("CalamityTargetStillValid", kTriggerCalamityTargetStillValid);
    FUN_00617c34("CanDamageAttacker", kTriggerCanDamageAttacker);
    FUN_00617c34("CanFlee", kTriggerCanFlee);
    FUN_00617c34("CanIMove", kTriggerCanIMove);
    FUN_00617c34("CanIMoveFreely", kTriggerCanIMoveFreely);
    FUN_00617c34("CanIPursuePastInitialContactLOS", kTriggerCanIPursuePastInitialContactLOS);
    FUN_00617c34("CanITargetEnemies", kTriggerCanITargetEnemies);
    FUN_00617c34("CannotAffordRepair", kTriggerCannotAffordRepair);
    FUN_00617c34("CannotPathToTarget", kTriggerCannotPathToTarget);
    FUN_00617c34("CanISeeEnemy", kTriggerCanISeeEnemy);
    FUN_00617c34("CanUseThisTileAsWaitingArea", kTriggerCanUseThisTileAsWaitingArea);
    FUN_00617c34("CeaseFire", kTriggerCeaseFire);
    FUN_00617c34("ChooseRandomVolcanoTarget", kTriggerChooseRandomVolcanoTarget);
    FUN_00617c34("IsClosed", kTriggerIsClosed);
    FUN_00617c34("CompletedUnitFacing", kTriggerCompletedUnitFacing);
    FUN_00617c34("ContainerHasLostGoal", kTriggerContainerHasLostGoal);
    FUN_00617c34("ContainerHasNoMoreWaypoints", kTriggerContainerHasNoMoreWaypoints);
    FUN_00617c34("ContainerInRange", kTriggerContainerInRange);
    FUN_00617c34("ContainerIsDead", kTriggerContainerIsDead);
    FUN_00617c34("ContainerIsFull", kTriggerContainerIsFull);
    FUN_00617c34("ContainerIsIdle", kTriggerContainerIsIdle);
    FUN_00617c34("ConvertGoalStillValid", kTriggerConvertGoalStillValid);
    FUN_00617c34("DamagedBuildingSpotted", kTriggerDamagedBuildingSpotted);
    FUN_00617c34("DefendedBuildingDestroyed", kTriggerDefendedBuildingDestroyed);
    FUN_00617c34("DefendedBuildingTakingHeavyDamage", kTriggerDefendedBuildingTakingHeavyDamage);
    FUN_00617c34("DefendedBuildingTakingLightDamage", kTriggerDefendedBuildingTakingLightDamage);
    FUN_00617c34("DefendedUnitDestroyed", kTriggerDefendedUnitDestroyed);
    FUN_00617c34("DefendedUnitTakingHeavyDamage", kTriggerDefendedUnitTakingHeavyDamage);
    FUN_00617c34("DefendedUnitTakingLightDamage", kTriggerDefendedUnitTakingLightDamage);
    FUN_00617c34("DyingAnimationFinished", kTriggerDyingAnimationFinished);
    FUN_00617c34("EnemyBuildingConverted", kTriggerEnemyBuildingConverted);
    FUN_00617c34("EnemyBuildingDestroyed", kTriggerEnemyBuildingDestroyed);
    FUN_00617c34("EnemyBuildingSpotted", kTriggerEnemyBuildingSpotted);
    FUN_00617c34("EnemyInsideInitialContactLOS", kTriggerEnemyInsideInitialContactLOS);
    FUN_00617c34("EnemyIsBuilding", kTriggerEnemyIsBuilding);
    FUN_00617c34("EnemyUnitConverted", kTriggerEnemyUnitConverted);
    FUN_00617c34("EnemyUnitDestroyed", kTriggerEnemyUnitDestroyed);
    FUN_00617c34("EnemyUnitInLOS", kTriggerEnemyUnitInLOS);
    FUN_00617c34("EnemyUnitInsideFiringArch", kTriggerEnemyUnitInsideFiringArch);
    FUN_00617c34("EnemyUnitLeftLOS", kTriggerEnemyUnitLeftLOS);
    FUN_00617c34("EnemyUnitMoving", kTriggerEnemyUnitMoving);
    FUN_00617c34("EnemyUnitMoved", kTriggerEnemyUnitMoved);
    FUN_00617c34("EnemyUnitHasNotMovedOneTile", kTriggerEnemyUnitHasNotMovedOneTile);
    FUN_00617c34("EnemyUnitNoLongerVisible", kTriggerEnemyUnitNoLongerVisible);
    FUN_00617c34("EnemyUnitReachable", kTriggerEnemyUnitReachable);
    FUN_00617c34("EnemyUnitSpotted", kTriggerEnemyUnitSpotted);
    FUN_00617c34("EnemyWithinMinimumRange", kTriggerEnemyWithinMinimumRange);
    FUN_00617c34("ExtraLoadableUnitsBumped", kTriggerExtraLoadableUnitsBumped);
    FUN_00617c34("FacingEnemyUnit", kTriggerFacingEnemyUnit);
    FUN_00617c34("FacingHealee", kTriggerFacingHealee);
    FUN_00617c34("FarmNotFound", kTriggerFarmNotFound);
    FUN_00617c34("FighterHasGoal", kTriggerFighterHasGoal);
    FUN_00617c34("FlightTimeAlarm", kTriggerFlightTimeAlarm);
    FUN_00617c34("GarrisonedAtBuilding", kTriggerGarrisonedAtBuilding);
    FUN_00617c34("GarrisonCostMet", kTriggerGarrisonCostMet);
    FUN_00617c34("GarrisonUpgrade", kTriggerGarrisonUpgrade);
    FUN_00617c34("GoalIsAttackLocation", kTriggerGoalIsAttackLocation);
    FUN_00617c34("GoalIsBuild", kTriggerGoalIsBuild);
    FUN_00617c34("GoalIsBuildSite", kTriggerGoalIsBuildSite);
    FUN_00617c34("GoalIsCalamity", kTriggerGoalIsCalamity);
    FUN_00617c34("GoalIsConversion", kTriggerGoalIsConversion);
    FUN_00617c34("GoalIsExplore", kTriggerGoalIsExplore);
    FUN_00617c34("GoalIsHeal", kTriggerGoalIsHeal);
    FUN_00617c34("GoalIsLoadContainer", kTriggerGoalIsLoadContainer);
    FUN_00617c34("GoalIsLoadGarrison", kTriggerGoalIsLoadGarrison);
    FUN_00617c34("GoalIsLocation", kTriggerGoalIsLocation);
    FUN_00617c34("GoalIsNotConversion", kTriggerGoalIsNotConversion);
    FUN_00617c34("GoalIsNotPlayerInitiated", kTriggerGoalIsNotPlayerInitiated);
    FUN_00617c34("GoalIsNotAttack", kTriggerGoalIsNotAttack);
    FUN_00617c34("GoalIsPatrol", kTriggerGoalIsPatrol);
    FUN_00617c34("GoalIsPlayerInitiated", kTriggerGoalIsPlayerInitiated);
    FUN_00617c34("GoalIsRepairSite", kTriggerGoalIsRepairSite);
    FUN_00617c34("GoalIsResource", kTriggerGoalIsResource);
    FUN_00617c34("GoalIsStorage", kTriggerGoalIsStorage);
    FUN_00617c34("GoalIsUnit", kTriggerGoalIsUnit);
    FUN_00617c34("GoalIsUnloadTransport", kTriggerGoalIsUnloadTransport);
    FUN_00617c34("GoalIsWaitingArea", kTriggerGoalIsWaitingArea);
    FUN_00617c34("GoalIsWall", kTriggerGoalIsWall);
    FUN_00617c34("GuardedBuildingDestroyed", kTriggerGuardedBuildingDestroyed);
    FUN_00617c34("GuardedBuildingTakingHeavyDamage", kTriggerGuardedBuildingTakingHeavyDamage);
    FUN_00617c34("GuardedBuildingTakingLightDamage", kTriggerGuardedBuildingTakingLightDamage);
    FUN_00617c34("GuardedUnitDestroyed", kTriggerGuardedUnitDestroyed);
    FUN_00617c34("GuardedUnitTakingHeavyDamage", kTriggerGuardedUnitTakingHeavyDamage);
    FUN_00617c34("GuardedUnitTakingLightDamage", kTriggerGuardedUnitTakingLightDamage);
    FUN_00617c34("HasEnoughManaForConversion", kTriggerHasEnoughManaForConversion);
    FUN_00617c34("HasGroupAttack", kTriggerHasGroupAttack);
    FUN_00617c34("HasGroupFlee", kTriggerHasGroupFlee);
    FUN_00617c34("HasParentalVengance", kTriggerHasParentalVengance);
    FUN_00617c34("HasValidInitialContactLocation", kTriggerHasValidInitialContactLocation);
    FUN_00617c34("HealSearchTimeElapsed", kTriggerHealSearchTimeElapsed);
    FUN_00617c34("HealeeDestroyed", kTriggerHealeeDestroyed);
    FUN_00617c34("HealeeInHealingRange", kTriggerHealeeInHealingRange);
    FUN_00617c34("HealeeNoLongerVisible", kTriggerHealeeNoLongerVisible);
    FUN_00617c34("HoldingPatternComputed", kTriggerHoldingPatternComputed);
    FUN_00617c34("ImAFarmer", kTriggerImAFarmer);
    FUN_00617c34("InitalObstacleDetected", kTriggerInitalObstacleDetected);
    FUN_00617c34("Invalid", kTriggerInvalid);
#ifdef PORT
    FUN_00617c34("AmmoExhausted", kTriggerAmmoExhausted);
    FUN_00617c34("AttackerInWeaponRange", kTriggerAttackerInWeaponRange);
    FUN_00617c34("CargoIsEmpty", kTriggerCargoIsEmpty);
    FUN_00617c34("EnemyUnitUndetectable", kTriggerEnemyUnitUndetectable);
    FUN_00617c34("FlyOffMapAfterAttack", kTriggerFlyOffMapAfterAttack);
    FUN_00617c34("GoalIsNotCalamity", kTriggerGoalIsNotCalamity);
    FUN_00617c34("LocationInSpace", kTriggerLocationInSpace);
    FUN_00617c34("UnitHitSpace", kTriggerUnitHitSpace);
    FUN_00617c34("ReachedBottomOfSpace", kTriggerReachedBottomOfSpace);
#endif
    FUN_00617c34("IsAttackerInRetaliationRange", kTriggerIsAttackerInRetaliationRange);
    FUN_00617c34("IsAnimal", kTriggerIsAnimal);
    FUN_00617c34("IsAnimalLeader", kTriggerIsAnimalLeader);
    FUN_00617c34("IsAdult", kTriggerIsAdult);
    FUN_00617c34("IsBaby", kTriggerIsBaby);
    FUN_00617c34("IsNotAnimal", kTriggerIsNotAnimal);
    FUN_00617c34("IsPartOfHerd", kTriggerIsPartOfHerd);
    FUN_00617c34("LandingClearanceGranted", kTriggerLandingClearanceGranted);
    FUN_00617c34("LaunchedAirplane", kTriggerLaunchedAirplane);
    FUN_00617c34("LocationInsideFiringArch", kTriggerLocationInsideFiringArch);
    FUN_00617c34("LocationInWeaponRange", kTriggerLocationInWeaponRange);
    FUN_00617c34("LocationOffMap", kTriggerLocationOffMap);
    FUN_00617c34("LocationUnderAttack", kTriggerLocationUnderAttack);
    FUN_00617c34("LocationWayOffMap", kTriggerLocationWayOffMap);
    FUN_00617c34("Locked", kTriggerLocked);
    FUN_00617c34("MoreWallSectionsToBuild", kTriggerMoreWallSectionsToBuild);
    FUN_00617c34("MoreLoadableUnitsToPickUp", kTriggerMoreLoadableUnitsToPickUp);
    FUN_00617c34("MovePreparationComplete", kTriggerMovePreparationComplete);
    FUN_00617c34("MoveWaypointCollisionDetected", kTriggerMoveWaypointCollisionDetected);
    FUN_00617c34("MovedTooFarFromCharge", kTriggerMovedTooFarFromCharge);
    FUN_00617c34("NewResourceFound", kTriggerNewResourceFound);
    FUN_00617c34("NewTargetSelected", kTriggerNewTargetSelected);
    FUN_00617c34("NextPatrolPointRetrieved", kTriggerNextPatrolPointRetrieved);
    FUN_00617c34("NextWaypointRetrieved", kTriggerNextWaypointRetrieved);
    FUN_00617c34("NoLaunchRequests", kTriggerNoLaunchRequests);
    FUN_00617c34("NoLongerUnderAttack", kTriggerNoLongerUnderAttack);
    FUN_00617c34("NoMoreLoadableUnitsToPickUp", kTriggerNoMoreLoadableUnitsToPickUp);
    FUN_00617c34("NoMoreWallSectionsToBuild", kTriggerNoMoreWallSectionsToBuild);
    FUN_00617c34("NoMoreWaypoints", kTriggerNoMoreWaypoints);
    FUN_00617c34("NoTargetUnit", kTriggerNoTargetUnit);
    FUN_00617c34("NotLocked", kTriggerNotLocked);
    FUN_00617c34("NoUnexploredAreasLeft", kTriggerNoUnexploredAreasLeft);
    FUN_00617c34("ObstacleClearedPath", kTriggerObstacleClearedPath);
    FUN_00617c34("ObstacleDetected", kTriggerObstacleDetected);
    FUN_00617c34("OneSecondElapsed", kTriggerOneSecondElapsed);
    FUN_00617c34("OneAndAHalfSecondsElapsed", kTriggerOneAndAHalfSecondsElapsed);
    FUN_00617c34("TwoSecondsElapsed", kTriggerTwoSecondsElapsed);
    FUN_00617c34("ThreeSecondsElapsed", kTriggerThreeSecondsElapsed);
    FUN_00617c34("OneWaypointRemaining", kTriggerOneWaypointRemaining);
    FUN_00617c34("OpenPositionAvailable", kTriggerOpenPositionAvailable);
    FUN_00617c34("IsOpen", kTriggerIsOpen);
    FUN_00617c34("OwnerIsComputer", kTriggerOwnerIsComputer);
    FUN_00617c34("OwnerIsHuman", kTriggerOwnerIsHuman);
    FUN_00617c34("LoadableUnitLoaded", kTriggerLoadableUnitLoaded);
    FUN_00617c34("ProjectileHitGround", kTriggerProjectileHitGround);
    FUN_00617c34("ProjectileHitUnit", kTriggerProjectileHitUnit);
    FUN_00617c34("ProjectileHitWater", kTriggerProjectileHitWater);
    FUN_00617c34("HaveReachedRendezvousPoint", kTriggerHaveReachedRendezvousPoint);
    FUN_00617c34("HaveNotReachedRendezvousPoint", kTriggerHaveNotReachedRendezvousPoint);
    FUN_00617c34("ReadyToFireAgain", kTriggerReadyToFireAgain);
    FUN_00617c34("Reloaded", kTriggerReloaded);
    FUN_00617c34("RepairSiteInRange", kTriggerRepairSiteInRange);
    FUN_00617c34("RequestStillValid", kTriggerRequestStillValid);
    FUN_00617c34("RepairIsSpecialUnit", kTriggerRepairIsSpecialUnit);
    FUN_00617c34("RepathCompleted", kTriggerRepathCompleted);
    FUN_00617c34("ResourceAccessible", kTriggerResourceAccessible);
    FUN_00617c34("ResourceCapacityEmpty", kTriggerResourceCapacityEmpty);
    FUN_00617c34("ResourceCapacityFilled", kTriggerResourceCapacityFilled);
    FUN_00617c34("ResourceDepleted", kTriggerResourceDepleted);
    FUN_00617c34("ResourceInRange", kTriggerResourceInRange);
    FUN_00617c34("ResourcesRottedAway", kTriggerResourcesRottedAway);
    FUN_00617c34("ResourceTargetIsTree", kTriggerResourceTargetIsTree);
    FUN_00617c34("ReturnsToInitialContactLocation", kTriggerReturnsToInitialContactLocation);
    FUN_00617c34("SafeLocationFound", kTriggerSafeLocationFound);
    FUN_00617c34("SearchingForAreaToExplore", kTriggerSearchingForAreaToExplore);
    FUN_00617c34("SecondaryTargetFound", kTriggerSecondaryTargetFound);
    FUN_00617c34("SecondaryTargetNotFound", kTriggerSecondaryTargetNotFound);
    FUN_00617c34("ShouldIRun", kTriggerShouldIRun);
    FUN_00617c34("ShouldIRetaliate", kTriggerShouldIRetaliate);
    FUN_00617c34("ShouldMoveToNextAutoWaypoint", kTriggerShouldMoveToNextAutoWaypoint);
    FUN_00617c34("SmartTaskNotAssigned", kTriggerSmartTaskNotAssigned);
    FUN_00617c34("SpecialUnitInOpeningRange", kTriggerSpecialUnitInOpeningRange);
    FUN_00617c34("SpecialUnitNotInOpeningRange", kTriggerSpecialUnitNotInOpeningRange);
    FUN_00617c34("StorageDestroyed", kTriggerStorageDestroyed);
    FUN_00617c34("StorageFound", kTriggerStorageFound);
    FUN_00617c34("StorageInRange", kTriggerStorageInRange);
    FUN_00617c34("TakeoffClearanceGranted", kTriggerTakeoffClearanceGranted);
    FUN_00617c34("TakingHeavyDamage", kTriggerTakingHeavyDamage);
    FUN_00617c34("TakingLightDamage", kTriggerTakingLightDamage);
    FUN_00617c34("TargetNeedsHealing", kTriggerTargetNeedsHealing);
    FUN_00617c34("TargetIsNotDefensiveBuilding", kTriggerTargetIsNotDefensiveBuilding);
    FUN_00617c34("TargetIsSpecialEnemy", kTriggerTargetIsSpecialEnemy);
    FUN_00617c34("TurnComplete", kTriggerTurnComplete);
    FUN_00617c34("TurnParametersCalculated", kTriggerTurnParametersCalculated);
    FUN_00617c34("UnexploredAreaFound", kTriggerUnexploredAreaFound);
    FUN_00617c34("UnitDestroyed", kTriggerUnitDestroyed);
    FUN_00617c34("UnitFacingNotRequired", kTriggerUnitFacingNotRequired);
    FUN_00617c34("UnitHasGoal", kTriggerUnitHasGoal);
    FUN_00617c34("UnitIdleOrAttackingDefenselessBuilding", kTriggerUnitIdleOrAttackingDefenselessBuilding);
    FUN_00617c34("UnitInOpeningRange", kTriggerUnitInOpeningRange);
    FUN_00617c34("UnitInWeaponRange", kTriggerUnitInWeaponRange);
    FUN_00617c34("UnitNotInOpeningRange", kTriggerUnitNotInOpeningRange);
    FUN_00617c34("UnitNotInWeaponRange", kTriggerUnitNotInWeaponRange);
    FUN_00617c34("UnitNotOnMap", kTriggerUnitNotOnMap);
    FUN_00617c34("UnitOnTileBorderingTarget", kTriggerUnitOnTileBorderingTarget);
    FUN_00617c34("UnitRepaired", kTriggerUnitRepaired);
    FUN_00617c34("UnitRottedAway", kTriggerUnitRottedAway);
    FUN_00617c34("UnitTargetNoLongerValid", kTriggerUnitTargetNoLongerValid);
    FUN_00617c34("WaitingAreaInRange", kTriggerWaitingAreaInRange);
    FUN_00617c34("WallSectionBuilt", kTriggerWallSectionBuilt);
    FUN_00617c34("WallSectionInRange", kTriggerWallSectionInRange);
    FUN_00617c34("WallSectionNotInRange", kTriggerWallSectionNotInRange);
    FUN_00617c34("WaypointInAir", kTriggerWaypointInAir);
    FUN_00617c34("WaypointIsHigherElevation", kTriggerWaypointIsHigherElevation);
    FUN_00617c34("WaypointIsLowerElevation", kTriggerWaypointIsLowerElevation);
    FUN_00617c34("WaypointIsSameElevation", kTriggerWaypointIsSameElevation);
    FUN_00617c34("WaypointOnGround", kTriggerWaypointOnGround);
}

U32 EEUnitTrigger::FUN_00618b74(const char *name)
{
    UString key(name);
    U32 condition = 0;

    if (DAT_00941848.size() == 0)
        FUN_00617cfc();
    std::map<UString, U32>::iterator found = DAT_00941848.find(key);
    if (found != DAT_00941848.end())
        condition = found->second;
    return condition;
}

const UString &EEUnitTrigger::FUN_00618bc3(U32 condition)
{
    return DAT_00941838.find(condition)->second;
}

void EEUnitTrigger::FUN_00618be0(EEUnitActionMap *&actions)
{
    if (mTrueState != 0) {
        EEUnitActionMap::iterator found = actions->find(mTrueState);
        if (found != actions->end()) {
            mTrueAction = found->second;
        } else {
            mTrueAction = new EEUnitAction(mTrueState);
            (*actions)[mTrueState] = mTrueAction;
            EEUnitAction::FUN_00619a3a(mTrueState);
        }
    }
    if (mFalseState != 0) {
        EEUnitActionMap::iterator found = actions->find(mFalseState);
        if (found != actions->end()) {
            mFalseAction = found->second;
        } else {
            mFalseAction = new EEUnitAction(mFalseState);
            (*actions)[mFalseState] = mFalseAction;
            EEUnitAction::FUN_00619a3a(mFalseState);
        }
    }
}

S32 EEUnitTrigger::FUN_00618ccb(EEComplexUnit *unit, EEUnitAction **action)
{
    EEUnitClass *unitClass = unit->mClass;
    U32 count = mConditions.size();
    S32 result = 0;
    S32 answer = 0;
    U32 i;

    if (mIsAllOf) {
        for (i = 0; i < count; i++) {
            U32 condition = mConditions[i];
            S32 is = unitClass->FUN_0061b677(unit, condition);
            if (is == 0)
                break;
            if (is == 2)
                answer = 2;
        }
        if (i == count) {
            if (mTrueState != 0) {
                *action = mTrueAction;
                result = answer == 0 ? 1 : answer;
            }
        } else if (mFalseState != 0) {
            *action = mFalseAction;
            result = answer == 0 ? 1 : answer;
        }
    } else if (mIsAnyOf) {
        for (i = 0; i < count; i++) {
            U32 condition = mConditions[i];
            S32 is = unitClass->FUN_0061b677(unit, condition);
            if (is != 0) {
                if (is == 2)
                    answer = 2;
                break;
            }
        }
        if (i < count) {
            if (mTrueState != 0) {
                *action = mTrueAction;
                result = answer == 0 ? 1 : answer;
            }
        } else if (mFalseState != 0) {
            *action = mFalseAction;
            result = answer == 0 ? 1 : answer;
        }
    }
    return result;
}

EEUnitAction::~EEUnitAction()
{
    for (U32 i = 0; i < mTriggers.size(); i++)
        delete mTriggers[i];
    mTriggers.clear();
}

void EEUnitAction::FUN_00618e11(const char *name, U32 state)
{
    std::pair<UString, U32> byName;
    std::pair<U32, UString> byNumber;

    byName.first = UString(name);
    byName.second = state;
    DAT_00941868.insert(byName);
    byNumber.first = state;
    byNumber.second = UString(name);
    DAT_00941858.insert(byNumber);
}

void EEUnitAction::FUN_00618ed9(EEUnitTrigger *trigger)
{
    bool isDone = false;
    bool isRemoval = false;

    if (trigger->mIsAnyOf && trigger->FUN_00575324() == 1) {
        for (S32 i = 0; i < (S32)mTriggers.size(); i++) {
            EEUnitTrigger *other = GetTrigger(i);
            if (other->mIsAnyOf && other->FUN_00575324() == 1
                && other->GetCondition(0) == trigger->GetCondition(0)) {
                if (trigger->mTrueState == 0 && trigger->mFalseState == 0) {
                    delete other;
                    mTriggers.erase(mTriggers.begin() + i);
                    isDone = true;
                    isRemoval = true;
                    i--;
                } else {
                    mTriggers[i] = trigger;
                    delete other;
                    isDone = true;
                }
            }
        }
        if (isRemoval)
            delete trigger;
        if (isDone)
            return;
    }
    mTriggers.push_back(trigger);
}

void EEUnitAction::FUN_00619030()
{
    FUN_00618e11("Accelerate", kStateAccelerate);
    FUN_00618e11("AddResourceToStorage", kStateAddResourceToStorage);
    FUN_00618e11("Advance", kStateAdvance);
    FUN_00618e11("AirportOpen", kStateAirportOpen);
    FUN_00618e11("AnimalRetaliation", kStateAnimalRetaliation);
    FUN_00618e11("AnimalParentalVengance", kStateAnimalParentalVengance);
    FUN_00618e11("AttackEnemyBuilding", kStateAttackEnemyBuilding);
    FUN_00618e11("AttackEnemyUnit", kStateAttackEnemyUnit);
    FUN_00618e11("AttackLocation", kStateAttackLocation);
    FUN_00618e11("BoardTransport", kStateBoardTransport);
    FUN_00618e11("Brake", kStateBrake);
    FUN_00618e11("BuildBuilding", kStateBuildBuilding);
    FUN_00618e11("BuildListOfBuildings", kStateBuildListOfBuildings);
    FUN_00618e11("BuildWall", kStateBuildWall);
    FUN_00618e11("BumpExtraLoadableUnits", kStateBumpExtraLoadableUnits);
    FUN_00618e11("CalamityPreCast", kStateCalamityPreCast);
    FUN_00618e11("CannotReachContainer", kStateCannotReachContainer);
    FUN_00618e11("CastCalamity", kStateCastCalamity);
    FUN_00618e11("ChangeTargetForSpecialEnemy", kStateChangeTargetForSpecialEnemy);
    FUN_00618e11("ChangeTargetForSpecialRepair", kStateChangeTargetForSpecialRepair);
    FUN_00618e11("CheckBuildSiteValidity", kStateCheckBuildSiteValidity);
    FUN_00618e11("CheckBuildSiteVisibility", kStateCheckBuildSiteVisibility);
    FUN_00618e11("CheckForMoreWallSections", kStateCheckForMoreWallSections);
    FUN_00618e11("CheckForOpenPosition", kStateCheckForOpenPosition);
    FUN_00618e11("CheckOwner", kStateCheckOwner);
    FUN_00618e11("CheckPreviousResource", kStateCheckPreviousResource);
    FUN_00618e11("CheckRange", kStateCheckRange);
    FUN_00618e11("CheckRepairSiteAccessibility", kStateCheckRepairSiteAccessibility);
    FUN_00618e11("CheckResourceAccessibility", kStateCheckResourceAccessibility);
    FUN_00618e11("CheckResourceCapacity", kStateCheckResourceCapacity);
    FUN_00618e11("CheckSafety", kStateCheckSafety);
    FUN_00618e11("CheckStorageAccessibility", kStateCheckStorageAccessibility);
    FUN_00618e11("Circle", kStateCircle);
    FUN_00618e11("CircleAirtrafficController", kStateCircleAirtrafficController);
    FUN_00618e11("Climb", kStateClimb);
    FUN_00618e11("Closed", kStateClosed);
    FUN_00618e11("Closing", kStateClosing);
    FUN_00618e11("ContinueToBrake", kStateContinueToBrake);
    FUN_00618e11("ContinueToClimb", kStateContinueToClimb);
    FUN_00618e11("ContinueToDescend", kStateContinueToDescend);
    FUN_00618e11("ContinueToFly", kStateContinueToFly);
    FUN_00618e11("ContinueToTaxi", kStateContinueToTaxi);
    FUN_00618e11("ContinueToWaitForLandingClearance", kStateContinueToWaitForLandingClearance);
    FUN_00618e11("ConvertEnemyBuilding", kStateConvertEnemyBuilding);
    FUN_00618e11("ConvertEnemyUnit", kStateConvertEnemyUnit);
    FUN_00618e11("ConvertToLocationGoal", kStateConvertToLocationGoal);
    FUN_00618e11("Dead", kStateDead);
    FUN_00618e11("Decelerate", kStateDecelerate);
    FUN_00618e11("DefendBuilding", kStateDefendBuilding);
    FUN_00618e11("DefendLocation", kStateDefendLocation);
    FUN_00618e11("DefendUnit", kStateDefendUnit);
    FUN_00618e11("Descend", kStateDescend);
    FUN_00618e11("Disband", kStateDisband);
    FUN_00618e11("DropoffResource", kStateDropoffResource);
    FUN_00618e11("Dying", kStateDying);
    FUN_00618e11("EmergencyTakeoff", kStateEmergencyTakeoff);
    FUN_00618e11("Engage", kStateEngage);
    FUN_00618e11("FaceEnemyUnit", kStateFaceEnemyUnit);
    FUN_00618e11("FaceLocation", kStateFaceLocation);
    FUN_00618e11("FindFarm", kStateFindFarm);
    FUN_00618e11("FindNewResource", kStateFindNewResource);
    FUN_00618e11("FindNewStorage", kStateFindNewStorage);
    FUN_00618e11("FindSafeLocation", kStateFindSafeLocation);
    FUN_00618e11("FindStorage", kStateFindStorage);
    FUN_00618e11("FindUnexploredArea", kStateFindUnexploredArea);
    FUN_00618e11("FleeDanger", kStateFleeDanger);
    FUN_00618e11("Fly", kStateFly);
    FUN_00618e11("GarrisonAtBuilding", kStateGarrisonAtBuilding);
    FUN_00618e11("GarrisonUpgrade", kStateGarrisonUpgrade);
    FUN_00618e11("GatherResource", kStateGatherResource);
    FUN_00618e11("GetNextAutoWaypoint", kStateGetNextAutoWaypoint);
    FUN_00618e11("GetNextPatrolPoint", kStateGetNextPatrolPoint);
    FUN_00618e11("GetNextMoveWaypoint", kStateGetNextMoveWaypoint);
    FUN_00618e11("GetNextTransportWaypoint", kStateGetNextTransportWaypoint);
    FUN_00618e11("GetContainerProgress", kStateGetContainerProgress);
    FUN_00618e11("GuardBuilding", kStateGuardBuilding);
    FUN_00618e11("GuardUnit", kStateGuardUnit);
    FUN_00618e11("HealUnit", kStateHealUnit);
    FUN_00618e11("HoldingPattern", kStateHoldingPattern);
    FUN_00618e11("HasResourceGoal", kStateHasResourceGoal);
    FUN_00618e11("Idle", kStateIdle);
    FUN_00618e11("InitialAttackState", kStateInitialAttackState);
    FUN_00618e11("InitialCollision", kStateInitialCollision);
    FUN_00618e11("InitialCollisionResolution", kStateInitialCollisionResolution);
    FUN_00618e11("InsufficientResources", kStateInsufficientResources);
    FUN_00618e11("Invalid", kStateInvalid);
#ifdef PORT
    FUN_00618e11("SendParatrooperPlaneOffMap", kStateSendParatrooperPlaneOffMap);
    FUN_00618e11("SpecialLocation", kStateSpecialLocation);
    FUN_00618e11("SwitchToAttackGround", kStateSwitchToAttackGround);
    FUN_00618e11("HitTarget", kStateHitTarget);
    FUN_00618e11("KillSilently", kStateKillSilently);
    FUN_00618e11("FadingOutInSpace", kStateFadingOutInSpace);
#endif
    FUN_00618e11("Kill", kStateKill);
    FUN_00618e11("Land", kStateLand);
    FUN_00618e11("LaunchNextAirplane", kStateLaunchNextAirplane);
    FUN_00618e11("LoadIntoContainer", kStateLoadIntoContainer);
    FUN_00618e11("LookForEnemies", kStateLookForEnemies);
    FUN_00618e11("LookForHealee", kStateLookForHealee);
    FUN_00618e11("MoveToBuildSite", kStateMoveToBuildSite);
    FUN_00618e11("MoveToBuilding", kStateMoveToBuilding);
    FUN_00618e11("MoveToConversionRange", kStateMoveToConversionRange);
    FUN_00618e11("MoveToDefendedBuilding", kStateMoveToDefendedBuilding);
    FUN_00618e11("MoveToDefendedLocation", kStateMoveToDefendedLocation);
    FUN_00618e11("MoveToDefendedUnit", kStateMoveToDefendedUnit);
    FUN_00618e11("MoveToGuardedBuilding", kStateMoveToGuardedBuilding);
    FUN_00618e11("MoveToGuardedUnit", kStateMoveToGuardedUnit);
    FUN_00618e11("MoveToLocation", kStateMoveToLocation);
    FUN_00618e11("MoveToNextBuildSite", kStateMoveToNextBuildSite);
    FUN_00618e11("MoveToNextPatrolPoint", kStateMoveToNextPatrolPoint);
    FUN_00618e11("MoveToRendezvous", kStateMoveToRendezvous);
    FUN_00618e11("MoveToRepairSite", kStateMoveToRepairSite);
    FUN_00618e11("MoveToResource", kStateMoveToResource);
    FUN_00618e11("MoveToSafeLocation", kStateMoveToSafeLocation);
    FUN_00618e11("MoveToStorage", kStateMoveToStorage);
    FUN_00618e11("MoveToTownCenter", kStateMoveToTownCenter);
    FUN_00618e11("MoveToUnexploredArea", kStateMoveToUnexploredArea);
    FUN_00618e11("MoveToUnit", kStateMoveToUnit);
    FUN_00618e11("MoveToValidMapLocation", kStateMoveToValidMapLocation);
    FUN_00618e11("MoveToWaitingArea", kStateMoveToWaitingArea);
    FUN_00618e11("MoveToWallSection", kStateMoveToWallSection);
    FUN_00618e11("NotifyWaitingCitizen", kStateNotifyWaitingCitizen);
    FUN_00618e11("Open", kStateOpen);
    FUN_00618e11("Opening", kStateOpening);
    FUN_00618e11("PickedUpLoadableUnits", kStatePickedUpLoadableUnits);
    FUN_00618e11("PostCollisionNextWaypoint", kStatePostCollisionNextWaypoint);
    FUN_00618e11("PostCalamityFlee", kStatePostCalamityFlee);
    FUN_00618e11("PrepareToCastCalamity", kStatePrepareToCastCalamity);
    FUN_00618e11("PrepareToMove", kStatePrepareToMove);
    FUN_00618e11("PrepareToStop", kStatePrepareToStop);
    FUN_00618e11("PrepareToTurn", kStatePrepareToTurn);
    FUN_00618e11("QueueNewBuilding", kStateQueueNewBuilding);
    FUN_00618e11("ReacquireEnemyUnit", kStateReacquireEnemyUnit);
    FUN_00618e11("ReacquireGoal", kStateReacquireGoal);
    FUN_00618e11("ReacquireLoadContainer", kStateReacquireLoadContainer);
    FUN_00618e11("RecalculateLanding", kStateRecalculateLanding);
    FUN_00618e11("RepairBuilding", kStateRepairBuilding);
    FUN_00618e11("RepairUnit", kStateRepairUnit);
    FUN_00618e11("RepathAroundObstacle", kStateRepathAroundObstacle);
    FUN_00618e11("RequestLanding", kStateRequestLanding);
    FUN_00618e11("ResourcesDepleting", kStateResourcesDepleting);
    FUN_00618e11("ResourcesRotting", kStateResourcesRotting);
    FUN_00618e11("RetaliateAgainstAttacker", kStateRetaliateAgainstAttacker);
    FUN_00618e11("ReturnToInitialContactLocation", kStateReturnToInitialContactLocation);
    FUN_00618e11("RunFromAttacker", kStateRunFromAttacker);
    FUN_00618e11("SearchForSecondaryTarget", kStateSearchForSecondaryTarget);
    FUN_00618e11("SelectNewTarget", kStateSelectNewTarget);
    FUN_00618e11("ShouldIFollowEnemyUnit", kStateShouldIFollowEnemyUnit);
    FUN_00618e11("ShouldIReturnToInitialContactLocation", kStateShouldIReturnToInitialContactLocation);
    FUN_00618e11("Stop", kStateStop);
    FUN_00618e11("TaskSmartCitizen", kStateTaskSmartCitizen);
    FUN_00618e11("Takeoff", kStateTakeoff);
    FUN_00618e11("Taxi", kStateTaxi);
    FUN_00618e11("TrackEnemyUnit", kStateTrackEnemyUnit);
    FUN_00618e11("Turn", kStateTurn);
    FUN_00618e11("TurnToFaceHealee", kStateTurnToFaceHealee);
    FUN_00618e11("TurnToUnitFacing", kStateTurnToUnitFacing);
    FUN_00618e11("UnderAttack", kStateUnderAttack);
    FUN_00618e11("UnitRotting", kStateUnitRotting);
    FUN_00618e11("UnloadTransport", kStateUnloadTransport);
    FUN_00618e11("WaitForBuildSiteToClear", kStateWaitForBuildSiteToClear);
    FUN_00618e11("WaitForGarrisonCost", kStateWaitForGarrisonCost);
    FUN_00618e11("WaitForLandingClearance", kStateWaitForLandingClearance);
    FUN_00618e11("WaitForObstacleToClear", kStateWaitForObstacleToClear);
    FUN_00618e11("WaitForOpenPosition", kStateWaitForOpenPosition);
    FUN_00618e11("WaitForPassengers", kStateWaitForPassengers);
    FUN_00618e11("WaitForTransport", kStateWaitForTransport);
    FUN_00618e11("WaitForReload", kStateWaitForReload);
    FUN_00618e11("WaitForTakeoffClearance", kStateWaitForTakeoffClearance);
}

U32 EEUnitAction::FUN_006199eb(const char *name)
{
    UString key(name);
    U32 state = 0;

    if (DAT_00941868.size() == 0)
        FUN_00619030();
    std::map<UString, U32>::iterator found = DAT_00941868.find(key);
    if (found != DAT_00941868.end())
        state = found->second;
    return state;
}

const UString &EEUnitAction::FUN_00619a3a(U32 state)
{
#ifdef PORT
    // the first script may be asked for before the states have their names
    std::map<U32, UString>::iterator found = DAT_00941858.find(state);
    static const UString kNone;

    if (found == DAT_00941858.end())
        return kNone;
#endif
    return DAT_00941858.find(state)->second;
}

void EEUnitAction::FUN_00619a57(EEUnitActionMap *&actions)
{
    for (U32 i = 0; i < mTriggers.size(); i++)
        mTriggers[i]->FUN_00618be0(actions);
}

void EEUnitAction::FUN_00619a84(EEUnitActionMap *actions)
{
    EEUnitActionMap::iterator it;

    for (it = actions->begin(); it != actions->end(); ++it)
        it->second->FUN_00619a57(actions);
}

EEUnitActionMap *EEUnitAction::FUN_00619ac0(const UString &script)
{
    EEUnitActionMap *actions = NULL;
    EEUnitAction *idle = NULL;
    std::map<UString, EEUnitActionMap *>::iterator found = DAT_00941878.find(script);

    if (found != DAT_00941878.end())
        return found->second;
    actions = new EEUnitActionMap;
    FUN_00619b9d(script, actions);
    FUN_00619a84(actions);
    EEUnitActionMap::iterator it = actions->find(kStateIdle);
    if (it == actions->end()) {
        idle = new EEUnitAction(kStateIdle);
        (*actions)[kStateIdle] = idle;
    }
    DAT_00941878[script] = actions;
    return actions;
}

static inline bool Has(const UString &text, const char *word)
{
    return text.Find(word) < text.GetLength();
}

// What is there of an unknown word, a missing file or a mistake is taken as it
// comes: nobody is told (docs/UNITAI.md)
void EEUnitAction::FUN_00619b9d(const UString &script, EEUnitActionMap *&actions)
{
    enum { kOutside, kInState, kInTrigger, kInConditions, kInOutcomes };
    UString name;
    UString pending((U32)256);      // a token that is to be read again
    UString token((U32)256);
    UString word;
    FSFileSpec *file = NULL;
    EEUnitTrigger *trigger = NULL;
    EEUnitAction *action = NULL;
    char *text = NULL;
    const char *delimiters = " ";
    S32 where = kOutside;
    U32 state;
    char *next;
    S32 result;
    U32 size;
    U32 read;

    {
        UString directory("Unit AI Scripts\\");
        result = DAT_0091978c->FindFile(directory + script + ".tai", file);
    }
    if (result == 0) {
        if (file == NULL)
            return;
        if (file->Open(1) == 0) {
            file->GetLength(size);
            next = new char[size + 1];
            file->Read(next, size, read);
            next[size] = 0;
            text = next;
            FUN_00617b42(next);
            while (true) {
                if (pending.GetLength() > 0) {
                    token = pending;
                    pending = "";
                } else if (!FUN_00617ad1(delimiters, next, token)) {
                    break;
                }
                switch (where) {
                case kOutside:
                    if (Has(token, "#include(")) {
                        name.Copy(token, 10, token.GetLength() - 16);
                        FUN_00619b9d(name, actions);
                    } else {
                        state = FUN_006199eb(token);
                        EEUnitActionMap::iterator found = actions->find(state);
                        if (found == actions->end()) {
                            action = new EEUnitAction(state);
                            (*actions)[state] = action;
                        } else {
                            action = found->second;
                        }
                        where = kInState;
                    }
                    break;
                case kInState:
                    if (token[0] == '{') {
                        trigger = new EEUnitTrigger;
                        where = kInTrigger;
                    }
                    break;
                case kInTrigger:
                    trigger->mIsAnyOf = Has(token, "anyof(");
                    trigger->mIsAllOf = Has(token, "allof(");
                    if (!trigger->mIsAnyOf && !trigger->mIsAllOf) {
                        trigger->mIsAnyOf = true;
                        trigger->FUN_0061ab48(EEUnitTrigger::FUN_00618b74(token));
                        where = kInOutcomes;
                    } else {
                        delimiters = ", ";
                        next += (S32)(5 - token.GetLength());
                        where = kInConditions;
                    }
                    break;
                case kInConditions:
                    if (token[0] == ')') {
                        delimiters = " ";
                        where = kInOutcomes;
                    } else {
                        trigger->FUN_0061ab48(EEUnitTrigger::FUN_00618b74(token));
                    }
                    break;
                case kInOutcomes: {
                    U32 at = token.Find("true(");
                    if (at < token.GetLength()) {
                        word.Copy(token, at + 5, token.GetLength() - 6);
                        state = FUN_006199eb(word);
                        trigger->mTrueState = state;
                        trigger->mUnknown34 = 100.0f;
                        break;
                    }
                    at = token.Find("false(");
                    if (at < token.GetLength()) {
                        word.Copy(token, at + 6, token.GetLength() - 7);
                        state = FUN_006199eb(word);
                        trigger->mFalseState = state;
                        trigger->mUnknown38 = 100.0f;
                        break;
                    }
                    if (Has(token, "remove()"))
                        break;
                    action->FUN_00618ed9(trigger);
                    if (token[0] == '}') {
                        where = kOutside;
                    } else {
                        trigger = new EEUnitTrigger;
                        pending = token;
                        where = kInTrigger;
                    }
                    break;
                }
                }
            }
        }
    }
    if (file != NULL) {
        file->Close();
        delete file;
    }
    if (text != NULL)
        delete[] text;
}

S32 EEUnitAction::FUN_00619ff5(EEComplexUnit *unit, EEUnitAction **action)
{
    S32 result = 0;

    for (std::vector<EEUnitTrigger *>::iterator it = mTriggers.begin(); it != mTriggers.end() && result == 0; ++it)
        result = (*it)->FUN_00618ccb(unit, action);
    return result;
}

void EEUnitAction::FUN_0061a020()
{
    std::map<UString, EEUnitActionMap *>::iterator script;
    EEUnitActionMap::iterator it;

    for (script = DAT_00941878.begin(); script != DAT_00941878.end(); ++script) {
        EEUnitActionMap *actions = script->second;
        for (it = actions->begin(); it != actions->end(); ++it)
            delete it->second;
        delete actions;
    }
    DAT_00941878.clear();
}
