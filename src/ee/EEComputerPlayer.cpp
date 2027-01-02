#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEComputerPlayer.h"

#include "../common/Edition.h"
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "CivilizationBuilder.h"
#include "EEArtificialIntelligence.h"
#include "EECPResourceCenter.h"
#include "EECPUnitManager.h"
#include "DbCPBehavior.h"
#include "EEAIContinentManager.h"
#include "EEAIFOUnitSelectionScreener.h"
#include "EEAIFOUnitsToKillScoringBase.h"
#include "EEActiveGroup.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatManager.h"
#include "EECPDefenseCommander.h"
#include "EECPDiplomacyManager.h"
#include "EECPExplorationManager.h"
#include "EECPPersonnel.h"
#include "EECPPlayerInteractionManager.h"
#include "EECPResearchManager.h"
#include "EECPResourceManager.h"
#include "EECPUMGatherUnitsScreenBase.h"
#include "EECPWallManager.h"
#include "EETechTree.h"
#include "EEUCUpgradeTable.h"
#include "EEUGLocation.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../../port/FairComputer.h"
#endif

#include <algorithm>
#include <math.h>

#ifdef PORT
const U32 kFirstFavoriteSpace = 730;            // the unit class before there is a choice (our name)
#endif

const UString EEComputerPlayer::DAT_008cf598("EEComputerPlayer-Data");
const UString EEComputerPlayer::DAT_008cf580("EEComputerPlayer-CPU Only Flag");

// The areas nearest to a place first (our names, these two)
struct AreaSorter {
    AreaSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(EECPResourceCenter *a, EECPResourceCenter *b) const;

    U2DPoint<S32> mFrom;
};

// and units
struct UnitSorter {
    UnitSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(EEUnit *a, EEUnit *b) const;

    U2DPoint<S32> mFrom;
};

// (our name)
template <class T>
U32 DeleteAll(T &items)
{
    U32 count = 0;

    for (typename T::iterator item = items.begin(); item != items.end(); ++item) {
        delete *item;
        count++;
    }
    items.clear();
    return count;
}

// These two are our names
inline S32 GetRandom(S32 least, S32 most)
{
    return gPhysicsThread->FUN_005531c2(least, most);
}

inline S32 Limit(S32 value, S32 least, S32 most)
{
    if (value < least)
        value = least;
    if (value > most)
        value = most;
    return value;
}

void EEArtificialIntelligence::FUN_0042f30a()
{
    mPlayers.clear();
    for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEComputerPlayer *player = EEWorld::DAT_00918300.GetPlayer(i)->mComputerPlayer;

        if (player != NULL)
            mPlayers.push_back(player);
    }
    if (mPlayers.size() > 0)
        mInterval = 1000 / mPlayers.size();
    mNext = 0;
    mNextTime = 0;
}

void EEArtificialIntelligence::FUN_0042f395()
{
    U32 now = gPhysicsThread->mTime;

    if (now >= mNextTime && mPlayers.size() > 0) {
        EEComputerPlayer *player = mPlayers[mNext];

        if (player->mUnknownef9)
            player->FUN_0043f91a(now);
        mNext++;
        if (mNext == mPlayers.size())
            mNext = 0;
        mNextTime = now + mInterval;
    }
}

#pragma optimize("", off)
bool AreaSorter::operator()(EECPResourceCenter *a, EECPResourceCenter *b) const
{
    S32 distance;
    S32 thatDistance;
    bool result;
    U2DPoint<S32> first;
    U2DPoint<S32> second;

    a->FUN_0048844c(first);
    b->FUN_0048844c(second);
    distance = mFrom.DistanceToSquared(first);
    thatDistance = mFrom.DistanceToSquared(second);
    result = distance < thatDistance;
    return result;
}

bool UnitSorter::operator()(EEUnit *a, EEUnit *b) const
{
    U2DPoint<S32> first(a->mTileX, a->mTileY);
    S32 distance = mFrom.DistanceToSquared(first);
    U2DPoint<S32> second(b->mTileX, b->mTileY);
    S32 thatDistance = mFrom.DistanceToSquared(second);

    return distance < thatDistance;
}
#pragma optimize("", on)

EEComputerPlayer::EEComputerPlayer(const UWideString &name, U32 number)
    : EEPlayer(name, number)
{
    FUN_00431697();
    mComputerPlayer = dynamic_cast<EEComputerPlayer *>(this);
}

EEComputerPlayer::EEComputerPlayer()
{
    FUN_00431697();
    mComputerPlayer = dynamic_cast<EEComputerPlayer *>(this);
}

EEComputerPlayer::~EEComputerPlayer()
{
    for (S32 i = mToKill.size() - 1; i >= 0; i--)
        if (mToKill[i] != NULL)
            mToKill[i]->FUN_004fcad3();
    mToKill.clear();
    delete mExploration;
    delete mDiplomacy;
    delete mCombatManager;
    delete mCivilization;
    delete mInteraction;
    DeleteAll(mAreas);
}

void EEComputerPlayer::FUN_0042f783(S32 resource, S32 amount)
{
    EEPlayer::FUN_0042f783(resource, amount);
    mCivilization->mResources->FUN_0048b6e8(resource, amount);
}

void EEComputerPlayer::FUN_0042f7a5()
{
    float peopleWeight = DAT_008cfa80[92].c;
    float limitWeight = DAT_008cfa80[93].c;
    S32 limit = EEPlayer::FUN_00556ebc(0);
    bool isLast = false;
    S32 most = 0;
    bool isDeathmatch = FUN_00431141();

    if (!mIgnoresHumansLevel) {
        for (U32 i = 0; i < EEWorld::DAT_00918300.FUN_0044131b() && !isLast; i++)
            SPEND(4, EEWorld::DAT_00918300.mTeams.size()), isLast = EEWorld::DAT_00918300.mTeams[i].mVictoryCondition->FUN_0052c3a0()
                && !EEWorld::DAT_00918300.mTeams[i].FUN_004413d0(GetPlayerNumber());
        if (!isLast && !isDeathmatch) {
            for (U32 number = 1; number < EEWorld::DAT_00918300.mPlayerCount; number++) {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);

                if (player->Slot74()) {
                    S32 population = player->FUN_00556e11(true, true);

                    if (population >= limit)
                        population = limit;
                    if (most <= population)
                        most = population;
                }
            }
            mUnknownccc = URound((limit * limitWeight + most * peopleWeight) / (limitWeight + peopleWeight));
            mUnknownccc = URound(mUnknownccc * FUN_00431163());
        } else
            mUnknownccc = limit;
    }
}

void EEComputerPlayer::FUN_0042f912(U32 time)
{
    std::vector<S32> tasks;
    SPEND(33, tasks.size());
    std::vector<S32> later;             // these in any order
    U32 untilAttack = 0;
    U32 untilAdvance = 0;
    U32 attackMargin = mUnknowne24 * 1000;
    U32 advanceMargin = mUnknowne28 * 1000;
    U32 count;
    S32 most = 1 + mPrioritiesMore;
    U32 i;

    if (mUnknowned8 > time)
        untilAttack = mUnknowned8 - time;
    if (mCivilization->mNextEpochAdvanceTime > time)
        untilAdvance = mCivilization->mNextEpochAdvanceTime - time;
    mCivilization->mAdvances = false;
    mCivilization->mResources->mIsActive = false;
    mCivilization->mResearch->mIsActive = false;
    mCivilization->mUnits->mIsActive = false;
    mCivilization->mBuilds = false;
    mCivilization->mBuildsHouses = false;
    mCombatManager->mDefenseCommander->mIsActive = false;
    mExploration->mIsActive = false;
    mCombatManager->mIsActive = false;
#ifdef PORT
    if (FUN_00431156() || PlaysFair()) {
#else
    if (FUN_00431156()) {
#endif

        S32 task = kTaskAdvance;
        tasks.push_back(task);
        task = kTaskGather;
        tasks.push_back(task);
        task = kTaskResearch;
        tasks.push_back(task);
        task = kTaskTrain;
        tasks.push_back(task);
        task = kTaskBuild;
        tasks.push_back(task);
        task = kTask5;
        tasks.push_back(task);
        task = kTaskDefend;
        tasks.push_back(task);
        task = kTaskExplore;
        tasks.push_back(task);
        task = kTaskImprove;
        tasks.push_back(task);
        task = kTaskGranaries;
        tasks.push_back(task);
        most = tasks.size();
    } else {
        switch (mUnknowna28) {
        case 2:
            if (FUN_0043f66f(kTaskImprove, kGold))
                tasks.push_back(kTaskImprove);
            if ((FUN_0043f66f(kTaskDefend, kFood) && FUN_0043f66f(kTaskDefend, kGold)
                 && FUN_0043f66f(kTaskDefend, kIron))
                || mUnknownef8 || mUnknownef7)
                tasks.push_back(kTaskDefend);
            if (FUN_0043f66f(kTaskBuild, kWood) && FUN_0043f66f(kTaskBuild, kStone))
                tasks.push_back(kTaskBuild);
            if (untilAttack > attackMargin && FUN_0043f66f(kTaskTrain, kFood))
                tasks.push_back(kTaskTrain);
            if (FUN_0043f66f(kTaskGather, kWood))
                tasks.push_back(kTaskGather);
            if (FUN_0043f66f(kTaskGranaries, kWood))
                tasks.push_back(kTaskGranaries);
            if (FUN_0043f66f(kTaskResearch, kGold))
                later.push_back(kTaskResearch);
            if (untilAdvance < advanceMargin && untilAttack > attackMargin)
                later.push_back(kTaskAdvance);
            if (FUN_0043f66f(kTaskExplore, kFood) && FUN_0043f66f(kTaskExplore, kGold)
                && FUN_0043f66f(kTaskExplore, kIron))
                later.push_back(kTaskExplore);
            break;
        case 1:
            if (untilAdvance < advanceMargin && untilAttack > attackMargin)
                tasks.push_back(kTaskAdvance);
            if (FUN_0043f66f(kTaskResearch, kGold))
                tasks.push_back(kTaskResearch);
            if (FUN_0043f66f(kTaskGather, kWood))
                tasks.push_back(kTaskGather);
            if (untilAttack > attackMargin && FUN_0043f66f(kTaskTrain, kFood))
                tasks.push_back(kTaskTrain);
            if (FUN_0043f66f(kTaskBuild, kWood) && FUN_0043f66f(kTaskBuild, kStone))
                tasks.push_back(kTaskBuild);
            if (FUN_0043f66f(kTaskGranaries, kWood))
                tasks.push_back(kTaskGranaries);
            if ((FUN_0043f66f(kTaskDefend, kFood) && FUN_0043f66f(kTaskDefend, kGold)
                 && FUN_0043f66f(kTaskDefend, kIron))
                || mUnknownef8 || mUnknownef7)
                later.push_back(kTaskDefend);
            if (FUN_0043f66f(kTaskExplore, kFood) && FUN_0043f66f(kTaskExplore, kGold)
                && FUN_0043f66f(kTaskExplore, kIron))
                later.push_back(kTaskExplore);
            if (FUN_0043f66f(kTaskImprove, kGold))
                later.push_back(kTaskImprove);
            break;
        case 0:
            if (untilAttack > attackMargin && FUN_0043f66f(kTaskTrain, kFood))
                tasks.push_back(kTaskTrain);
            if (FUN_0043f66f(kTaskGather, kWood))
                tasks.push_back(kTaskGather);
            if (untilAdvance < advanceMargin && untilAttack > attackMargin)
                tasks.push_back(kTaskAdvance);
            if ((FUN_0043f66f(kTaskDefend, kFood) && FUN_0043f66f(kTaskDefend, kGold)
                 && FUN_0043f66f(kTaskDefend, kIron))
                || mUnknownef8 || mUnknownef7)
                tasks.push_back(kTaskDefend);
            if (FUN_0043f66f(kTaskBuild, kWood) && FUN_0043f66f(kTaskBuild, kStone))
                tasks.push_back(kTaskBuild);
            if (FUN_0043f66f(kTaskExplore, kFood) && FUN_0043f66f(kTaskExplore, kGold)
                && FUN_0043f66f(kTaskExplore, kIron))
                tasks.push_back(kTaskExplore);
            if (FUN_0043f66f(kTaskGranaries, kWood))
                later.push_back(kTaskGranaries);
            if (FUN_0043f66f(kTaskResearch, kGold))
                later.push_back(kTaskResearch);
            if (FUN_0043f66f(kTaskImprove, kGold))
                later.push_back(kTaskImprove);
            break;
        }
        // what these loops did, the original's compiler left out
        for (i = 0; i < tasks.size(); i++)
            tasks[i];
        for (i = 0; i < later.size(); i++)
            later[i];
        if (tasks.size() > 0 && later.size() > 0) {
            std::vector<S32>::iterator first = later.begin();
            std::vector<S32>::iterator last = later.end();

            FUN_00440311(later.begin(), later.end());
            tasks.insert(tasks.end(), later.begin(), later.end());
            for (i = 0; i < tasks.size(); i++)
                tasks[i];
            for (i = 0; i < later.size(); i++)
                later[i];
        }
    }

    for (i = 0, count = tasks.size(); i < count && i < most; i++) {
        tasks[i];
        switch (tasks.begin()[i]) {
        case kTaskAdvance:
            mCivilization->mAdvances = true;
            break;
        case kTaskGather:
            mCivilization->mResources->mIsActive = true;
            break;
        case kTaskResearch:
            mCivilization->mResearch->mIsActive = true;
            break;
        case kTaskTrain:
            mCivilization->mUnits->mIsActive = true;
            break;
        case kTaskBuild:
            mCivilization->mBuilds = true;
            break;
        case kTaskDefend:
            mCombatManager->mDefenseCommander->mIsActive = true;
            break;
        case kTaskExplore:
            mExploration->mIsActive = true;
            break;
        case kTaskImprove:
            mCombatManager->mIsActive = true;
            break;
        case kTaskGranaries:
            mCivilization->mBuildsHouses = true;
            break;
        case kTask5:
            break;
        }
    }
}

void EEComputerPlayer::FUN_005553de(EEComplexUnit *unit)
{
    unit->SetUnknown341(true);
    mCombatManager->FUN_00471f8e(unit);
    unit->SetUnknown324(290008);
}

void EEComputerPlayer::FUN_00430205(std::map<U32, std::vector<U32> *> &classes,
                                    const EEAIFOUnitSelectionScreener &screener)
{
    for (U32 i = 0; i < kUnitClassCount; i++) {
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];

        if (unitClass != NULL && unitClass->mInGame && screener.FUN_0042d99d(unitClass)) {
            std::map<U32, std::vector<U32> *>::iterator at = classes.find(unitClass->mField_224);

            if (at != classes.end())
                (*at).second->push_back(unitClass->GetIndex());
            else if (unitClass->mField_224 != 0) {
                std::vector<U32> *indices = new std::vector<U32>;

                indices->push_back(unitClass->GetIndex());
                classes.insert(std::make_pair(unitClass->mField_224, indices));
            }
        }
    }
}

bool EEComputerPlayer::FUN_0055574d(S32 technology, S32 a, S32 b, bool c, S32 d, UWideString *text)
{
    bool result = true;

    if (technology < 0 || technology >= kEpochCount) {
        result = EEPlayer::FUN_0055574d(technology, a, b, c, d, text);
        if (result) {
            EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

            if (node != NULL && node->mData->mKind != 5)
                result = true;
            else
                result = false;
        }
    }
    return result;
}

void EEComputerPlayer::FUN_0043033e(EEPlayer *a, bool b)
{
    mCombatManager->FUN_0046fd01(a, b);
    EEPlayer::FUN_0043033e(a, b);
}

void EEComputerPlayer::FUN_00430367()
{
    std::map<U32, std::vector<U32> *> classes;
    std::map<U32, std::vector<U32> *>::iterator at;

    FUN_00430205(classes, EEAIFOFavoriteUnitScreener(this, true, false, false, mTechTree->GetCurrentEpoch(), 0));
    if (classes.size() > 0) {
        S32 index = gPhysicsThread->FUN_005531c2(0, classes.size() - 1);

        at = classes.begin();
        for (S32 i = 0; i < index; i++)
            ++at;
        index = gPhysicsThread->FUN_005531c2(0, (*at).second->size() - 1);
        mFavoriteAir = (*(*at).second)[index];
        for (at = classes.begin(); at != classes.end(); ++at)
            delete (*at).second;
    }
    mFavorites.push_back(std::make_pair(mFavoriteAir, mTechTree->GetCurrentEpoch()));
}

void EEComputerPlayer::FUN_00430492()
{
    std::map<U32, std::vector<U32> *> classes;
    std::map<U32, std::vector<U32> *>::iterator at;

    FUN_00430205(classes, EEAIFOFavoriteUnitScreener(this, false, true, false, mTechTree->GetCurrentEpoch(), 0));
    if (classes.size() > 0) {
        S32 index = gPhysicsThread->FUN_005531c2(0, classes.size() - 1);

        at = classes.begin();
        for (S32 i = 0; i < index; i++)
            ++at;
        index = gPhysicsThread->FUN_005531c2(0, (*at).second->size() - 1);
        mFavoriteLand = (*(*at).second)[index];
        for (at = classes.begin(); at != classes.end(); ++at)
            delete (*at).second;
    }
    mFavorites.push_back(std::make_pair(mFavoriteLand, mTechTree->GetCurrentEpoch()));
}

void EEComputerPlayer::FUN_004305bd()
{
    std::map<U32, std::vector<U32> *> classes;
    std::map<U32, std::vector<U32> *>::iterator at;

    FUN_00430205(classes, EEAIFOFavoriteUnitScreener(this, false, false, true, mTechTree->GetCurrentEpoch(), 0));
    if (classes.size() > 0) {
        S32 index = gPhysicsThread->FUN_005531c2(0, classes.size() - 1);

        at = classes.begin();
        for (S32 i = 0; i < index; i++)
            ++at;
        index = gPhysicsThread->FUN_005531c2(0, (*at).second->size() - 1);
        mFavoriteNaval = (*(*at).second)[index];
        for (at = classes.begin(); at != classes.end(); ++at)
            delete (*at).second;
    }
    // the original's bug: not mFavoriteNaval, so no ship ever is a favourite in there
#ifdef PORT
    if (IsFixed(kFixFavoriteShipsAreRemembered))
        mFavorites.push_back(std::make_pair(mFavoriteNaval, mTechTree->GetCurrentEpoch()));
    else
#endif
    mFavorites.push_back(std::make_pair(mFavoriteLand, mTechTree->GetCurrentEpoch()));
}

#ifdef PORT
// aoc:0042e0b8
void EEComputerPlayer::ChooseFavoriteSpace()
{
    std::map<U32, std::vector<U32> *> classes;
    EEAIFOFavoriteUnitScreener screener(this, false, false, false, mTechTree->GetCurrentEpoch(), 0);

    screener.mInSpace = true;
    FUN_00430205(classes, screener);
    if (classes.size() > 0) {
        std::map<U32, std::vector<U32> *>::iterator at = classes.begin();

        std::advance(at, gPhysicsThread->FUN_005531c2(0, classes.size() - 1));
        mFavoriteSpace = (*at->second)[gPhysicsThread->FUN_005531c2(0, at->second->size() - 1)];
        for (at = classes.begin(); at != classes.end(); ++at)
            delete at->second;
    }
    mFavorites.push_back(std::make_pair(mFavoriteSpace, mTechTree->GetCurrentEpoch()));
}
#endif

void EEComputerPlayer::FUN_004306e8()
{
    EEPlayer::FUN_004306e8();
}

void EEComputerPlayer::FUN_00555ce7(EEUnit *unit)
{
    EEPlayer::FUN_00555ce7(unit);
    if (unit->mClass->Slot54()) {
        for (U32 i = 0, count = mAreas.size(); i < count; i++)
            mAreas[i]->FUN_0048746d(unit);
        mCivilization->mUnits->FUN_0048ee84(unit);
    }
}

S32 EEComputerPlayer::FUN_00555e93(bool hasUnits, bool hasQueued)
{
    EECPUGatherHeroesCount heroes(this, hasUnits, hasQueued);

    if (mCivilization != NULL && mCivilization->mUnits != NULL) {
        mCivilization->mUnits->FUN_0048f18f(heroes);
        return heroes.GetTotal();
    }
    return EEPlayer::FUN_00555e93(hasUnits, hasQueued);
}

void EEComputerPlayer::FUN_004307a7()
{
    std::vector<EEUnit *> resources;
    U2DPoint<S32> start;
    U2DPoint<S32> middle;
    std::vector<EEUnit *> unused;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEPlayer *nature = EEWorld::DAT_00918300.GetPlayer(0);
    U32 fish = 0;
    S32 distance = mDropOffDistance;
    bool isIslands = map != NULL && map->GetIsApart();
    U32 i;
    U32 count;
    EECPResourceCenter *area;

    start = mCivilization->mBuild->mStart;
    if (nature != NULL && start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        FUN_004312e3(resources, fish);

        for (i = 0, count = resources.size(); i < count; i++) {
            EEUnit *resource = resources[i];
            bool isIn = false;

            for (U32 j = 0, areas = mAreas.size(); j < areas && !isIn; j++)
                if (mAreas[j]->FUN_00488949(resource)) {
                    mAreas[j]->FUN_004873f0(resource);
                    isIn = true;
                }
            if (!isIn) {
                area = new EECPResourceCenter(this, resource);

                mAreas.push_back(area);
            }
        }
        std::sort(mAreas.begin(), mAreas.end(), AreaSorter(start));

        std::deque<EEComplexUnit *> *capitols = mCivilization->mUnits->FUN_0048f8af(41);

        if (capitols != NULL && capitols->size() > 0) {
            EEComplexUnit *capitol = capitols->front();

            if (capitol != NULL) {
                bool isIn = false;

                if (mAreas.size() > 0) {
                    mAreas[0]->FUN_0048746d(capitol);
                    if (mAreas[0]->mDropOff == capitol)
                        isIn = true;
                }
                if (!isIn) {
                    area = new EECPResourceCenter(this, NULL);

                    area->SetDropOff(capitol);
                    mAreas.insert(mAreas.begin(), area);
                }
                mCivilization->mWalls->FUN_00498017(capitol);
            }
        }

        S32 nearest = distance * distance * 36;

        SPEND(9, mAreas.size());
        for (i = 0, count = mAreas.size(); i < count; i++) {
            mAreas[i]->FUN_0048844c(middle);
            bool isNear = false;

            if (start.DistanceToSquared(middle) < nearest) {
                if (isIslands) {
                    EEAIContinent *there = DAT_00917bc8.FUN_0041c537(middle.GetX(), middle.GetY());

#ifdef PORT
                    EEAIContinent *home = DAT_00917bc8.FUN_0041c537(start.GetX(), start.GetY());

                    if (there == home
                        || (IsConquest() && there != NULL && home != NULL
                            && DAT_00917bc8.AreJoined(there->mNumber, home->mNumber, this)))
#else
                    if (there == DAT_00917bc8.FUN_0041c537(start.GetX(), start.GetY()))
#endif
                        isNear = true;
                } else
                    isNear = true;
            }
            if (isNear)
                mAreas[i]->FUN_00488a50(true, false);
            else
                mAreas[i]->FUN_00488a50(false, false);
        }
        mUnknownefa = fish >= 10 && map != NULL && map->GetIsIslands();
    }
}

void EEComputerPlayer::FUN_00430b98()
{
    std::vector<EEUnit *> capitols;
    U2DPoint<S32> middle;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isIslands = map != NULL && map->GetIsApart();
    bool isDone = false;
    for (U32 i = 0, count = mAreas.size(); i < count && !isDone; i++)
        if (!mAreas[i]->mIsOwn) {
            mAreas[i]->FUN_0048844c(middle);

            bool isFree = true;

            // on islands not one where an enemy's capitol is
            if (isIslands)
                for (U32 number = 0; number < EEWorld::DAT_00918300.mPlayerCount; number++) {
                    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);

                    if (this != player && player->mIsEnemy[mPlayerNumber] != 0) {
                        FUN_006363cd(41, number, capitols);
                        for (std::vector<EEUnit *>::iterator capitol = capitols.begin();
                             capitol != capitols.end() && isFree; ++capitol) {
                            U16 there = DAT_00917bc8.FUN_00412f4c(middle.GetX(), middle.GetY());

                            if (DAT_00917bc8.FUN_0041e111(*capitol) == there)
                                isFree = false;
                        }
                    }
                }
            if (isFree) {
                FUN_0043142d(i)->FUN_00488a50(true, true);
                isDone = true;
            }
        }
}

S32 EEComputerPlayer::FUN_00430d40(EEAIFOUnitsToKillScoringBase *scoring, bool isNow)
{
    typedef std::multimap<S32, EEComplexUnit *, std::greater<S32> > Units;
    Units units;
    Units::iterator at;
    S32 count = 0;

    if (scoring->mPopulation > 0 && !mIgnoresHumansLevel) {
        for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mComplexUnit != NULL && scoring->FUN_0042cf5e(unit->GetComplexUnit()))
                units.insert(std::make_pair(scoring->FUN_0042cfb5(unit->GetComplexUnit()), unit->mComplexUnit));

        S32 population = 0;

        for (at = units.begin(); at != units.end() && population < scoring->mPopulation; ++at) {
            if ((*at).second->mUnknown347) {
                if (scoring->mCitizens <= 0)
                    continue;
                scoring->mCitizens--;
            } else if ((*at).second->mClass->FUN_00404b37()) {
                if (scoring->mTransports <= 0)
                    continue;
                scoring->mTransports--;
            }
            if (std::find(mToKill.begin(), mToKill.end(), (*at).second) == mToKill.end()) {
                population += (*at).second->mClass->FUN_00605692();
                if (isNow)
                    (*at).second->FUN_00616c31(true, false, false);
                else {
                    (*at).second->Reference();
                    mToKill.push_back((*at).second);
                }
                count++;
            }
        }
    }
    return count;
}

U16 EEComputerPlayer::FUN_00430ed6(EEUnit *unit)
{
    std::map<U16, U32>::iterator at;
    std::map<U16, U32> counts;
    std::vector<U2DPoint<S32> > tiles;
    U16 area;

    FUN_00633338(unit->mTileX, unit->mTileY, 1, tiles);
    for (std::vector<U2DPoint<S32> >::iterator tile = tiles.begin(); tile != tiles.end(); ++tile) {
        SPEND(2, tiles.size());
        area = DAT_00917bc8.FUN_005f84d8(*tile);
        if (area != 0)
            counts[area] = counts[area] + 1;
    }

    // the original's bug: with no area around, counts is empty and this reads its head
    U32 most;

#ifdef PORT
    if (counts.empty())
        return 0;
#endif
    at = counts.begin();
    area = (*at).first;
    most = (*at).second;
    for (++at; at != counts.end(); ++at)
        if ((*at).second > most) {
            area = (*at).first;
            most = (*at).second;
        }
    return area;
}

#ifdef PORT
U32 gFairPlayers = ~0u;

bool EEComputerPlayer::PlaysFair() const
{
    return (EEWorld::DAT_00918300.mOptions.mDifficultyLevel & kComputersPlayFair) != 0 && (gFairPlayers >> mPlayerNumber & 1) != 0;
}

bool EEComputerPlayer::IsExplored(EEUnit *unit) const
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(U2DPoint<S32>(unit->mTileX, unit->mTileY));

    return tile != NULL && tile->FUN_0040f478(mPlayerNumber) > 0;
}

// Nature's things are known where the land is explored, as the picture of it shows them
bool EEComputerPlayer::Knows(EEUnit *unit) const
{
    EEPlayer *owner = (EEPlayer *)unit->mPlayer;

    if (!PlaysFair() || owner == NULL || owner->mPlayerNumber == mPlayerNumber)
        return true;
    if (owner->mPlayerNumber == 0)
        return IsExplored(unit);
    return mLastSeen.find(unit->mUnitID) != mLastSeen.end();
}

void EEComputerPlayer::LookAround(U32 time)
{
    enum { kLookEvery = 2000, kIsRemembered = 120000 };         // milliseconds

    if (!PlaysFair() || time < mNextLook)
        return;
    // a saved game doesn't have what it saw: then it remembers the buildings where it has been. At a game's start that is nowhere
    bool isFirst = mNextLook == 0;
    mNextLook = time + kLookEvery;
    std::map<U32, U32> seen;
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);

        if (other == NULL || other->mPlayerNumber == mPlayerNumber)
            continue;
        for (EEUnit *unit = (EEUnit *)other->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            std::map<U32, U32>::iterator at = mLastSeen.find(unit->mUnitID);

            if (FUN_00631b64(unit, this, true))
                seen[unit->mUnitID] = time;
            else if (isFirst && unit->mClass->Slot54() && IsExplored(unit))
                seen[unit->mUnitID] = time;
            else if (at != mLastSeen.end() && (unit->mClass->Slot54() || time - at->second < kIsRemembered))
                seen[unit->mUnitID] = at->second;
        }
    }
    mLastSeen.swap(seen);
}

// In place of EEInfluenceTable's numbers, which count what nobody has seen, too
S32 EEComputerPlayer::GetKnownStrength(S32 player, const U2DPoint<S32> &tile, S32 around) const
{
    U2DPoint<S32> region = EEWorld::DAT_00918300.GetInfluence()->FUN_0046138c(tile);
    S32 count = 0;

    for (std::map<U32, U32>::const_iterator at = mLastSeen.begin(); at != mLastSeen.end(); ++at) {
        EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(at->first);

        if (unit == NULL || unit->mPlayer == NULL || unit->mHitPoints <= 0)
            continue;
        EEPlayer *owner = (EEPlayer *)unit->mPlayer;
        if (player >= 0 ? (S32)owner->mPlayerNumber != player : !mIsEnemy[owner->mPlayerNumber])
            continue;
        U2DPoint<S32> there = EEWorld::DAT_00918300.GetInfluence()->FUN_0046138c(unit->GetTilePoint());
        S32 x = there.GetX() - region.GetX(), y = there.GetY() - region.GetY();
        if (x >= -around && x <= around && y >= -around && y <= around)
            count++;
    }
    return count;
}

#endif
S32 EEComputerPlayer::FUN_004a0229(S32 cost)
{
    S32 result = cost;

#ifdef PORT
    if (mPaysOnePercent && !PlaysFair())
#else
    if (mPaysOnePercent)
#endif
        result = URound(cost * FUN_0043106b());
    if (result < 0)
        result = 0;
    return result;
}

KEPT EEComputerPlayer::FUN_00430feb()
{
    KEPT factor = 1.0f;

    if (mDifficulty == kDifficultyEasy)
        factor = mInitialAttackFactorEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        factor = mInitialAttackFactorHard * 0.01f;
    return factor;
}

KEPT EEComputerPlayer::FUN_00431015()
{
    KEPT factor = 1.0f;

    if (mDifficulty == kDifficultyEasy)
        factor = mAttackFrequencyFactorEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        factor = mAttackFrequencyFactorHard * 0.01f;
    return factor;
}

KEPT EEComputerPlayer::FUN_0043103f()
{
    if (mDifficulty == kDifficultyEasy)
        return mAttackGroupFactorEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        return mAttackGroupFactorHard * 0.01f;
    else
        return mAttackGroupFactorMedium * 0.01f;
}

KEPT EEComputerPlayer::FUN_0043106b()
{
    if (mDifficulty == kDifficultyEasy)
        return mUnitCostEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        return mUnitCostHard * 0.01f;
    else
        return mUnitCostMedium * 0.01f;
}

KEPT EEComputerPlayer::FUN_00431097()
{
    float factor = 1.0f;

    if (mDifficulty == kDifficultyEasy)
        factor = mAttackFrequencyFactorDeathmatchEasy;
    else if (mDifficulty == kDifficultyMedium)
        factor = mAttackFrequencyFactorDeathmatchMedium;
    else if (mDifficulty == kDifficultyHard)
        factor = mAttackFrequencyFactorDeathmatchHard;
    return factor;
}

KEPT EEComputerPlayer::FUN_004310c8()
{
    float factor = 1.0f;

    if (mDifficulty == kDifficultyEasy)
        factor = mInitialAttackFactorDeathmatchEasy;
    else if (mDifficulty == kDifficultyMedium)
        factor = mInitialAttackFactorDeathmatchMedium;
    else if (mDifficulty == kDifficultyHard)
        factor = mInitialAttackFactorDeathmatchHard;
    return factor;
}

KEPT EEComputerPlayer::FUN_004310f9()
{
    KEPT factor = 1.0f;

    if (FUN_00431141())
        factor = mUnknownbec;
    else if (mDifficulty == kDifficultyEasy)
        factor = mEpochFactorEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        factor = mEpochFactorHard * 0.01f;
    return factor;
}

bool EEComputerPlayer::FUN_00431141()
{
    bool result = false;

    if (EEWorld::DAT_00918300.mOptions.mStartingResources == 4)
        result = !EEWorld::DAT_00918300.mOptions.mField_409;
    return result;
}

bool EEComputerPlayer::FUN_00431156()
{
    return EEWorld::DAT_00918300.mOptions.mStartingResources == 5;
}

KEPT EEComputerPlayer::FUN_00431163()
{
    if (mDifficulty == kDifficultyEasy)
        return mPopulationFactorEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        return mPopulationFactorHard * 0.01f;
    else
        return mPopulationFactorMedium * 0.01f;
}

KEPT EEComputerPlayer::FUN_0043118f()
{
    KEPT factor = 1.0f;

    if (mDifficulty == kDifficultyEasy)
        factor = mResearchFactorEasy * 0.01f;
    else if (mDifficulty == kDifficultyHard)
        factor = mResearchFactorHard * 0.01f;
    return factor;
}

S32 EEComputerPlayer::FUN_00556ebc(S32 value)
{
#ifdef PORT
    if (PlaysFair())                                // a level below Hard has less, and nobody more than people
        return URound(EEPlayer::FUN_00556ebc(value) * min((float)FUN_00431163(), 1.0f));
#endif
    if (mIgnoresHumansLevel)
        return EEPlayer::FUN_00556ebc(value);
    if (mUnknownccc == 0 && !mUnknownef9)
        FUN_0042f7a5();
    return mUnknownccc;
}

U32 EEComputerPlayer::FUN_004311f0()
{
    U32 minutes = 60000;

    if (mDifficulty == kDifficultyEasy)
        minutes = mIslandExpansionMinutesEasy;
    else if (mDifficulty == kDifficultyMedium)
        minutes = mIslandExpansionMinutesMedium;
    else if (mDifficulty == kDifficultyHard)
        minutes = mIslandExpansionMinutesHard;
    return minutes;
}

bool EEComputerPlayer::FUN_0043121e(U32 time)
{
#ifdef PORT
    if (PlaysFair() && !FairMayAttack(*this))
        return false;
#endif
    return mAttacks && time >= mUnknowned8;
}

bool EEComputerPlayer::FUN_0043123a()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    return map != NULL && map->GetIsApart() && gPhysicsThread->mTime >= mUnknownef0;
}

U32 EEComputerPlayer::FUN_00431269(S32 classType, std::vector<U32> &classes)
{
    EEAIFOCurrentlyBuildableUnitScreener screener(this);

    for (U32 i = 0; i < kUnitClassCount; i++) {
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];

        if (unitClass != NULL && unitClass->mClassType == classType && unitClass->mInGame
            && screener.FUN_0042d99d(unitClass))
            classes.push_back(unitClass->GetIndex());
    }
    return classes.size();
}

void EEComputerPlayer::FUN_004312e3(std::vector<EEUnit *> &resources, U32 &fish)
{
    EEPlayer *nature = EEWorld::DAT_00918300.GetPlayer(0);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U2DPoint<S32> start;
    bool isIslands = map != NULL && map->GetIsApart();

    start = mCivilization->mBuild->mStart;
    resources.clear();
    fish = 0;
    for (EEUnit *unit = (EEUnit *)nature->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mResourceAmount > 0) {
            if (unit->mResource == kStone || unit->mResource == kGold || unit->mResource == kIron
                || unit->mClass->mIndex == 55) {
                if ((isIslands
                     && DAT_00917bc8.FUN_0041c537(start.GetX(), start.GetY()) != DAT_00917bc8.FUN_0042c49a(unit))
#ifdef PORT
                    || DAT_00917bc8.FUN_005f84d8(start) == FUN_00430ed6(unit)
                    || (IsConquest() && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_00412f4c(start.GetX(), start.GetY()),
                                                               DAT_00917bc8.FUN_0041e111(unit), this)))
#else
                    || DAT_00917bc8.FUN_005f84d8(start) == FUN_00430ed6(unit))
#endif
                    resources.push_back(unit);
            } else if (unit->mClass->mIndex == 315)
                fish++;
        }
}

S32 EEComputerPlayer::FUN_004a0230(S32 object)
{
    S32 result = 1;

    if (object == 32 || object == 480)
        if (mCivilization->mSettlement != NULL || mCivilization->mTownCenterTime != 0)
            result = 50;
    return result;
}

EECPResourceCenter *EEComputerPlayer::FUN_0043142d(U32 index)
{
    return mAreas[index];
}

EECPResourceCenter *EEComputerPlayer::FUN_0043143d(EEUnit *unit)
{
    std::vector<EEUnit *> resources;
    std::vector<EEUnit *>::iterator at;
    EECPResourceCenter *result = NULL;
    SPEND(4, mAreas.size());
    for (U32 i = 0, count = mAreas.size(); i < count; i++) {
        EECPResourceCenter *area = mAreas[i];

        resources = area->mResources;
        at = std::find(resources.begin(), resources.end(), unit);
        if (at != resources.end()) {
            result = area;
            break;
        }
    }
    return result;
}

bool EEComputerPlayer::FUN_00557115(EETechTreeNode *technology, S32 unitClass, S32 count)
{
#ifdef PORT
    if (PlaysFair())
        return EEPlayer::FUN_00557115(technology, unitClass, count) && FairMayBuy(*this, *technology);
#endif
    if (mTechTree != NULL && technology->mData->mId >= 0 && technology->mData->mId < kEpochCount)
        return true;
    return EEPlayer::FUN_00557115(technology, unitClass, count);
}

void EEComputerPlayer::FUN_00431533(EEPlayer *player)
{
    U32 next = mCivilization->mNextEpochAdvanceTime;
    U32 now = gPhysicsThread->mTime;
    S32 least;
    S32 most;

    if (player->mTechTree->GetCurrentEpoch() == 9) {
        least = 60000;
        most = 120000;
    } else {
        least = mUnknownd68 * 60000;
        most = mUnknownd6c * 60000;
        if (FUN_00431141())
            most = URound(most * mUnknownbec);
        else if (mDifficulty == kDifficultyEasy)
            most = URound(most * mUnknownbe4);
        else if (mDifficulty == kDifficultyHard)
            most = URound(most * mUnknownbe8);
    }

    U32 time = gPhysicsThread->FUN_005531c2(least, most) + now;

    if (player->mTechTree->GetCurrentEpoch() > mTechTree->GetCurrentEpoch() && (next < now || next > time))
        mCivilization->SetNextEpochAdvanceTime(time, true);
}

void EEComputerPlayer::FUN_00557147(U32 player, S32 damage, EEUnit *unit)
{
    S32 type = unit->mClass->mClassType;

    EEPlayer::FUN_00557147(player, damage, unit);
    mUnknownee0 = gPhysicsThread->mTime;
    if (unit->mClass->Slot54())
        mUnknownef8 = true;
    if (type == kClassNavalCitizen || type == kClassLandCitizen)
        mUnknownef7 = true;
}

// The settings, from the table's rows. A scenario can change them later.
void EEComputerPlayer::FUN_00431697()
{
    mDifficulty = EEWorld::DAT_00918300.mUnknown51c.mDifficultyLevel;
#ifdef PORT
    mDifficulty &= kDifficultyMask;
    mNextLook = 0;
#endif
    mUnknownba0 = 0;
    mFavoriteLand = 20;
    mFavoriteNaval = 242;
    mFavoriteAir = 72;
#ifdef PORT
    mFavoriteSpace = kFirstFavoriteSpace;
#endif
    mUnknownca0 = mPlayerNumber % 10;
    mUnknowned8 = 0;
    mAttacks = true;
    mUnknownef5 = false;
    mUnknowned4 = 0;
    mUnknownc90 = 0;
    mUnknownc94 = 0;
    mUnknownc98 = 0;
    mUnknownc9c = 0;
    mUnknownedc = 0;
    mUnknownef6 = false;
    mUnknownee0 = 0;
    mUnknownef8 = false;
    mUnknownef7 = false;
    mUnknownef9 = true;
    mIgnoresHumansLevel = false;
    mUnknownee4 = 0;
    mUnknownccc = 0;
    mUnknownee8 = 0;
    mUnknownef0 = 0;
    mUnknownefa = false;
    mAllyAidEasy = DAT_008cfa80[4].a * 60000;
    mAllyAidMedium = DAT_008cfa80[4].b * 60000;
    mAllyAidHard = (S32)DAT_008cfa80[4].c * 60000;
    mNavalUnitWeight = DAT_008cfa80[111].c;
    mAirUnitWeight = DAT_008cfa80[112].c;
    mFlameThrowers = DAT_008cfa80[113].a;
    mUnitCostMedium = DAT_008cfa80[67].c;
    mCarriersMax = DAT_008cfa80[52].a;
    mCarrierCapShare = DAT_008cfa80[52].c;
    mCarrierChance = DAT_008cfa80[52].b * 0.01f;
    mAirExplorers = DAT_008cfa80[10].a;
    mComputerVsComputerAggression = DAT_008cfa80[91].c;
    mAttackEnemyChance = DAT_008cfa80[25].a;
    mAttackClaimResourceChance = DAT_008cfa80[26].a;
    mAttackRevengeChance = DAT_008cfa80[27].a;
    mUnknownce4 = DAT_008cfa80[13].b;
    mUnknownce8 = DAT_008cfa80[13].a;
    mUnknownbc4 = DAT_008cfa80[22].c;
    mAttackFrequencyFactorEasy = DAT_008cfa80[7].a;
    mAttackFrequencyFactorHard = DAT_008cfa80[7].b;
    mAttackDelayMax = DAT_008cfa80[19].b;
    mAttackDelayMin = DAT_008cfa80[19].a;
    mAttackFrequencyMax = DAT_008cfa80[6].b;
    mAttackFrequencyMin = DAT_008cfa80[6].a;
    mUnknownd04 = DAT_008cfa80[18].a;
    mInitialAttackFactorEasy = DAT_008cfa80[2].a;
    mInitialAttackFactorHard = DAT_008cfa80[2].b;
    mInitialAttackDelayBoundMax = DAT_008cfa80[19].b;
    mInitialAttackDelayBoundMin = DAT_008cfa80[19].a;
    mInitialAttackDelayMax = DAT_008cfa80[1].b;
    mInitialAttackDelayMin = DAT_008cfa80[1].a;
    mUnknownbc8 = DAT_008cfa80[45].c;
    mAttackGroupFactorEasy = DAT_008cfa80[11].a;
    mAttackGroupFactorMedium = DAT_008cfa80[11].b;
    mAttackGroupFactorHard = (S32)DAT_008cfa80[11].c;
    mCounterShare = DAT_008cfa80[53].c;
    mCounterShareIslands = DAT_008cfa80[110].c;
    mCounterSpecializedChance = DAT_008cfa80[54].c;
    mLastAttackBuildings = DAT_008cfa80[120].a;
    mUnknowneec = DAT_008cfa80[105].b * 60000;
    mUnknownbe0 = DAT_008cfa80[105].a * 0.01f;
    mTownGuardShare = DAT_008cfa80[90].c;
    mUnknownd40 = DAT_008cfa80[17].a;
    mUnknownd44 = DAT_008cfa80[16].a;
    mCitizenShare = DAT_008cfa80[3].c;
    mUnitCostEasy = DAT_008cfa80[96].a;
    mUnitCostHard = DAT_008cfa80[96].b;
    mDefenseGroupSizeMax = DAT_008cfa80[87].b;
    mDefenseGroupSizeMin = DAT_008cfa80[87].a;
    mEpochMinutesMax = DAT_008cfa80[28].b;
    mEpochMinutesMin = DAT_008cfa80[28].a;
    mUnknownd6c = DAT_008cfa80[102].b;
    mUnknownd68 = DAT_008cfa80[102].a;
    mUnknownbe4 = DAT_008cfa80[107].a * 0.01f;
    mUnknownbe8 = DAT_008cfa80[107].b * 0.01f;
    mUnknownbec = DAT_008cfa80[107].c * 0.01f;
    mEpochFactorEasy = DAT_008cfa80[29].a;
    mEpochFactorHard = DAT_008cfa80[29].b;
    mExpansionSecondsEasy = DAT_008cfa80[97].a;
    mExpansionSecondsMedium = DAT_008cfa80[97].b;
    mExpansionSecondsHard = (S32)DAT_008cfa80[97].c;
    mGuardContinentShare = DAT_008cfa80[71].c;
    mGuardChokepointAirShare = DAT_008cfa80[77].c;
    mGuardChokepointShare = DAT_008cfa80[70].c;
    mGuardHighGroundShare = DAT_008cfa80[72].c;
    mUnknownc00 = DAT_008cfa80[79].c;
    mUnknownc04 = DAT_008cfa80[83].c;
    mUnknownc08 = DAT_008cfa80[80].c;
    mUnknownc0c = DAT_008cfa80[74].c;
    mUnknownc10 = DAT_008cfa80[84].c;
    mUnknownc14 = DAT_008cfa80[81].c;
    mUnknownc18 = DAT_008cfa80[75].c;
    mUnknownc1c = DAT_008cfa80[85].c;
    mUnknownc20 = DAT_008cfa80[76].c;
    mGuardTownShare = DAT_008cfa80[78].c;
    mUnknownc28 = DAT_008cfa80[73].c;
    mGuardWaterwayShare = DAT_008cfa80[82].c;
    mHeroesMax = DAT_008cfa80[51].a;
    mHeroCapShare = DAT_008cfa80[51].c;
    mHeroChance = DAT_008cfa80[51].b * 0.01f;
    mImprovedUnits = DAT_008cfa80[46].a;
    mImprovementsPerUnit = DAT_008cfa80[47].a;
    mDefenseReplenishDelayMax = DAT_008cfa80[89].b;
    mDefenseReplenishDelayMin = DAT_008cfa80[89].a;
    mLandExplorers = DAT_008cfa80[8].a;
    mUnknownd94 = DAT_008cfa80[86].a;
    mAntiAirMax = (S32)DAT_008cfa80[109].c;
    mAirportsMax = (S32)DAT_008cfa80[36].c;
    mArcheryRangesMax = (S32)DAT_008cfa80[31].c;
    mBarracksMax = (S32)DAT_008cfa80[30].c;
    mDocksMax = (S32)DAT_008cfa80[33].c;
#ifdef PORT
    mSpaceDocksMax = IsConquest() ? (S32)DAT_008cfa80[117].c : 0;
    mSpaceDocksPerUnits = IsConquest() ? DAT_008cfa80[117].a : 0;
#endif
    mGranariesMax = (S32)DAT_008cfa80[41].c;
    mHospitalsMax = (S32)DAT_008cfa80[40].c;
    mCyberFactoriesMax = (S32)DAT_008cfa80[37].c;
    mCyberLaboratoriesMax = (S32)DAT_008cfa80[42].c;
    mNavalYardsMax = (S32)DAT_008cfa80[35].c;
    mUniversitiesMax = (S32)DAT_008cfa80[38].c;
    mSiegeFactoriesMax = (S32)DAT_008cfa80[34].c;
    mStablesMax = (S32)DAT_008cfa80[32].c;
    mTankFactoriesMax = (S32)DAT_008cfa80[108].c;
    mTemplesMax = (S32)DAT_008cfa80[39].c;
    mTowersMax = DAT_008cfa80[95].b;
    mDefensiveUnitCap = DAT_008cfa80[20].c;
    mSiegePercentage = DAT_008cfa80[119].c * 0.01f;
    mAttackResponseRange = DAT_008cfa80[48].c;
    mMilitaryBuildingsMinEasy = DAT_008cfa80[103].a;
    mMilitaryBuildingsMinDeathmatchEasy = DAT_008cfa80[103].b;
    mMilitaryBuildingsMinMedium = DAT_008cfa80[106].a;
    mMilitaryBuildingsMinDeathmatchMedium = DAT_008cfa80[106].b;
    mMilitaryBuildingsMinHard = DAT_008cfa80[104].a;
    mMilitaryBuildingsMinDeathmatchHard = DAT_008cfa80[104].b;
    mUnknownc44 = DAT_008cfa80[43].c;
    mUnknownc48 = DAT_008cfa80[69].c;
    mPopulationFactorEasy = DAT_008cfa80[98].a;
    mPopulationFactorMedium = DAT_008cfa80[98].b;
    mPopulationFactorHard = (S32)DAT_008cfa80[98].c;
    mPriestsMax = DAT_008cfa80[49].a;
    mPriestCapShare = DAT_008cfa80[49].c;
    mPriestChance = DAT_008cfa80[49].b * 0.01f;
    mProphetsMax = DAT_008cfa80[50].a;
    mProphetCapShare = DAT_008cfa80[50].c;
    mProphetChance = DAT_008cfa80[50].b * 0.01f;
    mResearchSeconds = DAT_008cfa80[15].a;
    mResearchFactorEasy = DAT_008cfa80[23].a;
    mResearchFactorHard = DAT_008cfa80[23].b;
    mDropOffDistance = DAT_008cfa80[14].a;
    mExtraResources = DAT_008cfa80[101].a;
    mSeaExplorers = DAT_008cfa80[9].a;
    mTownCenterUpgradeSeconds = DAT_008cfa80[99].a;
    mPrioritiesMore = DAT_008cfa80[66].a;
    mUnknowne24 = DAT_008cfa80[65].a;
    mUnknowne28 = DAT_008cfa80[64].a;
    mUnknowne2c = DAT_008cfa80[58].a;
    mUnknowne30 = DAT_008cfa80[56].a;
    mUnknowne34 = DAT_008cfa80[55].a;
    mUnknowne38 = DAT_008cfa80[62].a;
    mUnknowne3c = DAT_008cfa80[61].a;
    mUnknowne40 = DAT_008cfa80[59].a;
    mUnknowne44 = DAT_008cfa80[60].a;
    mUnknowne48 = DAT_008cfa80[57].a;
    mUnknowne4c = DAT_008cfa80[63].a;
    mUnknownc5c = DAT_008cfa80[68].c;
    mUnknownc64 = DAT_008cfa80[12].a * 0.01f;
    mUnknownc60 = DAT_008cfa80[12].b * 0.01f;
    mAntiAirPerUnits = DAT_008cfa80[109].a;
    mAirportsPerUnits = DAT_008cfa80[36].a;
    mArcheryRangesPerUnits = DAT_008cfa80[31].a;
    mBarracksPerUnits = DAT_008cfa80[30].a;
    mDocksPerUnits = DAT_008cfa80[33].a;
    mGranariesPerUnits = DAT_008cfa80[41].a;
    mHospitalsPerUnits = DAT_008cfa80[40].a;
    mCyberFactoriesPerUnits = DAT_008cfa80[37].a;
    mCyberLaboratoriesPerUnits = DAT_008cfa80[42].a;
    mNavalYardsPerUnits = DAT_008cfa80[35].a;
    mUniversitiesPerUnits = DAT_008cfa80[38].a;
    mSiegeFactoriesPerUnits = DAT_008cfa80[34].a;
    mStablesPerUnits = DAT_008cfa80[32].a;
    mTankFactoriesPerUnits = DAT_008cfa80[108].a;
    mTemplesPerUnits = DAT_008cfa80[39].a;
    mTowersPerUnits = DAT_008cfa80[95].a;
    mCapitolUpgradeSeconds = DAT_008cfa80[100].a;
    mUnknownc70 = DAT_008cfa80[95].c;
    mShipsDeathmatchEasy = DAT_008cfa80[44].a;
    mShipsDeathmatchMedium = DAT_008cfa80[44].b;
    mShipsDeathmatchHard = (S32)DAT_008cfa80[44].c;
    mShipsEasy = DAT_008cfa80[5].a;
    mShipsMedium = DAT_008cfa80[5].b;
    mShipsHard = (S32)DAT_008cfa80[5].c;
    mShipMinutes = DAT_008cfa80[118].a;
    mDefenseUpdateEasy = DAT_008cfa80[88].a * 60000;
    mDefenseUpdateMedium = DAT_008cfa80[88].b * 60000;
    mDefenseUpdateHard = (S32)DAT_008cfa80[88].c * 60000;
    mDefenseUpdateDeathmatchEasy = DAT_008cfa80[116].a * 60000;
    mDefenseUpdateDeathmatchMedium = DAT_008cfa80[116].b * 60000;
    mDefenseUpdateDeathmatchHard = (S32)DAT_008cfa80[116].c * 60000;
    mTownGuardUpdateEasy = DAT_008cfa80[114].a * 60000;
    mTownGuardUpdateMedium = DAT_008cfa80[114].b * 60000;
    mTownGuardUpdateHard = (S32)DAT_008cfa80[114].c * 60000;
    mTownGuardUpdateDeathmatchEasy = DAT_008cfa80[115].a * 60000;
    mTownGuardUpdateDeathmatchMedium = DAT_008cfa80[115].b * 60000;
    mTownGuardUpdateDeathmatchHard = (S32)DAT_008cfa80[115].c * 60000;
    mIslandExpansionMinutesEasy = DAT_008cfa80[121].a;
    mIslandExpansionMinutesMedium = DAT_008cfa80[121].b;
    mIslandExpansionMinutesHard = (S32)DAT_008cfa80[121].c;
    mAttackFrequencyFactorDeathmatchEasy = DAT_008cfa80[122].a * 0.01f;
    mAttackFrequencyFactorDeathmatchMedium = DAT_008cfa80[122].b * 0.01f;
    mAttackFrequencyFactorDeathmatchHard = DAT_008cfa80[122].c * 0.01f;
    mInitialAttackFactorDeathmatchEasy = DAT_008cfa80[123].a * 0.01f;
    mInitialAttackFactorDeathmatchMedium = DAT_008cfa80[123].b * 0.01f;
    mInitialAttackFactorDeathmatchHard = DAT_008cfa80[123].c * 0.01f;
    mUnknownd18 = 1;
    mUnknownd1c = 1;
    mUnknownd10 = 1;
    mUnknownd14 = 1;
    mDropOffDistance = URound((KEPT)sqrt(mDropOffDistance));
    mBuildsAndRepairs = true;
    mPaysOnePercent = true;
    mDefends = true;
    mUnknownefe = true;
    mExplores = true;
    mGathers = true;
    mUnknownf01 = true;
    mUnknownf03 = false;
    mUnknownf04 = false;
    mHasAttacked = false;
    mExploration = new EECPExplorationManager(this);
    mCivilization = new EECPCivilizationManager(this);
    mCombatManager = new EECPCombatManager(this);
    mInteraction = new EECPPlayerInteractionManager(this);
    mDiplomacy = new EECPDiplomacyManager(this);
}

// (our names)
#define READ(field) \
    if (result == keseOK) \
    result = file.Read(field)
#define READ_SINCE(version, field) \
    if (result == keseOK && minor >= version) \
    result = file.Read(field)

// One list of fields for each time that they changed. The original's compiler
// gave up global optimisation at a function of this size; ours needs to be
// told. Without it the places on the stack go by the locals' names.
#pragma optimize("g", off)
S32 EEComputerPlayer::FUN_0055fc01(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    S32 unusedWhole = 0;                // settings that aren't there any more
    S32 oldInt = 0;
    U32 count;
    float unusedFloat;
    U32 i;
    EECPResourceCenter *item;               // an area

    result = EEPlayer::FUN_0055fc01(major, minor, file);
    if (major == 0 && minor < 198) {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (minor >= 32)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(unusedFloat);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(unusedWhole);
        READ(oldInt);
        READ(oldInt);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(unusedWhole);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ_SINCE(141, mExpansionSecondsEasy);
        READ_SINCE(141, mUnknownee8);
        READ_SINCE(176, mTankFactoriesPerUnits);
        READ_SINCE(176, mTankFactoriesMax);
        READ_SINCE(176, mMilitaryBuildingsMinEasy);
        READ_SINCE(176, mMilitaryBuildingsMinDeathmatchEasy);
        READ_SINCE(176, mMilitaryBuildingsMinMedium);
        READ_SINCE(176, mMilitaryBuildingsMinDeathmatchMedium);
        READ_SINCE(176, mMilitaryBuildingsMinHard);
        READ_SINCE(176, mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ_SINCE(196, mHasAttacked);
    } else if (major == 0 && minor < 202) {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (result == keseOK)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(unusedFloat);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(unusedWhole);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(unusedWhole);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ(mExpansionSecondsEasy);
        READ(mUnknownee8);
        READ(mTankFactoriesPerUnits);
        READ(mTankFactoriesMax);
        READ(mMilitaryBuildingsMinEasy);
        READ(mMilitaryBuildingsMinDeathmatchEasy);
        READ(mMilitaryBuildingsMinMedium);
        READ(mMilitaryBuildingsMinDeathmatchMedium);
        READ(mMilitaryBuildingsMinHard);
        READ(mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ(mHasAttacked);
        READ(mDefenseUpdateEasy);
        READ(mDefenseUpdateMedium);
        READ(mDefenseUpdateHard);
        READ(mDefenseUpdateDeathmatchEasy);
        READ(mDefenseUpdateDeathmatchMedium);
        READ(mDefenseUpdateDeathmatchHard);
        READ(mTownGuardUpdateEasy);
        READ(mTownGuardUpdateMedium);
        READ(mTownGuardUpdateHard);
        READ(mTownGuardUpdateDeathmatchEasy);
        READ(mTownGuardUpdateDeathmatchMedium);
        READ(mTownGuardUpdateDeathmatchHard);
    } else if (major == 0 && minor < 206) {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (result == keseOK)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(unusedWhole);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(unusedWhole);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ(mExpansionSecondsEasy);
        READ(mUnknownee8);
        READ(mTankFactoriesPerUnits);
        READ(mTankFactoriesMax);
        READ(mMilitaryBuildingsMinEasy);
        READ(mMilitaryBuildingsMinDeathmatchEasy);
        READ(mMilitaryBuildingsMinMedium);
        READ(mMilitaryBuildingsMinDeathmatchMedium);
        READ(mMilitaryBuildingsMinHard);
        READ(mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ(mHasAttacked);
        READ(mDefenseUpdateEasy);
        READ(mDefenseUpdateMedium);
        READ(mDefenseUpdateHard);
        READ(mDefenseUpdateDeathmatchEasy);
        READ(mDefenseUpdateDeathmatchMedium);
        READ(mDefenseUpdateDeathmatchHard);
        READ(mTownGuardUpdateEasy);
        READ(mTownGuardUpdateMedium);
        READ(mTownGuardUpdateHard);
        READ(mTownGuardUpdateDeathmatchEasy);
        READ(mTownGuardUpdateDeathmatchMedium);
        READ(mTownGuardUpdateDeathmatchHard);
        READ(mPopulationFactorMedium);
        READ(mAttackGroupFactorMedium);
        READ(mAllyAidEasy);
        READ(mAllyAidMedium);
        READ(mAllyAidHard);
    } else if (major == 0 && minor < 209) {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (result == keseOK)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ(mExpansionSecondsEasy);
        READ(mUnknownee8);
        READ(mTankFactoriesPerUnits);
        READ(mTankFactoriesMax);
        READ(mMilitaryBuildingsMinEasy);
        READ(mMilitaryBuildingsMinDeathmatchEasy);
        READ(mMilitaryBuildingsMinMedium);
        READ(mMilitaryBuildingsMinDeathmatchMedium);
        READ(mMilitaryBuildingsMinHard);
        READ(mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ(mHasAttacked);
        READ(mDefenseUpdateEasy);
        READ(mDefenseUpdateMedium);
        READ(mDefenseUpdateHard);
        READ(mDefenseUpdateDeathmatchEasy);
        READ(mDefenseUpdateDeathmatchMedium);
        READ(mDefenseUpdateDeathmatchHard);
        READ(mTownGuardUpdateEasy);
        READ(mTownGuardUpdateMedium);
        READ(mTownGuardUpdateHard);
        READ(mTownGuardUpdateDeathmatchEasy);
        READ(mTownGuardUpdateDeathmatchMedium);
        READ(mTownGuardUpdateDeathmatchHard);
        READ(mPopulationFactorMedium);
        READ(mAttackGroupFactorMedium);
        READ(mAllyAidEasy);
        READ(mAllyAidMedium);
        READ(mAllyAidHard);
        READ(mShipsDeathmatchEasy);
        READ(mShipsDeathmatchMedium);
        READ(mShipsDeathmatchHard);
        READ(mShipsEasy);
        READ(mShipsMedium);
        READ(mShipsHard);
        READ(mShipMinutes);
    } else if (major == 0 && minor < 214) {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (result == keseOK)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ(mExpansionSecondsEasy);
        READ(mUnknownee8);
        READ(mTankFactoriesPerUnits);
        READ(mTankFactoriesMax);
        READ(mMilitaryBuildingsMinEasy);
        READ(mMilitaryBuildingsMinDeathmatchEasy);
        READ(mMilitaryBuildingsMinMedium);
        READ(mMilitaryBuildingsMinDeathmatchMedium);
        READ(mMilitaryBuildingsMinHard);
        READ(mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ(mHasAttacked);
        READ(mDefenseUpdateEasy);
        READ(mDefenseUpdateMedium);
        READ(mDefenseUpdateHard);
        READ(mDefenseUpdateDeathmatchEasy);
        READ(mDefenseUpdateDeathmatchMedium);
        READ(mDefenseUpdateDeathmatchHard);
        READ(mTownGuardUpdateEasy);
        READ(mTownGuardUpdateMedium);
        READ(mTownGuardUpdateHard);
        READ(mTownGuardUpdateDeathmatchEasy);
        READ(mTownGuardUpdateDeathmatchMedium);
        READ(mTownGuardUpdateDeathmatchHard);
        READ(mPopulationFactorMedium);
        READ(mAttackGroupFactorMedium);
        READ(mAllyAidEasy);
        READ(mAllyAidMedium);
        READ(mAllyAidHard);
        READ(mShipsDeathmatchEasy);
        READ(mShipsDeathmatchMedium);
        READ(mShipsDeathmatchHard);
        READ(mShipsEasy);
        READ(mShipsMedium);
        READ(mShipsHard);
        READ(mShipMinutes);
        READ(mSiegePercentage);
        READ(mLastAttackBuildings);
        READ(mFavoriteNaval);
        READ(mFavoriteAir);
    } else if (major == 0 && minor < 229) {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (result == keseOK)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ(mExpansionSecondsEasy);
        READ(mUnknownee8);
        READ(mTankFactoriesPerUnits);
        READ(mTankFactoriesMax);
        READ(mMilitaryBuildingsMinEasy);
        READ(mMilitaryBuildingsMinDeathmatchEasy);
        READ(mMilitaryBuildingsMinMedium);
        READ(mMilitaryBuildingsMinDeathmatchMedium);
        READ(mMilitaryBuildingsMinHard);
        READ(mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ(mHasAttacked);
        READ(mDefenseUpdateEasy);
        READ(mDefenseUpdateMedium);
        READ(mDefenseUpdateHard);
        READ(mDefenseUpdateDeathmatchEasy);
        READ(mDefenseUpdateDeathmatchMedium);
        READ(mDefenseUpdateDeathmatchHard);
        READ(mTownGuardUpdateEasy);
        READ(mTownGuardUpdateMedium);
        READ(mTownGuardUpdateHard);
        READ(mTownGuardUpdateDeathmatchEasy);
        READ(mTownGuardUpdateDeathmatchMedium);
        READ(mTownGuardUpdateDeathmatchHard);
        READ(mPopulationFactorMedium);
        READ(mAttackGroupFactorMedium);
        READ(mAllyAidEasy);
        READ(mAllyAidMedium);
        READ(mAllyAidHard);
        READ(mShipsDeathmatchEasy);
        READ(mShipsDeathmatchMedium);
        READ(mShipsDeathmatchHard);
        READ(mShipsEasy);
        READ(mShipsMedium);
        READ(mShipsHard);
        READ(mShipMinutes);
        READ(mSiegePercentage);
        READ(mLastAttackBuildings);
        READ(mFavoriteNaval);
        READ(mFavoriteAir);
        READ(mUnknownef0);
    } else {
        if (result == keseOK)
            result = mCombatManager->FUN_004708a1(major, minor, file);
        if (result == keseOK)
            result = mCivilization->FUN_0046d4a7(major, minor, file);
        if (result == keseOK)
            result = mExploration->FUN_0047afa9(major, minor, file);
        READ(mUnknownba0);
        READ(mFavoriteLand);
        READ(mUnknownedc);
        READ(mUnknownef6);
        READ(mUnknownef8);
        READ(mUnknownef7);
        READ(mUnknownef5);
        READ(mUnknowned8);
        READ(mUnknownef9);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK)
                for (i = 0; i < count; i++) {
                    item = new EECPResourceCenter(this, NULL);
                    item->FUN_004887b3(major, minor, file);
                    mAreas.push_back(item);
                }
        }
        READ(mUnknownefa);
        READ(mUnitCostMedium);
        READ(mCarriersMax);
        READ(mCarrierCapShare);
        READ(mCarrierChance);
        READ(mAirExplorers);
        READ(mComputerVsComputerAggression);
        READ(mAttackEnemyChance);
        READ(mAttackClaimResourceChance);
        READ(mAttackRevengeChance);
        READ(mUnknownce4);
        READ(mUnknownce8);
        READ(mUnknownbc4);
        READ(mAttackDelayMax);
        READ(mAttackDelayMin);
        READ(mAttackFrequencyMax);
        READ(mAttackFrequencyMin);
        READ(mUnknownd04);
        READ(mInitialAttackDelayBoundMax);
        READ(mInitialAttackDelayBoundMin);
        READ(mInitialAttackDelayMax);
        READ(mInitialAttackDelayMin);
        READ(mUnknownbc8);
        READ(mTownGuardShare);
        READ(mUnknownd40);
        READ(mUnknownd44);
        READ(mCitizenShare);
        READ(mDefenseGroupSizeMax);
        READ(mDefenseGroupSizeMin);
        READ(mEpochMinutesMax);
        READ(mEpochMinutesMin);
        READ(mGuardContinentShare);
        READ(mGuardChokepointAirShare);
        READ(mGuardChokepointShare);
        READ(mGuardHighGroundShare);
        READ(mUnknownc00);
        READ(mUnknownc04);
        READ(mUnknownc08);
        READ(mUnknownc0c);
        READ(mUnknownc10);
        READ(mUnknownc14);
        READ(mUnknownc18);
        READ(mUnknownc1c);
        READ(mUnknownc20);
        READ(mGuardTownShare);
        READ(mUnknownc28);
        READ(mGuardWaterwayShare);
        READ(mHeroesMax);
        READ(mHeroCapShare);
        READ(mHeroChance);
        READ(mImprovedUnits);
        READ(mImprovementsPerUnit);
        READ(mDefenseReplenishDelayMax);
        READ(mDefenseReplenishDelayMin);
        READ(mLandExplorers);
        READ(mUnknownd94);
        READ(mAirportsMax);
        READ(mArcheryRangesMax);
        READ(mBarracksMax);
        READ(mDocksMax);
        READ(mGranariesMax);
        READ(mHospitalsMax);
        READ(mCyberFactoriesMax);
        READ(mCyberLaboratoriesMax);
        READ(mNavalYardsMax);
        READ(mUniversitiesMax);
        READ(mSiegeFactoriesMax);
        READ(mStablesMax);
        READ(mTemplesMax);
        READ(mDefensiveUnitCap);
        READ(mAttackResponseRange);
        READ(mUnknownc44);
        READ(mUnknownc48);
        READ(mPriestsMax);
        READ(mPriestCapShare);
        READ(mPriestChance);
        READ(mProphetsMax);
        READ(mProphetCapShare);
        READ(mProphetChance);
        READ(mResearchSeconds);
        READ(mDropOffDistance);
        READ(mSeaExplorers);
        READ(mPrioritiesMore);
        READ(mUnknowne24);
        READ(mUnknowne28);
        READ(mUnknowne2c);
        READ(mUnknowne30);
        READ(mUnknowne34);
        READ(mUnknowne38);
        READ(mUnknowne3c);
        READ(mUnknowne40);
        READ(mUnknowne44);
        READ(mUnknowne48);
        READ(mUnknowne4c);
        READ(mUnknownc5c);
        READ(mUnknownc64);
        READ(mUnknownc60);
        READ(mAirportsPerUnits);
        READ(mArcheryRangesPerUnits);
        READ(mBarracksPerUnits);
        READ(mDocksPerUnits);
        READ(mGranariesPerUnits);
        READ(mHospitalsPerUnits);
        READ(mCyberFactoriesPerUnits);
        READ(mCyberLaboratoriesPerUnits);
        READ(mNavalYardsPerUnits);
        READ(mUniversitiesPerUnits);
        READ(mSiegeFactoriesPerUnits);
        READ(mStablesPerUnits);
        READ(mTemplesPerUnits);
        READ(mBuildsAndRepairs);
        READ(mPaysOnePercent);
        READ(mDefends);
        READ(mUnknownefe);
        READ(mExplores);
        READ(mGathers);
        READ(mUnknownf01);
        READ(mAttacks);
        READ(mIgnoresHumansLevel);
        READ(mDifficulty);
        READ(mAttackFrequencyFactorEasy);
        READ(mAttackFrequencyFactorHard);
        READ(mInitialAttackFactorEasy);
        READ(mInitialAttackFactorHard);
        READ(mAttackGroupFactorEasy);
        READ(mAttackGroupFactorHard);
        READ(mUnitCostEasy);
        READ(mUnitCostHard);
        READ(mEpochFactorEasy);
        READ(mEpochFactorHard);
        READ(mPopulationFactorEasy);
        READ(mPopulationFactorHard);
        READ(mResearchFactorEasy);
        READ(mResearchFactorHard);
        READ(mUnknownee8);
        READ(mTankFactoriesPerUnits);
        READ(mTankFactoriesMax);
        READ(mMilitaryBuildingsMinEasy);
        READ(mMilitaryBuildingsMinDeathmatchEasy);
        READ(mMilitaryBuildingsMinMedium);
        READ(mMilitaryBuildingsMinDeathmatchMedium);
        READ(mMilitaryBuildingsMinHard);
        READ(mMilitaryBuildingsMinDeathmatchHard);
        READ(mCounterShare);
        READ(mCounterShareIslands);
        READ(mCounterSpecializedChance);
        READ(mUnknowneec);
        READ(mUnknownbe0);
        READ(mNavalUnitWeight);
        READ(mAirUnitWeight);
        if (result == keseOK) {
            result = file.Read(count);
            if (result == keseOK) {
                mFavorites.resize(count, std::make_pair(0, 0));
                for (i = 0; i < count; i++) {
                    result = file.Read(mFavorites[i].first);
                    if (result == keseOK)
                        result = file.Read(mFavorites[i].second);
                }
            }
        }
        READ(mFlameThrowers);
        READ(mHasAttacked);
        READ(mDefenseUpdateEasy);
        READ(mDefenseUpdateMedium);
        READ(mDefenseUpdateHard);
        READ(mDefenseUpdateDeathmatchEasy);
        READ(mDefenseUpdateDeathmatchMedium);
        READ(mDefenseUpdateDeathmatchHard);
        READ(mTownGuardUpdateEasy);
        READ(mTownGuardUpdateMedium);
        READ(mTownGuardUpdateHard);
        READ(mTownGuardUpdateDeathmatchEasy);
        READ(mTownGuardUpdateDeathmatchMedium);
        READ(mTownGuardUpdateDeathmatchHard);
        READ(mPopulationFactorMedium);
        READ(mAttackGroupFactorMedium);
        READ(mAllyAidEasy);
        READ(mAllyAidMedium);
        READ(mAllyAidHard);
        READ(mShipsDeathmatchEasy);
        READ(mShipsDeathmatchMedium);
        READ(mShipsDeathmatchHard);
        READ(mShipsEasy);
        READ(mShipsMedium);
        READ(mShipsHard);
        READ(mShipMinutes);
        READ(mSiegePercentage);
        READ(mLastAttackBuildings);
        READ(mFavoriteNaval);
        READ(mFavoriteAir);
        READ(mUnknownef0);
        READ(mExpansionSecondsEasy);
        READ(mExpansionSecondsMedium);
        READ(mExpansionSecondsHard);
#ifdef PORT
        if (IsConquestFile(major, minor)) {
            READ(mConquestf14);
            READ(mConquestf1c);
            READ(mConquestf18);
            READ(mConquestf20);
            READ(mSpaceDocksPerUnits);
            READ(mSpaceDocksMax);
            READ(mFavoriteSpace);
        }
#endif
    }
    return result;
}
#pragma optimize("g", on)

#undef READ
#undef READ_SINCE

void EEComputerPlayer::FUN_0043d2fd(S32 technology)
{
    if (technology >= 0 && technology < kEpochCount)
        ((EETechTreeEpoch *)mTechTree->FUN_004019a1(technology))->FUN_005bdb5a(7);
    EEPlayer::FUN_0043d2fd(technology);
}

void EEComputerPlayer::FUN_0043d330(S32 epoch)
{
    if (mTechTree != NULL) {
        EETechTreeEpoch *node = dynamic_cast<EETechTreeEpoch *>(mTechTree->FUN_004019a1(epoch));

#ifdef PORT
        if (node != NULL && !PlaysFair())
#else
        if (node != NULL)
#endif
            node->FUN_005bddbd(7);
    }
    FUN_00430492();
    FUN_004305bd();
    FUN_00430367();
#ifdef PORT
    if (IsConquest())
        ChooseFavoriteSpace();
#endif
    if (!EEWorld::DAT_00918300.mUnknownb98) {
        mCombatManager->mPersonnel->FUN_00482b10();
        mCombatManager->FUN_00470e16(epoch);
    }
}

void EEComputerPlayer::FUN_0043d3ab()
{
    std::vector<UString> names;
    S32 epoch = mTechTree != NULL ? mTechTree->GetCurrentEpoch() : kNoTechnology;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isWithoutSea = map != NULL && map->GetIsWithoutSea();

    if (epoch != kNoTechnology) {
        if (epoch >= 0 && epoch <= 3)
            names.push_back(UString("Babylon"));
        if (epoch >= 0 && epoch <= 4 && !isWithoutSea)
            names.push_back(UString("Classical Greece"));
        if (epoch >= 0 && epoch <= 4 && !isWithoutSea)
            names.push_back(UString("Carthage"));
        if (epoch >= 0 && epoch <= 4)
            names.push_back(UString("Kingdom of Israel"));
        if (epoch >= 0 && epoch <= 4)
            names.push_back(UString("Assyrian Empire"));
        if (epoch >= 0 && epoch <= 5)
            names.push_back(UString("Byzantine Rome"));
        if (epoch >= 4 && epoch <= 8 && !isWithoutSea)
            names.push_back(UString("England"));
        if (epoch >= 4 && epoch <= 8)
            names.push_back(UString("Franks"));
        if (epoch >= 4 && epoch <= 8 && !isWithoutSea)
            names.push_back(UString("Spain"));
        if (epoch >= 4 && epoch <= 8)
            names.push_back(UString("Kingdom of Italy"));
        if (epoch >= 4 && epoch <= 8)
            names.push_back(UString("Austria"));
        if (epoch >= 4 && epoch <= 8)
            names.push_back(UString("Ottoman Empire"));
        if (epoch >= 8 && epoch <= kEpochCount - 1 && !isWithoutSea)
            names.push_back(UString("United States"));
        if (epoch >= 8 && epoch <= kEpochCount - 1)
            names.push_back(UString("Germany"));
        if (epoch >= 8 && epoch <= kEpochCount - 1)
            names.push_back(UString("Russia"));
        if (epoch >= 8 && epoch <= kEpochCount - 1 && !isWithoutSea)
            names.push_back(UString("Great Britain"));
        if (epoch >= 8 && epoch <= kEpochCount - 1)
            names.push_back(UString("Italy"));
        if (epoch >= 8 && epoch <= kEpochCount - 1)
            names.push_back(UString("France"));
        if (epoch >= 11 && epoch <= kEpochCount - 1)
            names.push_back(UString("Rebel Forces"));
        if (epoch >= 11 && epoch <= kEpochCount - 1)
            names.push_back(UString("China"));
        if (epoch >= 12 && epoch <= kEpochCount - 1)
            names.push_back(UString("Novaya Russia"));
#ifdef PORT
        if (epoch >= 12 && map != NULL && map->GetTerrainMesh().GetIsSpaceMap()) {
            names.push_back(UString("Japan"));
            names.push_back(UString("Korea"));
        }
#endif
        if (names.size() > 0) {
            S32 index = gPhysicsThread->FUN_005531c2(0, names.size() - 1);

            FUN_00668465(names[index], this);
            mUnknown7ac = names[index];
        }
    }
}

void EEComputerPlayer::FUN_0043d724(EEPlayer *from, const U2DPoint<S32> &where)
{
    if (!mUnknown467)
        mCombatManager->FUN_0047111d(from, where, true, true, true, true, true);
}

void EEComputerPlayer::FUN_0043d74b()
{
    if (mAreas.size() == 0)
        FUN_004307a7();
    else
        FUN_0043fb96();
    if (mAreas.size() == 0)
        FUN_004307a7();
    mCombatManager->FUN_004716bc();
    mCivilization->mResources->FUN_0048c75b();
    FUN_0055c7c0();
}

void EEComputerPlayer::FUN_0055c7c0()
{
    mCombatManager->mPersonnel->FUN_00482520();
}

void EEComputerPlayer::FUN_00558fa5(std::vector<EEReplacedUnit> &units)
{
    mCombatManager->FUN_004716d1(units);
    mCivilization->FUN_0046d6ad(units);
    for (std::vector<EEReplacedUnit>::iterator unit = units.begin(); unit != units.end(); unit++) {
        EEComplexUnit *to = (*unit).mTo;

        if (to->mClass->FUN_00404aee()) {
            for (U32 i = 0, count = mAreas.size(); i < count; i++)
                mAreas[i]->FUN_0048746d(to);
        }
    }
    mExploration->FUN_0047b072(units);
    EEPlayer::FUN_00558fa5(units);
}

void EEComputerPlayer::FUN_005592bf()
{
    EEPlayer::FUN_005592bf();
    DeleteAll(mAreas);
    mUnknownef5 = false;
    mCivilization->FUN_0046d745();
    delete mExploration;
    mExploration = new EECPExplorationManager(this);
    delete mCombatManager;
    mCombatManager = new EECPCombatManager(this);
}

S32 EEComputerPlayer::FUN_0055fd9b(U32 major, U32 minor)
{
    S32 result = EEPlayer::FUN_0055fd9b(major, minor);

    SPEND(64, mAreas.size());

    if (result == keseOK) {
        result = mCombatManager->FUN_00471980(major, minor);
        if (result == keseOK) {
            result = mExploration->FUN_0047b157(major, minor);
            if (result == keseOK) {
                result = mCivilization->FUN_0046db0e(major, minor);
                if (result == keseOK) {
                    mUnknowned8 += gPhysicsThread->mTime;

                    for (U32 i = 0, count = mAreas.size(); i < count && result == keseOK; i++)
                        result = mAreas[i]->FUN_0048884a(major, minor);
                    if (result == keseOK)
                        mUnknownee8 += gPhysicsThread->mTime;
                }
            }
        }
    }
    mAttackFrequencyMin = mAttackFrequencyMin < mAttackFrequencyMax ? mAttackFrequencyMin : mAttackFrequencyMax;
    mAttackFrequencyMax = mAttackFrequencyMin > mAttackFrequencyMax ? mAttackFrequencyMin : mAttackFrequencyMax;
    mAttackDelayMin = mAttackDelayMin < mAttackDelayMax ? mAttackDelayMin : mAttackDelayMax;
    mAttackDelayMax = mAttackDelayMin > mAttackDelayMax ? mAttackDelayMin : mAttackDelayMax;
    // older ones have the square of it
    if (result == keseOK && mDropOffDistance > 25)
        mDropOffDistance = URound((KEPT)sqrt(mDropOffDistance));
    mUnknownf04 = true;
    if (EEUnitClass::DAT_009418a0[mFavoriteAir] == NULL) {
        FUN_00430367();
        if (EEUnitClass::DAT_009418a0[mFavoriteAir] == NULL)
            mFavoriteAir = 72;
    }
    if (EEUnitClass::DAT_009418a0[mFavoriteLand] == NULL) {
        FUN_00430492();
        if (EEUnitClass::DAT_009418a0[mFavoriteLand] == NULL)
            mFavoriteLand = 20;
    }
    if (EEUnitClass::DAT_009418a0[mFavoriteNaval] == NULL) {
        FUN_004305bd();
        if (EEUnitClass::DAT_009418a0[mFavoriteNaval] == NULL)
            mFavoriteNaval = 242;
    }
#ifdef PORT
    // the original's slip: it then makes the class the favourite at sea (aoc:0043cff8)
    if (IsConquest() && (mFavoriteSpace >= kUnitClassCount || EEUnitClass::DAT_009418a0[mFavoriteSpace] == NULL)) {
        ChooseFavoriteSpace();
        if (EEUnitClass::DAT_009418a0[mFavoriteSpace] == NULL)
            mFavoriteSpace = kFirstFavoriteSpace;
    }
#endif
    mUnknownca0 = mPlayerNumber % 10;
    if (mInteraction != NULL)
        mInteraction->mUnknown24 = mUnknownca0;
    // units that stand where they can't be, in deep water
    for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mTileX != kOffTheMap && unit->mComplexUnit != NULL && unit->mTile != NULL
            && unit->mTile->mTerrainType == 9 && unit->mClass->mIndex != 223
            && (unit->mClass->mTerrain & (kUnitInAir | kUnitOnWater)) == 0 && !unit->mClass->mIsProjectile
            && !CAN_ENTER(unit, 9))
            FUN_00554e1c(unit);
    if (major == 0 && minor < 229) {
        mExpansionSecondsMedium = mExpansionSecondsEasy;
        mExpansionSecondsHard = mExpansionSecondsEasy;
    }
    return result;
}

void EEComputerPlayer::FUN_0043db7d(EEComplexUnit *transport)
{
    GETransformation location;
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    std::vector<EEUnit *> units;

    if (transport->mClass->mClassType == kClassNavalTransport)
        FUN_006363cd(36, mPlayerNumber, units);
    else if (transport->mClass->mClassType == kClassHelicopterTransport)
        FUN_006363cd(66, mPlayerNumber, units);
    if (units.size() > 0) {
        std::sort(units.begin(), units.end(), UnitSorter(transport->FUN_00409823()));
        if (FUN_0062d91e(from, transport->GetClass(), units.front(), false, location)) {
            transport->FUN_004412d4(new EEUGLocation(location.GetX(), location.GetY(), location.GetZ(), false, true,
                                                     false, 0.0f, false, 0),
                                    0);
            FUN_005553de(transport);
        }
    }
}

void EEComputerPlayer::FUN_0055a569(S32 technology)
{
    mCivilization->mResearch->FUN_00486977(technology);
    if (technology >= 0 && technology < kEpochCount)
        FUN_0043d330(technology);
    EEPlayer::FUN_0055a569(technology);
}

void EEComputerPlayer::FUN_0043dcf4(U32 time)
{
    KEPT seconds = mUnknownc5c;

    mUnknownedc = URound(seconds * 1000.0f + time);
    mUnknownef6 = true;
}

void EEComputerPlayer::FUN_0043dd2f(U32 time)
{
    S32 epochs = EEWorld::DAT_00918300.mOptions.mEndingEpoch - EEWorld::DAT_00918300.mOptions.mStartingEpoch + 1;
    S32 minutes;

    if (!mUnknownef5) {
        minutes = GetRandom(mInitialAttackDelayMin, mInitialAttackDelayMax);
        minutes += mUnknownd04 * epochs;
        if (FUN_00431141())
            minutes = URound(minutes * FUN_004310c8());
        else
            minutes = URound(minutes * FUN_00430feb());
        minutes = Limit(minutes, mInitialAttackDelayBoundMin, mInitialAttackDelayBoundMax);
        mUnknowned8 = minutes * 60000 + time;
    } else {
        minutes = GetRandom(mAttackFrequencyMin, mAttackFrequencyMax);
        KEPT factor = mUnknownbc4;

        minutes += URound(epochs * factor);
        if (FUN_00431141())
            minutes = URound(minutes * FUN_00431097());
        else
            minutes = URound(minutes * FUN_00431015());
        minutes = Limit(minutes, mAttackDelayMin, mAttackDelayMax);
        mUnknowned8 = minutes * 60000 + time;
        mHasAttacked = true;
    }
}

void EEComputerPlayer::FUN_0043de7c(U32 time)
{
    S32 seconds;

    if (mDifficulty == kDifficultyEasy)
        seconds = mExpansionSecondsEasy;
    else if (mDifficulty == kDifficultyMedium)
        seconds = mExpansionSecondsMedium;
    else
        seconds = mExpansionSecondsHard;
    mUnknownee8 = seconds * 1000 + time;
}

void EEComputerPlayer::FUN_0043deb4()
{
    U32 now = gPhysicsThread->mTime;

    mUnknownef0 = FUN_004311f0() * 60000 + now;
}

// (our name)
#define WRITE(field) \
    if (result == keseOK) \
    result = file.Write(field)

S32 EEComputerPlayer::FUN_0055fdc0(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEPlayer::FUN_0055fdc0(major, minor, file);
    U32 count;
    U32 i;

    if (result == keseOK)
        result = mCombatManager->FUN_00471cb4(major, minor, file);
    if (result == keseOK)
        result = mCivilization->FUN_0046dc72(major, minor, file);
    if (result == keseOK && minor >= 32)
        result = mExploration->FUN_0047b257(major, minor, file);
    WRITE(mUnknownba0);
    WRITE(mFavoriteLand);
#ifdef PORT
    bool isSet = mUnknownef6;
#endif
    mUnknownef6 = false;
    WRITE(mUnknownedc);
    WRITE(mUnknownef6);
#ifdef PORT
    if (IsFixed(kFixSavingChangesNothing))
        mUnknownef6 = isSet;
#endif
    WRITE(mUnknownef8);
    WRITE(mUnknownef7);
    WRITE(mUnknownef5);
    if (result == keseOK) {
        U32 left = mUnknowned8 - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    WRITE(mUnknownef9);
    if (result == keseOK) {
        count = mAreas.size();
        result = file.Write(count);
        for (i = 0; i < count; i++)
            mAreas[i]->FUN_00488993(major, minor, file);
    }
    WRITE(mUnknownefa);
    WRITE(mUnitCostMedium);
    WRITE(mCarriersMax);
    WRITE(mCarrierCapShare);
    WRITE(mCarrierChance);
    WRITE(mAirExplorers);
    WRITE(mComputerVsComputerAggression);
    WRITE(mAttackEnemyChance);
    WRITE(mAttackClaimResourceChance);
    WRITE(mAttackRevengeChance);
    WRITE(mUnknownce4);
    WRITE(mUnknownce8);
    WRITE(mUnknownbc4);
    WRITE(mAttackDelayMax);
    WRITE(mAttackDelayMin);
    WRITE(mAttackFrequencyMax);
    WRITE(mAttackFrequencyMin);
    WRITE(mUnknownd04);
    WRITE(mInitialAttackDelayBoundMax);
    WRITE(mInitialAttackDelayBoundMin);
    WRITE(mInitialAttackDelayMax);
    WRITE(mInitialAttackDelayMin);
    WRITE(mUnknownbc8);
    WRITE(mTownGuardShare);
    WRITE(mUnknownd40);
    WRITE(mUnknownd44);
    WRITE(mCitizenShare);
    WRITE(mDefenseGroupSizeMax);
    WRITE(mDefenseGroupSizeMin);
    WRITE(mEpochMinutesMax);
    WRITE(mEpochMinutesMin);
    WRITE(mGuardContinentShare);
    WRITE(mGuardChokepointAirShare);
    WRITE(mGuardChokepointShare);
    WRITE(mGuardHighGroundShare);
    WRITE(mUnknownc00);
    WRITE(mUnknownc04);
    WRITE(mUnknownc08);
    WRITE(mUnknownc0c);
    WRITE(mUnknownc10);
    WRITE(mUnknownc14);
    WRITE(mUnknownc18);
    WRITE(mUnknownc1c);
    WRITE(mUnknownc20);
    WRITE(mGuardTownShare);
    WRITE(mUnknownc28);
    WRITE(mGuardWaterwayShare);
    WRITE(mHeroesMax);
    WRITE(mHeroCapShare);
    WRITE(mHeroChance);
    WRITE(mImprovedUnits);
    WRITE(mImprovementsPerUnit);
    WRITE(mDefenseReplenishDelayMax);
    WRITE(mDefenseReplenishDelayMin);
    WRITE(mLandExplorers);
    WRITE(mUnknownd94);
    WRITE(mAirportsMax);
    WRITE(mArcheryRangesMax);
    WRITE(mBarracksMax);
    WRITE(mDocksMax);
    WRITE(mGranariesMax);
    WRITE(mHospitalsMax);
    WRITE(mCyberFactoriesMax);
    WRITE(mCyberLaboratoriesMax);
    WRITE(mNavalYardsMax);
    WRITE(mUniversitiesMax);
    WRITE(mSiegeFactoriesMax);
    WRITE(mStablesMax);
    WRITE(mTemplesMax);
    WRITE(mDefensiveUnitCap);
    WRITE(mAttackResponseRange);
    WRITE(mUnknownc44);
    WRITE(mUnknownc48);
    WRITE(mPriestsMax);
    WRITE(mPriestCapShare);
    WRITE(mPriestChance);
    WRITE(mProphetsMax);
    WRITE(mProphetCapShare);
    WRITE(mProphetChance);
    WRITE(mResearchSeconds);
    WRITE(mDropOffDistance);
    WRITE(mSeaExplorers);
    WRITE(mPrioritiesMore);
    WRITE(mUnknowne24);
    WRITE(mUnknowne28);
    WRITE(mUnknowne2c);
    WRITE(mUnknowne30);
    WRITE(mUnknowne34);
    WRITE(mUnknowne38);
    WRITE(mUnknowne3c);
    WRITE(mUnknowne40);
    WRITE(mUnknowne44);
    WRITE(mUnknowne48);
    WRITE(mUnknowne4c);
    WRITE(mUnknownc5c);
    WRITE(mUnknownc64);
    WRITE(mUnknownc60);
    WRITE(mAirportsPerUnits);
    WRITE(mArcheryRangesPerUnits);
    WRITE(mBarracksPerUnits);
    WRITE(mDocksPerUnits);
    WRITE(mGranariesPerUnits);
    WRITE(mHospitalsPerUnits);
    WRITE(mCyberFactoriesPerUnits);
    WRITE(mCyberLaboratoriesPerUnits);
    WRITE(mNavalYardsPerUnits);
    WRITE(mUniversitiesPerUnits);
    WRITE(mSiegeFactoriesPerUnits);
    WRITE(mStablesPerUnits);
    WRITE(mTemplesPerUnits);
    WRITE(mBuildsAndRepairs);
    WRITE(mPaysOnePercent);
    WRITE(mDefends);
    WRITE(mUnknownefe);
    WRITE(mExplores);
    WRITE(mGathers);
    WRITE(mUnknownf01);
    WRITE(mAttacks);
    WRITE(mIgnoresHumansLevel);
    WRITE(mDifficulty);
    WRITE(mAttackFrequencyFactorEasy);
    WRITE(mAttackFrequencyFactorHard);
    WRITE(mInitialAttackFactorEasy);
    WRITE(mInitialAttackFactorHard);
    WRITE(mAttackGroupFactorEasy);
    WRITE(mAttackGroupFactorHard);
    WRITE(mUnitCostEasy);
    WRITE(mUnitCostHard);
    WRITE(mEpochFactorEasy);
    WRITE(mEpochFactorHard);
    WRITE(mPopulationFactorEasy);
    WRITE(mPopulationFactorHard);
    WRITE(mResearchFactorEasy);
    WRITE(mResearchFactorHard);
    if (result == keseOK) {
        U32 left = mUnknownee8 - gPhysicsThread->mTime;

        result = file.Write(left);
    }
    WRITE(mTankFactoriesPerUnits);
    WRITE(mTankFactoriesMax);
    WRITE(mMilitaryBuildingsMinEasy);
    WRITE(mMilitaryBuildingsMinDeathmatchEasy);
    WRITE(mMilitaryBuildingsMinMedium);
    WRITE(mMilitaryBuildingsMinDeathmatchMedium);
    WRITE(mMilitaryBuildingsMinHard);
    WRITE(mMilitaryBuildingsMinDeathmatchHard);
    WRITE(mCounterShare);
    WRITE(mCounterShareIslands);
    WRITE(mCounterSpecializedChance);
    WRITE(mUnknowneec);
    WRITE(mUnknownbe0);
    WRITE(mNavalUnitWeight);
    WRITE(mAirUnitWeight);
    if (result == keseOK) {
        count = mFavorites.size();
        result = file.Write(count);
        for (i = 0; i < count; i++) {
            WRITE(mFavorites[i].first);
            WRITE(mFavorites[i].second);
        }
    }
    WRITE(mFlameThrowers);
    WRITE(mHasAttacked);
    WRITE(mDefenseUpdateEasy);
    WRITE(mDefenseUpdateMedium);
    WRITE(mDefenseUpdateHard);
    WRITE(mDefenseUpdateDeathmatchEasy);
    WRITE(mDefenseUpdateDeathmatchMedium);
    WRITE(mDefenseUpdateDeathmatchHard);
    WRITE(mTownGuardUpdateEasy);
    WRITE(mTownGuardUpdateMedium);
    WRITE(mTownGuardUpdateHard);
    WRITE(mTownGuardUpdateDeathmatchEasy);
    WRITE(mTownGuardUpdateDeathmatchMedium);
    WRITE(mTownGuardUpdateDeathmatchHard);
    WRITE(mPopulationFactorMedium);
    WRITE(mAttackGroupFactorMedium);
    WRITE(mAllyAidEasy);
    WRITE(mAllyAidMedium);
    WRITE(mAllyAidHard);
    WRITE(mShipsDeathmatchEasy);
    WRITE(mShipsDeathmatchMedium);
    WRITE(mShipsDeathmatchHard);
    WRITE(mShipsEasy);
    WRITE(mShipsMedium);
    WRITE(mShipsHard);
    WRITE(mShipMinutes);
    WRITE(mSiegePercentage);
    WRITE(mLastAttackBuildings);
    WRITE(mFavoriteNaval);
    WRITE(mFavoriteAir);
    WRITE(mUnknownef0);
    WRITE(mExpansionSecondsEasy);
    WRITE(mExpansionSecondsMedium);
    WRITE(mExpansionSecondsHard);
#ifdef PORT
    if (IsConquestFile(major, minor)) {
        WRITE(mConquestf14);
        WRITE(mConquestf1c);
        WRITE(mConquestf18);
        WRITE(mConquestf20);
        WRITE(mSpaceDocksPerUnits);
        WRITE(mSpaceDocksMax);
        WRITE(mFavoriteSpace);
    }
#endif
    return result;
}

#undef WRITE

void EEComputerPlayer::FUN_0043f3e7(bool plays)
{
    if (plays) {
        if (!mUnknownef9)
            mCivilization->mUnits->FUN_0048fab5();
    } else if (mUnknownef9)
        mCivilization->mUnits->FUN_0048ee0d();
    mUnknownef9 = plays;
}

void EEComputerPlayer::FUN_0043f42e(float citizenShare)
{
    mCitizenShare = citizenShare;
    mUnknownf01 = true;
}

void EEComputerPlayer::FUN_0043f442(float factor)
{
    if (mDifficulty == kDifficultyEasy)
        mAttackFrequencyFactorDeathmatchEasy = factor;
    else if (mDifficulty == kDifficultyMedium)
        mAttackFrequencyFactorDeathmatchMedium = factor;
    else if (mDifficulty == kDifficultyHard)
        mAttackFrequencyFactorDeathmatchHard = factor;
}

void EEComputerPlayer::FUN_0043f47b(float factor)
{
    if (mDifficulty == kDifficultyEasy)
        mInitialAttackFactorDeathmatchEasy = factor;
    else if (mDifficulty == kDifficultyMedium)
        mInitialAttackFactorDeathmatchMedium = factor;
    else if (mDifficulty == kDifficultyHard)
        mInitialAttackFactorDeathmatchHard = factor;
}

void EEComputerPlayer::FUN_0043f4b4(S32 minutes)
{
    if (mDifficulty == kDifficultyEasy)
        mIslandExpansionMinutesEasy = minutes;
    else if (mDifficulty == kDifficultyMedium)
        mIslandExpansionMinutesMedium = minutes;
    else if (mDifficulty == kDifficultyHard)
        mIslandExpansionMinutesHard = minutes;
}

void EEComputerPlayer::FUN_0043f4ed(EEComplexUnit *unit)
{
    unit->Reference();
    mToKill.push_back(unit);
    if (unit->mUnknown347)
        mCombatManager->FUN_0046fd28(unit, true);
}

void EEComputerPlayer::FUN_0055be18(S32 resource, S32 amount)
{
    if (amount > 0)
        EEPlayer::FUN_0055be18(resource, amount);
}

void EEComputerPlayer::FUN_0055be2c(EETechTreeNode *technology, S32 unitClass, float share)
{
#ifdef PORT
    if (technology->mData->mId < 0 || technology->mData->mId >= kEpochCount || PlaysFair())
#else
    if (technology->mData->mId < 0 || technology->mData->mId >= kEpochCount)
#endif
        EEPlayer::FUN_0055be2c(technology, unitClass, share);
}

void EEComputerPlayer::FUN_0055bf4a(EEUnitClass *unitClass, S32 improvement)
{
    S32 technology = EEUnitClass::GetTechOf(unitClass->mIndex);

    if (unitClass != NULL && technology != kNoTechnology) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

        if (node != NULL) {
            SPEND(10, mUpgrades.size());

            EEUCUpgradeTable *table = unitClass->mUpgrade;
            EEUnitClassUpgrade *upgrade = GetUpgrade(unitClass->GetIndex());

            if (table != NULL) {
                float share = FUN_00556b41(unitClass->GetIndex(), improvement) * table->GetCost(improvement);
                for (S32 resource = kFood; resource < kCostCount; resource++)
                    mCivilization->mResources->FUN_0048c595(
                        resource, FUN_004a0229(URound(node->mData->mCosts[resource] * upgrade->GetUnknown90() * share)));
            }
        }
    }
    EEPlayer::FUN_0055bf4a(unitClass, improvement);
}

bool EEComputerPlayer::FUN_0043f66f(S32 task, S32 resource)
{
    S32 amount = mResources[resource];
    bool result = false;

    switch (task) {
    case kTaskAdvance:
        result = amount >= mUnknowne34;
        break;
    case kTaskGather:
        result = amount >= mUnknowne30;
        break;
    case kTaskResearch:
        result = amount >= mUnknowne48;
        break;
    case kTaskTrain:
        result = amount >= mUnknowne2c;
        break;
    case kTask5:
        result = amount >= mUnknowne44;
        break;
    case kTaskDefend:
        result = amount >= mUnknowne3c;
        break;
    case kTaskExplore:
        result = amount >= mUnknowne38;
        break;
    case kTaskImprove:
        result = amount >= mUnknowne4c;
        break;
    case kTaskBuild:
    case kTaskGranaries:
        result = amount >= mUnknowne40;
        break;
    }
    return result;
}

void EEComputerPlayer::FUN_0055c315(EEUnit *unit)
{
    EEPlayer::FUN_0055c315(unit);
    if (mUnknownef9) {
        mCivilization->FUN_0046e0b9(unit);
        mCombatManager->FUN_00471f29(unit);
    }
}

void EEComputerPlayer::FUN_0055c397(EEUnit *unit, bool flag)
{
    EEPlayer::FUN_0055c397(unit, flag);
    if (mUnknownef9)
        mCivilization->FUN_0046e246(unit, flag);
    if (mCombatManager != NULL)
        mCombatManager->FUN_00471f8e(unit);
    if (mExploration != NULL && unit->mComplexUnit != NULL)
        mExploration->FUN_0047b2f9(unit->mComplexUnit, flag);
    if (unit->mClass->Slot54()) {
        for (U32 i = 0, count = mAreas.size(); i < count; i++)
            mAreas[i]->FUN_00488a74(unit);
    }
}

void EEComputerPlayer::FUN_0055c567(EEComplexUnit *unit)
{
    SPEND(13, mAreas.size());

    U32 orders = unit->GetGoalQueue(0).mGoals.size();

    if (unit->mClass->FUN_00404b37()) {
        mCivilization->mResources->FUN_0048ce8f(unit);
        if (orders == 1 && unit->FUN_005edc82() && unit->FUN_0042e347() == 0)
            FUN_0043db7d(unit);
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == 7 && unit->FUN_0042e347() == 0)
            unit->FUN_005e9664(0);
    }
    orders = unit->GetGoalQueue(0).mGoals.size();
    if (unit->mUnknown341 && orders <= 1) {
        unit->SetUnknown341(false);
        mCombatManager->FUN_00471f29(unit);
    }
    if (unit->mClass->GetIsCitizen())
        mCivilization->mResources->FUN_0048b344(unit);
    if (orders <= 1 && unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005f6e9e(unit);
}

void EEComputerPlayer::FUN_0043f8e7(S32 technology)
{
    if (technology >= 0 && technology < kEpochCount)
        ((EETechTreeEpoch *)mTechTree->FUN_004019a1(technology))->FUN_005bdf6f(7);
    EEPlayer::FUN_0043f8e7(technology);
}

void EEComputerPlayer::FUN_0043f91a(U32 time)
{
    UWideString unused1;
    UWideString unused2;

    if (!mUnknownef5) {
        EEWorld::DAT_00918300.GetMap()->FUN_005190ae(this);
        FUN_0042f912(time);
        FUN_0043dcf4(time);
        FUN_0043dd2f(time);
        FUN_0043de7c(time);
        FUN_0043deb4();
        if (mAreas.size() == 0)
            FUN_004307a7();
        if (EEWorld::DAT_00918300.mUnknown51c.mGameType == 0)
            FUN_0043d3ab();
        S32 &extra = mExtraResources;

#ifdef PORT
        if (!PlaysFair())
#endif
        mResources[kGold] += extra;
#ifdef PORT
        if (!PlaysFair())
#endif
        mResources[kIron] += extra;
        mUnknownef5 = true;
#ifdef PORT
        if (PlaysFair())
            mIgnoresHumansLevel = true;             // its own limits, and epochs when it can pay for them
#endif
        if (FUN_00431141()) {
            mCivilization->FUN_0046cd18();
            for (S32 i = 0; i < 3; i++)
                mCombatManager->mDefenseCommander->FUN_00474a6f();
        }
    }
#ifdef PORT
    if (!mUnknown467 && mFirstUnit != NULL)
        LookAround(time);
#endif
    if (!mUnknown467 && mFirstUnit != NULL) {
        if (mUnknownf04) {
            FUN_0043fb96();
            mUnknownf04 = false;
        }
        if (!mUnknownef6)
            FUN_0043dcf4(time);
        // a minute after the last damage it calms down
        if (mUnknowna28 == 2 && mUnknownab4 == 0 && time - mUnknownee0 > 60000) {
            FUN_004a0236(1);
            mUnknownef8 = false;
            mUnknownef7 = false;
        }
        if (time >= mUnknownedc) {
            FUN_0042f912(time);
            FUN_0043dcf4(time);
        }
        if (time >= mUnknownee4) {
            FUN_0042f7a5();
            mUnknownee4 = time + 60000;
        }
        if (time >= mUnknownee8) {
            FUN_00430b98();
            FUN_0043de7c(time);
        }
        mCivilization->Update(time);
        mDiplomacy->FUN_006048ab(time);
        mCombatManager->FUN_004720d8(time);
        mExploration->FUN_0047b395(time);
    } else if (mCombatManager != NULL)
        mCombatManager->FUN_0046fcf9();
    if (mToKill.size() != 0) {
        bool was = mCombatManager->mUnknown64;

        mCombatManager->mUnknown64 = false;
        for (S32 i = mToKill.size() - 1; i >= 0; i--) {
            mToKill[i]->FUN_00616c31(true, false, false);
            mToKill[i]->FUN_004fcad3();
        }
        mToKill.clear();
        mCombatManager->mUnknown64 = was;
    }
}

void EEComputerPlayer::FUN_0043fb96()
{
    std::vector<EEUnit *> resources;
    U2DPoint<S32> start;
    EECPResourceCenter *area = NULL;
    std::vector<EEUnit *>::iterator at;
    std::vector<EECPResourceCenter *>::iterator place;
    std::vector<EECPResourceCenter *>::iterator own;
    U32 fish;
    U32 count;
    U32 i;
    bool isIn;

    start = mCivilization->mBuild->mStart;
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        FUN_004312e3(resources, fish);
        for (at = resources.begin(); at != resources.end();) {
            isIn = false;
            for (i = 0, count = mAreas.size(); i < count && !isIn; i++)
                isIn = mAreas[i]->FUN_00487407(*at);
            if (isIn)
                at = resources.erase(at);
            else
                ++at;
        }
        for (at = resources.begin(); at != resources.end();) {
            isIn = false;
            for (i = 0, count = mAreas.size(); i < count && !isIn; i++)
                if (mAreas[i]->FUN_00488949(*at)) {
                    mAreas[i]->FUN_004873f0(*at);
                    isIn = true;
                }
            if (isIn)
                at = resources.erase(at);
            else
                ++at;
        }
        while (resources.size() > 0) {
            EEUnit *resource = resources.back();

            resources.pop_back();
            area = new EECPResourceCenter(this, resource);
            for (at = resources.begin(); at != resources.end();) {
                isIn = false;
                for (i = 0, count = mAreas.size(); i < count && !isIn; i++)
                    if (area->FUN_00488949(*at)) {
                        area->FUN_004873f0(*at);
                        isIn = true;
                    }
                if (isIn)
                    at = resources.erase(at);
                else
                    ++at;
            }
            area->FUN_00488a50(false, false);
            mAreas.push_back(area);
        }
        if (area != NULL) {
            std::sort(mAreas.begin(), mAreas.end(), AreaSorter(start));
            own = mAreas.end();
            for (place = mAreas.begin(); place != mAreas.end() && own == mAreas.end(); ++place)
                if ((*place)->mIsOwn)
                    own = place;
            if (own != mAreas.begin() && own != mAreas.end())
                for (place = mAreas.begin(); place != own; ++place)
                    (*place)->FUN_00488a50(true, false);
            // the original's bug: with one area alone this goes past the end
#ifdef PORT
            if (mAreas.size() > 1)
#endif
            for (place = mAreas.begin() + 1; place != mAreas.end() - 1; ++place)
                if (!(*place)->mIsOwn && (*(place - 1))->mIsOwn && (*(place + 1))->mIsOwn)
                    (*place)->FUN_00488a50(true, false);
        }
    }
}

bool EEComputerPlayer::FUN_0043fee3(EEComplexUnit *unit)
{
    bool result = unit->mClass->GetIsCitizen();

    if (!result && unit->mClass->FUN_00404b37() && unit->FUN_0042e347() > 0) {
        U32 i = 0;

        result = true;
        for (; i < unit->FUN_0042e347() && result; i++)
            result = unit->GetPassenger(i)->mClass->GetIsCitizen();
    }
    return result;
}

void EEComputerPlayer::FUN_0043ff5f(EEComplexUnit *unit)
{
    mCombatManager->FUN_00472bc1(unit);
}

void EEComputerPlayer::FUN_004a0236(S32 value)
{
    if (value != mUnknowna28)
        mUnknownedc = 0;
    mUnknowna28 = value;
}
