#define U2DPOINT_INLINE     // its constructor is inline here
#include "EECPUnitManager.h"

#include "../aoc/SpacePlaces.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UShutdown.h"
#include "../lle/UString.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIPathArea.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatManager.h"
#include "EECPPersonnel.h"
#include "EECPResourceManager.h"
#include "EECPUMGatherUnitsScreenBase.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EETown.h"
#include "EEUGBuildRepair.h"
#include "EEUGGather.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#include "../common/Edition.h"
#include "../common/Fixes.h"
#ifdef PORT
#include "../../port/FairComputer.h"
#endif

#include <algorithm>

// never used
const UString EECPUnitManager::DAT_008cf6b0("EECPUnitManager-Data");

EECPUnitManager::EECPUnitManager(EECPCivilizationManager *civilization)
{
    mCivilization = civilization;
    mPlayer = civilization->mPlayer;
    mToTrainCount = 0;
    mTrainedCount = 0;
    mIsActive = false;
}

EECPUnitManager::~EECPUnitManager()
{
    FUN_0048ee0d();
}

bool EECPUnitManager::FUN_0048e9d8(U32 unitClass)
{
    bool result = false;

    for (S32 epoch = 0; epoch < kEpochCount && !result; epoch++)
        for (std::deque<QueuedUnits_0049014f>::iterator i = mToTrain[epoch].begin(); i != mToTrain[epoch].end() && !result;
             ++i)
            result = (*i).mUnitClass == unitClass;
    return result;
}

bool EECPUnitManager::FUN_0048ea2e(U32 unitClass)
{
    std::deque<EEComplexUnit *>::iterator i;
    EETechTree *techTree = mPlayer->GetTechTree();
    bool result = false;

    if (techTree != NULL) {
        S32 technology = EEUnitClass::GetTechOf(unitClass);
        EETechTreeNode *node = techTree->FUN_004019a1(technology);

        if (node != NULL)
            for (U32 j = 0; j < node->FUN_00487268() && !result; j++) {
                std::deque<EEComplexUnit *> *buildings = FUN_0048f8af(node->FUN_0042e31f(j));

                if (buildings != NULL)
                    for (i = buildings->begin(); i != buildings->end() && !result; ++i)
                        result = (*i)->GetUnknown25c() == technology || (*i)->FUN_004928b7(technology);
            }
    }
    return result;
}

bool EECPUnitManager::FUN_0048eb1f(U32 unitClass)
{
    std::deque<EEComplexUnit *>::iterator i;
    bool result = false;
    std::deque<EEComplexUnit *> *units = FUN_0048f8af(unitClass);

    if (units != NULL)
        for (i = units->begin(); i != units->end() && !result; ++i)
            result = !(*i)->mUnknown340;
    return result;
}

bool EECPUnitManager::FUN_0048eb80(U32 unitClass, U32 count, S32 town, U16 continent)
{
    std::deque<QueuedUnits_0049014f>::iterator i;
    std::deque<EEComplexUnit *>::iterator j;
    EETechTree *techTree = mPlayer->GetTechTree();
    U32 left = count;
    S32 technology = EEUnitClass::GetTechOf(unitClass);
    EETechTreeNode *node = techTree->FUN_004019a1(technology);

    U32 k;

#ifdef PORT
    // what wasn't begun is off what is still to train, and none is passed over
    if (IsFixed(kFixOrdersTakenBackWereToTrain)) {
        for (k = 0; k < kEpochCount; k++)
            for (i = mToTrain[k].begin(); i != mToTrain[k].end() && left > 0;)
                if ((*i).mUnitClass == unitClass && (*i).mContinent == continent && (*i).mTown == town) {
                    U32 taken = (U32)(*i).mCount < left ? (U32)(*i).mCount : left;
                    U32 &counted = mCounts[unitClass];

                    left -= taken;
                    (*i).mCount -= taken;
                    mToTrainCount -= taken;
                    counted -= taken < counted ? taken : counted;
                    if ((*i).mCount == 0)
                        i = mToTrain[k].erase(i);
                    else
                        ++i;
                } else
                    ++i;
    } else
#endif
    for (k = 0; k < kEpochCount && left > 0; k++)
        for (i = mToTrain[k].begin(); i != mToTrain[k].end() && left > 0; ++i)
            if ((*i).mUnitClass == unitClass && (*i).mContinent == continent && (*i).mTown == town) {
                if ((*i).mCount > count) {
                    (*i).mCount -= count;
                    left -= count;
                    mTrainedCount -= count;
                } else {
                    left -= (*i).mCount;
                    mTrainedCount -= (*i).mCount;
                    mToTrain[k].erase(i);
                }
            }
    if (left > 0) {
        const std::vector<U32> &objects = node->GetObjects();

        for (k = 0; k < objects.size() && left > 0; k++) {
            std::deque<EEComplexUnit *> *buildings = FUN_0048f8af(objects[k]);

            if (buildings != NULL)
                for (j = buildings->begin(); j != buildings->end() && left > 0; ++j) {
                    EEComplexUnit *building;
                    building = *j;

                    while (left > 0 && building->FUN_004928b7(technology)) {
                        building->FUN_005ef738(technology, false);
                        left--;
                        mTrainedCount--;
                    }
                }
        }
        mCivilization->mResources->FUN_0048d050(node, left);
    }
    if (mTrainedCount < 0)
        mTrainedCount = 0;
    return left == 0;
}

S32 EECPUnitManager::FUN_0048eddb()
{
    S32 most = mPlayer->FUN_00556ebc(0);
    KEPT share = mPlayer->mCitizenShare;

#ifdef PORT
    if (mPlayer->PlaysFair())
        return FairCitizens(*mPlayer);
#endif
    return URound(share * most);
}

void EECPUnitManager::FUN_0048ee0d()
{
    std::map<U32, std::deque<EEComplexUnit *> *>::iterator at;

    for (at = mUnits.begin(); at != mUnits.end(); ++at) {
        std::deque<EEComplexUnit *> *units = (*at).second;

        while (units->size() > 0) {
            EEComplexUnit *unit = units->front();

            units->pop_front();
            unit->FUN_004fcad3();
        }
        delete units;
    }
    mUnits.clear();
}

void EECPUnitManager::FUN_0048ee84(EEUnit *unit)
{
    std::vector<S32> technologies;
    std::vector<EEComplexUnit *> buildings;
    std::deque<EEComplexUnit *>::iterator i;
    EEUnitClass *unitClass = unit->mClass;
    EETechTree *techTree = mPlayer->GetTechTree();
    S32 technology;
    bool isTraining = false;
    std::deque<EEComplexUnit *> *same = FUN_0048f8af(unitClass->mIndex);

    if (same != NULL && same->size() > 1) {
        for (S32 k = 0; k < (S32)unitClass->mBuildTechCount && !isTraining; k++) {
            EETechTreeNode *node = techTree->FUN_004019a1(unitClass->mBuildTechs[k]);

            isTraining = node != NULL && node->mData->mMakesObject;
        }
        if (isTraining) {
            for (i = same->begin(); i != same->end(); ++i)
#ifdef PORT
                if (DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(*i), DAT_00917bc8.FUN_0041e111(unit), mPlayer))
#else
                if (DAT_00917bc8.FUN_0041e111(*i) == DAT_00917bc8.FUN_0041e111(unit))
#endif
                    buildings.push_back(*i);

            std::vector<EEComplexUnit *>::iterator j;

            for (j = buildings.begin(); j != buildings.end(); ++j)
                while ((*j)->mBuildingQueue.size() > 0) {
                    technology = (*j)->mBuildingQueue[0];

                    (*j)->FUN_0049291f();
                    technologies.push_back(technology);
                }

#ifdef PORT
            // they're paid already, and only those on this continent get any
            if (IsFixed(kFixQueuesAreSharedWithoutPaying) && buildings.size() > 0) {
                for (U32 k = 0; k < technologies.size(); k++)
                    buildings[k % buildings.size()]->mBuildingQueue.push_back(technologies[k]);
                technologies.clear();
            }
#endif
            U32 each = technologies.size() / same->size();

            for (j = buildings.begin(); j != buildings.end(); ++j)
                for (U32 k = 0; k < each; k++) {
                    technology = technologies.back();

                    technologies.pop_back();
                    (*j)->FUN_005e8908(technology, false);
                }
            while (technologies.size() > 0) {
                technology = technologies.back();

                technologies.pop_back();
                ((EEComplexUnit *)unit)->FUN_005e8908(technology, false);
            }
        }
    }
}

EEComplexUnit *EECPUnitManager::FUN_0048f09f()
{
    std::vector<EEComplexUnit *> citizens;
    EEComplexUnit *result = NULL;

    FUN_0048f725(citizens);
    for (U32 i = 0, count = citizens.size(); i < count && result == NULL; i++) {
        EEComplexUnit *citizen = citizens[i];
        EEUGBuildRepair *goal = dynamic_cast<EEUGBuildRepair *>(citizen->GetUnknown1ec());

        if (goal != NULL && !citizen->mUnknown341
            && (citizen->GetState() == kStateWaitForBuildSiteToClear || citizen->mUnknown33b)) {
            EEComplexUnit *target = dynamic_cast<EEComplexUnit *>(goal->GetTargetUnit());

            if (!target->mUnknown340 && goal->FUN_0060cdcf())
                result = citizen;
        }
    }
    return result;
}

void EECPUnitManager::FUN_0048f18f(EECPUMGatherUnitsScreenBase &gather)
{
    std::map<U32, std::deque<EEComplexUnit *> *>::iterator at;
    S32 i;

    if (gather.mHasUnits)
        for (at = mUnits.begin(); at != mUnits.end(); ++at) {
            std::deque<EEComplexUnit *> *units = (*at).second;

            if (!gather.mIsEach)
                gather.FUN_0042dd36(EEUnitClass::DAT_009418a0[(*at).first], units);
            else
                for (i = units->size() - 1; i >= 0; i--)
                    gather.FUN_0042dd24((*units)[i]);
        }
    if (gather.mHasQueued) {
        for (S32 epoch = mPlayer->GetTechTree()->GetStartEpoch(); epoch <= mPlayer->GetTechTree()->GetEndEpoch(); epoch++)
            for (i = mToTrain[epoch].size() - 1; i >= 0; i--) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[mToTrain[epoch][i].mUnitClass];

                gather.FUN_0042dd0b(unitClass, &mToTrain[epoch][i]);
            }

        QueuedUnits_0049014f one(0, 0, 0, 0);

        for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
            EEComplexUnit *building = unit->GetComplexUnit();

            if (building != NULL && building->GetClass()->Slot54()) {
                if (building->GetUnknown25c() != kNoTechnology) {
                    EETechTreeNode *node = mPlayer->GetTechTree()->FUN_004019a1(building->GetUnknown25c());

                    if (node != NULL) {
                        S32 made = node->GetMadeObject();

                        if (made > 0 && EEUnitClass::DAT_009418a0[made] != NULL) {
                            one.mUnitClass = made;
                            one.mCount = 1;
                            gather.FUN_0042dd0b(EEUnitClass::DAT_009418a0[made], &one);
                        }
                    }
                }
                for (i = building->FUN_0049290c(); --i >= 0;) {
                    EETechTreeNode *node = mPlayer->GetTechTree()->FUN_004019a1(building->GetQueued(i));

                    if (node != NULL) {
                        S32 made = node->GetMadeObject();

                        if (made > 0 && EEUnitClass::DAT_009418a0[made] != NULL) {
                            one.mUnitClass = made;
                            one.mCount = 1;
                            gather.FUN_0042dd0b(EEUnitClass::DAT_009418a0[made], &one);
                        }
                    }
                }
            }
        }
    }
}

void EECPUnitManager::FUN_0048f3a6(std::vector<EEComplexUnit *> &units)
{
    std::vector<EEComplexUnit *> citizens;

    units.clear();
    FUN_0048f725(citizens);
    for (U32 i = 0, count = citizens.size(); i < count; i++)
        if (FUN_0048f7cb(citizens[i]))
            units.push_back(citizens[i]);
}

EEComplexUnit *EECPUnitManager::FUN_0048f41c(const U2DPoint<S32> &tile, U32 unitClass)
{
    return FUN_0048f463(U2DPoint<float>(tile.GetX(), tile.GetY()), unitClass);
}

EEComplexUnit *EECPUnitManager::FUN_0048f43f(EEUnit *unit, U32 unitClass)
{
    return FUN_0048f463(U2DPoint<float>(unit->mTileX, unit->mTileY), unitClass);
}

EEComplexUnit *EECPUnitManager::FUN_0048f463(const U2DPoint<float> &point, U32 unitClass)
{
    U2DPoint<S32> tile(UMFloor(point.GetX()), UMFloor(point.GetY()));
    std::vector<EEComplexUnit *> citizens;
    U2DPoint<S32> place;
    std::vector<U2DPoint<S32> > shore;
    EEComplexUnit *result = NULL;
    EEAIPathArea *area = DAT_00917bc8.FUN_00425f16(tile);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isAtEdge = map != NULL && map->FUN_00492878(tile.GetX(), tile.GetY());

    FUN_0048f3a6(citizens);
    if (citizens.size() > 0) {
        std::sort(citizens.begin(), citizens.end(), NearestUnitSorter(tile));
        for (U32 i = 0, count = citizens.size(); i < count && result == NULL; i++) {
            EEComplexUnit *citizen = citizens[i];

            if (isAtEdge) {
                result = citizen;
            } else {
                bool isThere = DAT_00917bc8.FUN_00492948(citizen) == area;

                if (!isThere
#ifdef PORT
                    && (unitClass == kDock || unitClass == kNavalYard || IsBuiltAtSpace(unitClass)
                        || unitClass == mCivilization->FUN_0046d2b1())) {
#else
                    && (unitClass == kDock || unitClass == kNavalYard || unitClass == mCivilization->FUN_0046d2b1())) {
#endif
                    U32 size = EEUnitClass::DAT_009418a0[unitClass]->mField_194;

                    shore = DAT_00917bc8.FUN_0041c537(citizen->mTileX, citizen->mTileY)->mShore;
                    for (U32 x = tile.GetX(); x < tile.GetX() + size && !isThere; x++)
                        for (U32 y = tile.GetY(); y < tile.GetY() + size && !isThere; y++) {
                            place.SetXY(x, y);
                            isThere = std::find(shore.begin(), shore.end(), place) != shore.end();
                        }
                }
                if (isThere) {
                    if (unitClass == kFarm) {
                        EEUGGather *goal = dynamic_cast<EEUGGather *>(citizen->GetUnknown1ec());

                        if (goal != NULL && goal->mResourceTarget != NULL
                            && goal->mResourceTarget->mClass->mIndex == kFarm)
                            continue;
                    }
                    result = citizen;
                }
            }
        }
    }
    return result;
}

void EECPUnitManager::FUN_0048f725(std::vector<EEComplexUnit *> &units)
{
    std::map<U32, std::deque<EEComplexUnit *> *>::iterator at;

    units.clear();
    at = mUnits.find(kCitizen);
    if (at != mUnits.end()) {
        std::deque<EEComplexUnit *> *citizens = (*at).second;

        units.insert(units.begin(), citizens->begin(), citizens->end());
    }
    at = mUnits.find(kFemaleCitizen);
    if (at != mUnits.end()) {
        std::deque<EEComplexUnit *> *citizens = (*at).second;

        units.insert(units.begin(), citizens->begin(), citizens->end());
    }
}

bool EECPUnitManager::FUN_0048f7cb(EEComplexUnit *unit)
{
    return unit->mHitPoints > 0 && !unit->mIsQueuedForDeletion && !unit->mUnknown33b && !unit->mUnknown341
        && unit->mTileX != kOffTheMap && unit->mTileY != kOffTheMap && unit->mCitizenBuildQueue.size() == 0
        && (unit->mUnknown1ec == NULL || unit->mUnknown1ec->mKind == kGoalGather);
}

U32 EECPUnitManager::FUN_0048f819()
{
    return FUN_0048f885(mCivilization->FUN_0046d209()) + FUN_0048f885(kFemaleCitizen) + FUN_0048f885(kCitizen);
}

S32 EECPUnitManager::FUN_0048f84e(bool hasUnits, bool hasQueued)
{
    EECPUGatherMilitaryUnitsCount gather(mPlayer, hasUnits, hasQueued, true);

    FUN_0048f18f(gather);
    return gather.GetTotal();
}

S32 EECPUnitManager::FUN_0048f8d6(U32 major, U32 minor, FSFile &file)
{
#ifdef PORT
    U32 epochs = GetSavedEpochs(major, minor);
#else
    const U32 epochs = kEpochCount;
#endif
    S32 result = keseOK;
    QueuedUnits_0049014f units;
    U32 i;
    U32 count;
    U32 unitClass;
    U32 value;

    for (i = 0; i < epochs && result == keseOK; i++) {
        result = file.Read(count);
        if (result == keseOK) {
            mToTrain[i].clear();
            for (U32 j = 0; j < count && result == keseOK; j++) {
                result = file.Read(units.mUnitClass);
                if (result == keseOK)
                    result = file.Read(units.mCount);
                if (result == keseOK)
                    result = file.Read(units.mContinent);
                if (result == keseOK)
                    result = file.Read(units.mTown);
                if (result == keseOK && EEUnitClass::GetTechOf(units.mUnitClass) != kNoTechnology
                    && EEUnitClass::DAT_009418a0[units.mUnitClass] != NULL && units.mCount < 300)
                    mToTrain[i].push_back(units);
            }
        }
    }
    if (result == keseOK)
        result = file.Read(count);
    if (result == keseOK) {
        mCounts.clear();
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(unitClass);
            if (result == keseOK)
                result = file.Read(value);
            if (result == keseOK)
                mCounts[unitClass] = value;
        }
    }
    if (result == keseOK)
        result = file.Read(mToTrainCount);
    if (result == keseOK)
        result = file.Read(mIsActive);
    return result;
}

bool EECPUnitManager::FUN_0048fa7d()
{
    bool result = false;

    for (S32 epoch = mPlayer->GetTechTree()->GetCurrentEpoch() + 1; epoch < kEpochCount && !result; epoch++)
        if (mToTrain[epoch].size() > 0)
            result = true;
    return result;
}

void EECPUnitManager::FUN_0048fab5()
{
    for (EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        FUN_004905df(unit, false);
        if (unit->mClass->GetIsCitizen() && unit->mHitPoints > 0)
            mCivilization->mResources->FUN_0048b344(unit->mComplexUnit);
    }
}

void EECPUnitManager::FUN_0048fb05(S32 count)
{
    U32 unitClass = mCivilization->FUN_0046d209();
    EECPUGatherSpecialUnitsCount gather(mPlayer, unitClass, 0, false, true);

    FUN_0048f18f(gather);
    if (gather.GetTotal() == 0)
        FUN_0048fb70(unitClass, count, 0, 0);
}

#ifdef PORT
// Whether a carrier that trains has a place left, if it's one: aoc:0042cc9a
bool EECPUnitManager::HasRoomToTrain(U32 building)
{
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[building];
    std::deque<EEComplexUnit *> *units = FUN_0048f8af(building);

    if (!IsConquest() || unitClass == NULL || unitClass->mField_344 == 0
        || (unitClass->mClassType != kClassNavalBuilding && unitClass->mClassType != kClassSpaceCarrier))
        return true;
    for (U32 i = 0; units != NULL && i < units->size(); i++)
        if ((*units)[i]->mUnknown2a4 != 0)
            return true;
    return false;
}
#endif

void EECPUnitManager::FUN_0048fb70(U32 unitClass, U32 count, S32 town, U16 continent)
{
    std::vector<U32> buildings;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool canTrain = false;
    QueuedUnits_0049014f units(unitClass, count, town, continent);
    EETechTree *techTree = mPlayer->GetTechTree();
    S32 technology = EEUnitClass::GetTechOf(unitClass);
    S32 epoch = TechEpoch(technology);
    U32 i;
    U32 queued;
    U32 building;
    EETechTreeNode *node = techTree->FUN_004019a1(technology);
    bool isQueued = false;

    for (i = 0, queued = mToTrain[epoch].size(); i < queued && !isQueued; i++)
        if (mToTrain[epoch][i].mUnitClass == unitClass) {
            mCivilization->mResources->FUN_0048b9e9(node, count);
            mToTrain[epoch][i].mCount += count;
            mCounts[unitClass] += count;
            mToTrainCount += count;
            isQueued = true;
        }
    if (!isQueued) {
        for (i = 0; i < node->FUN_00487268(); i++) {
            building = node->FUN_0042e31f(i);

            if (FUN_0048f885(building) > 0) {
#ifdef PORT
                canTrain = HasRoomToTrain(building);
#else
                canTrain = true;
#endif
                break;
            }
            if (building != kTownCenter && building != kCapitol
                && techTree->FUN_004019a1(EEUnitClass::GetTechOf(building)) != NULL)
                buildings.push_back(building);
        }
        if (!canTrain && buildings.size() > 0) {
            std::sort(buildings.begin(), buildings.end(), CheapestClassSorter(techTree));
            for (i = 0, queued = buildings.size(); i < queued; i++) {
                building = buildings[i];
                EETechTreeNode *made = techTree->FUN_004019a1(EEUnitClass::GetTechOf(building));

                if (made != NULL && made->FUN_005be746()) {
                    bool isFirst =
                        map != NULL && map->GetIsApart() && building == mCivilization->FUN_0046d0ef();
#ifdef PORT
                    // the building is asked for first if what it trains is the transport
                    isFirst = map != NULL && map->GetIsApart() && unitClass == mCivilization->FUN_0046d0ef();
#endif

#ifdef PORT
                    // what trains it can be a carrier
                    if (IsConquest() && !EEUnitClass::DAT_009418a0[building]->Slot54())
                        FUN_0048fb70(building, 1, 0, 0);
                    else
#endif
                    mCivilization->mBuild->FUN_0046802d(building, false, isFirst);
                    canTrain = true;
                }
            }
        }
        if (canTrain) {
            mCivilization->mResources->FUN_0048b9e9(node, count);
            mToTrain[epoch].push_back(units);
            mCounts[unitClass] += count;
            mToTrainCount += count;
        }
    }
}

void EECPUnitManager::FUN_0048fe8d()
{
    FUN_0048ee0d();
#ifdef PORT
    for (U32 epoch = 0; epoch < kEpochCount; epoch++)
#else
    for (U32 epoch = 0; epoch < 7; epoch++)     // half of them
#endif
        mToTrain[epoch].clear();
    mCounts.clear();
}

void EECPUnitManager::FUN_0048feb9(S32 epoch)
{
    std::deque<QueuedUnits_0049014f>::iterator j;
    EETechTree *techTree = mPlayer->GetTechTree();

    for (S32 i = 0; i < epoch; i++) {
        for (j = mToTrain[i].begin(); j != mToTrain[i].end();) {
            QueuedUnits_0049014f units = *j;
            EETechTreeNode *node = techTree->FUN_004019a1(EEUnitClass::GetTechOf(units.mUnitClass));

            if (node->mToEpoch < epoch) {
                j = mToTrain[i].erase(j);
                mPlayer->mCombatManager->mPersonnel->FUN_004825c6(units.mUnitClass, units.mCount);
            } else {
                ++j;
            }
        }
    }
}

S32 EECPUnitManager::FUN_0048ffa8(U32 major, U32 minor)
{
    if (mPlayer->mUnknownef9)
        FUN_0048fab5();
    return keseOK;
}

S32 EECPUnitManager::FUN_0048ffc1(U32 major, U32 minor, FSFile &file)
{
    std::deque<QueuedUnits_0049014f>::iterator i;
    std::map<U32, U32>::iterator at;
    S32 result = keseOK;
    U32 count;

    for (U32 epoch = 0; epoch < kEpochCount && result == keseOK; epoch++) {
        count = mToTrain[epoch].size();
        result = file.Write(count);
        if (result == keseOK)
            for (i = mToTrain[epoch].begin(); i != mToTrain[epoch].end() && result == keseOK; ++i) {
                QueuedUnits_0049014f units = *i;

                result = file.Write(units.mUnitClass);
                if (result == keseOK)
                    result = file.Write(units.mCount);
                if (result == keseOK)
                    result = file.Write(units.mContinent);
                if (result == keseOK)
                    result = file.Write(units.mTown);
            }
    }
    if (result == keseOK) {
        count = mCounts.size();
        result = file.Write(count);
    }
    if (result == keseOK)
        for (at = mCounts.begin(); at != mCounts.end() && result == keseOK; ++at) {
            result = file.Write((*at).first);
            if (result == keseOK)
                result = file.Write((*at).second);
        }
    if (result == keseOK)
        result = file.Write(mToTrainCount);
    if (result == keseOK)
        result = file.Write(mIsActive);
    return result;
}

bool EECPUnitManager::FUN_0049014f(const QueuedUnits_0049014f &units, S32 &trained)
{
    std::vector<EEComplexUnit *> buildings;
    std::vector<EEComplexUnit *> there;
    std::map<U16, U32> counts;
    std::map<U16, U32>::iterator at;
    std::deque<EEComplexUnit *>::iterator j;
    std::deque<QueuedUnits_0049014f> unused;
    EETechTree *techTree = mPlayer->GetTechTree();
    U32 unitClass = units.mUnitClass;
    S32 technology = EEUnitClass::GetTechOf(unitClass);
    U32 count = units.mCount;
    S32 done = 0;
    bool result = false;
    EETechTreeNode *node = techTree->FUN_004019a1(technology);
    U32 i;

    for (i = 0; i < node->GetObjects().size(); i++) {
        U32 made = node->FUN_0042e31f(i);

        if (EEUnitClass::DAT_009418a0[made]->Slot48()) {
            std::deque<EEComplexUnit *> *same = FUN_0048f8af(made);

            if (same != NULL)
                for (j = same->begin(); j != same->end(); ++j) {
                    EEComplexUnit *building = *j;

                    if (building->mUnknown340)
                        buildings.push_back(building);
                }
        }
    }
    if (units.mTown != 0) {
        U32 buildingCount;

        for (i = 0, buildingCount = buildings.size(); i < buildingCount; i++) {
            EETown *town = buildings[i]->FUN_005ecb95();

            if (town != NULL && town->mNumber == units.mTown)
                there.push_back(buildings[i]);
        }
    } else if (units.mContinent != 0) {
        U32 buildingCount;

        for (i = 0, buildingCount = buildings.size(); i < buildingCount; i++) {
            EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(buildings[i]);

            if (continent != NULL && continent->mNumber == units.mContinent)
                there.push_back(buildings[i]);
        }
    }
    if (there.size() == 0) {
        // those on the continent with most of them
        U32 buildingCount;
        U16 best = 0;
        U32 most = 0;

        for (i = 0, buildingCount = buildings.size(); i < buildingCount; i++) {
            EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(buildings[i]);

            if (continent != NULL)
                counts[continent->mNumber] = counts[continent->mNumber] + 1;
        }
        for (at = counts.begin(); at != counts.end(); ++at)
            if (best == 0 || (*at).second > most) {
                best = (*at).first;
                most = (*at).second;
            }
        for (i = 0, buildingCount = buildings.size(); i < buildingCount; i++) {
            EEAIContinent *continent = DAT_00917bc8.FUN_0042c49a(buildings[i]);

            if (continent != NULL && continent->mNumber == best)
                there.push_back(buildings[i]);
        }
    }
#ifdef PORT
    // carriers train if they have a place left
    if (IsConquest() && there.size() > 0 && !there[0]->mClass->Slot54())
        there.erase(std::remove_if(there.begin(), there.end(), [](EEComplexUnit *carrier) { return carrier->mUnknown2a4 == 0; }),
                    there.end());
#endif
    if (there.size() > 0) {
        U32 next = 0;

        std::sort(there.begin(), there.end(), ShortestQueueSorter(units));
        for (U32 k = 0; k < count; k++) {
            EEComplexUnit *building = there[next];

            building->FUN_005e8908(technology, false);
            if (++next == there.size())
                next = 0;
            done++;
        }
        result = true;
        if (mCounts[unitClass] >= done)
            mCounts[unitClass] -= done;
        if (mToTrainCount >= done)
            mToTrainCount -= done;
        mTrainedCount += done;
    }
    trained = done;
    return result;
}

void EECPUnitManager::FUN_004905df(EEUnit *unit, bool)
{
    U2DPoint<float> tile(unit->mTileX, unit->mTileY);
    U2DPoint<S32> start;
    std::deque<EEComplexUnit *>::iterator i;
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    U32 unitClass = unit->mClass->mIndex;
    S32 classType = complexUnit != NULL ? complexUnit->mClass->mClassType : kClassProjectile;

    mCivilization->mBuild->GetStart(start);
    if (complexUnit != NULL && classType != kClassProjectile && classType != kClassBomb && classType != kClassMissile
        && unitClass != kPathPoint) {
        std::deque<EEComplexUnit *> *units = FUN_0048f8af(unitClass);

        if (units != NULL) {
            i = std::find(units->begin(), units->end(), complexUnit);
            if (i == units->end()) {
                complexUnit->Reference();
                if (unit->GetClass()->Slot54() && start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
                    for (i = units->begin(); i != units->end(); ++i) {
                        EEComplexUnit *other = *i;

                        if (other != complexUnit) {
                            U2DPoint<float> otherTile(other->mTileX, other->mTileY);

                            if (start.DistanceToSquared(U2DPoint<S32>(tile.GetX(), tile.GetY()))
                                < start.DistanceToSquared(U2DPoint<S32>(otherTile.GetX(), otherTile.GetY())))
                                break;
                        }
                    }
                    units->insert(i, complexUnit);
                } else {
                    units->push_back(complexUnit);
                }
            }
        } else {
            units = new std::deque<EEComplexUnit *>;
            complexUnit->Reference();
            units->push_front(complexUnit);
            mUnits.insert(std::pair<const U32, std::deque<EEComplexUnit *> *>(unitClass, units));
            if (start.GetX() == kOffTheMap && start.GetY() == kOffTheMap && !complexUnit->mClass->Slot54())
                mCivilization->mBuild->mStart = U2DPoint<S32>(complexUnit->mTileX, complexUnit->mTileY);
        }
        if (mTrainedCount > 0 && !unit->GetClass()->Slot54())
            mTrainedCount--;
    }
}

void EECPUnitManager::FUN_00490866(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    U32 unitClass = unit->mClass->mIndex;
    EETechTree *techTree = mPlayer->GetTechTree();
    S32 classType = complexUnit != NULL ? complexUnit->mClass->mClassType : kClassProjectile;

    if (mUnits.size() > 0 && complexUnit != NULL && classType != kClassProjectile && classType != kClassBomb
        && classType != kClassMissile && unitClass != kPathPoint) {
        std::deque<EEComplexUnit *> *units = FUN_0048f8af(complexUnit->mClass->mIndex);
        std::deque<EEComplexUnit *>::iterator i = std::find(units->begin(), units->end(), complexUnit);

        if (i != units->end()) {
            units->erase(i);
            complexUnit->FUN_004fcad3();
            if (classType == kClassLandCitizen || classType == kClassNavalCitizen)
                mCivilization->mBuild->FUN_0046569c(complexUnit);
        }
    }
    if (!UShutdownInProgress() && complexUnit != NULL && complexUnit->mClass->Slot54() && complexUnit->mUnknown340) {
        // it trains elsewhere what it was training
        S32 town = complexUnit->FUN_005ecb95() != NULL ? complexUnit->FUN_005ecb95()->mNumber : 0;
        U16 continent = DAT_00917bc8.FUN_0041e111(complexUnit);
        S32 technology;

        for (U32 i = 0; i < complexUnit->FUN_0049290c(); i++) {
            technology = complexUnit->mBuildingQueue[i];
            if (technology < 0 || technology >= kEpochCount) {
                EETechTreeNode *node = techTree->FUN_004019a1(technology);

                if (node != NULL && node->mData->mMakesObject) {
                    FUN_0048fb70(techTree->FUN_004019a1(technology)->GetMadeObject(), 1, town, continent);
                    mTrainedCount--;
                }
            }
        }
        technology = complexUnit->GetUnknown25c();
        if (technology != kNoTechnology) {
            if (technology < 0 || technology >= kEpochCount) {
                EETechTreeNode *node = techTree->FUN_004019a1(technology);

                if (node != NULL && node->mData->mMakesObject) {
                    FUN_0048fb70(techTree->FUN_004019a1(technology)->GetMadeObject(), 1, town, continent);
                    mTrainedCount--;
                }
            } else {
                mCivilization->mIsAdvancing = false;
                mCivilization->mIsTimeNeeded = true;
                mCivilization->SetNextEpochAdvanceTime(gPhysicsThread->mTime, true);
            }
        }
    }
}

void EECPUnitManager::FUN_00490ad6(U32 time)
{
    std::deque<QueuedUnits_0049014f>::iterator i;
    EETechTree *techTree = mPlayer->GetTechTree();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 transport = mCivilization->FUN_0046d0ef();
    U32 current = techTree->GetCurrentEpoch();
    bool isIslands = map != NULL && map->GetIsIslands();
    bool isTrained = false;
    S32 room = mPlayer->FUN_00556ebc(0) - mTrainedCount - mPlayer->FUN_00556e11(true, false);
    bool hasCitizens = FUN_0048e9d8(kCitizen) || FUN_0048e9d8(kFemaleCitizen);
    bool isTraining = FUN_0048ea2e(kCitizen) || FUN_0048ea2e(kFemaleCitizen);
    S32 trained;
    U32 epoch;
    EETechTreeNode *node;

    if (room > 0 && mIsActive && !hasCitizens && !isTraining) {
        S32 citizens = FUN_0048f819();
        S32 missing = FUN_0048eddb() - citizens;

        if (missing > 0) {
            if (isIslands) {
                if (missing >= 5)
                    missing = 5;
            } else if (missing >= 10) {
                missing = 10;
            }
            FUN_0048fb70(kCitizen, missing, 0, 0);
        }
    }
    // a transport first
    for (epoch = 0; epoch < kEpochCount && !isTrained; epoch++)
        for (i = mToTrain[epoch].begin(); i != mToTrain[epoch].end() && !isTrained; ++i)
            if ((*i).mUnitClass == transport) {
                node = techTree->FUN_004019a1(EEUnitClass::DAT_009418a0[(*i).mUnitClass]->mTech);

                if (mPlayer->FUN_00557115(node, (*i).mUnitClass, 1)) {
                    U32 count = (*i).mCount;

                    (*i).mCount = 1;
                    if (FUN_0049014f(*i, trained)) {
                        (*i).mCount = count - trained;
                        if ((*i).mCount == 0)
                            mToTrain[epoch].erase(i);
                        isTrained = true;
                    } else {
                        (*i).mCount = count;
                    }
                }
            }
    if (room > 0)
        for (epoch = 0; epoch <= current && room > 0; epoch++)
            for (i = mToTrain[epoch].begin(); i != mToTrain[epoch].end() && room > 0;) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[(*i).mUnitClass];
                node = techTree->FUN_004019a1(unitClass->mTech);
                S32 places = unitClass->FUN_00605692();
                bool isRoomForAll = room >= (*i).mCount * places;

                if (node->FUN_005be74a() || (*i).mCount == 0) {
                    i = mToTrain[epoch].erase(i);
                } else {
                    bool canPayAll = mPlayer->FUN_00557115(node, (*i).mUnitClass, (*i).mCount);

                    if (isRoomForAll) {
                        if (canPayAll) {
                            if (FUN_0049014f(*i, trained)) {
                                room -= places * trained;
                                (*i).mCount -= trained;
                                if ((*i).mCount == 0)
                                    i = mToTrain[epoch].erase(i);
                                continue;
                            }
                        } else if (mPlayer->FUN_00557115(node, (*i).mUnitClass, 1)) {
                            bool isWaiting = false;

                            if ((*i).mUnitClass != kCitizen && (*i).mUnitClass != kFemaleCitizen) {
                                U32 citizens = FUN_0048f819();
                                U32 others = mPlayer->FUN_00556e11(false, false) - citizens;

                                isWaiting = others > citizens && hasCitizens;
                            }
                            if (!isWaiting) {
                                U32 count = (*i).mCount;

                                (*i).mCount = 1;
                                if (FUN_0049014f(*i, trained)) {
                                    room -= places * trained;
                                    (*i).mCount = count - trained;
                                } else {
                                    (*i).mCount = count;
                                }
                            }
                        }
                        ++i;
                    } else {
                        if (places < room && mPlayer->FUN_00557115(node, (*i).mUnitClass, 1)) {
                            U32 count = (*i).mCount;

                            (*i).mCount = 1;
                            if (FUN_0049014f(*i, trained)) {
                                room -= places * trained;
                                (*i).mCount = count - trained;
                            } else {
                                (*i).mCount = count;
                            }
                        }
                        i++;
                    }
                }
            }
}

// Compiled without optimisation, as the other sorts by distance
#pragma optimize("", off)
bool NearestUnitSorter::operator()(EEUnit *a, EEUnit *b) const
{
    U2DPoint<S32> first(a->GetTileX(), a->GetTileY());
    U2DPoint<S32> second(b->GetTileX(), b->GetTileY());
    S32 distance = first.DistanceToSquared(mFrom);
    S32 thatDistance = second.DistanceToSquared(mFrom);
    bool result = distance < thatDistance;

    return result;
}
#pragma optimize("", on)

bool CheapestClassSorter::operator()(U32 a, U32 b) const
{
    S32 first = 0;
    S32 second = 0;
    EETechTreeNode *firstNode = mTechTree->FUN_004019a1(EEUnitClass::GetTechOf(a));
    EETechTreeNode *secondNode = mTechTree->FUN_004019a1(EEUnitClass::GetTechOf(b));

    for (S32 cost = kFood; cost < kCostCount; cost++) {
        first += firstNode->mData->mCosts[cost];
        second += secondNode->mData->mCosts[cost];
    }
    return first < second;
}

// Two inline functions of headers, which nobody has inline: with the first file that calls them
bool EEMap::FUN_00492878(S32 x, S32 y) const
{
    return x + y == mLeftEdge || y - x == mPlayableHeight || x + y == mRightEdge || x - y == mPlayableHeight;
}

EEAIPathArea *EEAIContinentManager::FUN_00492948(EEUnit *unit) const
{
    return FUN_00425f16(U2DPoint<S32>(unit->mTileX, unit->mTileY));
}
