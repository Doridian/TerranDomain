#define U2DPOINT_INLINE
#include "EECPDefenseCommander.h"

#include "../common/Edition.h"
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "../lle/URandom.h"
#include "EEAIChokePoint.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIForest.h"
#include "EEAIHill.h"
#include "EECPAGTask.h"
#include "EECPAttackCommander.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroup.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatManager.h"
#include "EECPCombatStrategy.h"
#include "EECPILocation.h"
#include "EECPIArmy.h"
#include "EECPIntelligence.h"
#include "EECPPersonnel.h"
#include "EECPUnitManager.h"
#include "EECPUnitRequirement.h"
#include "EECPUnitSelector.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEShuffle.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"
#include "UnitFamilies.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/ComputerAttacks.h"
#endif

#include <algorithm>

const U32 kMinute = 60000;              // ms (our names)
const U32 kPause = 30000;               // between two updates at most
const U32 kPauseIdle = 8000;            // while the player isn't to defend itself
const S32 kDeathmatchMost = 20;        // soldiers for the defence before a deathmatch starts
const S32 kWaterTilesForShips = 50;     // a map with less water needs none
#define kNear 225.0f             // how near to a town, squared, its own soldiers have to be to count,
#define kFar 3025.0f             // and enemies, by the difficulty
#define kMediumFar 900.0f
const S32 kNearPlace = 1225;            // how far a group goes to a hill or forest to guard, squared
const S32 kNowhere = -10000;            // mTileX of a unit that's on no tile (inside another)

// (our names) orders for the lists below
struct TownWorthMoreThan {
    bool operator()(EETown *a, EETown *b) const { return a->mUnknown78 > b->mUnknown78; }
};
struct ThreatAttackMore {
    bool operator()(const EECPThreat &a, const EECPThreat &b) const { return a.mAttack > b.mAttack; }
};
struct ThreatOpenMore {
    bool operator()(const EECPThreat &a, const EECPThreat &b) const
    {
        return a.mAttack - a.mDefense > b.mAttack - b.mDefense;
    }
};
struct EnemyStronger {
    bool operator()(const std::pair<EEPlayer *, U32> &a, const std::pair<EEPlayer *, U32> &b) const
    {
        return a.second > b.second;
    }
};
// (our name) towns on a continent, 0 for any
struct TownOnContinent {
    TownOnContinent(U16 area) { mArea = area; }
    bool operator()(EETown *town) const { return town->mArea == mArea || mArea == 0; }

    U16 mArea;
};

// ee:004789ac: shuffles towns
template <class Iterator>
void FUN_004789ac(UNCHANGED Iterator &first, UNCHANGED Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

bool EECPDefenseScreen::FUN_0042d32c(EECPAttackGroup *group)
{
    return group->mContinent == 0;
}

bool EECPDefenseScreen::FUN_0042d33c(EECPAttackSubGroup *group)
{
    bool result = group->FUN_00409870() > 0
        && (!group->mTask.mUnknown30
            || ((group->mTask.mUnknown2c == 1 || group->mTask.mUnknown2c == 0) && group->mTask.mUnknown28 != 2
                && !group->SlotBC()));

    if (result) {
    result = mKinds.find(group->GetKind()) != mKinds.end();
    if (result && mArea != 0) {
        U16 area = group->FUN_0045c5f0();

        result = mArea == area;
        if (!result && mWithConnected)
            result = DAT_00917bc8.IsConnected(mArea, area);
    }
    if (result == true && !mWithTaken)
        result = mTaken.find(group->GetNumber()) == mTaken.end();
    }
    return result;
}

void EECPDefenseScreen::FUN_0042d421(std::map<S32, EECPMilitaryAidPackage *> &packages)
{
    mPackages.clear();
    mTaken.clear();

    std::map<S32, EECPMilitaryAidPackage *>::iterator at;
    EECPMilitaryAidPackage *package;

    for (at = packages.begin(); at != packages.end(); ++at) {
        package = (*at).second;

        if (package != NULL) {
            mPackages.push_back(package);
            for (S32 i = package->FUN_0040dd91() - 1; i >= 0; i--)
                mTaken.insert(package->mGroups[i]);
        }
    }
}

bool EECPUGatherBuildingUnitsCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL && unitClass->Slot54() && !unitClass->mIsInSet9) {
        mQueued += queued->mCount;
        result = true;
    }
    return result;
}

bool EECPUGatherBuildingUnitsCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL && unit->mClass->Slot54() && unit->mHitPoints > 0 && !unit->mClass->mIsInSet9
        && !IS_FARM(unit->mClass->mIndex)) {
        mCount++;
        result = true;
    }
    return result;
}

bool EECPUGatherBuildingUnitsCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL && unitClass->Slot54() && !unitClass->mIsInSet9) {
        mCount += units->size();
        result = true;
    }
    return result;
}

bool EECPUGatherCitizenUnits::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL && unit->mClass->GetIsCitizen()) {
        mCount++;
        result = true;
        mUnits.push_back((EEComplexUnit *&)unit);
    }
    return result;
}

bool EECPUGatherCitizenUnits::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL && unitClass->GetIsCitizen()) {
        mCount += units->size();
        mUnits.insert(mUnits.end(), units->begin(), units->end());
        result = true;
    }
    return result;
}

bool EECPUGatherNavalUnitsCount::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL && unitClass->mTerrain & kUnitOnWater && !unitClass->FUN_00404b37() && !unitClass->GetIsCitizen()) {
        mQueued += queued->mCount;
        result = true;
    }
    return result;
}

bool EECPUGatherNavalUnitsCount::FUN_0042dd24(EEUnit *unit)
{
    bool result = false;

    if (unit != NULL && unit->mClass->mTerrain & kUnitOnWater && !unit->mClass->FUN_00404b37()
        && !((EEComplexUnit *)unit)->mUnknown347) {
        mCount++;
        result = true;
    }
    return result;
}

bool EECPUGatherNavalUnitsCount::FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
{
    bool result = false;

    if (unitClass != NULL && units != NULL && unitClass->mTerrain & kUnitOnWater && !unitClass->FUN_00404b37()
        && !unitClass->GetIsCitizen()) {
        mCount += units->size();
        result = true;
    }
    return result;
}

bool EEAIFOGatherAllDeathMatchDefenseBuildUpUnits::FUN_0042d99d(EEUnitClass *unitClass) const
{
    bool result = false;

    if (unitClass->mEpoch <= mPlayer->GetTechTree()->GetCurrentEpoch() && unitClass->mSpeed != 0.0f && unitClass->mField_2ec) {
        EETechTreeNode *node = mPlayer->GetTechTree()->FUN_004019a1(unitClass->GetTech());

        if (node != NULL && !node->FUN_005be74a() && !node->mIsObsoleteInEditor) {
            EEUnitClass *building = EEUnitClass::DAT_009418a0[node->FUN_0042e31f(0)];

            if (building != NULL) {
                EETechTreeNode *maker = mPlayer->GetTechTree()->FUN_004019a1(building->GetTech());

                if (maker != NULL) {
                    bool canMake = true;

                    if (maker->FUN_005be74a() || node->mIsObsoleteInEditor) {
                        EECPUnitManager *units = mPlayer->mCivilization->mUnits;
                        std::deque<EEComplexUnit *> *buildings = units->FUN_0048f8af(node->FUN_0042e31f(0));

                        canMake = buildings != NULL && buildings->size() > 0;
                    }
                    result = canMake && unitClass->mClassType == kClassLand && unitClass->mFamily != 22 && !unitClass->mUnknown61f
                        && !unitClass->mIsProjectile && !unitClass->mIsInSet81
                        && unitClass->FUN_00622017(kStateInitialAttackState) != NULL;

                    if (result) {
                        switch (unitClass->mField_224) {
                        case kFamily3:
                        case kFamily10:
                        case kFamily13:
                        case kFamily16:
                        case kFamily20:
                        case kFamily28:
                        case kFamily30:
                            result = false;
                            break;
                        default:
                            if (mPlayer->mDifficulty == kDifficultyEasy)
                                result = mPlayer->mMilitaryBuildingsMinDeathmatchEasy != 0;
                            else if (mPlayer->mDifficulty == kDifficultyMedium)
                                result = mPlayer->mMilitaryBuildingsMinDeathmatchMedium != 0;
                            else if (mPlayer->mDifficulty == kDifficultyHard)
                                result = mPlayer->mMilitaryBuildingsMinDeathmatchHard != 0;
                            else
                                result = false;
                            break;
                        }
                    }
                }
            } else {
                node->FUN_0042e31f(0);
            }
        }
    }
    return result;
}

EEAIFOUnitsToKillForNavalMaintenance::EEAIFOUnitsToKillForNavalMaintenance(EEComputerPlayer *player)
{
    mPopulation = -1;
    mCitizens = 0;
    mTransports = 0;
    mSoldiers = 0;
    mPlayer = player;
    mCitizens = FUN_0042d0de(player);
}

bool EEAIFOUnitsToKillForNavalMaintenance::FUN_0042cf5e(EEComplexUnit *unit)
{
    return unit->mHitPoints > 0 && unit->mUnknown347 && !(unit->mClass->mTerrain & kUnitOnWater)
        && unit->mClass->FUN_00605692() > 0 && unit->mUnknown2d8 != 0 && (!unit->mUnknown347 || mCitizens > 0);
}

S32 EEAIFOUnitsToKillForNavalMaintenance::FUN_0042cfb5(EEComplexUnit *unit)
{
    return unit->mUnknown347 ? FUN_0042ce80(unit) : FUN_0042cd06(unit);
}

EECPDefenseCommander::EECPDefenseCommander(EEComputerPlayer *player)
{
    S32 most = player->mDefenseReplenishDelayMax;
    S32 least = player->mDefenseReplenishDelayMin;
    U32 delay = gPhysicsThread->FUN_005531c2(least, most) * kMinute;

    mPlayer = player;
    mNextUpdate = (player->mPlayerNumber + 5) * 1000;
    mUnknown3c = mNextUpdate + delay;
    mIsActive = false;
    mAttackCommander = NULL;
    mNextShips = 0;
    mNextCitizens = 0;
#ifdef PORT
    mConquest48 = 0;
    mConquest4c = 0;
#endif
}

EECPDefenseCommander::~EECPDefenseCommander()
{
    FUN_004755df();
}

void EECPDefenseCommander::FUN_0047462a()
{
    EECPAGTask task;
    EEPlayer *enemy = mAttackCommander->mIntelligence->FUN_0047d99a(mPlayer);

    if (enemy != NULL) {
        task.mPlayer = EEWorld::DAT_00918300.GetPlayer(enemy->mPlayerNumber);
        if (FUN_00475fe1() > 0) {
            task.mUnknown30 = false;
            task.mUnknown28 = 1;
            task.mUnknown2c = 1;

            EECPAttackGroup *group = mAttackCommander->FUN_00450f36(task, 1);

            if (group != NULL)
                for (S32 i = group->FUN_0040dd91() - 1; i >= 0; i--)
                    group->mSubGroups[i]->mRole = kRoleDefense;
        }
    }
}

bool EECPDefenseCommander::FUN_004746ad(EEPlayer *player, S32 number, bool isNew)
{
    bool result = false;
    EECPMilitaryAidPackage *package = NULL;
    U32 enemy = 0;
    EETown *town = player->FUN_0055706e(number);

    if (town != NULL) {
        std::map<S32, EECPMilitaryAidPackage *>::iterator at = mGroups.find(number);

        if (at == mGroups.end()) {
            result = false;
            package = new EECPMilitaryAidPackage(mPlayer);
            package->mTown = number;
            package->mTile = town->mHull.GetCenter();
            KEPT need = FUN_0047a686(town, enemy);

            package->mNeed = need;
            package->mPlayer = player;
            if (enemy == 0) {
                EEPlayer *other = mAttackCommander->mIntelligence->FUN_0047d99a(player);

                if (other != NULL)
                    enemy = other->mPlayerNumber;
            }
            if (enemy != 0) {
                package->mEnemy = enemy;
                result = FUN_004777ea(package, isNew);
            }
            if (player->mHumanPlayer != NULL)
                package->mNextGroup = 0;
            if (result)
                mGroups.insert(std::make_pair(package->mTown, package));
            else
                delete package;
        } else {
            result = FUN_004777ea((*at).second, isNew);
        }
    }
    return result;
}

void EECPDefenseCommander::FUN_004747c6()
{
    EECPIntelligence *intelligence = mPlayer->mCombatManager->mIntelligence;

    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

        if (player != NULL) {
            EECPIntelligencePlayerFile *file = intelligence->FUN_0044471f(player);

            if (file != NULL)
                file->FUN_0047cbcc(mPlayer, file->FUN_0040dd91() == 0, true);
        }
    }
}

// The one that's as strong as what comes, or the nearest one when nothing does
bool EECPDefenseCommander::FUN_00474835(std::vector<EECPAttackSubGroup *> &groups, EECPMilitaryAidPackage *package)
{
    std::map<U2DPoint<S32>, EECPThreat> threats;
    std::map<U2DPoint<S32>, EECPThreat>::iterator at;
    std::vector<EECPThreat> strongest;
    U2DPoint<S32> tile;
    EECPILocation place;
    EECPAGTask task;
    EECPAttackSubGroup *best = NULL;
    S32 leastDifference = 0;
    S32 leastDistance = 0;
    S32 open = 0;
    bool result = false;

    if (groups.size() > 0 && package->mPlayer != NULL) {
        EETown *town = package->mPlayer->FUN_0055706e(package->mTown);

        if (town != NULL) {
            FUN_00475270(package->mPlayer, package->mTown, threats, strongest);
            for (at = threats.begin(); at != threats.end(); ++at)
#ifdef PORT
                if (IsFixed(kFixDefendersAreAsManyAsNeeded))
                    open += (*at).second.mAttack - (*at).second.mDefense;
                else
#endif
                open = (*at).second.mAttack - (*at).second.mDefense;
            for (S32 i = groups.size() - 1; i >= 0; i--) {
                EECPAttackSubGroup *group = groups[i];

                if (group->mKind == kSubGroupLand) {
                    if (open > 0) {
                        if (best == NULL) {
                            best = group;
                            leastDifference = UMAbs(open - group->mStats.mWorth);
                        } else {
                            S32 difference = UMAbs(open - group->mStats.mWorth);

                            if (difference < leastDifference) {
                                best = group;
                                leastDifference = difference;
                            }
                        }
                    } else {
                        group->FUN_0045a524(tile, true, false);
                        if (best == NULL) {
                            best = group;
                            leastDistance = tile.DistanceToSquared(town->mHull.GetCenter());
                        } else {
                            S32 distance = tile.DistanceToSquared(town->mHull.GetCenter());

                            if (distance < leastDistance) {
                                best = group;
                                leastDistance = distance;
                            }
                        }
                    }
                }
            }
            if (best != NULL) {
                result = true;
                place.mArea = town->mID;
                place.mKind = kAreaTown;
                place.mPlayer = town->mPlayer->mPlayerNumber;
                place.FUN_0047c879();
                if (place.FUN_0044e547()) {
                    task.mLocation = place;
                    task.mUnknown28 = 1;
                    task.mUnknown2c = 2;
                    task.mUnknown30 = true;
                }
                best->mRole = 3;
                package->mGroups.push_back(best->GetNumber());
            }
        }
    }
    return result;
}

void EECPDefenseCommander::FUN_00474a6f()
{
    EEAIFOGatherAllDeathMatchDefenseBuildUpUnits screener(mPlayer);
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    std::map<U32, std::vector<U32> *> buildable;
    std::map<U32, std::vector<U32> *>::iterator at;
    std::vector<U32> classes;
    std::vector<U32> units;
    EECPAGTask task;

    if (mPlayer->FUN_00556ebc(0) == 0)
        mPlayer->FUN_0042f7a5();
    mPlayer->FUN_00556ebc(0);
    mAttackCommander->mPlayer->FUN_00430205(buildable, screener);
    if (buildable.size() > 0) {
        for (at = buildable.begin(); at != buildable.end(); ++at)
            classes.insert(classes.end(), (*at).second->begin(), (*at).second->end());
        if (classes.size() > 0) {
            U32 unitClass = classes[gPhysicsThread->FUN_004605b6(classes)];
            S32 count = FUN_00475fe1();

            if (count >= kDeathmatchMost)
                count = kDeathmatchMost;
            if (count > 0) {
                strategy.FUN_00473ca7();
                strategy.mUsesFavorites = false;
                strategy.mSize = count;
                strategy.mLeft = count;
                strategy.mKind = kStrategyDeathmatchDefense;
                requirement.mUnitClass = unitClass;
                requirement.mKind = kUnitsSpecified;
                requirement.mLeft = count;
                requirement.mCount = count;
                strategy.mRequirements.push_back(requirement);
                task.mPlayer = mPlayer->GetCombatManager()->mIntelligence->FUN_0047d99a(mPlayer);
                task.mUnknown30 = false;
                mAttackCommander->FUN_0045106c(task, strategy, units);
            }
        }
    }
    for (at = buildable.begin(); at != buildable.end(); ++at)
        delete (*at).second;
}

void EECPDefenseCommander::FUN_00474cc8(U32 time)
{
    EECPMilitaryAidPackage package(mPlayer);
    std::vector<EETown *> towns;

    if (FUN_00475fe1() > 0) {
        KEPT chance = gPhysicsThread->FUN_004446a5();
        KEPT share = mPlayer->mTownGuardShare;

        if (chance < share) {
            S32 number = FUN_004761b8(mPlayer, package, 0);

            if (number != 0) {
                if (package.mNeed > 0.0f) {
                    FUN_004746ad(mPlayer, number, true);
                } else {
                    towns = mPlayer->mTowns;
                    if (towns.size() > 0) {
                        std::sort(towns.begin(), towns.end(), TownWorthMoreThan());
                        if (towns.size() > 3)
                            towns.erase(towns.begin() + 3, towns.end());
                        if (gPhysicsThread->mRandom.Generate() <= 0.25f)
                            FUN_004789ac(towns.begin(), towns.end());
                        FUN_004746ad(mPlayer, towns.front()->mNumber, true);
                    }
                }
            }
        } else {
            FUN_0047462a();
        }
    }
    FUN_004775f3(time);
}

void EECPDefenseCommander::FUN_00474e82(EEPlayer *player, bool isGone)
{
}

void EECPDefenseCommander::FUN_00474e85()
{
    std::vector<EEPlayer *> allies(mPlayer->mAllies);
    EECPMilitaryAidPackage package(mPlayer);

    FUN_0040cfc7(allies, SHUFFLE_SEED());
    for (S32 i = allies.size() - 1; i >= 0; i--) {
        if (allies[i] != mPlayer) {
            EEPlayer *ally = allies[i];
            S32 number = FUN_004761b8(ally, package, 0);
            float need = package.mNeed;
            std::map<S32, EECPMilitaryAidPackage *>::iterator at;


            if (number == 0)
                for (S32 j = ally->mTowns.size() - 1; j >= 0; j--)
                    if (ally->mTowns[j] != NULL && ally->mTowns[j]->mTiles.Size() > 2) {
                        at = mGroups.find(ally->mTowns[j]->GetNumber());
                        if (at == mGroups.end()) {
                            number = ally->mTowns[j]->mNumber;
                            break;
                        }
                    }
            if (number == 0)
                continue;
            at = mGroups.find(number);
            if (at == mGroups.end()
                && (mPlayer->mUnknownc48 < need || (ally != mPlayer && !mPlayer->mIsEnemy[ally->mPlayerNumber]))
                && FUN_00475fe1() > 0) {
                EECPMilitaryAidPackage *aid = new EECPMilitaryAidPackage(mPlayer);

                *aid = package;
                aid->mPlayer = ally;
                if (FUN_004777ea(aid, false)) {
                    if (ally->mHumanPlayer != NULL)
                        aid->mNextGroup = 0;
                    mGroups.insert(std::make_pair(aid->mTown, aid));
                } else {
                    delete aid;
                }
                break;
            }
        }
    }
}

void EECPDefenseCommander::FUN_00475120()
{
    SPEND(16, mPlayer->mTowns.size());
    EECPUGatherBuildingUnitsCount counter(mPlayer, true, false, true);

    if (mNextCitizens == 0)
        mNextCitizens = mPlayer->mInitialAttackDelayMax * kMinute;
    if (mPlayer->mHasAttacked && mNextCitizens <= gPhysicsThread->mTime) {
        mPlayer->mCivilization->mUnits->FUN_0048f18f(counter);
        mNextCitizens = gPhysicsThread->mTime + 80000;
        if (counter.GetTotal() < mPlayer->mLastAttackBuildings) {
            EEPlayer *enemy = mPlayer->GetCombatManager()->mIntelligence->FUN_0047d99a(mPlayer);

            if (enemy != NULL && enemy->mPlayerNumber != 0) {
                FUN_0047562c(enemy);
                mNextCitizens = gPhysicsThread->mTime + 300000;
            }
        }
    }
}

void EECPDefenseCommander::FUN_004751f1()
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;

    for (S32 i = mPlayer->mTowns.size() - 1; i >= 0; i--) {
        at = mGroups.find(mPlayer->mTowns[i]->GetNumber());

        if (at == mGroups.end())
            FUN_004746ad(mPlayer, mPlayer->mTowns[i]->mNumber, false);
    }
}

void EECPDefenseCommander::FUN_00475270(EEPlayer *player, S32 number, std::map<U2DPoint<S32>, EECPThreat> &threats,
                                        std::vector<EECPThreat> &strongest)
{
    std::map<U2DPoint<S32>, EECPThreat>::iterator at;
    EETown *town = player->FUN_0055706e(number);
    U32 enemy = 0;

    if (town != NULL) {
        FUN_004759ce(town, enemy, threats, true);
        if (threats.size() > 0) {
            strongest.reserve(threats.size());
            for (at = threats.begin(); at != threats.end(); ++at)
                strongest.push_back((*at).second);
            std::sort(strongest.begin(), strongest.end(), ThreatAttackMore());
            if ((S32)strongest.size() > 3)
                strongest.erase(strongest.begin() + 3, strongest.end());
            std::sort(strongest.begin(), strongest.end(), ThreatOpenMore());
        }
    }
}

bool EECPDefenseCommander::FUN_004753a9(EECPMilitaryAidPackage *package)
{
    std::vector<U32> units;
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    EECPAGTask task;
    EECPILocation place;
    U2DPoint<S32> nearest;
    bool result = false;

    if (package->mEnemy != 0) {
        task.mPlayer = EEWorld::DAT_00918300.GetPlayer(package->mEnemy);

        EETown *town = package->mPlayer->FUN_0055706e(package->mTown);

        if (town != NULL) {
            EETown *own;

            if (town->mPlayer != mPlayer)
                own = mPlayer->FUN_0055691a(town->mHull.GetCenter(), nearest);
            else
                own = town;
            if (FUN_00475fe1() > 0) {
                place.mArea = town->mID;
                place.mKind = kAreaTown;
                place.mPlayer = town->mPlayer->mPlayerNumber;
                place.FUN_0047c879();
                if (place.FUN_0044e547()) {
                    task.mLocation = place;
                    task.mUnknown28 = 1;
                    task.mUnknown2c = 2;
                    task.mUnknown30 = true;
                    strategy.FUN_00473ca7();
                    strategy.mUsesFavorites = true;
                    strategy.mKind = kStrategyDefense;
                    requirement.Clear();
                    requirement.mKind = kUnitsSpecial;
                    strategy.mRequirements.push_back(requirement);
                    requirement.Clear();
                    requirement.mKind = kUnitsCounter;
                    strategy.mRequirements.push_back(requirement);
                    if (own != NULL)
                        strategy.mUnknown20 = own->mNumber;
                    else
                        strategy.mUnknown24 = town->mArea;

                    EECPAttackGroup *group = mAttackCommander->FUN_0045106c(task, strategy, units);

                    if (group != NULL) {
                        result = true;
                        for (S32 i = group->FUN_0040dd91() - 1; i >= 0; i--) {
                            group->mSubGroups[i]->mRole = 3;
                            package->mGroups.push_back((S32)group->mSubGroups[i]->mNumber);
                        }
                    }
                }
            }
        }
    }
    return result;
}

void EECPDefenseCommander::FUN_004755df()
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;

    for (at = mGroups.begin(); at != mGroups.end(); ++at) {
        (*at).second->FUN_00481248();
        delete (*at).second;
    }
    mGroups.clear();
}

void EECPDefenseCommander::FUN_0047562c(EEPlayer *player)
{
    EECPUGatherCitizenUnits citizens(mPlayer);

    if (player != mPlayer && mPlayer->mIsEnemy[player->mPlayerNumber] && player != NULL && !player->mUnknown467
        && !mPlayer->mUnknown467) {
        EEComplexUnit *target = mPlayer->mCombatManager->FUN_00470ff5(player);

        if (target != NULL) {
            mPlayer->mCombatManager->FUN_00472427(target);
            mPlayer->mCivilization->mUnits->FUN_0048f18f(citizens);
            if (citizens.mUnits.size() > 0) {
#ifdef PORT
                // with Bundeswehr they become soldiers on the way
                S32 soldier = 0;
                for (size_t i = 0; i < citizens.mUnits.size() && soldier == 0; i++)
                    soldier = GetCitizensSoldier(citizens.mUnits[i]);
                for (S32 i = (S32)citizens.mUnits.size() - 1; i >= 0 && soldier != 0; i--) {
                    EEComplexUnit *citizen = citizens.mUnits[i];

                    if (citizen->mHitPoints > 0 && citizen->mTileX != kNowhere && !citizen->mUnknown33b
                        && mPlayer->FUN_0055574d(soldier, citizen->mClass->mIndex, 1, true, 3, NULL)) {
                        citizen->FUN_005efcf0(kStateIdle);
                        citizen->mClass->FUN_0061ad41(citizen);
                        citizen->FUN_005e8908(soldier, true);
                    }
                }
#endif
                EEUGLocation *goal = new EEUGLocation(target->GetTileX() + 0.5f, target->GetTileY() + 0.5f, 0.0f, true, false, false, 0.0f,
                                                      false, 0);

                for (S32 i = citizens.mUnits.size() - 1; i >= 0; i--)
                    if (citizens.mUnits[i]->mHitPoints > 0 && citizens.mUnits[i]->mTileX != kNowhere
                        && !citizens.mUnits[i]->mUnknown33b) {
                        if (citizens.mUnits[i]->mUpgrade->mAttack > 0.0f) {
                            citizens.mUnits[i]->FUN_005f05bd(goal->FUN_0060a9cf(), false, 0);
                            citizens.mUnits[i]->FUN_005efcf0(kStatePrepareToMove);
                            citizens.mUnits[i]->mClass->FUN_0061ad41(citizens.mUnits[i]);
                        } else {
                            (*(citizens.mUnits.begin() + i))->FUN_005f05bd(
                                new EEUGLocation(target->GetTileX() + 0.5f, target->GetTileY() + 0.5f, 0.0f, false, true, false, 0.0f,
                                                 false, 0),
                                false, 0);
                            (*(citizens.mUnits.begin() + i))->FUN_005efcf0(kStatePrepareToMove);
                            (*(citizens.mUnits.begin() + i))->mClass->FUN_0061ad41((*(citizens.mUnits.begin() + i)));
                        }
                    }
                delete goal;
            }
        }
    }
}

void EECPDefenseCommander::FUN_00475938(const EECPUSGatherUnitsFromDefendingGroups &screener,
                                        std::vector<EEComplexUnit *> &units)
{
    std::vector<EEComplexUnit *> all;

    mPlayer->mCombatManager->FUN_00470151(all);
    units.reserve(all.size());
    for (S32 i = all.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = all[i];

        if (screener.FUN_00495a59(unit))
            units.push_back(all[i]);
    }
}

// The enemies near enough count, and the player's own soldiers against them.
KEPT EECPDefenseCommander::FUN_004759ce(EETown *town, U32 &enemy, std::map<U2DPoint<S32>, EECPThreat> &threats,
                                         bool withThreats)
{
    std::vector<std::pair<EEPlayer *, U32> > enemies;
    std::map<U2DPoint<S32>, EECPThreat>::iterator at;
    EECPThreat threat;
    float result = 0.0f;
    EEPlayer *player = town->mPlayer;
    U2DPoint<S32> nearest;
    S32 danger = 0;
    float range;
    S32 i;
    S32 j;

    switch (mPlayer->mDifficulty) {
    case kDifficultyEasy:
        if (player->Slot74() == true)
            range = kFar;
        else
            range = kNear;
        break;
    case kDifficultyMedium:
        range = kMediumFar;
        break;
    case kDifficultyHard:
        range = kFar;
        break;
    default:
        range = kFar;
        break;
    }
    enemy = 0;
    threat.mPlayer = player->mPlayerNumber;
    for (i = EEWorld::DAT_00918300.mPlayerCount - 1; i > 0; i--) {
        EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);

        if (other != player && player->mIsEnemy[other->mPlayerNumber])
            enemies.push_back(std::make_pair(other, 0));
    }
    for (i = enemies.size() - 1; i >= 0; i--) {
        EECPIntelligencePlayerFile *file = mPlayer->GetCombatManager()->mIntelligence->FUN_0044471f(enemies[i].first);

        if (file != NULL) {
            std::vector<EECPIArmy *> &armies = file->mArmies;

            j = armies.size();
            while (--j >= 0) {
                EECPIArmy *army = armies[j];

                enemies[i].second += army->mPower;
                if (army->mPower > 0) {
                    if (!town->mHull.FUN_0040dda4(army->mHull.GetCenter())) {
                        nearest = town->mHull.GetClosestPoint(army->mHull.GetCenter());

                        KEPT distance = nearest.FUN_0041210d(army->mHull.GetCenter());

                        if (distance < range) {
                            U32 power = army->mPower;
                            S32 more = distance / range * power;
#ifdef PORT
                            if (IsFixed(kFixTownsThreatsAreWeighed))
                                more = (1.0f - distance / range) * power;
#endif

                            danger += more + power;
                            if (withThreats) {
                                nearest = town->mHull.GetClosestVertex(nearest);
                                at = threats.find(nearest);
                                if (at != threats.end()) {
                                    (*at).second.mAttack += more;
                                } else {
#ifdef PORT
                                    if (IsFixed(kFixTownsThreatsAreWeighed))
                                        threat.mAttack = threat.mDefense = 0;
#endif
                                    threat.mTile = nearest;
                                    threat.mAttack = more;
                                    threats.insert(std::make_pair(nearest, threat));
                                }
                            }
                        }
                    } else {
                        danger += (S32)(army->mPower * 2.0f);
                        if (withThreats) {
#ifdef PORT
                            // the army's, not what was nearest to the one before
                            if (IsFixed(kFixTownsThreatsAreWeighed))
                                nearest = army->mHull.GetCenter();
#endif
                            nearest = town->mHull.GetClosestVertex(nearest);
                            at = threats.find(nearest);
                            if (at != threats.end()) {
                                (*at).second.mAttack += (S32)(army->mPower * 1.5f);
                            } else {
#ifdef PORT
                                if (IsFixed(kFixTownsThreatsAreWeighed))
                                    threat.mAttack = threat.mDefense = 0;
#endif
                                threat.mAttack = army->mPower * 1.5f;
                                threat.mTile = nearest;
                                threats.insert(std::make_pair(nearest, threat));
                            }
                        }
                    }
                }
            }
        }
    }

    EECPIntelligencePlayerFile *own = mPlayer->GetCombatManager()->mIntelligence->FUN_0044471f(town->mPlayer);

    if (own != NULL) {
        std::vector<EECPIArmy *> &armies = own->mArmies;

        j = own->FUN_0040dd91();
        while (--j >= 0) {
            EECPIArmy *army = armies[j];

            if (army->mPower > 0) {
                if (!town->mHull.FUN_0040dda4(army->mHull.GetCenter())) {
                    nearest = town->mHull.GetClosestPoint(army->mHull.GetCenter());

                    KEPT distance = nearest.FUN_0041210d(army->mHull.GetCenter());

                    if (distance < kNear) {
                        KEPT part = distance * (float)(1.0f / kNear);
                        S32 less = part * army->mPower;
#ifdef PORT
                        if (IsFixed(kFixTownsThreatsAreWeighed))
                            less = (1.0f - part) * army->mPower;
#endif

                        danger -= less;
                        if (withThreats) {
                            nearest = town->mHull.GetClosestVertex(nearest);
                            at = threats.find(nearest);
                            if (at != threats.end()) {
                                (*at).second.mDefense += less;
                            } else {
#ifdef PORT
                                if (IsFixed(kFixTownsThreatsAreWeighed))
                                    threat.mAttack = threat.mDefense = 0;
#endif
                                threat.mTile = nearest;
                                threat.mDefense = less;
                                threats.insert(std::make_pair(nearest, threat));
                            }
                        }
                    }
                } else {
                    danger -= army->mPower;
                }
            }
        }
    }
    if (danger <= 0) {
        result = 0.0f;
    } else {
        own = mPlayer->GetCombatManager()->mIntelligence->FUN_0044471f(town->mPlayer);
        if (own != NULL) {
            U32 power = own->GetPower();

            if (power > 0) {
                result = (KEPT)danger / power;
                if (result >= 1.0f)
                    result = 1.0f;
            } else {
                result = 1.0f;
            }
        }
    }
    if (enemies.size() > 0) {
        std::sort(enemies.begin(), enemies.end(), EnemyStronger());
        enemy = enemies.front().first->mPlayerNumber;
        if (withThreats)
            for (at = threats.begin(); at != threats.end(); ++at)
                (*at).second.mEnemy = enemy;
    }
    return result;
}

S32 EECPDefenseCommander::FUN_00475fe1()
{
    std::vector<EECPAttackSubGroup *> groups;
    SPEND(16, groups.size());
    EECPDefenseScreen screen(0, true, true);
    float share = mPlayer->mDefensiveUnitCap;
    S32 most = mPlayer->mCombatManager->FUN_0047051f();
    S32 count = 0;

    screen.mKinds.insert(kSubGroupLand);
    screen.mKinds.insert(kSubGroupAir);
    screen.mKinds.insert(kSubGroupHelicopter);
    screen.mKinds.insert(kSubGroupSea);
    screen.mKinds.insert(kSubGroupSubmarine);
    mAttackCommander->FUN_00478c09(groups, screen);
    for (S32 i = groups.size() - 1; i >= 0; i--) {
        if (groups[i]->mUnknown188 == NULL) {
            for (S32 j = groups[i]->FUN_00409870() - 1; j >= 0; j--)
                count += groups[i]->FUN_00409883(j)->GetClass()->FUN_00605692();
        } else {
            count += groups[i]->mUnknown188->FUN_00481c10();
        }
    }
    if (most > 0) {
        KEPT part = (KEPT)count / (KEPT)most;

        if (part < share)
            count = (share - part) * most;
        else
            count = 0;
    }
    return count;
}

S32 EECPDefenseCommander::FUN_004761b8(EEPlayer *player, EECPMilitaryAidPackage &package, U16 area)
{
    std::vector<EETown *> towns;
    std::vector<EETown *> free;
    float most = 0.0f;
    float need;
    EETown *town = NULL;
    EETown *best = NULL;
    S32 result = 0;
    U32 enemy = 0;
    std::vector<EETown *> unused;

    package.mNeed = 0.0f;
    package.mTown = 0;
    package.mTile = U2DPoint<S32>();
    player->FUN_00478c6e(TownOnContinent(area), towns);
    if (towns.size() > 0)
        std::sort(towns.begin(), towns.end(), TownWorthMoreThan());
    for (S32 i = towns.size() - 1; i >= 0; i--) {
        town = towns[i];
        if (town != NULL) {
            std::map<S32, EECPMilitaryAidPackage *>::iterator at = mGroups.find(town->GetNumber());
            if (at == mGroups.end()) {
                {
                    std::map<U2DPoint<S32>, EECPThreat> threats;

                    need = FUN_004759ce(town, enemy, threats, false);
                }
                if (player != mPlayer && !mPlayer->mIsEnemy[player->mPlayerNumber])
                    free.push_back(town);
            } else {
                need = (*at).second->mNeed;
            }
            if (need > most) {
                best = town;
                most = need;
            }
        } else {
#ifdef PORT                                     // there is nothing to weigh
            continue;
#endif
            std::map<U2DPoint<S32>, EECPThreat> threats;

            best = town;
            most = FUN_004759ce(best, enemy, threats, false);
        }
    }
    if (best != NULL) {
        if (most < 0.0f)
            most = 0.0f;
        result = best->mNumber;
        package.mNeed = most;
        package.mTown = result;
        package.mTile = best->mHull.GetCenter();
        package.mEnemy = enemy;
    } else if (free.size() > 0) {
        result = free.front()->mNumber;
        package.mNeed = 0.0f;
        package.mTown = result;
        package.mTile = free.front()->mHull.GetCenter();
        package.mEnemy = enemy;
    }
    return result;
}

void EECPDefenseCommander::FUN_00476428(U32 time)
{
    U32 pause = kPauseIdle;

    if (mAttackCommander->mPlayer->mDefends && mIsActive) {
        FUN_004747c6();
        pause = FUN_0047793a(time);
        FUN_004751f1();
        FUN_00474e85();
        if (time >= mUnknown3c)
            FUN_00474cc8(time);
        FUN_00475120();
        FUN_004779fa(time);
#ifdef PORT
        if (IsConquest()) {
            KeepSpaceShips(time);
            KeepBatteries(time);
        }
#endif
    }
    mNextUpdate = time + pause;
}

S32 EECPDefenseCommander::FUN_0047648f(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 count;
    U32 i;
    bool isUsed;
    EECPMilitaryAidPackage *package;
    U32 number;

    mLoaded.clear();
    FUN_004755df();
    if (major == 0 && minor < 0xd0) {
        result = file.Read(mNextUpdate);
        if (result == keseOK)
            result = file.Read(mIsActive);
        count = 0;
        result = file.Read(count);
        for (i = 0; i < count; i++) {
            isUsed = false;
            package = NULL;

            if (result == keseOK) {
                result = file.Read(isUsed);
                if (isUsed) {
                    package = new EECPMilitaryAidPackage(mPlayer);
                    package->FUN_00480d08(major, minor, file);
                    mLoaded.push_back(package);
                }
            }
        }
        if (result == keseOK)
            result = file.Read(mUnknown3c);
        count = 0;
        result = file.Read(count);
        mFreed.resize(count, 0);
        for (i = 0; i < count; i++) {
            number = 0;
            if (result == keseOK)
                result = file.Read(number);
            mFreed[i] = number;
        }
    } else {
        result = file.Read(mNextUpdate);
        if (result == keseOK)
            result = file.Read(mIsActive);
        count = 0;
        result = file.Read(count);
        for (i = 0; i < count; i++) {
            isUsed = false;
            package = NULL;

            if (result == keseOK) {
                result = file.Read(isUsed);
                if (isUsed) {
                    package = new EECPMilitaryAidPackage(mPlayer);
                    package->FUN_00480d08(major, minor, file);
                    mLoaded.push_back(package);
                }
            }
        }
        if (result == keseOK)
            result = file.Read(mUnknown3c);
        count = 0;
        result = file.Read(count);
        mFreed.resize(count, 0);
        for (i = 0; i < count; i++) {
            number = 0;
            if (result == keseOK)
                result = file.Read(number);
            mFreed[i] = number;
        }
        if (result == keseOK)
            result = file.Read(mNextShips);
    }
#ifdef PORT
    if (result == keseOK && IsConquestFile(major, minor)) {
        result = file.Read(mConquest48);
        if (result == keseOK)
            result = file.Read(mConquest4c);
    }
#endif
    return result;
}

S32 EECPDefenseCommander::FUN_004766d8(U32 major, U32 minor)
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;
    std::vector<EECPMilitaryAidPackage *> done;
    S32 i;
    S32 j;

    for (i = mLoaded.size() - 1; i >= 0; i--) {
        mLoaded[i]->FUN_00481200(major, minor);
        if (mLoaded[i]->mTown != 0) {
            at = mGroups.find(mLoaded[i]->GetTown());
            if (at == mGroups.end()) {
                mGroups.insert(std::make_pair(mLoaded[i]->mTown, mLoaded[i]));
            } else {
                for (j = mLoaded[i]->mGroups.size() - 1; j >= 0; j--)
                    (*at).second->mGroups.push_back(mLoaded[i]->GetGroup(j));
                done.push_back(mLoaded[i]);
            }
        } else {
            mFreed.insert(mFreed.end(), mLoaded[i]->GetGroupsBegin(), mLoaded[i]->GetGroupsEnd());
            done.push_back(mLoaded[i]);
        }
    }
    for (i = mFreed.size() - 1; i >= 0; i--) {
        EECPAttackSubGroup *group = mAttackCommander->FUN_004512f3(mFreed[i]);

        if (group != NULL) {
            group->mTask.mUnknown2c = 1;
            group->mTask.mUnknown30 = false;
        }
    }
    for (i = done.size() - 1; i >= 0; i--)
        delete done[i];
    done.clear();
    mLoaded.clear();
    mFreed.clear();
    return 0;
}

// (our name) chance has it that something there is guarded: a forest, a
// chokepoint, one of the towns or the middle of the continent
bool EECPDefenseCommander::FUN_004769f7(EECPAttackSubGroup *group, EECPAGTask &task, bool isGuard)
{
    std::multimap<S32, EEAIChokePoint *> byDistance;
    std::multimap<S32, EEAIChokePoint *>::iterator at;
    std::vector<EEAIChokePoint *> chokePoints;
    std::vector<U16> hillNumbers;
    std::vector<U16> continentNumbers;
    std::vector<U16> forestNumbers;
    std::vector<EEAIForest *> forests;
    std::vector<EEAIContinent *> continents;
    std::vector<EEAIHill *> hills;
    std::vector<EETown *> unused;
    EECPMilitaryAidPackage package(mPlayer);
    EECPILocation place;
    EECPILocation from;
    U2DPoint<S32> nearest;
    bool onLand = true;
    bool onWater = true;
#ifdef PORT
    bool inSpace = false;
#endif
    bool isDone = false;
    S32 i;
    float chance = gPhysicsThread->FUN_004446a5();
    bool isAnywhere = group->SlotB0() > chance;
    U16 number = group->FUN_0045c5f0();

    group->FUN_0044e7cb(from);
    task.mUnknown30 = false;
    if (mAttackCommander->mPlayer->mCombatManager->mDefenseTasks.size() > 0) {
        chance = 0.9f > mAttackCommander->mPlayer->mCombatManager->mDefenseTasks.size() * 0.05f + 0.5f
            ? 0.9f
            : mAttackCommander->mPlayer->mCombatManager->mDefenseTasks.size() * 0.05f + 0.5f;
        switch (group->mKind) {
        case kSubGroupLand:
            onWater = false;
            break;
        case kSubGroupSea:
        case kSubGroupSeaTransport:
        case kSubGroupSubmarine:
            onLand = false;
            break;
#ifdef PORT
        case kSubGroupSpace:
        case kSubGroupSpaceTransport:
            onLand = onWater = false;
            inSpace = true;
            break;
#endif
        }
#ifdef PORT
        {
            chance = mAttackCommander->mPlayer->mCombatManager->mDefenseTasks.size() * 0.05f + 0.5f;
            if (chance > 0.9f)
                chance = 0.9f;
        }
#endif
        if (gPhysicsThread->FUN_004446a5() < chance)
            isDone = task.mUnknown30 =
#ifdef PORT
                mAttackCommander->mPlayer->mCombatManager->FUN_00470160(task, onLand, onWater, isAnywhere ? 0 : number,
                                                                        inSpace);
#else
                mAttackCommander->mPlayer->mCombatManager->FUN_00470160(task, onLand, onWater, isAnywhere ? 0 : number);
#endif
    }
    task.mPlayer = group->mGroup->mTask.mPlayer;
    if (!isDone) {
        if (group->mUnknown20.size() > 0) {
            if (group->HasUse(4)
                && gPhysicsThread->FUN_004446a5() < 0.8f) {
                EEAIContinent *continent = DAT_00917bc8.mContinents[number];

                if (continent != NULL && continent->mForests.size() > 0) {
                    forestNumbers = continent->mForests;
                    for (i = forestNumbers.size() - 1; i >= 0; i--) {
                        EEAIForest *forest = DAT_00917bc8.mForests[forestNumbers[i]];

                        if (forest != NULL
                            && (forest->mHull.FUN_0040dda4(from.mTile)
                                || forest->FUN_004113e2(from.mTile).DistanceToSquared(from.mTile) <= kNearPlace))
                            forests.push_back(forest);
                    }
                    if (forests.size() > 0) {
                        i = gPhysicsThread->FUN_004605b6(forests);
                        place.mArea = forests[i]->mID;
                        place.mKind = kAreaForest;
                        place.mTile = forests[i]->FUN_004115b4();
                        task.mLocation = place;
                        task.mUnknown2c = 1;
                        task.mUnknown28 = 1;
                        task.mUnknown30 = true;
                    }
                }
            }
            if (!task.mUnknown30
                && group->HasUse(3)
                && gPhysicsThread->FUN_004446a5() < 0.45f) {
                EEAIContinent *continent = DAT_00917bc8.mContinents[number];

                if (continent != NULL) {
                    DAT_00917bc8.FUN_0042559f(continentNumbers, continent->GetNumber());
                    for (i = continentNumbers.size() - 1; i >= 0; i--) {
                        continent = DAT_00917bc8.mContinents[continentNumbers[i]];
                        if (continent != NULL
                            && (continent->mHull.FUN_0040dda4(from.mTile)
                                || continent->FUN_004113e2(from.mTile).DistanceToSquared(from.mTile) <= kNearPlace))
                            continents.push_back(continent);
                    }
                    if (continents.size() > 0) {
                        i = gPhysicsThread->FUN_004605b6(continents);
                        place.mArea = continents[i]->mID;
                        place.mKind = kAreaPath;
                        place.mTile = continents[i]->FUN_004115b4();
                        task.mLocation = place;
                        task.mUnknown2c = 1;
                        task.mUnknown28 = 1;
                        task.mUnknown30 = true;
                    }
                }
            }
        }
        if (!task.mUnknown30 && gPhysicsThread->FUN_004446a5() < 0.35f) {
            EEAIContinent *continent = DAT_00917bc8.mContinents[number];

            if (continent != NULL && continent->GetHillCount() > 0) {
                hillNumbers = continent->mHills;
                for (i = hillNumbers.size() - 1; i >= 0; i--) {
                    EEAIHill *hill = DAT_00917bc8.mHills[hillNumbers[i]];

                    if (hill != NULL
                        && (hill->mHull.FUN_0040dda4(from.mTile)
                            || hill->FUN_004113e2(from.mTile).DistanceToSquared(from.mTile) <= kNearPlace))
                        hills.push_back(hill);
                }
                if (hills.size() > 0) {
                    i = gPhysicsThread->FUN_004605b6(hills);
                    place.mArea = hills[i]->mID;
                    place.mKind = kAreaHill;
                    place.mTile = hills[i]->FUN_004115b4();
                    task.mLocation = place;
                    task.mUnknown2c = 1;
                    task.mUnknown28 = 1;
                    task.mUnknown30 = true;
                }
            }
        }
        if (!task.mUnknown30) {
            chance = gPhysicsThread->FUN_004446a5();
            if (group->SlotA8() > chance && DAT_00917bc8.FUN_0047a531() > 0) {
                DAT_00917bc8.FUN_00425834(chokePoints, number, false);
                if (chokePoints.size() > 0 && (!isGuard || chokePoints.size() > mPlayer->mUnknownd94 || !isAnywhere)) {
                    if (isGuard && from.FUN_0044e547()) {
                        S32 distance;

                        // only the nearest
                        while (chokePoints.size() > 0) {
                            nearest = chokePoints.back()->FUN_00411423(from.mTile);
                            distance = nearest.DistanceToSquared(from.mTile);
                            byDistance.insert(std::make_pair(distance, chokePoints.back()));
                            chokePoints.pop_back();
                        }
                        for (at = byDistance.begin(), i = 0; at != byDistance.end() && i < mPlayer->mUnknownd94; ++at, i++)
                            chokePoints.push_back((*at).second);
                    }
                    i = gPhysicsThread->FUN_004605b6(chokePoints);
                    place.mArea = chokePoints[i]->mID;
                    place.mKind = kAreaChokePoint;
                    place.mTile = chokePoints[i]->FUN_004115b4();
                    task.mLocation = place;
                    task.mUnknown2c = 1;
                    task.mUnknown28 = 1;
                    task.mUnknown30 = true;
                } else if (isGuard) {
                    DAT_00917bc8.FUN_00425834(chokePoints, 0, true);
                    if (chokePoints.size() > 0) {
                        i = gPhysicsThread->FUN_004605b6(chokePoints);
                        place.mArea = chokePoints[i]->mID;
                        place.mKind = kAreaChokePoint;
                        place.mTile = chokePoints[i]->FUN_004115b4();
                        task.mLocation = place;
                        task.mUnknown28 = 1;
                        task.mUnknown2c = 1;
                        task.mUnknown30 = true;
                    }
                }
            }
        }
        if (!task.mUnknown30) {
            chance = gPhysicsThread->mRandom.Generate();
            if (group->SlotB4() > chance) {
                S32 townNumber = FUN_004761b8(mPlayer, package, isAnywhere ? 0 : group->FUN_0045c5f0());

                if (townNumber != 0) {
                    EETown *town = mPlayer->FUN_0055706e(townNumber);

                    if (town != NULL) {
                        EECPMilitaryAidPackage *its = FUN_0047a65c(town->mNumber);

                        if (its != NULL)
                            its->mGroups.push_back(group->GetNumber());
                        group->mRole = 3;
                        place.mArea = town->mID;
                        place.mKind = kAreaTown;
                        place.mTile = town->FUN_004115b4();
                        task.mLocation = place;
                        task.mUnknown28 = 1;
                        task.mUnknown2c = 1;
                        task.mUnknown30 = true;
                    }
                }
            }
        }
        if (!task.mUnknown30) {
            gPhysicsThread->mRandom.Generate();
            group->SlotAC();
        }
        if (!task.mUnknown30) {
            EEAIContinent *continent = DAT_00917bc8.GetContinent(number);

            if (continent != NULL) {
                place.mArea = continent->mID;
                place.mKind = kAreaContinent;
                place.mTile = continent->FUN_004115b4();
                task.mLocation = place;
                task.mUnknown28 = 1;
                task.mUnknown30 = true;
            }
        }
        if (task.mUnknown30)
            group->mRole = kRoleDefense;
    }
    return task.mUnknown30;
}

void EECPDefenseCommander::FUN_004775f3(U32 time)
{
    S32 pause;

    if (!mPlayer->FUN_00431141()) {
        BY_DIFFICULTY(mPlayer, pause, mDefenseUpdateEasy, mDefenseUpdateMedium, mDefenseUpdateHard);
    } else {
        BY_DIFFICULTY(mPlayer, pause, mDefenseUpdateDeathmatchEasy, mDefenseUpdateDeathmatchMedium, mDefenseUpdateDeathmatchHard);
    }
    mUnknown3c = time + pause;
}

S32 EECPDefenseCommander::FUN_00477656(U32 major, U32 minor, FSFile &file)
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;
    U32 count = 0;
    bool isUsed = true;
    U32 i;
    S32 result = file.Write(mNextUpdate);

    if (result == keseOK)
        result = file.Write(mIsActive);
    mFreed.clear();
    count = mGroups.size();
    if (result == keseOK)
        result = file.Write(count);
    for (at = mGroups.begin(); at != mGroups.end(); ++at) {
        isUsed = false;
        if ((*at).second->mPlayer != NULL) {
            EETown *town = (*at).second->mPlayer->FUN_0055706e((*at).second->mTown);

            if (town != NULL)
                isUsed = town->mTiles.Size() > 0;
        }
        if (result == keseOK)
            result = file.Write(isUsed);
        if (isUsed)
            (*at).second->FUN_004812a5(major, minor, file);
        else {
            const EECPMilitaryAidPackage *package = (*at).second;

            mFreed.insert(mFreed.end(), package->mGroups.begin(), package->mGroups.end());
        }
    }
    if (result == keseOK)
        result = file.Write(mUnknown3c);
    count = mFreed.size();
    if (result == keseOK)
        result = file.Write(count);
    for (i = 0; i < count; i++)
        if (result == keseOK)
            result = file.Write(mFreed[i]);
    if (result == keseOK)
        result = file.Write(mNextShips);
#ifdef PORT
    if (result == keseOK && IsConquestFile(major, minor)) {
        result = file.Write(mConquest48);
        if (result == keseOK)
            result = file.Write(mConquest4c);
    }
#endif
    return result;
}

bool EECPDefenseCommander::FUN_004777ea(EECPMilitaryAidPackage *package, bool isNew)
{
    EECPDefenseScreen screen(0, true, false);
    std::vector<EECPAttackSubGroup *> groups;
    std::vector<U16> unused;
    EECPAttackCommander *commander = mAttackCommander;
    bool result = false;

    if (package->mPlayer != NULL && (package->mPlayer == mPlayer || !mPlayer->mIsEnemy[package->mPlayer->mPlayerNumber])) {
        EETown *town = package->mPlayer->FUN_0055706e(package->mTown);

        if (town != NULL) {
            screen.mWithConnected = true;
            screen.mArea = town->mArea;
            screen.mKinds.insert(kSubGroupLand);
            screen.mKinds.insert(kSubGroupAir);
            screen.mKinds.insert(kSubGroupHelicopter);
            if (town->mIsNearWater)
                screen.mKinds.insert(kSubGroupSea);
#ifdef PORT
            if (town->mIsNearSpace)
                screen.mKinds.insert(kSubGroupSpace);
#endif
            if (!isNew) {
                screen.FUN_0042d421(mGroups);
                commander->FUN_00478c09(groups, screen);
                result = FUN_00474835(groups, package);
            }
            if (!result)
                result = FUN_004753a9(package);
        } else {
            result = false;
        }
    }
    return result;
}

U32 EECPDefenseCommander::FUN_0047793a(U32 time)
{
    std::map<S32, EECPMilitaryAidPackage *>::iterator at;
    U32 result = kPause;

    for (at = mGroups.begin(); at != mGroups.end();) {
        U32 pause;

        if (time < (*at).second->mNextUpdate)
            pause = 0;
        else
            pause = (*at).second->FUN_00480c7f(time);
        if (!(*at).second->FUN_0047a606() || ((*at).second->mPlayer == mPlayer && (*at).second->FUN_0040dd91() != 0)
            || (*at).second->mNextGroup > time) {
            ++at;
            if (pause != 0 && pause <= result)
                result = pause;
        } else {
            delete (*at).second;
            (*at).second = NULL;
            at = mGroups.erase(at);
        }
    }
    return result;
}

U32 EECPDefenseCommander::FUN_004779fa(U32 time)
{
    if (mNextShips < time) {
        if ((S32)DAT_00917bc8.mWaterTileCount > kWaterTilesForShips) {
            EECPUGatherNavalUnitsCount counter(mPlayer, true, true);

            mPlayer->mCivilization->mUnits->FUN_0048f18f(counter);

            S32 most;

            switch (mPlayer->mDifficulty) {
            case kDifficultyEasy:
                most = mPlayer->FUN_00431141() ? mPlayer->mShipsDeathmatchEasy : mPlayer->mShipsEasy;
                break;
            case kDifficultyMedium:
                most = mPlayer->FUN_00431141() ? mPlayer->mShipsDeathmatchMedium : mPlayer->mShipsMedium;
                break;
            default:
                most = mPlayer->FUN_00431141() ? mPlayer->mShipsDeathmatchHard : mPlayer->mShipsHard;
                break;
            }

            if (counter.GetTotal() < most) {
                EECPCombatStrategy strategy;
                EECPAGTask task;
                EECPUnitRequirement requirement;

                most -= counter.mQueued;
                most -= counter.mCount;

                S32 room = mPlayer->mCombatManager->FUN_0047049e();

                if (room < most) {
                    EEAIFOUnitsToKillForNavalMaintenance scoring(mPlayer);

                    scoring.mPopulation = most - room;
                    mPlayer->FUN_00430d40(&scoring, false);
                }
                task.mPlayer = mPlayer->GetCombatManager()->mIntelligence->FUN_0047d99a(mPlayer);
                strategy.FUN_00473ca7();
                strategy.mUsesFavorites = true;
                strategy.mKind = kStrategyDeathmatchDefense;
                strategy.mNavalShare = 100.0f;
                strategy.mSize = most;
                strategy.mLeft = most;
                requirement.Clear();
                requirement.mKind = kUnitsCounter;
                strategy.mRequirements.push_back(requirement);

                std::vector<U32> units;

                mAttackCommander->FUN_0045106c(task, strategy, units);
            }
#ifdef PORT
            if (IsConquest())
                KeepCarrierPlanes();
#endif
        }
        mNextShips = time + mPlayer->mShipMinutes * kMinute;
    }
    return mNextShips;
}

void EECPAttackCommander::FUN_00478c09(std::vector<EECPAttackSubGroup *> &groups, EECPDefenseScreen &screen)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (screen.FUN_0042d32c(mGroups[i]))
            mGroups[i]->FUN_004792ed(groups, screen);
}

void EECPAttackGroup::FUN_004792ed(std::vector<EECPAttackSubGroup *> &groups, EECPDefenseScreen &screen)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (screen.FUN_0042d33c(mSubGroups[i]))
            groups.push_back(mSubGroups[i]);
}

bool EECPMilitaryAidPackage::FUN_0047a606() const
{
    return mComputer->mUnknownc48 >= mNeed || mGroups.empty();
}

KEPT EECPDefenseCommander::FUN_0047a686(EETown *town, U32 &enemy)
{
    std::map<U2DPoint<S32>, EECPThreat> threats;

    return (float)FUN_004759ce(town, enemy, threats, false);
}

// the same code as others, which the linker folds
void EECPDefenseCommander::FUN_005248d4()
{
}

void EECPDefenseCommander::FUN_006048ab(std::vector<EEReplacedUnit> &)
{
}

void EECPDefenseCommander::FUN_006048ab(EEComplexUnit *)
{
}
