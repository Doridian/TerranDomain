#include "EECPUnitSelector.h"

#include "../common/Spend.h"
#include "../lle/UFloat.h"
#include "EEAIContinentManager.h"
#include "EEAIFOUnitSelectionScreener.h"
#include "EEAIFOUnitsToKillScoringBase.h"
#include "EECPAttackCommander.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatManager.h"
#include "EECPDefenseCommander.h"
#include "EECPIntelligence.h"
#include "EECPPersonnel.h"
#include "EECPUMGatherUnitsScreenBase.h"
#include "EECPUSFavoriteUnitsScreen.h"
#include "EECPUnitManager.h"
#include "EECPUnitSelectionGroup.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "UnitClassRows.h"
#include "UnitFamilies.h"
#include "UnitFunctions.h"
#include "../common/Fixes.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#include "../aoc/Powers.h"
#include "../common/Edition.h"
#include "../common/RandomMap.h"
#endif

#include <algorithm>
#include <set>

// windows.h's max and min (our names)
#define MOST_OF(a, b) (((a) > (b)) ? (a) : (b))
#define LEAST_OF(a, b) (((a) < (b)) ? (a) : (b))

const U32 kSetKept = 0x80;              // EEUnitSetManager's: older classes that it goes on making
const S32 kRoundsMost = 8;              // so many classes are taken of what there are most of
const S32 kEpochOfAircraft = 9;         // from this epoch on groups have aircraft
const S32 kWaterTilesLeast = 100;       // with less water there are no ships

// what FUN_00494b46 chooses from
enum {
    kPlacesAir = 0,
    kPlacesLand = 1,
    kPlacesNaval = 2
#ifdef PORT
    , kPlacesSpace = 3
#endif
};

typedef std::pair<S32, S32> Weighted;   // a mField_224 and how much it counters (our name)

struct LeastWeightedSorter {
    bool operator()(const Weighted &a, const Weighted &b) const { return a.second < b.second; }
};

// ee:0042d2ad
struct NewestEpochSorter {
    bool operator()(const U32 &a, const U32 &b) const;
};

struct Referencer {
    void operator()(EEComplexUnit *unit) const { unit->Reference(); }
};

struct Dereferencer {
    void operator()(EEComplexUnit *unit) const { DropReference(unit); }
};

// ee:00496b51: whether a class isn't for what a group is for; what carries others always is
struct UnfitClass {
    UnfitClass(S32 kind) : mKind(kind) {}
    bool operator()(const U32 &unitClass) const
    {
        EEUnitClass *of = EEUnitClass::DAT_009418a0[unitClass];
        bool isUnfit = false;

        if (!of->FUN_00404b37()) {
            if (mKind == kStrategyAttack)
                isUnfit = !of->mField_2eb;
            else if (mKind == kStrategyDefense)
                isUnfit = !of->mField_2ec;
        }
        return isUnfit;
    }

    S32 mKind;
};

// (our names) ---- small ones that the functions share

inline S32 LessOne(S32 count) { return count - 1 > 0 ? count - 1 : 0; }

inline EEUnitClass *ClassOf(U32 unitClass) { return EEUnitClass::DAT_009418a0[unitClass]; }

// whether a class is for what a group is for
inline bool IsFit(EEUnitClass *unitClass, S32 kind)
{
    return kind == kStrategyDeathmatchAttack || kind == kStrategyDeathmatchDefense
        || (unitClass->mField_2eb && kind == kStrategyAttack) || (unitClass->mField_2ec && kind == kStrategyDefense);
}

// (our name) whether something with that chance, from 0 to 1, happens
inline bool Happens(float chance) { return gPhysicsThread->FUN_004446a5() <= chance; }

// (our name) the same, inline in the original
inline bool HappensInline(float chance) { return gPhysicsThread->GetRandomPart() <= chance; }

// (our name) whether there are classes of a kind
inline bool IsAmong(U32 family, EECPUnitSelector::Classes &classes) { return classes.find(family) != classes.end(); }

// (our name) whether its units take fewer places than a limit
inline bool HasRoom(EEPlayer *player, S32 limit) { return player->FUN_00555e93(true, true) < limit; }

// (our name) a share of a number, rounded up
inline S32 ShareOf(float share, S32 count) { return (S32)URoundUp(share * count); }

// (our name) a random number between two percentages
inline KEPT RandomPercent(S32 least, S32 most)
{
    return gPhysicsThread->FUN_005531a8(least * 0.01f, most * 0.01f);
}

// (our name) the one before a place
inline EETown *Before(std::vector<EETown *>::iterator at) { return *(at - 1); }

// the original's log, which does nothing in the game
static void FUN_00496648(const char *format, UString name, U32 unitClass)
{
}


bool NewestEpochSorter::operator()(const U32 &a, const U32 &b) const
{
    return ClassOf(a)->mEpoch > ClassOf(b)->mEpoch ? true : false;
}

void EECPCombatStrategy::FUN_00497401() { mLeft = mLeft - 1 > 0 ? mLeft - 1 : 0; }

EECPUnitSelector::EECPUnitSelector(EEComputerPlayer *player) { mPlayer = player; }

EECPUnitSelector::~EECPUnitSelector() {}

void EECPUnitSelector::FUN_004929ab(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted)
{
    EECPCombatStrategy *strategy = group->mStrategy;
    U32 unitClass = 0;

    for (S32 i = strategy->mLeft - 1; i >= 0; i--) {
        S32 family = wanted->mFamily;

        if (family != 0) {
            unitClass = group->mAvailable.FUN_0042d24d(family);
            if (unitClass == 0)
                unitClass = FUN_00496002(family, group->mBuildable);
        } else if (wanted->mUnitClass != 0) {
            if (FUN_00495d5b(wanted->mUnitClass, group->mAvailable))
                unitClass = wanted->mUnitClass;
            if (unitClass == 0) {
                U32 other = wanted->mUnitClass;

                if (FUN_00495cec(other, group->mBuildable))
                    unitClass = wanted->mUnitClass;
            }
        } else {
            S32 classType = wanted->mClassType;

            if (classType != kClassTypeCount) {
            unitClass = group->mAvailable.FUN_0042d1ed(classType);
            if (unitClass == 0)
                unitClass = FUN_00496056(classType, group->mBuildable);
            }
        }
        if (unitClass != 0) {
            EEUnitClass *made = ClassOf(unitClass);

            if (made->mSpeed > 0.0f
                && (made->mField_2eb || made->mField_2ec || made->FUN_00404b37())) {
                if (made->mTerrain & kUnitInAir && !made->FUN_006264ed())
                    strategy->mAirCount = LessOne(strategy->mAirCount);
                else if (made->mTerrain & kUnitOnWater)
                    strategy->mNavalCount = LessOne(strategy->mNavalCount);
                else if (made->mTerrain & kUnitOnLand || made->FUN_006264ed())
                    strategy->mLandCount = LessOne(strategy->mLandCount);
#ifdef PORT
                else if (made->mTerrain & kUnitInSpace)
                    strategy->mSpaceCount = LessOne(strategy->mSpaceCount);
#endif
                group->mClasses.push_back(unitClass);
            } else if (made->Slot54()) {
                if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(group->mLocation.mTile) != NULL)
                    mPlayer->mCivilization->mBuild->FUN_00468189(unitClass, group->mLocation.mTile.GetX(),
                                                                 group->mLocation.mTile.GetY());
                else
                    mPlayer->mCivilization->mBuild->FUN_0046802d(unitClass, true, true);
            } else {
                FUN_00496648("!Throwing Object %s(ID:%d) away in EECPUnitSelector::AllocateAlreadyDefinedUnits "
                             "since its not a building and doesn't have either velocity or use for ai attack/use for "
                             "ai defense checked.\n",
                             made->FUN_004973e0(), unitClass);
            }
        }
        strategy->FUN_00497401();
    }
}

void EECPUnitSelector::FUN_00492bae(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted)
{
    std::map<U32, S32> counts;
    std::vector<U32> chosen;
    EECPCombatStrategy *strategy = group->mStrategy;
    std::map<U32, S32>::iterator at;
    S32 left = wanted->mLeft;
    S32 air = strategy->mAirCount;
    S32 naval = strategy->mNavalCount;
    S32 land = strategy->mLandCount;
    S32 i;
#ifdef PORT
    S32 space = strategy->mSpaceCount;
#endif

    SPEND(24, group->mUnits.size());

    for (i = group->mAvailableUnits.size() - 1; i >= 0; i--) {
        EEUnitClass *unitClass = group->mAvailableUnits[i]->mClass;

        if (unitClass->mField_224 != kFamilyHero && unitClass->mIndex != kPriest && unitClass->mIndex != kProphet
            && unitClass->mClassType != kClassNavalBuilding) {
            U32 index = group->mAvailableUnits[i]->mClass->mIndex;

            at = counts.find(index);
            if (at != counts.end())
                (*at).second++;
            else
                counts.insert(std::pair<const U32, S32>(group->mAvailableUnits[i]->mClass->mIndex, 1));
        }
    }
    for (S32 round = 0; round <= kRoundsMost && left > 0 && counts.size() > 0; round++) {
        std::map<U32, S32>::iterator most = counts.begin();

        at = most;
        ++at;
        for (; at != counts.end(); ++at)
            if ((*at).second > (*most).second)
                most = at;

        EEUnitClass *unitClass = ClassOf((*most).first);
        S32 more = LEAST_OF((*most).second, left);
        S32 taken = 0;

        for (i = more - 1; i >= 0; i--, taken++) {
            if (unitClass->mTerrain & kUnitInAir && !unitClass->FUN_006264ed()) {
                if (air <= 0)
                    break;
                air--;
            } else if (unitClass->mTerrain & kUnitOnWater) {
                if (naval <= 0)
                    break;
                naval--;
#ifdef PORT
            } else if (unitClass->mTerrain & kUnitInSpace) {
                if (space <= 0)
                    break;
                space--;
#endif
            } else {
                if (land <= 0)
                    break;
                land--;
            }
            chosen.push_back(unitClass->GetIndex());
        }
        left -= taken;
        if (left < 0)
            left = 0;
        counts.erase(most);
    }
    for (i = chosen.size() - 1; i >= 0; i--)
        for (S32 j = group->mAvailableUnits.size() - 1; j >= 0; j--)
            if (group->mAvailableUnits[j]->mClass->GetIndex() == chosen[i]) {
                EEComplexUnit *unit = group->mAvailableUnits[j];

                if (unit != NULL) {
                    EEUnitClass *own = unit->mClass;

                if (own->mSpeed > 0.0f
                    && (own->mField_2eb || own->mField_2ec || own->FUN_00404b37())) {
                    group->mUnits.push_back(unit->GetUnitID());
                    if (own->mTerrain & kUnitInAir && !own->FUN_006264ed())
                        group->mStrategy->mAirCount = LessOne(group->mStrategy->mAirCount);
                    else if (own->mTerrain & kUnitOnWater)
                        group->mStrategy->mNavalCount = LessOne(group->mStrategy->mNavalCount);
#ifdef PORT
                    else if (own->mTerrain & kUnitInSpace)
                        group->mStrategy->mSpaceCount = LessOne(group->mStrategy->mSpaceCount);
#endif
                    else
                        group->mStrategy->mLandCount = LessOne(group->mStrategy->mLandCount);
                    wanted->mLeft--;
                    strategy->FUN_00497401();
                    group->mAvailableUnits[j]->FUN_004fcad3();
                    group->mAvailableUnits.erase(group->mAvailableUnits.begin() + j);
                }
                }
                break;
            }
    if (wanted->mLeft > 0)
        strategy->mLeft = strategy->mLeft - wanted->mLeft >= 0 ? strategy->mLeft - wanted->mLeft : 0;
}

void EECPUnitSelector::FUN_00492faa(EECPUnitSelectionGroup *group)
{
    EECPUSFavoriteUnitsScreen screen(true, true, true);
    std::vector<U32> air;
    std::vector<U32> naval;
    std::vector<U32> land;
    EECPCombatStrategy *strategy = group->mStrategy;
    EETechTree *techTree = mPlayer->GetTechTree();
    U32 favorite;
    EEUnitClass *unitClass;
    EETechTreeNode *node;
    S32 i;

    if (strategy->mUsesFavorites) {
        FUN_00494d39(group, air, naval, land);
#ifdef PORT
        std::vector<U32> space;

        GatherSpaceClasses(group, space);
#endif
        if (strategy->mAirCount > 0) {
            favorite = group->mPlayer->mFavoriteAir;
            unitClass = ClassOf(favorite);
            bool isUsable = unitClass != NULL && unitClass->mTerrain & kUnitInAir
                         && (node = techTree->FUN_004019a1(unitClass->GetTech())) != NULL && node->FUN_005be746();

            if (!isUsable) {
                for (i = air.size() - 1; i >= 0; i--) {
                    unitClass = ClassOf(air[i]);

                    bool isThere = unitClass != NULL;

                    if (!isThere || (node = techTree->FUN_004019a1(unitClass->GetTech())) == NULL
                        || !node->FUN_005be746()
                        || !screen.FUN_0042d629(unitClass))
                        air.erase(air.begin() + i);
                }
                if (air.size() > 0) {
                    favorite = air[gPhysicsThread->FUN_005531c2(0, air.size() - 1)];
                    for (i = strategy->mAirCount - 1; i >= 0; i--)
                        group->mClasses.push_back(favorite);
                    strategy->mAirCount = 0;
                } else {
                    favorite = 0;
                }
            } else if (favorite != 0) {
                for (i = strategy->mAirCount - 1; i >= 0; i--)
                    group->mClasses.push_back(favorite);
#ifdef PORT
                if (IsFixed(kFixFavoritesAreAskedForOnce))
                    strategy->mAirCount = 0;
#endif
            }
            // the original's bug: the favourites are asked for on land once more
            strategy->mLandCount += strategy->mAirCount;
            strategy->mAirCount = 0;
        }
        if (strategy->mNavalCount > 0) {
            favorite = group->mPlayer->mFavoriteNaval;
            unitClass = ClassOf(favorite);
            bool isUsable = unitClass != NULL && unitClass->mTerrain & kUnitOnWater
                         && (node = techTree->FUN_004019a1(unitClass->GetTech())) != NULL && node->FUN_005be746();

            if (!isUsable) {
                for (i = naval.size() - 1; i >= 0; i--) {
                    unitClass = ClassOf(naval[i]);

                    bool isThere = unitClass != NULL;

                    if (!isThere || (node = techTree->FUN_004019a1(unitClass->GetTech())) == NULL
                        || !node->FUN_005be746()
                        || !screen.FUN_0042d732(unitClass))
                        naval.erase(naval.begin() + i);
                }
                if (naval.size() > 0) {
                    favorite = naval[gPhysicsThread->FUN_005531c2(0, naval.size() - 1)];
                    for (i = strategy->mNavalCount - 1; i >= 0; i--)
                        group->mClasses.push_back(favorite);
                    strategy->mNavalCount = 0;
                } else {
                    favorite = 0;
                }
            } else if (favorite != 0) {
                for (i = strategy->mNavalCount - 1; i >= 0; i--)
                    group->mClasses.push_back(favorite);
#ifdef PORT
                if (IsFixed(kFixFavoritesAreAskedForOnce))
                    strategy->mNavalCount = 0;
#endif
            }
            // the same
            strategy->mLandCount += strategy->mNavalCount;
            strategy->mNavalCount = 0;
        }
#ifdef PORT
        if (strategy->mSpaceCount > 0) {            // aoc:004980a0
            favorite = group->mPlayer->mFavoriteSpace;
            unitClass = ClassOf(favorite);
            bool isUsable = unitClass != NULL && unitClass->mTerrain & kUnitInSpace
                         && (node = techTree->FUN_004019a1(unitClass->GetTech())) != NULL && node->FUN_005be746();

            if (!isUsable) {
                space.erase(std::remove_if(space.begin(), space.end(), [&](U32 index) {
                    EEUnitClass *of = ClassOf(index);
                    EETechTreeNode *its = of != NULL ? techTree->FUN_004019a1(of->GetTech()) : NULL;

                    return its == NULL || !its->FUN_005be746() || !screen.FightsInSpace(of);
                }), space.end());
                favorite = space.empty() ? 0 : space[gPhysicsThread->FUN_005531c2(0, space.size() - 1)];
            }
            if (favorite != 0) {
                group->mClasses.insert(group->mClasses.end(), strategy->mSpaceCount, favorite);
                if (!isUsable || IsFixed(kFixFavoritesAreAskedForOnce))
                    strategy->mSpaceCount = 0;
            }
            strategy->mLandCount += strategy->mSpaceCount;
            strategy->mSpaceCount = 0;
        }
#endif
        if (strategy->mLandCount > 0) {
            favorite = group->mPlayer->mFavoriteLand;
            unitClass = ClassOf(favorite);
            bool isUsable = unitClass != NULL && unitClass->mTerrain & kUnitOnLand
                         && (node = techTree->FUN_004019a1(unitClass->GetTech())) != NULL && node->FUN_005be746();

            if (!isUsable) {
                for (i = land.size() - 1; i >= 0; i--) {
                    unitClass = ClassOf(land[i]);

                    bool isThere = unitClass != NULL;

                    if (!isThere || (node = techTree->FUN_004019a1(unitClass->GetTech())) == NULL
                        || !node->FUN_005be746()
                        || !screen.FUN_0042d833(unitClass))
                        land.erase(land.begin() + i);
                }
                if (land.size() > 0) {
                    favorite = land[gPhysicsThread->FUN_005531c2(0, land.size() - 1)];
                    for (i = strategy->mLandCount - 1; i >= 0; i--)
                        group->mClasses.push_back(favorite);
                } else {
                    favorite = 0;
                }
            } else if (favorite != 0) {
                for (i = strategy->mLandCount - 1; i >= 0; i--)
                    group->mClasses.push_back(favorite);
            }
            strategy->mLandCount = 0;
        }
    }
}

void EECPUnitSelector::FUN_00493494(EECPUnitSelectionGroup *group)
{
    EECPCombatStrategy *strategy = group->mStrategy;

    std::vector<EECPUnitRequirement> *all = &strategy->mRequirements;

    for (U32 i = 0; i < all->size(); i++) {
        EECPUnitRequirement *wanted = &(*all)[i];

        switch (wanted->mKind) {
        case kUnitsCounter:
            FUN_0049352a(group, wanted);
            break;
        case kUnitsMostNumerous:
            FUN_00492bae(group, wanted);
            break;
        case kUnitsSpecial:
            FUN_0049400d(group, wanted);
            break;
        case kUnitsSpecified:
            FUN_004929ab(group, wanted);
            break;
        }
    }
    if (strategy->mUsesFavorites)
        FUN_00492faa(group);
}

void EECPUnitSelector::FUN_0049352a(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted)
{
    std::vector<Weighted> kinds;
    std::map<U32, U32> unused;             // nothing is ever put into it
    std::vector<U32> air;
    std::vector<U32> naval;
    std::vector<U32> land;
    std::vector<U32> candidates;
    std::vector<U32> siege;
    std::map<U32, S32> weights;
    EECPCombatStrategy *strategy = group->mStrategy;
    std::vector<EECPIntelligencePlayerFile::ClassCount> &enemies = group->mEnemyFile->mClasses;
    std::map<U32, S32>::iterator at;
    U32 unitClass;
    S32 count = 0;
    S32 most;
    S32 i;
    S32 j;

    FUN_00494d39(group, air, naval, land);
    for (i = enemies.size() - 1; i >= 0; i--) {
        EEUnitClass *enemy = ClassOf(enemies[i].mUnitClass);

        if (enemy != NULL)
            FUN_00495b40(enemy, weights, group->mBuildable);
    }
    for (at = weights.begin(); at != weights.end(); ++at)
        kinds.push_back(Weighted((*at).first, (*at).second));
    std::sort(kinds.begin(), kinds.end(), LeastWeightedSorter());
    if (kinds.size() > 0) {
        if (strategy->mAirCount > 0) {
            most = gPhysicsThread->FUN_005531c2(3, 5);
            FUN_00440311(air.begin(), air.end());
            for (i = air.size() - 1; i >= 0; i--) {
                EEUnitClass *own = ClassOf(air[i]);

                if (own != NULL) {
                    if (own->mField_224 != kFamily3) {
                        if (count < most)
                            for (j = kinds.size() - 1; j >= 0; j--)
                                if (own->mField_224 == kinds.begin()[j].first) {
                                    // the more it counters, the more often it is in there
                                    candidates.insert(candidates.end(), kinds[j].second, own->GetIndex());
                                    count++;
                                    break;
                                }
                    } else {
                        siege.push_back(own->GetIndex());
                    }
                }
            }
            if (candidates.size() > 0) {
                KEPT share = EEWorld::DAT_00918300.GetMap()->GetIsApart() ? mPlayer->mCounterShareIslands
                                                                             : mPlayer->mCounterShare;

                for (i = (S32)URoundUp(strategy->mAirCount * share) - 1; i >= 0; i--) {
                    if (siege.size() != 0 && Happens(mPlayer->mCounterSpecializedChance)) {
                        unitClass = siege[gPhysicsThread->FUN_005531c2(0, siege.size() - 1)];
                    } else {
                        unitClass = group->mAvailable.FUN_0042d1a8(*candidates.begin());
                        if (unitClass == 0)
                            unitClass = candidates[gPhysicsThread->FUN_005531c2(0, candidates.size() - 1)];
                    }
                    if (unitClass != 0) {
                        group->mClasses.push_back(unitClass);
                        strategy->mAirCount = LessOne(strategy->mAirCount);
                    }
                }
            }
        }
        candidates.clear();
        siege.clear();
        count = 0;
        if (strategy->mNavalCount > 0) {
            most = gPhysicsThread->FUN_005531c2(3, 5);
            FUN_00440311(naval.begin(), naval.end());
            for (i = naval.size() - 1; i >= 0; i--) {
                EEUnitClass *own = ClassOf(naval[i]);

                if (own != NULL) {
                    if (own->mField_224 != kFamily3) {
                        if (count < most)
                            for (j = kinds.size() - 1; j >= 0; j--)
                                if (own->mField_224 == kinds[j].first) {
                                    // the more it counters, the more often it is in there
                                    candidates.insert(candidates.end(), kinds[j].second, own->GetIndex());
                                    SPEND(12, group->mUnits.size());
                                    count++;
                                    SPEND(12, group->mUnits.size());
                                    break;
                                }
                    } else {
                        siege.push_back(own->GetIndex());
                    }
                }
            }
            if (candidates.size() > 0) {
                KEPT share = EEWorld::DAT_00918300.GetMap()->GetIsApart() ? mPlayer->mCounterShareIslands
                                                                             : mPlayer->mCounterShare;

                for (i = (S32)URoundUp(strategy->mNavalCount * share) - 1; i >= 0; i--) {
                    if (siege.size() != 0 && Happens(mPlayer->mCounterSpecializedChance)) {
                        unitClass = siege[gPhysicsThread->FUN_005531c2(0, siege.size() - 1)];
                    } else {
                        unitClass = group->mAvailable.FUN_0042d1a8(*candidates.begin());
                        if (unitClass == 0)
                            unitClass = candidates[gPhysicsThread->FUN_005531c2(0, candidates.size() - 1)];
                    }
                    if (unitClass != 0) {
                        group->mClasses.push_back(unitClass);
                        strategy->mNavalCount = LessOne(strategy->mNavalCount);
                    }
                }
            }
        }
        candidates.clear();
        siege.clear();
        count = 0;
#ifdef PORT
        if (strategy->mSpaceCount > 0) {            // aoc:004987c7
            std::vector<U32> space;

            GatherSpaceClasses(group, space);
            most = gPhysicsThread->FUN_005531c2(1, 3);
            FUN_00440311(space.begin(), space.end());
            for (i = space.size() - 1; i >= 0; i--) {
                EEUnitClass *own = ClassOf(space[i]);

                if (own->mField_224 == kFamily3) {
                    siege.push_back(own->GetIndex());
                } else if (count < most) {
                    for (j = kinds.size() - 1; j >= 0; j--)
                        if (own->mField_224 == kinds[j].first) {
                            candidates.insert(candidates.end(), kinds[j].second, own->GetIndex());
                            count++;
                            break;
                        }
                }
            }
            if (candidates.size() > 0) {
                float share = EEWorld::DAT_00918300.GetMap()->GetIsApart() ? mPlayer->mCounterShareIslands
                                                                            : mPlayer->mCounterShare;

                for (i = (S32)URoundUp(strategy->mSpaceCount * share) - 1; i >= 0; i--) {
                    if (siege.size() != 0 && HappensInline(mPlayer->mCounterSpecializedChance)) {
                        unitClass = siege[gPhysicsThread->FUN_005531c2(0, siege.size() - 1)];
                    } else {
                        unitClass = group->mAvailable.FUN_0042d1a8(candidates.front());
                        if (unitClass == 0)
                            unitClass = candidates[gPhysicsThread->FUN_005531c2(0, candidates.size() - 1)];
                    }
                    if (unitClass != 0) {
                        // fighters come by three, and count as one (aoc:0042cc87)
                        group->mClasses.insert(group->mClasses.end(), unitClass == kSpaceFighter ? 3 : 1, unitClass);
                        strategy->mSpaceCount = LessOne(strategy->mSpaceCount);
                    }
                }
            }
            candidates.clear();
            siege.clear();
            count = 0;
        }
#endif
        if (strategy->mLandCount > 0) {
            S32 specialMost = ShareOf(mPlayer->mSiegePercentage, strategy->mLandCount);
            S32 special = 0;

            most = gPhysicsThread->FUN_005531c2(2, 6);
            FUN_00440311(land.begin(), land.end());
            for (i = land.size() - 1; i >= 0; i--) {
                EEUnitClass *own = ClassOf(land[i]);

                if (own != NULL) {
                    if (own->mField_224 != kFamily3) {
                        if (count < most)
                            for (j = kinds.size() - 1; j >= 0; j--)
                                if (own->mField_224 == kinds[j].first) {
                                    if (own->mIsInSet81 && !own->mIsInSet38 && !own->mField_37e) {
                                        candidates.push_back(own->GetIndex());
                                    } else {
                                        candidates.insert(candidates.end(), kinds[j].second, own->GetIndex());
                                        count++;
                                    }
                                    if (own->mField_224 == kFamily20 || own->mField_224 == kFamily16) {
                                        special++;
                                        if (special >= specialMost)
                                            kinds.erase(kinds.begin() + j);
                                    }
                                    break;
                                }
                    } else {
                        siege.push_back(own->GetIndex());
                    }
                }
            }
            if (candidates.size() > 0) {
                KEPT share = EEWorld::DAT_00918300.GetMap()->GetIsApart() ? mPlayer->mCounterShareIslands
                                                                             : mPlayer->mCounterShare;

                for (i = (S32)URoundUp(strategy->mLandCount * share) - 1; i >= 0; i--) {
                    if (siege.size() != 0 && HappensInline(mPlayer->mCounterSpecializedChance)) {
                        unitClass = siege[gPhysicsThread->FUN_005531c2(0, siege.size() - 1)];
                    } else {
                        unitClass = group->mAvailable.FUN_0042d1a8(*candidates.begin());
                        if (unitClass == 0)
                            unitClass = candidates.begin()[gPhysicsThread->FUN_005531c2(0, candidates.size() - 1)];
                    }
                    if (unitClass != 0) {
                        group->mClasses.push_back(unitClass);
                        strategy->mLandCount = LessOne(strategy->mLandCount);
                    }
                }
            }
        }
    }
}

void EECPUnitSelector::FUN_0049400d(EECPUnitSelectionGroup *group, EECPUnitRequirement *wanted)
{
    EECPUGatherSpecialUnitsCount gather(group->mPlayer, 0, 0, true, true);
    Classes::iterator at;
    U32 unitClass = 0;
    EECPCombatStrategy *strategy = group->mStrategy;
    S32 population = mPlayer->FUN_00556ebc(0);
    EEUnitClass *one;
    S32 count;
    S32 i;

#ifdef PORT
    // aoc:004995ea: a plane with paratroopers for four soldiers and a plane
    if (IsConquest() && strategy->mLandCount > 3 && strategy->mAirCount > 0
        && (EEWorld::DAT_00918300.GetMap()->mUnknown181730 & kPlanetsMap) == 0 && HasPower(mPlayer, kPowerParatroopers)) {
        one = ClassOf(kParatrooperPlane);

        EETechTreeNode *node = one != NULL ? mPlayer->GetTechTree()->FUN_004019a1(one->GetTech()) : NULL;

        if (node != NULL && node->FUN_005be746() && HappensInline(0.5f)) {
            group->mClasses.push_back(kParatrooperPlane);
            strategy->mLandCount -= 4;
            strategy->mAirCount = LessOne(strategy->mAirCount);
        }
    }
#endif
    if (strategy->mLandCount > 0) {
        if (Happens(mPlayer->mPriestChance)) {
            one = ClassOf(kPriest);
            if (IsFit(one, strategy->mKind)) {
                count = gPhysicsThread->FUN_005531c2(
                    1, MOST_OF(1, LEAST_OF(mPlayer->mPriestsMax, strategy->mLandCount - 1)));
                gather.Set(kPriest, 0);
                mPlayer->mCivilization->mUnits->FUN_0048f18f(gather);

                S32 most = ShareOf(mPlayer->mPriestCapShare, population);

                if (gather.GetTotal() < most) {
                    count = LEAST_OF(count, most - gather.mCount - gather.mQueued);
                    if (count > 0) {
                        bool isThere = group->mAvailable.FUN_0042d1a8(kPriest) == kPriest;

                        if (!isThere) {
                            for (i = group->mAvailableUnits.size() - 1; i >= 0 && count > 0; i--)
                                if (group->mAvailableUnits[i]->mClass->mIndex == kPriest) {
                                    group->mUnits.push_back(group->mAvailableUnits[i]->GetUnitID());
                                    strategy->mLandCount = LessOne(strategy->mLandCount);
                                    group->mAvailableUnits[i]->FUN_004fcad3();
                                    group->mAvailableUnits.erase(group->mAvailableUnits.begin() + i);
                                    count--;
                                }
                            if (count > 0)
                                for (at = group->mBuildable.begin(); at != group->mBuildable.end() && !isThere; ++at)
                                    for (i = (*at).second->size() - 1; i >= 0 && !isThere; i--)
                                        isThere = (*(*at).second)[i] == kPriest;
                        }
                        if (isThere)
                            for (i = count - 1; i >= 0; i--) {
                                group->mClasses.push_back(kPriest);
                                group->mStrategy->mLandCount = LessOne(group->mStrategy->mLandCount);
                            }
                    }
                }
            }
        }
        gather.Set(0, 0);
        if (strategy->mSize > 1 && Happens(mPlayer->mProphetChance)) {
            one = ClassOf(kProphet);
            if (IsFit(one, strategy->mKind)) {
                count = gPhysicsThread->FUN_005531c2(
                    1, MOST_OF(1, LEAST_OF(mPlayer->mProphetsMax, strategy->mLandCount - 1)));
                gather.Set(kProphet, 0);
                mPlayer->mCivilization->mUnits->FUN_0048f18f(gather);

                S32 most = ShareOf(mPlayer->mProphetCapShare, population);

                if (gather.GetTotal() < most) {
                    count = LEAST_OF(count, most - gather.mCount - gather.mQueued);
                    if (count > 0) {
                        bool isThere = group->mAvailable.FUN_0042d1a8(kProphet) == kProphet;

                        if (!isThere) {
                            for (i = group->mAvailableUnits.size() - 1; i >= 0 && count > 0; i--)
                                if (group->mAvailableUnits[i]->mClass->mIndex == kProphet) {
                                    group->mUnits.push_back(group->mAvailableUnits[i]->GetUnitID());
                                    strategy->mLandCount = LessOne(strategy->mLandCount);
                                    group->mAvailableUnits[i]->FUN_004fcad3();
                                    group->mAvailableUnits.erase(group->mAvailableUnits.begin() + i);
                                    count--;
                                }
                            if (count > 0)
                                for (at = group->mBuildable.begin(); at != group->mBuildable.end() && !isThere; ++at)
                                    for (i = (*at).second->size() - 1; i >= 0 && !isThere; i--)
                                        isThere = (*(*at).second)[i] == kProphet;
                        }
                        if (isThere)
                            for (i = count - 1; i >= 0; i--) {
                                group->mStrategy->mLandCount = LessOne(group->mStrategy->mLandCount);
                                group->mClasses.push_back(kProphet);
                            }
                    }
                }
            }
        }
        gather.Set(0, 0);
        if (strategy->mSize > 1 && HappensInline(mPlayer->mHeroChance)) {
            one = ClassOf(kHeroStone);
            if (one == NULL || IsFit(one, strategy->mKind)) {
                count = gPhysicsThread->FUN_005531c2(
                    1, MOST_OF(1, LEAST_OF(mPlayer->mHeroesMax, strategy->mLandCount - 1)));
                gather.Set(0, kFamilyHero);
                mPlayer->mCivilization->mUnits->FUN_0048f18f(gather);

                S32 most = ShareOf(mPlayer->mHeroCapShare, population);

                if (gather.GetTotal() < most
                    && (EEWorld::DAT_00918300.mOptions.mField_409
                        || HasRoom(mPlayer, mPlayer->mUnknownae8))) {
                    count = LEAST_OF(count, most - gather.mCount - gather.mQueued);
                    if (count > 0) {
                        unitClass = group->mAvailable.FUN_0042d24d(kFamilyHero);
                        if (unitClass != 0) {
                            group->mClasses.push_back(unitClass);
                            count--;
                        }
                        if (count > 0) {
                            for (i = group->mAvailableUnits.size() - 1; i >= 0 && count > 0; i--)
                                if (group->mAvailableUnits[i]->mClass->mField_224 == kFamilyHero) {
                                    group->mUnits.push_back(group->mAvailableUnits[i]->GetUnitID());
                                    strategy->mLandCount = LessOne(strategy->mLandCount);
                                    group->mAvailableUnits[i]->FUN_004fcad3();
                                    group->mAvailableUnits.erase(group->mAvailableUnits.begin() + i);
                                    count--;
                                }
                            if (count > 0 && IsAmong(kFamilyHero, group->mBuildable)) {
                                unitClass = FUN_00496002(kFamilyHero, group->mBuildable);
                                if (unitClass != 0)
                                    for (i = count - 1; i >= 0; i--) {
                                        group->mStrategy->mLandCount = LessOne(group->mStrategy->mLandCount);
                                        group->mClasses.push_back(unitClass);
                                    }
                            }
                        }
                    }
                }
            }
        }
    }
    gather.Set(0, 0);
    if (strategy->mNavalCount > 0 && strategy->mSize > 1 && HappensInline(mPlayer->mCarrierChance)) {
        one = ClassOf(kAircraftCarrier1);
        if (one == NULL || IsFit(one, strategy->mKind)) {
            count = gPhysicsThread->FUN_005531c2(
                1, MOST_OF(1, LEAST_OF(mPlayer->mCarriersMax, strategy->mNavalCount - 1)));
            gather.Set(0, kFamily15);
            mPlayer->mCivilization->mUnits->FUN_0048f18f(gather);

            S32 most = ShareOf(mPlayer->mCarrierCapShare, population);

            if (gather.GetTotal() < most) {
                count = LEAST_OF(count, most - gather.mCount - gather.mQueued);
                if (count > 0) {
                    unitClass = group->mAvailable.FUN_0042d24d(kFamily15);
                    if (unitClass != 0) {
                        group->mClasses.push_back(unitClass);
                        count--;
                    }
                    if (count > 0) {
                        for (i = group->mAvailableUnits.size() - 1; i >= 0 && count > 0; i--)
                            if (group->mAvailableUnits[i]->mClass->mField_224 == kFamily15) {
                                group->mUnits.push_back(group->mAvailableUnits[i]->GetUnitID());
                                strategy->mNavalCount = LessOne(strategy->mNavalCount);
                                group->mAvailableUnits[i]->FUN_004fcad3();
                                group->mAvailableUnits.erase(group->mAvailableUnits.begin() + i);
                                count--;
                            }
                        if (count > 0 && IsAmong(kFamily15, group->mBuildable)) {
                            unitClass = FUN_00496002(kFamily15, group->mBuildable);
                            if (unitClass != 0)
                                for (i = count - 1; i >= 0; i--) {
                                    group->mStrategy->mNavalCount = LessOne(group->mStrategy->mNavalCount);
                                    group->mClasses.push_back(unitClass);
                                }
                        }
                    }
                }
            }
        }
    }
}

void EECPUnitSelector::FUN_00494b46(EECPUnitSelectionGroup *group)
{
    std::vector<U32> air;
    std::vector<U32> naval;
    std::vector<U32> land;
    std::vector<S32> places;
    EECPCombatStrategy *strategy = group->mStrategy;
    S32 airCount = strategy->mAirCount;
    S32 navalCount = strategy->mNavalCount;
    S32 landCount = strategy->mLandCount;
    S32 missing = 0;

    FUN_00494d39(group, air, naval, land);
    if (strategy->mLandCount > 0 && land.size() == 0) {
        missing = landCount;
        strategy->mLandCount = 0;
    }
    if (strategy->mNavalCount > 0 && naval.size() == 0) {
        missing += navalCount;
        strategy->mNavalCount = 0;
    }
    if (strategy->mAirCount > 0 && air.size() == 0) {
        missing += airCount;
        strategy->mAirCount = 0;
    }
#ifdef PORT
    S32 spaceCount = strategy->mSpaceCount;
    std::vector<U32> space;

    GatherSpaceClasses(group, space);
    if (strategy->mSpaceCount > 0 && space.empty()) {
        missing += spaceCount;
        strategy->mSpaceCount = 0;
    }
#endif
    SPEND(12, group->mUnits.size());
    if (missing != 0) {
        if (!air.empty() && strategy->mAirShare > 0.0f)
            places.push_back(kPlacesAir);
        if (naval.size() != 0 && strategy->mNavalShare > 0.0f && (S32)DAT_00917bc8.mWaterTileCount > kWaterTilesLeast)
            places.push_back(kPlacesNaval);
        if (land.size() != 0 && strategy->mLandShare > 0.0f)
            places.push_back(kPlacesLand);
#ifdef PORT
        if (!space.empty() && strategy->mSpaceShare > 0.0f && DAT_00917bc8.mSpaceTileCount > kWaterTilesLeast)
            places.push_back(kPlacesSpace);
#endif
        if (places.size() != 0) {
            FUN_00486c58(places.begin(), places.end());
            switch (places.back()) {
            case kPlacesAir:
                missing += airCount;
                strategy->mAirCount = missing;
                break;
            case kPlacesNaval:
                missing += navalCount;
                strategy->mNavalCount = missing;
                break;
#ifdef PORT
            case kPlacesSpace:
                missing += spaceCount;
                strategy->mSpaceCount = missing;
                break;
#endif
            default:
                missing += landCount;
                strategy->mLandCount = missing;
            }
        } else {
            missing += landCount;
            strategy->mLandCount = missing;
        }
    }
}

void EECPUnitSelector::FUN_00494d39(EECPUnitSelectionGroup *group, std::vector<U32> &air, std::vector<U32> &naval,
                                    std::vector<U32> &land)
{
    SPEND(12, group->mUnits.size());
    Classes::iterator at;

    for (at = group->mBuildable.begin(); at != group->mBuildable.end(); ++at)
        for (S32 i = (*at).second->size() - 1; i >= 0; i--) {
            EEUnitClass *unitClass = ClassOf((*(*at).second)[i]);

            if (unitClass != NULL && !unitClass->FUN_00404b37() && unitClass->mIndex != kPriest && !unitClass->Slot54()
                && unitClass->mIndex != kProphet && unitClass->mField_224 != kFamilyHero) {
                if (unitClass->mTerrain & kUnitInAir && !unitClass->FUN_006264ed()) {
                    U32 index = unitClass->mIndex;

                    air.push_back(index);
                } else if (unitClass->mTerrain & kUnitOnWater) {
                    U32 index = unitClass->mIndex;

                    naval.push_back(index);
                } else if (unitClass->mTerrain & kUnitOnLand || unitClass->FUN_006264ed()) {
                    U32 index = unitClass->mIndex;

                    land.push_back(index);
                }
            }
        }
}

#ifdef PORT
// What FUN_00494d39 leaves out: the original has both in one (aoc:0049a44f)
void EECPUnitSelector::GatherSpaceClasses(EECPUnitSelectionGroup *group, std::vector<U32> &space)
{
    for (const auto &family : group->mBuildable)
        for (S32 i = family.second->size() - 1; i >= 0; i--) {
            EEUnitClass *unitClass = ClassOf((*family.second)[i]);

            if (unitClass != NULL && !unitClass->FUN_00404b37() && unitClass->mIndex != kPriest && !unitClass->Slot54()
                && unitClass->mIndex != kProphet && unitClass->mField_224 != kFamilyHero && !unitClass->FUN_006264ed()
                && !(unitClass->mTerrain & (kUnitInAir | kUnitOnWater | kUnitOnLand)) && unitClass->mTerrain & kUnitInSpace)
                space.push_back(unitClass->mIndex);
        }
}
#endif

void EECPUnitSelector::FUN_00494e6c(EECPUnitSelectionGroup *group)
{
    FUN_00494ebf(group->mBuildable);
    std::for_each(group->mAvailableUnits.begin(), group->mAvailableUnits.end(), Dereferencer());
    group->mAvailableUnits.clear();
}

void EECPUnitSelector::FUN_00494ebf(Classes &classes)
{
    Classes::iterator at;

    for (at = classes.begin(); at != classes.end(); ++at)
        delete (*at).second;
    classes.clear();
}

void EECPUnitSelector::FUN_00494f0d(EECPUnitSelectionGroup *group)
{
    SPEND(16, group->mUnits.size());
    FUN_00495adb(group);
    FUN_00495c89(group);
    FUN_00495569(group);
    FUN_00495033(group);
    FUN_00496134(group);
    FUN_00494b46(group);
    FUN_00493494(group);
    FUN_00494e6c(group);

    // what's left of the original's checks: nothing uses the set
    std::set<EEComplexUnit *> units;
    EEComplexUnit *unit;
    S32 i;

    for (i = group->mUnits.size() - 1; i >= 0; i--) {
        unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(group->mUnits[i]));

        if (unit != NULL) {
            std::set<EEComplexUnit *>::iterator at = units.find(unit);

            if (at == units.end())
                units.insert(unit);
        }
    }
    for (i = group->mClasses.size() - 1; i >= 0; i--)
        group->mClasses.begin()[i];
}

#ifdef PORT
// (our names) The Art of Conquest's shares of a group's forces: of ships at sea, or in space (aoc:0049ab2f)
float EECPUnitSelector::ShareOfShips(EECPUnitSelectionGroup *group, bool isInSpace)
{
    const S32 tiles = DAT_00917bc8.mLandTileCount + DAT_00917bc8.mWaterTileCount + DAT_00917bc8.mSpaceTileCount;
    const EECPIntelligencePlayerFile *enemy = group->mEnemyFile;
    const EECPIntelligencePlayerFile *own = group->mOwnFile;
    const float enemyPower = isInSpace ? enemy->mSpacePower : enemy->mNavalPower;
    const float ownPower = isInSpace ? own->mSpacePower : own->mNavalPower;
    const float allPower = enemy->GetPower() + enemy->mSpacePower;

    if (tiles <= 0
        || DAT_00917bc8.FUN_0042c48a(DAT_00917bc8.FUN_00425db0(isInSpace ? kContinentSpace : kContinentWater)) == NULL)
        return 0.0f;

    const float enemyShare = allPower > 0.0f ? enemyPower / allPower : 0.0f;
    const float part = (float)(isInSpace ? DAT_00917bc8.mSpaceTileCount : DAT_00917bc8.mWaterTileCount) / tiles;
    float ratio;
    float share = 0.0f;

    if (enemyPower <= 0.0f)
        ratio = (isInSpace ? own->mSpaceCount : own->mShipCount) + 2.0f;
    else if (ownPower > 0.0f)
        ratio = ownPower / enemyPower;
    else
        ratio = 1.0f - enemyShare;
    if (part > 0.01f) {
        share = gPhysicsThread->FUN_005531a8(0.85f, 1.15f) * part;
        if (share > 1.0f)
            share = part;
        if (share > 0.01f) {
            if (ratio >= 1.0f)
                share /= ratio;
            else if (ratio > 0.01f)
                share *= 1.0f - ratio;
            else
                share *= gPhysicsThread->GetRandomPart();
        }
    }
    if (enemyShare > 0.0f && share > 0.0f)
        share = (std::min)((std::max)((float)(share + mPlayer->GetNavalUnitWeight() * (enemyShare - share)), 0.0f), 1.0f);
    return share;
}

// of aircraft: on planets, only for where the player's own town is (in aoc:0049a695)
float EECPUnitSelector::ShareOfAircraft(EECPUnitSelectionGroup *group)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEPlayer *player = group->mPlayer;
    EETown *own = player->mTowns.empty() ? NULL : player->mTowns.back();
    EETown *enemy = group->mEnemy->mTowns.empty() ? NULL : group->mEnemy->mTowns.back();
    const EECPIntelligencePlayerFile *file = group->mEnemyFile;
    float share = 0.0f;

    if (map->GetIsPlanets() && group->mTask.mUnknown30) {
        EEAIContinent *there = DAT_00917bc8.FUN_0042c48a(DAT_00917bc8.FUN_00412f4c(group->mTask.mLocation.mTile.GetX(), group->mTask.mLocation.mTile.GetY()));

        if (own == NULL || there == NULL || there->mNumber != own->GetArea() || there->mKind == kContinentSpace)
            return 0.0f;
    }
    if (own != NULL && enemy != NULL) {
        if (own->GetArea() != enemy->GetArea() && !map->GetTerrainMesh().GetIsSpaceMap())
            share = gPhysicsThread->FUN_005531a8(0.1f, 0.3f);
        if (group->mEnemy->mTowns.size() <= player->mTowns.size() && enemy->mUnknown78 > own->mUnknown78 * 1.5f)
            share += gPhysicsThread->FUN_005531a8(0.2f, 0.4f);
    }
    if (group->mEnemyFile->FUN_0047d0e6(kFamily13) > group->mOwnFile->FUN_0047d0e6(kFamily13))
        share += gPhysicsThread->FUN_005531a8(0.05f, 0.2f);
    if (share <= 0.0f)
        share = map->GetIsPlanets() ? gPhysicsThread->FUN_005531a8(0.0f, 0.1f) : gPhysicsThread->FUN_005531a8(0.2f, 0.35f);
    share *= gPhysicsThread->FUN_005531a8(0.9f, 1.35f);
    if (share > 1.0f)
        share = 0.95f;
    else if (share < 0.001f)
        share = 0.0f;
    if (file->mAirPower > 0 && share > 0.0f) {
        const float enemyShare = (float)file->mAirPower / (file->GetPower() + file->mSpacePower);

        share = (std::min)((std::max)((float)(share + mPlayer->GetAirUnitWeight() * (enemyShare - share)), 0.0f), 1.0f);
    }
    return share;
}

void EECPUnitSelector::ChooseConquestShares(EECPUnitSelectionGroup *group)      // aoc:0049a695
{
    const S32 epoch = group->mPlayer->GetTechTree()->GetCurrentEpoch();
    EECPCombatStrategy *strategy = group->mStrategy;
    float rest = 1.0f;

    strategy->mSpaceShare = 0.0f;
    if (epoch >= 14 && EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsSpaceMap())
        strategy->mSpaceShare = ShareOfShips(group, true);
    rest -= strategy->mSpaceShare;
    if (epoch >= kEpochOfAircraft) {
        strategy->mAirShare = (std::min)(ShareOfAircraft(group), rest);
        rest -= strategy->mAirShare;
    }
    strategy->mNavalShare = (std::min)(ShareOfShips(group, false), rest);
    rest -= strategy->mNavalShare;
    strategy->mLandShare = rest < 0.0001f ? 0.0f : rest;
}

#endif
void EECPUnitSelector::FUN_00495033(EECPUnitSelectionGroup *group)
{
#ifdef PORT
    if (IsConquest()) {
        ChooseConquestShares(group);
        group->mStrategy->FUN_00473ce2(group->mOwnFile, group->mEnemyFile);
        return;
    }

#endif
    float rest = 1.0f;
    KEPT share = 0.0f;
    float enemyShare = 0.0f;

    // nobody asks for shares, so it always chooses them itself
    if (group->mStrategy->GetLandShare() + group->mStrategy->GetNavalShare() + group->mStrategy->GetAirShare()
        != 100.0f) {
        EEPlayer *player = group->mPlayer;

        if (player->GetTechTree()->GetCurrentEpoch() >= kEpochOfAircraft) {
            std::vector<EETown *> &enemyTowns = group->mEnemy->mTowns;

            if (enemyTowns.size() > 0 && player->FUN_0040dcce() != 0) {
                U16 there = (*enemyTowns.rbegin())->GetArea();

                if (there != (*player->mTowns.rbegin())->GetArea())
                    share = (float)gPhysicsThread->FUN_005531a8(0.1f, 0.3f);
                if (enemyTowns.size() <= player->mTowns.size()) {
                    U32 enemySize = (*enemyTowns.rbegin())->mUnknown78;
                    U32 ownSize = (*player->mTowns.rbegin())->mUnknown78;

                    if ((KEPT)enemySize > (KEPT)ownSize * 1.5f)
                        share = (float)(share + gPhysicsThread->FUN_005531a8(0.2f, 0.4f));
                }
                (*enemyTowns.rbegin())->FUN_0041135b((*player->mTowns.rbegin()));
            }

            S32 enemyGuns = group->mEnemyFile->FUN_0047d0e6(kFamily13);
            S32 guns = group->mOwnFile->FUN_0047d0e6(kFamily13);

            if (enemyGuns > guns)
                share = (float)(share + gPhysicsThread->FUN_005531a8(0.05f, 0.2f));
            if (share <= 0.0f)
                share = (float)gPhysicsThread->FUN_005531a8(0.2f, 0.35f);
            KEPT airShare = gPhysicsThread->FUN_005531a8(0.9f, 1.35f) * share;
            if (airShare <= 1.0f) {
                if (airShare < 0.001f)
                    airShare = 0.0f;
            } else {
                airShare = 0.95f;
            }
            if (group->mEnemyFile->GetPower() != 0) {
                KEPT enemyAir = group->mEnemyFile->GetAirPart();

                if (enemyAir > 0.0f && airShare > 0.0f) {
#ifdef PORT
                    if (IsFixed(kFixAircraftAndShipsAreWeighedAsNamed))
                        airShare = mPlayer->GetAirUnitWeight() * (enemyAir - airShare) + airShare;
                    else
#endif
                    airShare = mPlayer->GetNavalUnitWeight() * (enemyAir - airShare) + airShare;
                    airShare = LEAST_OF(airShare, 1.0f);
                    airShare = MOST_OF(0.0f, airShare);
                }
            }
            group->mStrategy->mAirShare = airShare;
            rest = 1.0f - group->mStrategy->GetAirShare();
        }
        share = 0.0f;
        if (DAT_00917bc8.FUN_0042c48a(DAT_00917bc8.FUN_00425db0(2)) != NULL) {
            S32 landTiles = DAT_00917bc8.mLandTileCount;
            S32 tiles = landTiles + DAT_00917bc8.mWaterTileCount;

            if (tiles > 0) {
                float ratio;

                if (group->mEnemyFile->GetPower() != 0)
                    enemyShare = group->mEnemyFile->GetNavalPart();
                if (group->mEnemyFile->mNavalPower > 0) {
                    if (group->mOwnFile->mNavalPower != 0)
                        ratio = (KEPT)group->mOwnFile->mNavalPower / group->mEnemyFile->mNavalPower;
                    else
                        ratio = 1.0f - enemyShare;
                } else {
                    ratio = group->mOwnFile->mShipCount + 2.0f;
                }

                KEPT water = 1.0f - (KEPT)landTiles / tiles;

                if (water > 0.01f) {
                    share = gPhysicsThread->FUN_005531a8(0.85f, 1.15f) * (float)water;
                    if (share > 1.0f)
                        share = (float)water;
                    if (share > 0.01f) {
                        if (ratio > 1.0f)
                            share = share / ratio;
                        else if (ratio > 0.01f)
                            share *= 1.0f - ratio;
                        else
                            share = gPhysicsThread->GetRandomPart() * (float)share;
                    }
                }
                if (enemyShare > 0.0f && share > 0.0f) {
#ifdef PORT
                    if (IsFixed(kFixAircraftAndShipsAreWeighedAsNamed))
                        share = mPlayer->GetNavalUnitWeight() * (enemyShare - share) + share;
                    else
#endif
                    share = mPlayer->GetAirUnitWeight() * (enemyShare - share) + share;
                    share = LEAST_OF(share, 1.0f);
                    share = MOST_OF(0.0f, share);
                }
            }
        }
        if (share > rest)
            share = rest;
        group->mStrategy->mNavalShare = share;
        KEPT left = rest - share;
        if (left < 0.0001f)
            left = 0.0f;
        group->mStrategy->mLandShare = left;
    }
    group->mStrategy->FUN_00473ce2(group->mOwnFile, group->mEnemyFile);
}

void EECPUnitSelector::FUN_00495569(EECPUnitSelectionGroup *group)
{
    EEAIFOUnitsToKillForMilitary scoring(mPlayer, 0, 0, 0);
    EECPUnitRequirement others;
    float strength = group->mEnemyFile->mStrength;
    S32 size = 0;
    U32 wonders = 0;
    S32 citizens = FUN_0042d0de(mPlayer);
    S32 missing;
    bool isOpen;

    SPEND(48, group->mUnits.size());
    if (citizens > 0)
        scoring.mCitizens = citizens;
    if (group->mTask.mUnknown30 && group->mTask.mTarget != NULL && !group->mTask.mTarget->mPlayer->mUnknown467
        && group->mTask.mTarget->FUN_0040dce7() != NULL
        && group->mTask.mTarget->FUN_0040dce7()->mData->mKind == kTechWonder) {
        // it can lose by the wonders of a team: then it sends all it has
        EETeam &team = EEWorld::DAT_00918300.GetTeam(group->mTask.mTarget->GetPlayer()->FUN_0055701a());

        for (S32 i = team.GetPlayerCount() - 1; i >= 0; i--)
            wonders += EEWorld::DAT_00918300.GetPlayer(team.GetPlayer(i))->mUnknown8f8.FUN_0040dd91();
        if (wonders >= EEWorld::DAT_00918300.mUnknownb88) {
            citizens = mPlayer->mCivilization->mUnits->FUN_0048f819();
            scoring.mCitizens = citizens - 5 > 0 ? citizens - 5 : 0;
        }
    }
    scoring.mPopulation = scoring.mTransports + scoring.mCitizens;

    S32 killed = mPlayer->FUN_00430d40(&scoring, false);
    S32 room = mPlayer->mCombatManager->FUN_0047049e() + killed;
    KEPT factor;

    if (group->mStrategy->mKind == kStrategyDefense || group->mStrategy->mKind == kStrategyDeathmatchDefense)
        factor = RandomPercent(mPlayer->mDefenseGroupSizeMin, mPlayer->mDefenseGroupSizeMax);
    else
        factor = RandomPercent(mPlayer->mUnknownce8, mPlayer->mUnknownce4);

    EECPCombatStrategy *strategy = group->mStrategy;

    if (strategy->mSize <= 0) {
        size = (S32)(factor * strength);
        if (size > 0) {
            if (strategy->mKind == kStrategyAttack || strategy->mKind == kStrategyDeathmatchAttack)
                size = (S32)(mPlayer->FUN_0043103f() * size);
        } else {
            size = 1;
        }
        if (mPlayer->FUN_00431141()
            && (group->mStrategy->mKind == kStrategyAttack || group->mStrategy->mKind == kStrategyDeathmatchAttack)
            && gPhysicsThread->GetTime() <= mPlayer->mUnknowneec)
        {
            KEPT more = mPlayer->mUnknownbe0;

            size = (S32)URoundUp(more * size);
        }
    } else {
        size = strategy->mSize;
        if (strategy->mKind == kStrategyDeathmatchAttack || strategy->mKind == kStrategyDeathmatchDefense)
            goto chosen;
        isOpen = true;
        if (strategy->FUN_00473b9e() > 0)
            isOpen = group->mStrategy->mRequirements[0].mKind != kUnitsSpecified;
        if (!isOpen)
            goto chosen;
    }
    if (size > room) {
        if (room > 0) {
            missing = size - room;

            S32 left = group->mAvailableUnits.size() - missing;

            if (left < 0)
                size += left;
            if (missing >= (S32)group->mAvailableUnits.size())
                missing = group->mAvailableUnits.size();
        } else {
            if (size >= (S32)group->mAvailableUnits.size())
                size = group->mAvailableUnits.size();
            missing = size;
            group->mStrategy->mRequirements.clear();
            group->mStrategy->mUsesFavorites = false;
        }
        if (missing > 0) {
            others.mKind = kUnitsMostNumerous;
            others.mCount = missing;
            others.mLeft = missing;
            group->mStrategy->FUN_0049740f().insert(group->mStrategy->FUN_0049740f().begin(), others);
        }
    }
chosen:
    if (size <= 0)
        size = 0;
    strategy = group->mStrategy;
    strategy->mSize = size;
    strategy->mLeft = size;
}

void EECPUnitSelector::FUN_00495935(EECPUnitSelectionGroup *group)
{
    EECPUSGatherUnitsFromDefendingGroups screener(mPlayer, true, false);

    mPlayer->mCombatManager->mDefenseCommander->FUN_00475938(screener, group->mAvailableUnits);
    for (S32 i = group->mAvailableUnits.size() - 1; i >= 0; i--) {
        U32 id = group->mAvailableUnits[i]->mUnitID;

        if (std::find(group->mUnits.begin(), group->mUnits.end(), id) != group->mUnits.end())
            group->mAvailableUnits.erase(group->mAvailableUnits.begin() + i);
    }
    std::for_each(group->mAvailableUnits.begin(), group->mAvailableUnits.end(), Referencer());
}

bool EECPUSGatherUnitsFromDefendingGroups::FUN_00495a59(EEComplexUnit *unit) const
{
    EEUnitClass *unitClass = unit->mClass;
    bool result = true;

    if (mForAttack)
        result = unitClass->mField_2eb;
    if (result && mForDefense)
        result = unitClass->mField_2ec;
    if (result) {
        EECPAttackSubGroup *group = mPlayer->mCombatManager->mAttackCommander->FUN_0045125d(unit);

        if (group != NULL) {
            if (group->mState != kGroupState2006 && group->mState != kGroupState8001 && group->mRole >= 0
                && (group->mRole <= 1 || group->mRole == 3))
                result = group->mGroup->mContinent == 0;
            else
                result = false;
        }
    }
    return result;
}

void EECPUnitSelector::FUN_00495adb(EECPUnitSelectionGroup *group)
{
    mPlayer->mCombatManager->mPersonnel->FUN_00496748(&group->mAvailable);
    mPlayer->FUN_00430205(group->mBuildable, EEAIFOCurrentlyBuildableUnitScreener(mPlayer));
    if (group->mStrategy->mKind == kStrategyAttack || group->mStrategy->mKind == kStrategyDeathmatchAttack)
        FUN_00495935(group);
    FUN_00495dbc(group->mBuildable);
}

void EECPUnitSelector::FUN_00495b40(EEUnitClass *unitClass, std::map<U32, S32> &weights, Classes &classes)
{
    if (unitClass != NULL) {
        Classes::iterator kind;
        std::map<U32, S32>::iterator at;

        if (unitClass->mField_228 != 0) {
            kind = classes.find(unitClass->mField_228);
            if (kind != classes.end()) {
                at = weights.find((*kind).first);
                if (at != weights.end())
                    (*at).second += 3;
                else
                    weights.insert(std::make_pair((*kind).first, 3));
            }
        }
        SPEND(16, classes.size());
        if (unitClass->mField_22c != 0) {
            kind = classes.find(unitClass->mField_22c);
            if (kind != classes.end()) {
                at = weights.find((*kind).first);
                if (at != weights.end())
                    (*at).second += 2;
                else
                    weights.insert(std::make_pair((*kind).first, 2));
            }
        }
        if (unitClass->mField_230 != 0) {
            kind = classes.find(unitClass->mField_230);
            if (kind != classes.end()) {
                at = weights.find((*kind).first);
                if (at != weights.end())
                    (*at).second++;
                else
                    weights.insert(std::make_pair((*kind).first, 1));
            }
        }
    }
}

void EECPUnitSelector::FUN_00495c89(EECPUnitSelectionGroup *group)
{
    group->mEnemyFile = mPlayer->mCombatManager->mIntelligence->FUN_0044471f(group->mEnemy);
    group->mEnemyFile->FUN_0047cbcc(mPlayer, false, false);
    group->mOwnFile = mPlayer->mCombatManager->mIntelligence->FUN_0044471f(group->mPlayer);
    group->mOwnFile->FUN_0047cbcc(mPlayer, false, false);
}

bool EECPUnitSelector::FUN_00495cec(U32 unitClass, Classes &classes)
{
    Classes::iterator at;
    bool result = false;

    for (at = classes.begin(); at != classes.end(); ++at)
        for (S32 i = (*at).second->size() - 1; i >= 0; i--)
            if ((*(*at).second)[i] == unitClass) {
                result = true;
                at = classes.end();
                break;
            }
    return result;
}

bool EECPUnitSelector::FUN_00495d5b(U32 unitClass, EEAIFOPAvailablePersonnelGatherer &units)
{
    bool result = mPlayer->GetTechTree()->GetIsAvailable(EEUnitClass::GetTechOf(unitClass));

    if (!result)
        result = units.mUnits.find(unitClass) != units.mUnits.end();
    return result;
}

void EECPUnitSelector::FUN_00495dbc(Classes &classes)
{
    EEUnitSet *keptSet = DAT_00917570.GetSet(kSetKept);
    Classes::iterator at;
    std::vector<U32> kept;
    SPEND(24, kept.size());

    for (at = classes.begin(); at != classes.end(); ++at) {
        std::vector<U32> *kind = (*at).second;

        if (kind->size() > 0) {
            std::sort(kind->begin(), kind->end(), NewestEpochSorter());

            S32 epoch = 0;
            U32 count;

            for (count = 0; count < kind->size(); count++) {
                S32 its = ClassOf((*kind)[count])->mEpoch;

                if (its < epoch)
                    break;
                epoch = its;
            }
            for (U32 i = count; i < kind->size(); i++)
                if (ClassOf(kind->begin()[i])->FUN_00404b37() || keptSet->FUN_0052bfa4(kind->begin()[i]))
                    kept.push_back((*kind)[i]);
            if (count < kind->size())
                kind->erase(kind->begin() + count, kind->end());
            if (kept.size() != 0) {
                kind->insert(kind->end(), kept.begin(), kept.end());
                kept.clear();
            }
        }
    }
}

U32 EECPUnitSelector::FUN_00496002(U32 family, Classes &classes)
{
    Classes::iterator at = classes.find(family);
    U32 result = 0;

    if (at != classes.end())
        result = (*(*at).second)[gPhysicsThread->FUN_005531c2(0, (*at).second->size() - 1)];
    return result;
}

U32 EECPUnitSelector::FUN_00496056(S32 classType, Classes &classes)
{
    Classes::iterator at;
    std::vector<U32> found;
    SPEND(4, found.size());
    U32 result = 0;

    for (at = classes.begin(); at != classes.end(); ++at)
        for (S32 i = (*at).second->size() - 1; i >= 0; i--) {
            U32 index = (*(*at).second)[i];
            EEUnitClass *unitClass = ClassOf(index);

            if (unitClass != NULL && unitClass->mClassType == classType)
                found.push_back(index);
        }
    if (found.size() > 0)
        result = found[gPhysicsThread->FUN_005531c2(0, found.size() - 1)];
    return result;
}

void EECPUnitSelector::FUN_00496134(EECPUnitSelectionGroup *group)
{
    Classes::iterator at;

    if (group->mStrategy->mKind != kStrategyDeathmatchAttack && group->mStrategy->mKind != kStrategyDeathmatchDefense) {
        at = group->mBuildable.begin();
        while (at != group->mBuildable.end()) {
            std::vector<U32> *kind = (*at).second;

            if (kind->size() != 0) {
                std::vector<U32>::iterator last =
                    std::remove_if(kind->begin(), kind->end(), UnfitClass(group->mStrategy->mKind));

                if (kind->end() != last)
                    kind->erase(last, kind->end());
            }
            if (kind->size() == 0) {
                at = group->mBuildable.erase(at);
                delete kind;
            } else {
                ++at;
            }
        }
    }
}

// for EECPAttackGroup.cpp
template void FUN_00440311(UNCHANGED std::vector<EEAIChokePoint *>::iterator &first,
                           UNCHANGED std::vector<EEAIChokePoint *>::iterator &last);
