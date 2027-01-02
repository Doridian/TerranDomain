#include "EEPlayer.h"

#include "../lle/ESChecksum.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/NEMessage.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UMathTables.h"
#include "../lle/UResourceFile.h"
#include "../lle/TMTimer.h"
#include "../lle/UShutdown.h"
#include "CivilizationBuilder.h"
#include "EEAIContinentManager.h"
#include "EEActiveGroup.h"
#include "EEAirTrafficControl.h"
#include "EEAnimal.h"
#include "EEButtonObject.h"
#include "EEComputerPlayer.h"
#include "EEDoppelgangerManager.h"
#include "EEGameVariant.h"
#include "EEHerd.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPPatrolGroup.h"
#include "EEPSaveGameHeader.h"
#include "EESavedGroup.h"
#include "EESavedList.h"
#include "EESelectedGroup.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUCUpgradeTable.h"
#include "EEUGPatrol.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEUUUnitFunctor.h"
#include "EEUserInterface.h"
#include "EEWUnitsOffMapInfo.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "EEInfluenceTable.h"
#include "Nearer.h"
#include "RTSPhysics.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#include "../common/Edition.h"
#include "../common/Spend.h"
#include "../common/Fixes.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif

#include <algorithm>
#include <stdio.h>
#include <typeinfo>

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Player\\EEPlayer.cpp", line, #condition)

static const float DAT_0082d128 = 10000.0f;
static const float DAT_0082d12c = 0.4f;

UString EEPlayer::DAT_00919d18("EEPlayer-ClassObjectType");
UString EEPlayer::DAT_00919d00("EEPlayer-UnitIsComplex");
UString EEPlayer::DAT_00919cf0("EEPlayer-NumResources");
UString EEPlayer::DAT_00919ce0("EEPlayer-Resource");
UString EEPlayer::DAT_00919cd0("EEPlayer-PopLimit");
UString EEPlayer::DAT_00919cc0("EEPlayer-PatrolGroups");
UString EEPlayer::DAT_00919cb0("EEPlayer-HaveTechTree");
UString EEPlayer::DAT_00919ca0("EEPlayer-DiplomaticStance");
UString EEPlayer::DAT_00919c90("EEPlayer-Statistics");
UString EEPlayer::DAT_00919c78("EEPlayer-PopulationCount");
UString EEPlayer::DAT_00919c68("EEPlayer-EndOfGameCount");
UString EEPlayer::DAT_00919c58("EEPlayer-ObserverMode");
UString EEPlayer::DAT_00919c48("EEPlayer-Generic");
UString EEPlayer::DAT_00919c38("EEPlayer-SharedLOSFlag");
UString EEPlayer::DAT_00919c28("EEPlayer-SendChatMessage");
UString EEPlayer::DAT_00919c18("EEPlayer-SendChatMessageType");

// (our names)
struct Dereferencer {
    void operator()(UReferenceCounter *item) const { item->Dereference(); }
};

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

EEWUnitsOffMapInfo::EEWUnitsOffMapInfo()
{
    mUnit = NULL;
    mTime = 0;
    mUnknown14 = 0;
}

EEWUnitsOffMapInfo::~EEWUnitsOffMapInfo()
{
    FUN_00553bc3();
}

S32 EEWUnitsOffMapInfo::FUN_00553b72(U32 major, U32 minor, FSFile &file)
{
    U32 id = (U32)-1;
    S32 result = file.Read(id);

    mUnit = (EEUnit *)id;
    if (result == keseOK) {
        result = mTile.Load(file);
        if (result == keseOK) {
            result = file.Read(mTime);
            if (result == keseOK)
                result = file.Read(mUnknown14);
        }
    }
    return result;
}

void EEWUnitsOffMapInfo::FUN_00553bc3()
{
    if (mUnit != NULL) {
        mUnit->FUN_004fcad3();
        mUnit = NULL;
    }
}

S32 EEWUnitsOffMapInfo::FUN_00553bd8(U32 major, U32 minor)
{
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit((U32)mUnit);

    if (unit != NULL) {
        mUnit = unit;
        mUnit->Reference();
    } else
        mUnit = NULL;
    return keseOK;
}

S32 EEWUnitsOffMapInfo::FUN_00553bfe(U32 major, U32 minor, FSFile &file)
{
    U32 id = mUnit != NULL ? mUnit->GetUnitID() : (U32)-1;
    S32 result = file.Write(id);

    if (result == keseOK) {
        result = mTile.Save(file);
        if (result == keseOK) {
            result = file.Write(mTime);
            if (result == keseOK)
                result = file.Write(mUnknown14);
        }
    }
    return result;
}

void EEWUnitsOffMapInfo::FUN_00553c60(EEUnit *unit)
{
    if (unit != mUnit) {
        FUN_00553bc3();
        if (unit != NULL) {
            mUnit = unit;
            mUnit->Reference();
        }
    }
}

EEPlayer::EEPlayer(const UWideString &name, U32 number)
    : RTSPlayer(name, number)
{
    mUnknown9d8 = NULL;
    mUnknown9dc = NULL;
    FUN_00557182();
    mTechTree->FUN_005bd4e4(number);
    mTechTree->FUN_005bc93e(this);
    mComputerPlayer = NULL;
    mHumanPlayer = NULL;
}

EEPlayer::EEPlayer()
{
    SPEND(2, mUnknown834.size());  // the base of the last map is made by a call
    mUnknown9d8 = NULL;
    mUnknown9dc = NULL;
    FUN_00557182();
    mComputerPlayer = NULL;
    mHumanPlayer = NULL;
}

EEPlayer::~EEPlayer()
{
    U32 count = mUnknown834.size();
    U32 i;

    for (i = 0; i < count; i++) {
        mUnknown834[i]->FUN_005f6dfc();
        mUnknown834[i]->Dereference();
    }
    mEvents.FUN_0055ef60(NULL);

    U32 otherCount = mUnknown854.size();

    for (i = 0; i < otherCount; i++) {
        mUnknown854[i]->FUN_005f6dfc();
        mUnknown854[i]->Dereference();
    }
    mSelection->FUN_005f6dfc();
    mSelection->Dereference();
    mPredictedSelection->FUN_005f6dfc();
    mPredictedSelection->Dereference();
    mUnknown9c4->FUN_005f6dfc();
    mUnknown9c4->Dereference();
    for (i = 0; i < kSavedGroupCount; i++) {
        mSavedGroups[i]->FUN_005f6dfc();
        mSavedGroups[i]->Dereference();
    }
    mUnknown8a4.LetGo();
    mUnknown8a4.mItems.clear();
    if (mUnknown9d8 != NULL) {
        mUnknown9d8->FUN_004fcad3();
        mUnknown9d8 = NULL;
    }
    if (mUnknown9dc != NULL) {
        mUnknown9dc->FUN_004fcad3();
        mUnknown9dc = NULL;
    }
    DAT_00913b60.FUN_0040e926(this);
    delete mTechTree;
    mTechTree = NULL;
    for (i = 0; i < kAirTrafficKinds; i++) {
        delete mAirTrafficControls[i];
        mAirTrafficControls[i] = NULL;
    }
    for (i = 0; i < kUnitClassCount; i++)
        delete mUpgrades[i];
    mUpgrades.clear();
    DeleteAll(mTowns);
    mUnknown808.clear();
    FUN_00555c9f();
    DeleteAll(mHerds);
    DeleteAll(mUnknown7bc);
    std::for_each(mPatrolGroups.begin(), mPatrolGroups.end(), Dereferencer());
    mPatrolGroups.clear();
}

void EEPlayer::FUN_005544d8(U32 unitClass, U32 improvement, bool isFirst, bool isPaid)
{
    EEUnitClass *theClass = EEUnitClass::DAT_009418a0[unitClass];

    if (theClass != NULL && FUN_00555575(unitClass, improvement, NULL)) {
        if (!isPaid)
            FUN_0055bf4a(theClass, improvement);
        if (!isFirst)
            mQueuedImprovements[unitClass].mUnknown4.push_back(improvement);
        else
            mQueuedImprovements[unitClass].mUnknown4.insert(mQueuedImprovements[unitClass].mUnknown4.begin(),
                                                            improvement);
    }
}

void EEPlayer::FUN_0055f8bb(bool keepIDs, bool letGo)
{
    for (U32 i = 0; i < mActiveGroups.size(); i++)
        mUnknown834.push_back(mActiveGroups[i]);
    RTSPlayer::FUN_0055f8bb(keepIDs, letGo);
}

void EEPlayer::FUN_005545c9(EEPPatrolGroup *group)
{
    group->Reference();
    mPatrolGroups.push_back(group);
}

void EEPlayer::FUN_005545e3(EEPlayer *player)
{
    EEUnit *unit;

    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->Slot54())
            unit->FUN_005f34b5();
    mUnknown824.push_back(player);
    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->Slot54())
            unit->FUN_005f3467();
}

void EEPlayer::FUN_00554640(const std::vector<U32> &units)
{
    EESelectedGroup *selection = mSelection;
    EEComplexUnit *last = NULL;

    FUN_0055bb9f(NULL, true);
    for (U32 i = 0; i < units.size(); i++) {
        EEUnit *unit = (EEUnit *)FUN_0055fafb(units[i]);

        if (unit != NULL) {
            EEComplexUnit *complex = unit->GetComplexUnit();

            if (!selection->FUN_005f6507(complex) && complex->mUnknown340 && complex->mClass->mIndex != 223) {
                selection->FUN_005f62fd(complex);
                last = complex;
            } else
                selection->FUN_005f6e9e(complex);
        }
    }
    if (last != NULL && EEWorld::DAT_00918300.mField_b9e)
        FUN_0053bb1d(this, last->mUpgrade->FUN_006278dc((U32)-1));
}

void EEPlayer::FUN_005546f5(EETechTreeNode *technology, S32 unitClass, float share)
{
    for (U32 i = kFood; i < kCostCount; i++) {
        S32 cost = (S32)(FUN_004a0229(technology->FUN_005be8b4(i, unitClass, 1.0f)) * share);

        FUN_0042f783(i, cost);
    }
}

void EEPlayer::FUN_0055473f(EEUnitClass *unitClass, S32 improvement, float share)
{
    S32 technology = EEUnitClass::GetTechOf(unitClass->mIndex);

    if (unitClass != NULL && technology != kNoTechnology) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

        if (node != NULL) {
            EEUCUpgradeTable *table = unitClass->mUpgrade;

            if (table != NULL) {
                float cost = FUN_00556b41(unitClass->GetIndex(), improvement) * table->GetCost(improvement);

                for (U32 i = kFood; i < kCostCount; i++) {
                    S32 amount = (S32)(node->FUN_005be8b4(i, 0, 1.0f) * cost + 0.0001f);

                    amount = (S32)(FUN_004a0229(amount) * share);
                    FUN_0042f783(i, amount);
                }
            }
        }
    }
}

void EEPlayer::FUN_0055480e(U32 unit, bool isAdding)
{
    EEUnit *theUnit = EEWorld::DAT_00918300.GetUnit(unit);

    if (theUnit != NULL) {
        U32 owner = theUnit->mPlayer->mPlayerNumber;
        bool isAnothers;

        if (isAdding && (owner != mPlayerNumber || mSelection->FUN_004039d7() == NULL
                         || mSelection->FUN_004039d7()->mPlayer->mPlayerNumber != owner))
            isAnothers = true;
        else
            isAnothers = false;
        FUN_0055b2e2(unit, isAdding, isAnothers);
    }
}

void EEPlayer::FUN_00554887(const std::vector<U32> &units)
{
    EESelectedGroup *selection = mSelection;
    EEComplexUnit *last = NULL;

    FUN_0055bb9f(NULL, true);
    for (U32 i = 0; i < units.size(); i++) {
        EEUnit *unit = (EEUnit *)FUN_0055fafb(units[i]);

        if (unit != NULL) {
            EEComplexUnit *complex = unit->GetComplexUnit();

            if (!selection->FUN_005f6507(complex) && complex->mUnknown340 && complex->mClass->mIndex != 223) {
                selection->FUN_005f62fd(complex);
                last = complex;
            }
        }
    }
    if (last != NULL && EEWorld::DAT_00918300.mField_b9e)
        FUN_0053bb1d(this, last->mUpgrade->FUN_006278dc((U32)-1));
}

void EEPlayer::FUN_00554932(U32 time)
{
    for (std::vector<EEComplexUnit *>::iterator unit = mUnknown8f8.mItems.begin(); unit != mUnknown8f8.mItems.end();
         ++unit)
        (*unit)->mUnknown31c += time;
}

void EEPlayer::FUN_0055495e(EEComplexUnit *unit)
{
    if (unit != NULL && unit->mPlayer == this
        && std::find(mUnknown894.begin(), mUnknown894.end(), unit) == mUnknown894.end()) {
        mUnknown894.push_back(unit);
        unit->Reference();
    }
}

void EEPlayer::FUN_0055f8fb(RTSUnit *added, bool keepID)
{
    EEUnit *unit = (EEUnit *)added;
    EEComplexUnit *complex = unit->GetComplexUnit();

    mUnknownb10 += unit->mClass->FUN_00605692();
    RTSPlayer::FUN_0055f8fb(unit, keepID);
    if (complex != NULL && (!complex->mClass->mField_36c || complex->mHitPoints <= 0) && complex->mUnknown1cc == NULL
        && complex->mTileX != kOffTheMap)
        EEWorld::DAT_00918300.FUN_00530896(complex);
    mTechTree->FUN_005bc927(unit->mClass->mTech, true);
    if (unit->GetComplexUnit() != NULL && unit->GetComplexUnit()->mUnknown340
        && EEWorld::DAT_00918300.mPlayerCount > 0)
        mTechTree->FUN_005bc4b6(unit->mClass->mTech);

    EETechTreeNode *node = mTechTree->FUN_004019a1(unit->mClass->mTech);

    if (node != NULL && !node->mUnknown06)
        mTechTree->FUN_005bc927(unit->mClass->mTech, false);
    FUN_0055c315(unit);
    if (!unit->mClass->Slot54() && unit->mClass->mField_246
        && (unit->GetComplexUnit() == NULL || unit->GetComplexUnit()->mUnknown1cc == NULL))
        mUnknownb14++;

    S32 index = unit->mClass->mIndex;

    if (mTechTree->FUN_004019a1(1074)->FUN_005befcb(index)) {
        mUnknownb18++;
        if (mUnknownb18 == 1 && !UShutdownInProgress()) {
            gUserInterfaceThread->FUN_00661fd4();
            mTechTree->FUN_004019a1(1053)->mUnknown1d = false;
#ifdef PORT
            GetSmallCenter()->mUnknown1d = true;
#else
            mTechTree->FUN_004019a1(1028)->mUnknown1d = true;
#endif
        }
    }
#ifdef PORT
    if (unit->GetComplexUnit() != NULL && gPhysicsThread->GetReplacing(unit->GetComplexUnit()) != 3) {
#else
    if (unit->GetComplexUnit() != NULL && gPhysicsThread->FUN_00546478(unit->GetComplexUnit()) != 3) {
#endif
        U32 kind = EEPlayerStatistics::FUN_0055dd66(unit);

        if (kind != 0)
            mStatistics.FUN_0055dbcf(kind, 1);
    }
}

void EEPlayer::FUN_00554b86(EEUnit *unit)
{
    EEWUnitsOffMapInfo *info = NULL;

    if (unit != NULL) {
        info = new EEWUnitsOffMapInfo;
        info->FUN_00553c60(unit);
        U2DPoint<S32> tile;
        tile.SetXY(unit->GetTileX(), unit->GetTileY());
        info->mTile = tile;
        info->mTime = gPhysicsThread != NULL ? gPhysicsThread->mTime : 0;
        mUnknown7bc.push_back(info);
    }
}

bool EEPlayer::FUN_00554bfd(EEComplexUnit *unit)
{
    std::vector<EEHerd *> herds;
    S32 animal = unit->mClass->mAnimal;
    bool result = false;

    SPEND(27, mHerds.size());
    if (EEHerd::FUN_0049e237(unit)) {
        EEHerd *herd;
        S32 i;

        result = true;
        for (i = mHerds.size() - 1; i >= 0; i--) {
            if (mHerds.begin()[i]->FUN_0049efdb(unit))
                herds.push_back(mHerds.begin()[i]);
            if (mHerds.begin()[i]->FUN_004a00b0(unit))
                goto done;
        }
        if (herds.size() == 0) {
            herd = new EEHerd(this, animal, EEWorld::DAT_00918300.GetNextHerd());
            herd->mID = DAT_00917bc8.GetNextID();
            DAT_00917bc8.FUN_0042c464(herd);
            result = herd->FUN_0049c882(unit);
            if (result)
                mHerds.push_back(herd);
            else
                delete herd;
        } else if (herds.size() == 1) {
            herd = *herds.begin();
            result = herd->FUN_0049c882(unit);
        } else {
            S32 index = -1;

            if (unit->mUnknown1e4 != NULL)
                for (i = herds.size() - 1; i >= 0; i--) {
                    EEComplexUnit *other = unit->mUnknown1e4;

                    if (herds.begin()[i]->FUN_004a00b0(other)) {
                        index = i;
                        break;
                    }
                }
            if (index == -1)
                index = gPhysicsThread->FUN_005531c2(0, herds.size() - 1);
            herd = *(herds.begin() + index);
            result = herd->FUN_0049c882(unit);
        }
    }
done:
    return result;
}

void EEPlayer::FUN_00554e1c(EEUnit *unit)
{
    std::vector<EEUnit *>::iterator at = std::find(mUnknown7ec.begin(), mUnknown7ec.end(), unit);

    if (at == mUnknown7ec.end()) {
        unit->Reference();
        mUnknown7ec.push_back(unit);
    }
}

bool EEPlayer::FUN_00554e85(EEUnit *unit, bool isAdding)
{
    bool result = true;

    if (isAdding) {
        if (unit->mPlayer == this) {
            if (unit->mLink != NULL) {
                FUN_0055bb9f(NULL, true);
                if (!mSelection->FUN_005f6507(unit->GetComplexUnit()))
                    mSelection->FUN_005f62fd(unit->GetComplexUnit());
            }
        } else if (mSelection->FUN_004039d7() != NULL)
            result = false;
        else
            FUN_0055bb9f(unit, true);
    } else if (unit->mLink != NULL) {
        FUN_0055bb9f(NULL, true);
        if (!mSelection->FUN_005f6507(unit->GetComplexUnit()))
            mSelection->FUN_005f62fd(unit->GetComplexUnit());
    } else if (mSelection->FUN_0055d82a() == 0)
        FUN_0055bb9f(unit, true);
    return result;
}

bool EEPlayer::FUN_00554f11(EEComplexUnit *unit)
{
    std::vector<EEPPatrolGroup *> groups;
    std::vector<EETown *> towns;
    bool result = false;

    if (EETown::FUN_004a6e54(unit)) {
        U2DPoint<S32> tile = unit->FUN_00616a49(true, 1);
        EETown *town;
        S32 i;

        for (i = mTowns.size() - 1; i >= 0; i--)
            if (mTowns[i]->FUN_004a7295(unit))
                towns.push_back(mTowns[i]);
        if (towns.size() == 0) {
            town = new EETown(this, EEWorld::DAT_00918300.GetNextTown());
            town->mID = DAT_00917bc8.GetNextID();
            DAT_00917bc8.FUN_0042c464(town);
            result = town->FUN_004a6817(unit);
            if (result) {
                AddTown(town->mNumber, town);
                mTowns.push_back(town);
            } else
                delete town;
        } else if (towns.size() == 1) {
            town = *towns.begin();
            result = town->FUN_004a6817(unit);
        } else {
            EETown *largest = towns.back();
            S32 most = largest->mTiles.Size();

            for (i = towns.size() - 2; i >= 0; i--)
                if (towns[i]->mTiles.Size() > most) {
                    largest = towns[i];
                    most = largest->mTiles.Size();
                }
            for (i = towns.size(); --i >= 0;)
                if (towns[i] != largest) {
                    largest->FUN_004a6ace(towns[i]);
                    DAT_00917bc8.FUN_0042823e(towns[i]);

                    std::vector<EETown *>::iterator at;

                    at = std::find(mTowns.begin(), mTowns.end(), towns[i]);
                    if (at != mTowns.end()) {
                        town = *at;
                        FUN_0055d891(town->mNumber);
                        mTowns.erase(at);

                        EEPPatrolGroup *group = town->mPatrolGroup;

                        if (group != NULL) {
                            EEComplexUnit *point;

                            while ((point = group->FUN_0055d8ca()) != NULL) {
                                group->FUN_00552a61(point);
                                point->FUN_005f0599(NULL);
                                point->FUN_00616c31(true, false, false);
                                point->GetPlayer()->FUN_0055fd76(point, false);
                            }
                            group->Reference();
                            groups.push_back(group);
                        }
                        delete town;
                    }
                    towns[i] = NULL;
                }
            result = largest->FUN_004a6817(unit);
            if (largest->GetPatrolGroup() != NULL && groups.size() > 0) {
                for (EEUnit *other = (EEUnit *)mFirstUnit; other != NULL; other = (EEUnit *)other->mNext)
                    if (other->GetComplexUnit() != NULL) {
                        EEUGPatrol *patrol = dynamic_cast<EEUGPatrol *>(other->GetComplexUnit()->GetCurrentGoal());

                        if (patrol != NULL) {
                            EEPPatrolGroup *group = patrol->mPatrolGroup;

                            if (group != NULL) {
                                std::vector<EEPPatrolGroup *>::iterator at;

                                at = std::find(groups.begin(), groups.end(), group);
                                if (at != groups.end())
                                    patrol->FUN_0055d8e5(largest->mPatrolGroup);
                            }
                        }
                    }
                std::for_each(groups.begin(), groups.end(), Dereferencer());
            }
        }
    }
    return result;
}

void EEPlayer::FUN_005553de(EEComplexUnit *unit)
{
    unit->SetUnknown341(true);
}

void EEPlayer::FUN_005553f2(EEComplexUnit *unit)
{
    if (!mUnknown8a4.Contains(unit))
        mUnknown8a4.Add(unit);
}

void EEPlayer::FUN_0055542d(EEComplexUnit *unit, bool isLoading)
{
    if (!isLoading) {
        mUnknown8f8.Add(unit);
        unit->mUnknown31c = gPhysicsThread->mTime;
        mStatistics.FUN_0055dbcf(kStatisticWonders, 1);
    }
    if (mUnknown7fc.find(unit->mClass->GetIndex()) == mUnknown7fc.end()) {
        mUnknown7fc[unit->mClass->GetIndex()] = 1;
        FUN_005564fb(unit);
    } else
        mUnknown7fc[unit->mClass->GetIndex()]++;
}

void EEPlayer::FUN_005554fb()
{
    S32 population = 0;
    S32 units = 0;
#ifdef PORT
    S32 buildings = 0;
#endif

    for (EEComplexUnit *unit = NULL; (unit = FUN_00558f13(unit)) != NULL;)
        if (unit->mHitPoints > 0) {
            if (unit->mUnknown1d8 == NULL || unit->mUnknown1d8->mClass->mClassType != kClassFortress)
                population += unit->mClass->FUN_00605692();
            if (unit->mClass->mField_246 && unit->mUnknown1cc == NULL
                && (!unit->mClass->Slot54() || unit->mUnknown340 == true))
                units++;
#ifdef PORT
            if (unit->mClass->mField_246 && unit->mClass->Slot54())
                buildings++;
#endif
        }
    mUnknownb10 = population;
    mUnknownb14 = units;
#ifdef PORT
    mConquestb78 = buildings;
#endif
}

bool EEPlayer::FUN_00555575(U32 unitClass, S32 improvement, UWideString *text)
{
    bool result = false;
    EEUnitClass *theClass = EEUnitClass::DAT_009418a0[unitClass];
    S32 technology = theClass != NULL ? theClass->mTech : kNoTechnology;

    SPEND(5, kNoItems.size());
    if (theClass != NULL && technology != kNoTechnology) {
        EEUCUpgradeTable *table = theClass->mUpgrade;
        EEUnitClassUpgrade *upgrade = mUpgrades[unitClass];

        if (table->GetStep(improvement) > 0.0f
            && upgrade->GetImprovement().FUN_006266b5(upgrade->mUnitClass, improvement) == true) {
            U32 total = upgrade->GetImprovement().GetTotal();

            if (mQueuedImprovements.find(unitClass) != mQueuedImprovements.end()) {
                std::vector<U32> &queued = mQueuedImprovements[unitClass].mUnknown4;

                for (U32 i = 0; i < queued.size(); i++)
                    total += upgrade->GetImprovement().FUN_00626f9a(queued[i]);
            }

            U32 most = DAT_00917bb0.GetField_10(47);
            bool isFull = true;

            if (upgrade->GetImprovement().FUN_00626f9a(improvement) + total <= most) {
                S32 highest = table->mField_d8;

                if (FUN_00556b41(unitClass, improvement) <= highest) {
                    KEPT cost = FUN_00556b41(unitClass, improvement) * table->GetCost(improvement);

                    result = FUN_00555a06(technology, cost, text);
                    isFull = false;
                }
            }
            if (isFull && text != NULL)
                gResource->GetString(10060, *text);
        }
    }
    return result;
}

bool EEPlayer::FUN_00555710(U32 unitClass, S32 unknown, UWideString *text)
{
    S32 technology = EEUnitClass::GetTechOf(unitClass);

    return technology != kNoTechnology ? FUN_0055574d(technology, unknown, 1, true, 3, text) : false;
}

bool EEPlayer::FUN_0055574d(S32 technology, S32 unknown2, S32 unknown3, bool isPaid, S32 unknown5, UWideString *text)
{
    EETechTreeNode *node = mTechTree->FUN_004019a1(technology);
    bool result = false;

    if (node != NULL && node->FUN_005be746()) {
        result = true;
        if (node->mData->mMakesObject) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[node->GetMadeObject()];

            if (unitClass != NULL) {
                if (unitClass->mField_1ac == 0
                    || unitClass->FUN_00605692() + mUnknownb10
                        <= FUN_004a0230(node->GetMadeObject()) + FUN_00556ebc(0)
                    || (mUnknownb10 == FUN_00556ebc(0) - 1
                        && unitClass->FUN_00605692() + mUnknownb10
                            <= FUN_004a0230(node->GetMadeObject()) + FUN_00556ebc(0))) {
                    result = true;
#ifdef PORT
                    if (unitClass->mIndex == 787 && mTeleporters > 0) {
                        if (text != NULL)
                            gResource->GetString(23001, *text);
                        return false;
                    }
#endif
                    if (unitClass->mField_224 == 27 && !EEWorld::DAT_00918300.mOptions.mField_409 && unknown5 != 0) {
                        if (unknown5 == 3) {
                            S32 most = mUnknownae8;
                            result = FUN_00555e93(true, true) < most;
                        } else if (unknown5 == 1) {
                            S32 most = mUnknownae8;
                            result = FUN_00555e93(false, true) < most;
                        } else if (unknown5 == 2) {
                            S32 most = mUnknownae8;
                            result = FUN_00555e93(true, false) < most;
                        }
                        if (!result && text != NULL)
                            gResource->GetString(23000, *text);
                    }
                } else {
                    result = false;
                    if (text != NULL)
                        gResource->GetString(10059, *text);
                }
            }
        }
        if (isPaid == true && result) {
            result = FUN_00557115(node, unknown2, unknown3);
            if (!result && text != NULL) {
                if (node->mData->mMakesObject)
                    gResource->GetString(10042, *text);
                else
                    gResource->GetString(10061, *text);
            }
        }
        if (result) {
            result = node->FUN_00487268() > 0;
            for (S32 i = node->FUN_00487268(); --i >= 0 && !result;)
                result = mTechTree->GetIsResearched(EEUnitClass::GetTechOf(node->FUN_0042e31f(i)));
        }
    }
    return result;
}

bool EEPlayer::FUN_00555954(U32 unitClass, S32 improvement, S32)
{
    bool result = false;
    EEUnitClass *theClass = EEUnitClass::DAT_009418a0[unitClass];
    S32 technology = theClass != NULL ? theClass->mTech : kNoTechnology;

    if (theClass != NULL && technology != kNoTechnology) {
        EEUnitClassUpgrade *upgrade = mUpgrades[unitClass];
        EEUCUpgradeTable *table = theClass->mUpgrade;
        U32 total = upgrade->GetImprovement().GetTotal();
        EEUnitClassImprovement &its = upgrade->GetImprovement();

        if (table->GetStep(improvement) > 0.0f
            && upgrade->GetImprovement().FUN_006266b5(upgrade->mUnitClass, improvement) == true) {
            U32 most = DAT_00917bb0.GetField_10(47);

            if (upgrade->GetImprovement().FUN_00626f9a(improvement) + total <= most) {
                S32 highest = table->mField_d8;

                if (upgrade->GetImprovement().FUN_00626954(improvement) <= highest)
                    result = true;
            }
        }
    }
    return result;
}

bool EEPlayer::FUN_00555a06(S32 technology, float share, UWideString *text)
{
    EETechTreeNode *node = mTechTree->FUN_004019a1(technology);
    bool result = FUN_00556faa(node, 0, share, true);

    if (!result && text != NULL)
        gResource->GetString(10042, *text);
    return result;
}

void EEPlayer::FUN_00555a56(U32 unitClass, EEButtonObject *was, EEButtonObject *is)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL
        && mUpgrades[unitClass]->GetClassReferenceCount() > 0 && Slot74() == true) {
        if (was != NULL)
            was->FUN_004d031c();
        if (is != NULL)
            is->FUN_004cfdcd();
    }
}

void EEPlayer::FUN_00555a9d(U32 unitClass, EESoundObject *sound, S32 index)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00627ebb(sound, index);
}

void EEPlayer::FUN_00555ac5(U32 unitClass, EESoundObject *sound)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00627f25(sound);
}

void EEPlayer::FUN_00555ae9(U32 unitClass, EESoundObject *sound)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00627f89(sound);
}

void EEPlayer::FUN_00555b0d(U32 unitClass, EEGraphicObject *graphic)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00627fed(graphic);
}

void EEPlayer::FUN_00555b31(U32 unitClass, EEButtonObject *button)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_006280e9(button);
}

void EEPlayer::FUN_00555b55(U32 unitClass, EESoundObject *sound, S32 index)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_006281bb(sound, index);
}

void EEPlayer::FUN_00555b7d()
{
    for (S32 i = mHerds.size() - 1; i >= 0; i--)
        delete mHerds[i];
    mHerds.clear();
}

void EEPlayer::FUN_00555bc6()
{
    for (S32 i = mTowns.size() - 1; i >= 0; i--)
        delete mTowns[i];
    mTowns.clear();
    mUnknown808.clear();
}

void EEPlayer::FUN_00555c1a(U32 unitClass)
{
    if (mQueuedImprovements.find(unitClass) != mQueuedImprovements.end())
        mQueuedImprovements.erase(mQueuedImprovements.find(unitClass));
}

void EEPlayer::FUN_0055fa26()
{
    mActiveGroups.clear();
    RTSPlayer::FUN_0055fa26();
}

void EEPlayer::FUN_00555c79(U32 savedGroup)
{
    mSavedGroups[savedGroup]->FUN_005f6dfc();
    if (gUserInterfaceThread != NULL)
        gUserInterfaceThread->FUN_00662088(savedGroup + 1);
}

void EEPlayer::FUN_00555c9f()
{
    for (S32 i = mUnknown894.size() - 1; i >= 0; i--)
        if (mUnknown894[i] != NULL)
            mUnknown894[i]->FUN_004fcad3();
    mUnknown894.clear();
}

void EEPlayer::FUN_00555ce7(EEUnit *built)
{
    EEComplexUnit *unit = (EEComplexUnit *)built;

    mUnknownb0c += unit->mClass->mField_320;

    EETechTreeNode *node = mTechTree->FUN_004019a1(unit->mClass->mTech);

    if (node != NULL && node->mData->mKind == 4) {
        unit->GetPlayer()->FUN_0055542d(unit, false);
        if (EEWorld::DAT_00918300.mUnknownb96)
            for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++)
                if (EEWorld::DAT_00918300.GetPlayer(i) != this)
                    EEWorld::DAT_00918300.GetPlayer(i)->FUN_0043ff5f(unit);
    }
    if (unit->mClass->Slot54() && unit->mUnknown1cc == NULL && unit->mClass->mField_246)
        mUnknownb14++;
#ifdef PORT
    if (unit->mClass->Slot54() && unit->mClass->mField_246 && ++mConquestb78 == 1)
        StartCamouflage(this);
    Explore(this, unit);
#endif
    FUN_0055b4ad(unit);
    if (unit->mClass->mIndex == 37)
        FUN_0055c00e();
    if (unit->mClass->mIsInSet9)
        FUN_00559fa6(unit);
    if (!EEWorld::DAT_00918300.mUnknownb98 && EEWorld::DAT_00918300.mUnknownb97) {
        FUN_00554f11(unit);
        if (unit->mClass->mField_37c || unit->mClass->mClassType == kClassGate)
            DAT_00917bc8.FUN_004288a7(unit, unit->mClass->mClassType == kClassGate);
    }
}

void EEPlayer::FUN_00555e0b(U32 unitClass, U32 to)
{
    if (mQueuedImprovements.find(unitClass) != mQueuedImprovements.end()) {
        mQueuedImprovements[to].mUnknown0 = mQueuedImprovements[unitClass].mUnknown0;
        mQueuedImprovements[to].mUnknown4 = mQueuedImprovements[unitClass].mUnknown4;
        mQueuedImprovements.erase(mQueuedImprovements.find(unitClass));
    }
}

S32 EEPlayer::FUN_00555e93(bool first, bool second)
{
    S32 count = 0;

    if (first)
        count = mUnknownb24;
    if (second)
        count += mUnknownb28;
    return count;
}

void EEPlayer::FUN_00555eb1(RTSUnit *added)
{
    EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(added);

    if (unit != NULL)
        for (U32 i = 0; i < unit->FUN_004446d3(); i++)
            unit->FUN_005e9664(i);
}

void EEPlayer::FUN_00555ef7(RTSTile *tile)
{
    if (tile != NULL) {
        tile->FUN_00519e26(this);
        DAT_00913b60.FUN_0040e41e(tile, this);
        if (mUnknownb3f == true)
            for (S32 i = mAllies.size() - 1; i >= 0; i--)
                if (mAllies[i]->mUnknownb3f == true) {
                    tile->FUN_00519e26(mAllies[i]);
                    DAT_00913b60.FUN_0040e41e(tile, mAllies[i]);
                }
    }
}

void EEPlayer::FUN_00555f79(const U2DPoint<S32> &where)
{
    FUN_00555ef7(EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(where));
}

void EEPlayer::FUN_00555f97(RTSTile *tile)
{
    if (tile != NULL) {
        tile->FUN_00519e26(this);
        DAT_00913b60.FUN_0040e41e(tile, this);
    }
}

void EEPlayer::FUN_00555fbc(const U2DPoint<S32> &where)
{
    FUN_00555f97(EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(where));
}

void EEPlayer::FUN_00555fda(FSFileSpec &file)
{
    UWideString name;
    U32 i;

    fprintf(file, "Media Information For Player %d, The Players Name is %s\n\n", mPlayerNumber, (const char *)mName);
    for (i = 0; i < mUpgrades.size(); i++)
        if (mUpgrades[i] != NULL)
            mUpgrades[i]->FUN_00627872(file);
    fprintf(file, "\n\n\t\tMedia that might not have been loaded correctly:\n");
    for (i = 0; i < mUnknown814.size(); i++)
        fprintf(file, "\t\t%s", (const char *)mUnknown814[i]);
}

void EEPlayer::FUN_0055609b(EEUnit *unit)
{
    if (mUnknowna28 == 0 && unit->mPlayer->mPlayerNumber != 0)
        mUnknowna28 = 1;
}

void EEPlayer::FUN_005560c3()
{
    std::vector<EEComplexUnit *> animals;
    S32 i;

    for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        EEComplexUnit *animal = unit->GetComplexUnit();
        bool isInHerd = false;

        if (animal != NULL && EEHerd::FUN_0049e237(animal)) {
            for (i = mHerds.size() - 1; i >= 0 && !isInHerd; i--)
                isInHerd = mHerds[i]->FUN_004a00b0(animal);
            if (!isInHerd)
                animals.push_back(animal);
        }
    }
    for (i = animals.size() - 1; i >= 0; i--)
        FUN_00554bfd(animals[i]);
}

void EEPlayer::FUN_0055618a()
{
    std::vector<EEComplexUnit *> buildings;
    U2DPoint<S32> tile;
    S32 i;

    for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
        EEComplexUnit *building = unit->GetComplexUnit();
        bool isInTown = false;

        if (building != NULL && building->mClass->Slot54() && building->mUnknown1d8 == NULL) {
            if (building->mTileX != kOffTheMap)
                tile.SetXY(unit->GetTileX(), unit->GetTileY());
            else
                tile.SetXY(UMFloor(building->mUnknown124.GetX()), UMFloor(building->mUnknown124.GetY()));
            if (tile.GetX() != kOffTheMap) {
                for (i = mTowns.size() - 1; i >= 0 && !isInTown; i--)
                    isInTown = mTowns[i]->FUN_0040dd2e(tile);
                if (!isInTown)
                    buildings.push_back(building);
            }
        }
    }
    for (i = buildings.size() - 1; i >= 0; i--)
        FUN_00554f11(buildings[i]);
    for (i = mTowns.size() - 1; i >= 0; i--)
        if (mTowns[i] != NULL && mTowns[i]->GetPatrolGroup() == NULL)
            mTowns[i]->FUN_004a7054();
}

void EEPlayer::FUN_0055636c(NEMessage *message)
{
    EESelectedGroup *selection = mSelection;
    EEUnit *other;

    if (mUnknown9d8 != NULL) {
        other = mUnknown9d8;
        other->Reference();
    } else
        other = NULL;
    mSelection = mPredictedSelection;
    EEWorld::DAT_00918300.mField_b9e = true;
    message->Execute();
    EEWorld::DAT_00918300.mField_b9e = false;
    mPredictedSelection = mSelection;
    mSelection = selection;
    FUN_0055bb7c(mUnknown9d8);
    FUN_0055bb9f(other, false);
    if (other != NULL)
        other->FUN_004fcad3();
}

EETown *EEPlayer::FUN_005563f1(const U2DPoint<S32> &tile, bool inArea) const
{
    U2DPoint<S32> nearest;
    unsigned short area = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());
    EETown *best = NULL;
    S32 least = 0;

    for (S32 i = FUN_0040dcce() - 1; i >= 0; i--) {
        EETown *town = mTowns[i];

        if (town != NULL && (!inArea || town->mArea == area)) {
            nearest = town->FUN_00411423(tile);

            S32 distance = nearest.DistanceToSquared(tile);

            if (best == NULL || distance < least) {
                best = town;
                least = distance;
            }
        }
    }
    return best;
}

EEComplexUnit *EEPlayer::FUN_00556490(EEUnit *unit) const
{
    EEComplexUnit *best = NULL;
    S32 least = 100;
    U2DPoint<S32> tile;
    U2DPoint<S32> other;

    tile.SetXY(unit->GetTileX(), unit->GetTileY());
    for (std::vector<EEComplexUnit *>::const_iterator i = mUnknown8a4.mItems.begin(); i != mUnknown8a4.mItems.end(); ++i) {
        other.SetXY((*i)->GetTileX(), (*i)->GetTileY());

        S32 distance = tile.DistanceToSquared(other);

        if (distance < least) {
            least = distance;
            best = *i;
        }
    }
    return best;
}

void EEPlayer::FUN_005564fb(EEComplexUnit *unit)
{
    U32 i;

    switch (unit->mClass->mField_34c) {
    case 1:
        mUnknown8e8.push_back(1);
        mUnknownb3d = true;
        break;
    case 2: {
        mUnknown8e8.push_back(2);

        EEUnitSet *set = DAT_00917570.FUN_0040dd73(unit->mClass->mField_350);

        for (i = 0; i < mUpgrades.size(); i++)
            if (mUpgrades[i] != NULL && set->FUN_0052bfa4(mUpgrades[i]->mUnitClass->mIndex)) {
                U32 index = mUpgrades[i]->GetUnitClass()->GetIndex();
                float share = EEGameVariant::GetShare(index);
                float most = DAT_00917bb0.GetField_0(50);

                FUN_00638c1b(mUpgrades[i], mUpgrades[i]->GetUnitClass()->GetIndex(), (share + 1.0f) * most, this);
            }
        break;
    }
    case 3:
        mUnknown8e8.push_back(3);
        break;
    case 4:
        EEWorld::DAT_00918300.FUN_00530d4b();
        mUnknown8e8.push_back(4);
        EEWorld::DAT_00918300.FUN_0052d3fe();
        break;
    case 5:
        mUnknown8e8.push_back(5);
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
            if (i != mPlayerNumber && EEWorld::DAT_00918300.GetPlayer(i) != NULL && mIsEnemy[i] == 1)
                EEWorld::DAT_00918300.GetPlayer(i)->FUN_005545e3(this);
        break;
    case 6:
        mUnknownb42 = true;
        mUnknowna40 = DAT_0082d128;
        mUnknown9c8 = DAT_00917570.FUN_0040dd73(unit->mClass->mField_350);
        mUnknown8e8.push_back(6);
        break;
    }
}

EEActiveGroup *EEPlayer::FUN_005567b9(EEComplexUnit *unit)
{
    EEActiveGroup *group = NULL;
    S32 i;

    for (i = mUnknown834.size() - 1; i >= 0; i--)
        if (mUnknown834[i]->FUN_005f6507(unit)) {
            group = mUnknown834[i];
            break;
        }
    if (group == NULL)
        for (i = mActiveGroups.size() - 1; i >= 0; i--)
            if (mActiveGroups[i]->FUN_005f6507(unit)) {
                group = mActiveGroups[i];
                break;
            }
    return group;
}

bool EEPlayer::FUN_00556854(EEUnit *unit, EEUnit *by, U32 hitPoints)
{
    U32 most = unit->mUpgrade->mHitPoints;
    S32 technology = unit->mClass->mTech;
    EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

    return FUN_00556faa(node, by->mClass->GetIndex(), (KEPT)hitPoints / most,
                        true);
}

void EEPlayer::FUN_0055fa5c(ESChecksum &checksum)
{
    S32 sum = 0;

    RTSPlayer::FUN_0055fa5c(checksum);
    for (U32 i = 0; i < 7; i++)
        sum += mResources[i];
    sum += mUnknownb10;
    mTechTree->FUN_005bbb15(checksum);
    checksum.AddChecksum("EEPlayer", sum);
}

EETown *EEPlayer::FUN_0055691a(const U2DPoint<S32> &tile, U2DPoint<S32> &nearest)
{
    EETown *town = NULL;
    U2DPoint<S32> its;
    S32 least = 0;

    for (S32 i = mTowns.size() - 1; i >= 0; i--) {
        EETown *candidate = mTowns[i];

        if (candidate->mHull.FUN_0040dda4(tile)) {
            town = mTowns[i];
            nearest = tile;
            break;
        }
        if (town != NULL) {
            its = mTowns[i]->FUN_00411423(tile);
            if (its.DistanceToSquared(tile) < least) {
                nearest = its;
#ifdef PORT
                if (IsFixed(kFixTownsAreMeasuredFromThePlace)) {
                    town = candidate;
                    least = its.DistanceToSquared(tile);
                } else
#endif
                least = its.DistanceToSquared(its);
            }
        } else {
            nearest = mTowns[i]->FUN_00411423(tile);
            town = mTowns[i];
            least = nearest.DistanceToSquared(tile);
        }
    }
    return town;
}

bool EEPlayer::FUN_00556a76()
{
    return !mUnknown467 || mUnknowna30 != 0;
}

EETown *EEPlayer::FUN_00556a8c(EEUnit *unit)
{
    U2DPoint<S32> tile;
    EETown *town;

    tile.SetXY(unit->GetTileX(), unit->GetTileY());
    town = NULL;
    for (S32 i = FUN_0040dcce(); --i >= 0;) {
        if (GetTown(i) != NULL && GetTown(i)->mHull.FUN_0040dda4(tile)) {
            town = GetTown(i);
            break;
        }
    }
    return town;
}

void EEPlayer::FUN_00556ae2(std::vector<EEHerd *> &herds, S32 object)
{
    EEAnimal *animal = EEAnimal::FUN_004cfad2(object);

    if (animal != NULL)
        for (S32 i = mHerds.size() - 1; i >= 0; i--)
            if (mHerds[i]->mAnimal == animal->mIndex)
                herds.push_back(mHerds[i]);
}

S32 EEPlayer::FUN_00556b41(U32 unitClass, S32 improvement) const
{
    S32 level = -1;

    if (mUpgrades[unitClass] != NULL) {
        level = mUpgrades[unitClass]->GetLevel(improvement);

        std::map<U32, EEQueuedImprovement>::iterator at = mQueuedImprovements.find(unitClass);

        if (at != mQueuedImprovements.end()) {
            const std::vector<U32> &queued = (*at).second.mUnknown4;

            for (U32 i = 0; i < queued.size(); i++)
                if (queued[i] == improvement)
                    level++;
        }
    }
    return level;
}

S32 EEPlayer::FUN_00556bb4(U32 unitClass, S32 improvement) const
{
    S32 count = 0;

    if (mUpgrades[unitClass] != NULL) {
        std::map<U32, EEQueuedImprovement>::iterator at = mQueuedImprovements.find(unitClass);

        if (at != mQueuedImprovements.end()) {
            const std::vector<U32> &queued = (*at).second.mUnknown4;

            for (U32 i = 1; i < queued.size(); i++)
                if (queued[i] == improvement)
                    count++;
        }
    }
    return count;
}

bool EEPlayer::FUN_00556c16(U32 unitClass, S32 improvement)
{
    bool result = true;
    EEUnitClass *theClass = EEUnitClass::DAT_009418a0[unitClass];
    S32 technology = theClass != NULL ? theClass->mTech : kNoTechnology;

    if (theClass != NULL && technology != kNoTechnology) {
        EEUCUpgradeTable *table = theClass->mUpgrade;
        EEUnitClassUpgrade *upgrade = mUpgrades[unitClass];
        U32 total = upgrade->GetImprovement().GetTotal();
        std::map<U32, EEQueuedImprovement>::iterator at = mQueuedImprovements.find(unitClass);

        if (at != mQueuedImprovements.end()) {
            const std::vector<U32> &queued = (*at).second.mUnknown4;

            for (U32 i = 0; i < queued.size(); i++)
                total += upgrade->GetImprovement().FUN_00626f9a(queued[i]);
        }

        U32 most = DAT_00917bb0.GetField_10(47);

        if (upgrade->GetImprovement().FUN_00626f9a(improvement) + total <= most) {
            S32 highest = table->mField_d8;

            if (FUN_00556b41(unitClass, improvement) <= highest)
                result = false;
        }
    }
    return result;
}

void EEPlayer::FUN_00556d0d()
{
    for (S32 i = mHerds.size() - 1; i >= 0; i--)
        if (mHerds[i] != NULL) {
            mHerds[i]->mID = DAT_00917bc8.GetNextID();
            DAT_00917bc8.FUN_0042c464(mHerds[i]);
        }
}

void EEPlayer::FUN_00556d6e()
{
    for (S32 i = mTowns.size() - 1; i >= 0; i--)
        if (mTowns[i] != NULL) {
            mTowns[i]->mID = DAT_00917bc8.GetNextID();
            DAT_00917bc8.FUN_0042c464(mTowns[i]);
        }
}

EEPPatrolGroup *EEPlayer::FUN_00556dcf(U32 id)
{
    EEPPatrolGroup *group = NULL;

    for (U32 i = 0; i < mPatrolGroups.size(); i++)
        if (mPatrolGroups[i]->mID == id) {
            group = mPatrolGroups[i];
            break;
        }
    return group;
}

S32 EEPlayer::FUN_00556e11(bool withWaiting, bool withInside)
{
    S32 population = mUnknownb10;

    if (withWaiting)
        for (U32 i = 0; i < mWaiting.size(); i++)
            population += dynamic_cast<EEUnit *>(GetWaiting(i))->mClass->FUN_00605692();
    if (withInside)
        for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mComplexUnit != NULL && unit->mComplexUnit->mUnknown1d8 != NULL
                && unit->mComplexUnit->mUnknown1d8->mClass->mClassType == kClassFortress)
                population += unit->mClass->FUN_00605692();
    return population;
}

S32 EEPlayer::FUN_00556ebc(S32)
{
    return mUnknownb20 + mUnknownb1c + EEWorld::DAT_00918300.mUnknownd4;
}

bool EEPlayer::FUN_00556ed1(EETechTreeNode *technology, S32 unitClass, S32 count)
{
    bool result = false;

    if (technology->mData->mField_c0 != 0 && technology->mData->mField_c8 != 0) {
        S32 resource = technology->mData->mField_c0;

        if (resource != 1) {
            S32 amount = mResources[resource];

            if (amount >= FUN_004a0229(technology->FUN_005be8b4(resource, unitClass, 1.0f)) * count)
                result = true;
        }
        for (U32 i = kFood; i < kCostCount && !result; i++) {
            S32 amount = mResources[i];

            result = amount >= FUN_004a0229(technology->FUN_005be8b4(i, unitClass, 1.0f)) * count;
#ifdef PORT
            if (FUN_004a0229(technology->FUN_005be8b4(i, unitClass, 1.0f)) <= 0)
                result = false;             // what costs nothing of it isn't the one that pays
            if (!result && IsMetal(i) && CanPayWithMetals(technology, unitClass, 1.0f, count))
                result = true;
#endif
        }
        if (result == true) {
            U32 needed = technology->mData->mField_c8;

            if (mStatistics.FUN_0055dcd3(technology->mData->mField_c4) < needed)
                result = false;
        }
    }
    return result;
}

bool EEPlayer::FUN_00556faa(EETechTreeNode *technology, S32 unitClass, float share, S32 count)
{
    bool result = true;

    for (U32 i = kFood; i < kCostCount && result; i++) {
        S32 amount = mResources[i];

        result = amount
                 >= FUN_004a0229((S32)(technology->FUN_005be8b4(i, unitClass, 1.0f) * share + 0.0001f)) * count;
#ifdef PORT
        if (!result && IsMetal(i))
            result = CanPayWithMetals(technology, unitClass, share, count);
#endif
    }
    return result;
}

U32 EEPlayer::FUN_0055701a()
{
    U32 result = 0;
    U32 number = mPlayerNumber;

    for (U32 i = 0; i < EEWorld::DAT_00918300.FUN_0044131b(); i++)
        if (EEWorld::DAT_00918300.mTeams[i].FUN_004413d0(number)) {
            result = i;
            break;
        }
    return result;
}

EETown *EEPlayer::FUN_0055706e(S32 number)
{
    EETown *town = NULL;

    for (U32 i = 0; i < mTowns.size() && town == NULL; i++)
        if (mTowns[i]->mNumber == number)
            town = mTowns[i];
    return town;
}

EEWUnitsOffMapInfo *EEPlayer::FUN_005570af(EEUnit *unit)
{
    EEWUnitsOffMapInfo *info = NULL;

    if (unit != NULL)
        for (S32 i = mUnknown7bc.size() - 1; i >= 0; i--)
            if (unit == mUnknown7bc[i]->mUnit) {
                info = mUnknown7bc[i];
                break;
            }
    return info;
}

U32 EEPlayer::FUN_005570fd(U32 index)
{
    return GetWonder(index)->mUnknown31c;
}

bool EEPlayer::FUN_00557115(EETechTreeNode *technology, S32 unitClass, S32 count)
{
    bool result = FUN_00556faa(technology, unitClass, 1.0f, count);

    if (!result)
#ifdef PORT
        result = FUN_00556ed1(technology, unitClass, count);
#else
        result = FUN_00556ed1(technology, count, 1);
#endif
    return result;
}

void EEPlayer::FUN_00557147(U32 player, S32 damage, EEUnit *unit)
{
    mUnknowna70[player] += damage;
    if (player != 0 && EEWorld::DAT_00918300.GetPlayer(player) != this
        && mIsEnemy[EEWorld::DAT_00918300.GetPlayer(player)->mPlayerNumber] != 0)
        mUnknowna28 = 2;
}

void EEPlayer::FUN_00557182()
{
    U32 i;

    mSelection = new EESelectedGroup(this);
    mPredictedSelection = new EESelectedGroup(this);
    mUnknown9c4 = new EESelectedGroup(this);
    for (i = 0; i < kSavedGroupCount; i++)
        mSavedGroups[i] = new EESavedGroup(this, i + 1);

    U32 count = mUnknown834.size();

    for (i = 0; i < count; i++) {
        mUnknown834[i]->FUN_005f6dfc();
        mUnknown834[i]->Dereference();
    }
    mUnknown834.clear();
    mSelection->FUN_005f6dfc();
    for (i = 0; i < kSavedGroupCount; i++)
        mSavedGroups[i]->FUN_005f6dfc();
    if (mUnknown9d8 != NULL) {
        mUnknown9d8->FUN_004fcad3();
        mUnknown9d8 = NULL;
    }
    for (i = kFood; i < kCostCount; i++)
        mResources[i] = 0;
    mStatistics.FUN_0055dde0();
    mStatistics.FUN_0055d876(FUN_0055d817());
    for (i = 0; i <= 16; i++)
        mIsEnemy[i] = mPlayerNumber != i;
    mUpgrades.resize(kUnitClassCount, NULL);
    for (S32 j = 0; j < kUnitClassCount; j++) {
        if (EEUnitClass::DAT_009418a0[j] != NULL)
            mUpgrades[j] = new EEUnitClassUpgrade(EEUnitClass::DAT_009418a0[j]);
        else
            mUpgrades[j] = NULL;
    }
    mTechTree = new EETechTree;
    *mTechTree = DAT_00917de8;
    for (i = 0; i < kAirTrafficKinds; i++)
        mAirTrafficControls[i] = new EEAirTrafficControl(this);
    mUnknowna34 = 1.0f;
    mUnknownae8 = 1;
    mUnknowna3c = 0.0f;
    mUnknownb28 = 0;
    mUnknownb0c = 0;
    mUnknownb10 = 0;
    mUnknownb14 = 0;
    mUnknownb24 = 0;
    mUnknownb18 = 0;
    mUnknownb3f = true;
    mUnknown9e0 = 1;
    mUnknowna38 = DAT_0082d12c;
    mUnknownb1c = 0;
    mUnknownb20 = 0;
    mUnknownb40 = false;
    mUnknownb41 = false;
    mUnknownaec = 0;
#ifdef PORT
    mConquestae8 = 0;
    for (U32 c = 0; c < 5; c++)
        mConquestb50[c] = mConquestb64[c] = 0;
    mConquestb78 = 0;
    mTeleporters = 0;
    mConquestaec = 1;
    mIsInHurry = false;
    mMostGatherers = DAT_00917bb0.GetField_10(22);
#endif
    mUnknownb42 = false;
    mUnknown9c8 = NULL;
    mUnknowna30 = 0;
    mUnknowna40 = 0.0f;
    mUnknowna6c = DAT_00917bb0.GetField_10(48);
    mUnknownb3d = false;
    mUnknownb43 = false;
    mUnknownb44 = false;
    mUnknownb3e = false;
    mUnknownb45 = false;
    mUnknownb46 = false;
    mUnknownb47 = false;
    mUnknownb49 = false;
    mUnknownae0 = 0;
    mUnknownae4 = 0;
    mUnknownb48 = false;
    for (i = 0; i < 10; i++)
        (&mUnknownab8[0][0])[i] = 0;
    for (i = 0; i <= 16; i++) {
        mUnknowna70[i] = 0;
        mUnknownb2c[i] = true;
    }
    mUnknownab4 = 0;
    mUnknowna28 = 0;
    mUnknowna2c = kUnitClassCount;
    for (i = 0; i < 10; i++)
        mUnknowna44[i] = 0;
    mEvents.FUN_0055ef60(this);
}

void EEPlayer::FUN_00557535(EEHerd *herd, bool isSeen)
{
    std::vector<EEComplexUnit *> units(herd->mUnits);

    while (units.size() != 0) {
        units.back()->FUN_00616c31(isSeen, false, false);
        units.pop_back();
    }
}

void EEPlayer::FUN_00557585()
{
    for (S32 i = mUnknown7ec.size() - 1; i >= 0; i--)
        if (mUnknown7ec[i] != NULL) {
            mUnknown7ec[i]->FUN_00616c31(false, false, false);
            FUN_0055fd76(mUnknown7ec[i], false);
            mUnknown7ec[i]->FUN_004fcad3();
        }
    mUnknown7ec.clear();
}

void EEPlayer::FUN_00558c38()
{
    for (S32 i = 0; i < kUnitClassCount; i++)
        if (mUpgrades[i] != NULL && mUpgrades[i]->GetReferenceCount() > 0) {
            mUpgrades[i]->GetUnitClass()->FUN_006214cb();
            mUnknown8d8.push_back(mUpgrades[i]->GetUnitClass()->GetIndex());
        }
}

void EEPlayer::FUN_00558c93(U32 unitClass)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00627c75(this);
}

void EEPlayer::FUN_00558cb6(U32 unitClass, unsigned char which)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00627d0f(this, which);
}

S32 EEPlayer::FUN_00558cdd(U32 major, U32 minor, FSFile &file)
{
    U32 index = 0;
    bool isComplex = false;
    bool isThere = true;
    S32 result;
    EEUnitClass *unitClass;
    EEUnit *unit;

    if (major == 0 && minor < 223) {
        result = file.Read(index);
        if (result == keseOK) {
            result = file.Read(isComplex);
            if (result == keseOK) {
                unitClass = EEUnitClass::DAT_009418a0[index];
                if (unitClass != NULL
                    && ((unitClass->GetIndex() != 223 && unitClass->mIsComplex == 0 && !isComplex)
                        || ((unitClass->GetIndex() == 223 || unitClass->mIsComplex == 1) && isComplex))) {
                    unit = unitClass->FUN_0061e7ba(this, kOffTheMap, kOffTheMap, NULL, PI);
                    result = unit->FUN_00628d9e(0, minor, file);
                    if (unit->mIsQueuedForDeletion)
                        FUN_0055fd76(unit, true);
                } else {
                    unit = isComplex ? EEComplexUnit::FUN_005ea0af() : EEUnit::FUN_006167ab();
                    result = unit->FUN_00628d9e(0, minor, file);
                    mUnknown8c8.push_back(unit->GetUnitID());
                    unit->FUN_00628e89(0, minor);
                    unit->FUN_00628f9a();
                    unit->FUN_004fcad3();
                }
            }
        }
    } else {
        result = file.Read(index);
        if (result == keseOK) {
            result = file.Read(isThere);
            if (isThere && result == keseOK) {
                result = file.Read(isComplex);
                if (result == keseOK) {
                    unitClass = EEUnitClass::DAT_009418a0[index];
                    if (unitClass != NULL
                        && ((unitClass->GetIndex() != 223 && unitClass->mIsComplex == 0 && !isComplex)
                            || ((unitClass->GetIndex() == 223 || unitClass->mIsComplex == 1) && isComplex))) {
                        unit = unitClass->FUN_0061e7ba(this, kOffTheMap, kOffTheMap, NULL, PI);
                        result = unit->FUN_00628d9e(major, minor, file);
                        if (unit->mIsQueuedForDeletion)
                            FUN_0055fd76(unit, true);
                    } else {
                        unit = isComplex ? EEComplexUnit::FUN_005ea0af() : EEUnit::FUN_006167ab();
                        result = unit->FUN_00628d9e(major, minor, file);
                        mUnknown8c8.push_back(unit->GetUnitID());
                        unit->FUN_00628e89(major, minor);
                        unit->FUN_00628f9a();
                        unit->FUN_004fcad3();
                    }
                }
            }
        }
    }
    return result;
}

EEComplexUnit *EEPlayer::FUN_00558f13(EEUnit *unit)
{
    EEUnit *at = unit;
    EEComplexUnit *result = NULL;

    if (mLastUnit != NULL) {
        if (at == NULL) {
            at = (EEUnit *)mFirstUnit;
            result = at->GetComplexUnit();
        }
        while (at != NULL && result == NULL) {
            at = (EEUnit *)at->mNext;
            if (at != NULL)
                result = at->GetComplexUnit();
        }
    }
    return result;
}

void EEPlayer::FUN_00558f45(EEUnit *unit)
{
    U32 changed = mSelection->mChanged;

    if (mUnknownae4 == changed) {
        U32 least = DAT_00917bb0.GetField_10(83);

        if (TMGetTime() - mUnknownae0 <= least)
            return;
    } else
        mUnknownae4 = changed;
    mUnknownae0 = TMGetTime();
    FUN_0053bb1d(this, unit->GetUpgrade()->FUN_006278b7((U32)-1));
}

void EEPlayer::FUN_00558fa5(std::vector<EEReplacedUnit> &units)
{
    EEComplexUnit *first = NULL;
    EEComplexUnit *second = NULL;
    EESelectedGroup *selection = mSelection;
    S32 i;

    for (EEComplexUnit *other = NULL; (other = FUN_00558f13(other)) != NULL;)
        other->FUN_005ee5b3(units);
    for (i = 0; i < kAirTrafficKinds; i++)
        mAirTrafficControls[i]->FUN_00543710(units);
    for (std::vector<EEReplacedUnit>::iterator at = units.begin(); at != units.end();
         ++at) {
        first = (*at).mFrom;
        second = (*at).mTo;
        if (first != NULL && second != NULL) {
            if (selection->FUN_005f6507(first)) {
                selection->FUN_005f6e9e(first);
                if (first->mPlayer == second->mPlayer)
                    selection->FUN_005f62fd(second);
                mPredictedSelection->FUN_005f92ff(mSelection);
            }
            for (i = 0; i < kSavedGroupCount; i++)
                if (mSavedGroups[i]->FUN_005f6507(first)) {
                    mSavedGroups[i]->FUN_005f6e9e(first);
                    if (first->mPlayer == second->mPlayer)
                        mSavedGroups[i]->FUN_005f62fd(second);
                }
            if (this == EEWorld::DAT_00918300.GetOwnPlayer())
                gUserInterfaceThread->FUN_00662165();
            if (second->mClass->mIsInSet9 && !second->mUnknown340)
                FUN_005553f2(second);
            if (mUnknown8f8.Contains(first))
                mUnknown8f8.Replace(first, second);
        }
    }
}

void EEPlayer::FUN_00559117()
{
    for (S32 i = mTowns.size() - 1; i >= 0; i--)
        if (mTowns[i] != NULL)
            mTowns[i]->FUN_004a6bca();
}

void EEPlayer::FUN_00559153(RTSTile *tile, S32 x, S32 y)
{
    if (tile != NULL) {
        if (!tile->GetIsSeenBy(mPlayerNumber))
            mStatistics.FUN_0055dbcf(kStatisticTilesSeen, 1);
        tile->FUN_00519f4f(this);
        DAT_00913b60.FUN_0040e85e(tile, x, y, this);
        if (mUnknownb3f == true)
            for (S32 i = mAllies.size() - 1; i >= 0; i--)
                if (mAllies[i]->mUnknownb3f) {
                    tile->FUN_00519f4f(mAllies[i]);
                    DAT_00913b60.FUN_0040e85e(tile, x, y, mAllies[i]);
                }
    }
}

void EEPlayer::FUN_0055921b(const U2DPoint<S32> &where)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(where);

    FUN_00559153(tile, where.GetX(), where.GetY());
}

void EEPlayer::FUN_00559241(RTSTile *tile, S32 x, S32 y)
{
    if (tile != NULL) {
        if (!tile->GetIsSeenBy(mPlayerNumber))
            mStatistics.FUN_0055dbcf(kStatisticTilesSeen, 1);
        tile->FUN_00519f4f(this);
        DAT_00913b60.FUN_0040e85e(tile, x, y, this);
    }
}

void EEPlayer::FUN_00559299(const U2DPoint<S32> &where)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(where);

    FUN_00559241(tile, where.GetX(), where.GetY());
}

void EEPlayer::FUN_005592bf()
{
    DAT_00913b60.FUN_0040e926(this);

    U32 count = mUnknown834.size();
    U32 i;

    for (i = 0; i < count; i++) {
        mUnknown834[i]->FUN_005f6dfc();
        mUnknown834[i]->Dereference();
    }
    mUnknown834.clear();
    mSelection->FUN_005f6dfc();
    for (i = 0; i < kSavedGroupCount; i++)
        mSavedGroups[i]->FUN_005f6dfc();
    if (mUnknown9d8 != NULL) {
        mUnknown9d8->FUN_004fcad3();
        mUnknown9d8 = NULL;
    }
    mEvents.FUN_0055ef60(this);
    DeleteAll(mTowns);
    mUnknown808.clear();
    DeleteAll(mHerds);
    FUN_00555c9f();
    DeleteAll(mUnknown7bc);
    std::for_each(mPatrolGroups.begin(), mPatrolGroups.end(), Dereferencer());
    mPatrolGroups.clear();
    RTSPlayer::FUN_005592bf();
}

void EEPlayer::FUN_0055940d(EEPlayer *player)
{
    for (U32 i = 0; i < mAllies.size(); i++)
        if (mAllies[i] == player) {
            mAllies.erase(mAllies.begin() + i);
            break;
        }
}

void EEPlayer::FUN_00559472(EEPlayer *player)
{
    EEUnit *unit;

    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->Slot54())
            unit->FUN_005f34b5();
    mUnknown824.erase(std::find(mUnknown824.begin(), mUnknown824.end(), player));
    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->Slot54())
            unit->FUN_005f3467();
}

void EEPlayer::FUN_00559515()
{
    EEGroup *group;
    U32 count = mUnknown834.size();
    U32 i;

    for (i = 0; i < count; i++) {
        group = mUnknown834[i];

        if (group->FUN_0055d82a() == 0 && std::find(mUnknown854.begin(), mUnknown854.end(), group) == mUnknown854.end())
            ((EEActiveGroup *)group)->FUN_005dd2aa();
    }

    U32 otherCount = mUnknown854.size();

    for (i = 0; i < otherCount; i++) {
        mUnknown854[i]->FUN_005f6dfc();
        mUnknown854[i]->Dereference();

        std::vector<EEActiveGroup *>::iterator at = std::find(mUnknown834.begin(), mUnknown834.end(), mUnknown854[i]);

        if (at != mUnknown834.end()) {
            (*at)->Dereference();
            mUnknown834.erase(at);
        }
    }
    mUnknown854.clear();
}

void EEPlayer::FUN_005596d5(U32 unitClass, S32 improvement, bool notFirst)
{
    std::map<U32, EEQueuedImprovement>::iterator at;

    at = mQueuedImprovements.find(unitClass);
    if (at != mQueuedImprovements.end()) {
        std::vector<U32>::iterator which;

        if (notFirst == true) {
            if ((*at).second.mUnknown4.size() > 1)
                which = std::find((*at).second.mUnknown4.begin() + 1, (*at).second.mUnknown4.end(), improvement);
            else
                which = (*at).second.mUnknown4.end();
        } else
            which = std::find((*at).second.mUnknown4.begin(), (*at).second.mUnknown4.end(), improvement);
        if (which != (*at).second.mUnknown4.end()) {
            (*at).second.mUnknown4.erase(which);
            FUN_0055473f(EEUnitClass::DAT_009418a0[unitClass], improvement, 1.0f);
            if (at == mQueuedImprovements.begin())
                mQueuedImprovements[unitClass].mUnknown0 = 0.0f;
            if ((*at).second.mUnknown4.size() == 0)
                mQueuedImprovements.erase(at);
        }
    }
}

void EEPlayer::FUN_00559850(EEPPatrolGroup *group)
{
    std::vector<EEPPatrolGroup *>::iterator at = std::find(mPatrolGroups.begin(), mPatrolGroups.end(), group);

    mPatrolGroups.erase(at);
    group->Dereference();
}

void EEPlayer::FUN_005598b4(U32 unit)
{
    EEUnit *theUnit = EEWorld::DAT_00918300.GetUnit(unit);

    if (theUnit != NULL)
        FUN_00559e80(theUnit);
}

void EEPlayer::FUN_005598d5(EEComplexUnit *unit)
{
    U32 i;

    switch (unit->mClass->mField_34c) {
    case 1:
        mUnknown8e8.erase(std::find(mUnknown8e8.begin(), mUnknown8e8.end(), 1));
        mUnknownb3d = false;
        break;
    case 2: {
        mUnknown8e8.erase(std::find(mUnknown8e8.begin(), mUnknown8e8.end(), 2));

        EEUnitSet *set = DAT_00917570.FUN_0040dd73(unit->mClass->mField_350);

        for (i = 0; i < mUpgrades.size(); i++)
            if (mUpgrades[i] != NULL && set->FUN_0052bfa4(mUpgrades[i]->GetUnitClass()->GetIndex())) {
                float share = EEGameVariant::GetShare(mUpgrades[i]->GetUnitClass()->GetIndex());
                float most = DAT_00917bb0.GetField_0(50);

                FUN_00638c1b(mUpgrades[i], mUpgrades[i]->GetUnitClass()->GetIndex(), -((share + 1.0f) * most), this);
            }
        break;
    }
    case 3:
        mUnknown8e8.erase(std::find(mUnknown8e8.begin(), mUnknown8e8.end(), 3));
        break;
    case 4:
        EEWorld::DAT_00918300.FUN_00530d4b();
        mUnknown8e8.erase(std::find(mUnknown8e8.begin(), mUnknown8e8.end(), 4));
        EEWorld::DAT_00918300.FUN_0052d3fe();
        break;
    case 5:
        mUnknown8e8.erase(std::find(mUnknown8e8.begin(), mUnknown8e8.end(), 5));
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
            if (i != mPlayerNumber && EEWorld::DAT_00918300.GetPlayer(i) != NULL && mIsEnemy[i] == 1)
                EEWorld::DAT_00918300.GetPlayer(i)->FUN_00559472(this);
        break;
    case 6:
        mUnknownb42 = false;
        mUnknown9c8 = NULL;
        mUnknown8e8.erase(std::find(mUnknown8e8.begin(), mUnknown8e8.end(), 6));
        break;
    }
}

void EEPlayer::FUN_00559cfa(EEComplexUnit *unit)
{
    if (EEHerd::FUN_0049e237(unit))
        for (S32 i = mHerds.size() - 1; i >= 0; i--) {
            EEHerd *herd = mHerds[i];

            if (herd->FUN_004a00b0(unit)) {
                herd->FUN_0049e57f(unit);
                if (herd->mTiles.Size() == 0) {
                    DAT_00917bc8.FUN_0042823e(herd);
                    mHerds.erase(mHerds.begin() + i);
                    delete herd;
                }
            }
        }
}

void EEPlayer::FUN_00559db2(RTSUnit *removed)
{
    EEUnit *unit = (EEUnit *)removed;

    unit->mClass->FUN_006225d3(unit);
    if (unit->mLink != NULL) {
        unit->mClass->FUN_00622544(unit);
        if (unit->mClass->mField_370 != 0)
            EEWorld::DAT_00918300.mInfluence->FUN_004a056b(unit, unit->mTileX, unit->mTileY);
    }
}

void EEPlayer::FUN_00559df7(EEUnit *unit)
{
    if (unit != NULL)
        for (S32 i = mUnknown7bc.size() - 1; i >= 0; i--)
            if (unit == mUnknown7bc[i]->mUnit) {
                EEWUnitsOffMapInfo *info = mUnknown7bc[i];

                mUnknown7bc.erase(mUnknown7bc.begin() + i);
                delete info;
                break;
            }
}

void EEPlayer::FUN_00559e80(EEUnit *unit)
{
    if (unit != mUnknown9d8 && unit->GetComplexUnit() != NULL) {
        mSelection->FUN_005f6e9e(unit->GetComplexUnit());
        mPredictedSelection->FUN_005f6e9e(unit->GetComplexUnit());
    } else if (mUnknown9d8 != NULL) {
        mUnknown9d8->FUN_004fcad3();
        mUnknown9d8 = NULL;
    }
}

void EEPlayer::FUN_00559eca(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;

    if (EETown::FUN_004a6e54(unit)) {
        tile = unit->FUN_00616a49(true, 1);
        for (S32 i = mTowns.size() - 1; i >= 0; i--) {
            EETown *town = mTowns[i];

            if (town->FUN_0040dd2e(tile)) {
                town->FUN_004a6eef(unit);
                if (town->mTiles.Size() == 0) {
                    DAT_00917bc8.FUN_0042823e(town);
                    mTowns.erase(mTowns.begin() + i);
                    delete town;
                }
            }
        }
    }
}

void EEPlayer::FUN_00559fa6(EEComplexUnit *unit)
{
    mUnknown8a4.FUN_0055ceef(unit);
}

void EEPlayer::FUN_00559fb9(EEComplexUnit *unit)
{
    mUnknown8f8.FUN_0055ceef(unit);
    unit->mUnknown31c = 0;
    mStatistics.FUN_0055db8e(kStatisticWonders, 1);
    mUnknown7fc[unit->mClass->GetIndex()]--;
    if (mUnknown7fc[unit->mClass->GetIndex()] == 0) {
        FUN_005598d5(unit);
        mUnknown7fc.erase(unit->mClass->GetIndex());
    }
}

S32 EEPlayer::FUN_0055a06c(U32 major, U32 minor)
{
    for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        unit->FUN_00616e4d(major, minor);
    return keseOK;
}

void EEPlayer::FUN_0055a569(S32 value)
{
    if (Slot74() && value >= 0 && value < kEpochCount)
        for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEComputerPlayer *player = dynamic_cast<EEComputerPlayer *>(EEWorld::DAT_00918300.GetPlayer(i));

            if (player != NULL)
                player->FUN_00431533(this);
        }
}

bool EEPlayer::FUN_0055a5cc(U32 unitClass)
{
    bool result = false;

    if (mQueuedImprovements.find(unitClass) != mQueuedImprovements.end()) {
        EEUnitClass *theClass = EEUnitClass::DAT_009418a0[unitClass];

        if (theClass != NULL && mQueuedImprovements[unitClass].mUnknown4.size() > 0) {
            S32 improvement = mQueuedImprovements[unitClass].mUnknown4.front();

            if (FUN_00555954(theClass->GetIndex(), improvement, 0) == true) {
                if (mUnknownb41)
                    mQueuedImprovements[unitClass].mUnknown0 = 1.0f;
                else if (mUpgrades[unitClass]->GetLevel(improvement) == 1)
                    mQueuedImprovements[unitClass].mUnknown0 = (KEPT)DAT_00917bb0.GetField_10(improvement + 57);
                else
                    mQueuedImprovements[unitClass].mUnknown0 = (KEPT)DAT_00917bb0.GetField_14(improvement + 57);
                if (this == EEWorld::DAT_00918300.GetOwnPlayer())
                    gUserInterfaceThread->FUN_00661fd4();
            }
        } else
            result = true;
    }
    return result;
}

void EEPlayer::FUN_0055a736()
{
    *mTechTree = DAT_00917de8;
    mTechTree->FUN_005bd4e4(mPlayerNumber);
    mTechTree->FUN_005bc93e(this);
    mUnknownb40 = false;
    mUnknownb20 = 0;
    mUnknowna38 = DAT_0082d12c;
}

inline bool EEPlayer::GetIsDoppelganger(EEUnit *unit)
{
    return DAT_00913b60.FUN_0040e1b5(unit->GetTile(), unit, GetPlayerNumber());
}

void EEPlayer::FUN_0055b2e2(U32 number, bool isAdding, bool isAlone)
{
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(number);

    FUN_0055bb9f(NULL, true);
    if (isAlone)
        mSelection->FUN_005f6dfc();
    if (unit != NULL && unit->mClass->FUN_00626487(unit)) {
        S32 index = unit->mClass->GetIndex();

        if (index != 223) {
            if (index == 366)
                return;
            if (unit->mHitPoints > 0
                && (!isAdding || mUnknown465 || unit->mPlayer == this
                    || !GetIsDoppelganger(unit))) {
                if (FUN_00554e85(unit, isAdding) && (unit->mPlayer == this || unit->mPlayer->mPlayerNumber == 0)) {
                    if (EEWorld::DAT_00918300.mField_b9e)
                        FUN_0053bb1d(this, unit->mUpgrade->FUN_006278dc((U32)-1));
                    return;
                }
            }
            if (unit->mResourceAmount <= 0 || unit->mClass->GetIndex() == 42
                || GetIsDoppelganger(unit))
                return;
        }
        FUN_00554e85(unit, isAdding);
    }
}

void EEPlayer::FUN_0055b3fb(const std::vector<U32> &units)
{
    EEComplexUnit *last = NULL;
    EESelectedGroup *selection = mSelection;

    FUN_0055bb9f(NULL, true);
    selection->FUN_005f6dfc();
    for (U32 i = 0; i < units.size(); i++) {
        EEUnit *unit = (EEUnit *)FUN_0055fafb(units[i]);

        if (unit != NULL) {
            EEComplexUnit *complexUnit = unit->mComplexUnit;

            if (!selection->FUN_005f6507(complexUnit) && complexUnit->mUnknown340
                && complexUnit->mClass->GetIndex() != 223) {
                selection->FUN_005f62fd(complexUnit);
                last = complexUnit;
            }
        }
    }
    if (last != NULL && EEWorld::DAT_00918300.mField_b9e)
        FUN_0053bb1d(this, last->mUpgrade->FUN_006278dc((U32)-1));
}

void EEPlayer::FUN_0055b8bb(S32 amount)
{
    for (S32 i = kFood; i < kCostCount; i++)
        mResources[i] = amount;
}

void EEPlayer::FUN_0055b8cf(S32 value)
{
    mUnknown468.FUN_00521ea7(value);
}

void EEPlayer::FUN_0055b8e1(EEPlayer *player, U32 isEnemy, RTSMap *map)
{
    EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();
    EEUnit *unit;
    U32 *was = &mIsEnemy[player->mPlayerNumber];
    SPEND(36, mUnknown8e8.size());
    U32 i;

    if (*was != isEnemy) {
        if (mUnknown466 == true && player->mUnknown466 == true) {
            if (isEnemy == 0) {
                if (map != NULL) {
                    for (i = 0; i < mUnknown8e8.size(); i++)
                        if (GetUnknown8e8(i) == 5)
                            player->FUN_00559472(this);
                    if (player->mIsEnemy[mPlayerNumber] == 0) {
                        FUN_0055cba4(player);
                        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            unit->FUN_005f34b5();
                        mEvents.FUN_0055f342(this);
                        for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            unit->FUN_005f34b5();
                        player->mEvents.FUN_0055f342(player);
                        AddAlly(player);
                        player->AddAlly(this);
                        *was = 0;
                        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            unit->FUN_005f3467();
                        mEvents.FUN_0055efae(this);
                        for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            unit->FUN_005f3467();
                        player->mEvents.FUN_0055efae(player);
                    }
                } else
                    AddAlly(player);
            } else if (*was == 0) {
                for (i = 0; i < mUnknown8e8.size(); i++)
                    if (mUnknown8e8.begin()[i] == 5)
                        player->FUN_005545e3(this);
                if (player->mIsEnemy[mPlayerNumber] == 0) {
                    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                        unit->FUN_005f34b5();
                    for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                        unit->FUN_005f34b5();
                    FUN_0055940d(player);
                    player->FUN_0055940d(this);
                    *was = isEnemy;
                    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                        unit->FUN_005f3467();
                    for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                        unit->FUN_005f3467();
                    if (mUnknown9d8 != NULL && mUnknown9d8->mPlayer == player)
                        FUN_0055bb9f(NULL, true);
                }
            }
        }
        if (player == own || this == own)
            own->FUN_0055bc4e();
        *was = isEnemy;
        EEWorld::DAT_00918300.FUN_00530d4b();
        EEWorld::DAT_00918300.FUN_0052d3fe();
        if (DAT_009428a8 != NULL)
            DAT_009428a8->FUN_005150f2();
    }
}

void EEPlayer::FUN_0055bb7c(EEUnit *unit)
{
    if (mUnknown9dc != NULL)
        mUnknown9dc->FUN_004fcad3();
    mUnknown9dc = unit;
    if (mUnknown9dc != NULL)
        mUnknown9dc->Reference();
}

void EEPlayer::FUN_0055bb9f(EEUnit *unit, bool isAlone)
{
    if (unit != NULL && isAlone == true)
        mSelection->FUN_005f6dfc();
    if (mUnknown9d8 != NULL)
        mUnknown9d8->FUN_004fcad3();
    mUnknown9d8 = unit;
    if (mUnknown9d8 != NULL)
        mUnknown9d8->Reference();
}

void EEPlayer::FUN_0055bbe0(U32 unitClass)
{
    mUnknowna2c = unitClass;
}

void EEPlayer::FUN_0055bbed(bool isSharing, RTSMap *)
{
    if (mUnknownb3f != isSharing) {
        EEUnit *unit;

        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            unit->FUN_005f34b5();
        mEvents.FUN_0055f342(this);
        mUnknownb3f = isSharing;
        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            unit->FUN_005f3467();
        mEvents.FUN_0055efae(this);
    }
}

void EEPlayer::FUN_0055bc4e()
{
    RTSMap *map = EEWorld::DAT_00918300.GetMap();
    U32 size = map->mSize;

    for (U32 x = 0; x < size; x++)
        for (U32 y = 0; y < size; y++) {
            RTSTile *tile = map->GetTile(x, y);

            if (tile != NULL)
                map->GetTerrainMesh().SetTileReferenceCount(x, y, tile->FUN_0040f478(mPlayerNumber));
        }
}

void EEPlayer::FUN_0055be18(S32 resource, S32 amount)
{
    mResources[resource] -= amount;
}

void EEPlayer::FUN_0055be2c(EETechTreeNode *technology, S32 unitClass, float share)
{
    U32 i;
    S32 amount;

    if (FUN_00556ed1(technology, unitClass, 1) == true) {
        S32 resource = technology->mData->mField_c0;

        if (resource == 1) {
            for (i = kFood; i < kCostCount; i++) {
                amount = FUN_004a0229((S32)(technology->FUN_005be8b4(i, unitClass, 1.0f) * share));
#ifdef PORT
                if (amount > 0 && mResources[i] >= amount) {
#else
                if (mResources[i] <= amount) {      // sic: it takes from one that has too little
#endif
                    FUN_0055be18(i, amount);
                    break;
                }
            }
        } else {
            amount = FUN_004a0229((S32)(technology->FUN_005be8b4(resource, unitClass, 1.0f) * share));
#ifdef PORT
            if (amount > mResources[resource] && IsMetal(resource) && HasPower(this, kPowerMetallurgy))
                PayWithMetals(amount);
            else
#endif
            FUN_0055be18(technology->mData->mField_c0, amount);
        }
        mStatistics.FUN_0055db8e(technology->mData->mField_c4, technology->mData->mField_c8);
    } else
        for (i = kFood; i < kCostCount; i++) {
            amount = FUN_004a0229((S32)(technology->FUN_005be8b4(i, unitClass, 1.0f) * share));
#ifdef PORT
            if (i == kGold && HasPower(this, kPowerMetallurgy)) {
                S32 iron = FUN_004a0229((S32)(technology->FUN_005be8b4(kIron, unitClass, 1.0f) * share));

                if (amount > mResources[kGold] || iron > mResources[kIron]) {
                    PayWithMetals(amount + iron);
                    i = kIron;              // that is paid, too
                    continue;
                }
            }
#endif
            FUN_0055be18(i, amount);
        }
}

#ifdef PORT
// What citizens build where there's no capitol yet to belong to: a settlement, but with Expansionism it's obsolete
EETechTreeNode *EEPlayer::GetSmallCenter()
{
    EETechTreeNode *settlement = mTechTree->FUN_004019a1(1028);

    return IsConquest() && settlement->FUN_005be74a() ? mTechTree->FUN_004019a1(1025) : settlement;
}

bool EEPlayer::IsMetal(S32 resource)
{
    return resource == kGold || resource == kIron;
}

bool EEPlayer::CanPayWithMetals(EETechTreeNode *technology, S32 unitClass, float share, S32 count)
{
    if (!HasPower(this, kPowerMetallurgy))
        return false;

    S32 gold = FUN_004a0229((S32)(technology->FUN_005be8b4(kGold, unitClass, 1.0f) * share + 0.0001f));
    S32 iron = FUN_004a0229((S32)(technology->FUN_005be8b4(kIron, unitClass, 1.0f) * share + 0.0001f));

    return (gold + iron) * count <= mResources[kGold] + mResources[kIron];
}

// All of what there is less of, and the rest of the other
void EEPlayer::PayWithMetals(S32 amount)
{
    S32 least = mResources[kGold] < mResources[kIron] ? kGold : kIron;
    S32 most = least == kGold ? kIron : kGold;
    S32 ofLeast = amount < mResources[least] ? amount : mResources[least];

    FUN_0055be18(most, amount - ofLeast);
    FUN_0055be18(least, ofLeast);
}
#endif

void EEPlayer::FUN_0055bf4a(EEUnitClass *unitClass, S32 improvement)
{
    S32 technology = EEUnitClass::GetTechOf(unitClass->GetIndex());

    if (unitClass != NULL && technology != kNoTechnology) {
        EETechTreeNode *node = mTechTree->FUN_004019a1(technology);

        if (node != NULL && unitClass->mUpgrade != NULL) {
            float share = unitClass->mUpgrade->GetCost(improvement);

            share *= FUN_00556b41(unitClass->GetIndex(), improvement);

            for (U32 i = kFood; i < kCostCount; i++) {
                S32 amount = (S32)(node->FUN_005be8b4(i, 0, 1.0f) * share + 0.0001f);

                amount = FUN_004a0229(amount);
                FUN_0055be18(i, amount);
            }
        }
    }
}

void EEPlayer::FUN_0055c02a(EEComplexUnit *unit)
{
    unit->mUnknowne4.FUN_00664f22();
}

void EEPlayer::FUN_0055c03c()
{
    for (U32 i = 0; i < mUnknown8d8.size(); i++)
        EEUnitClass::DAT_009418a0[mUnknown8d8[i]]->FUN_00623cc5();
    mUnknown8d8.clear();
}

void EEPlayer::FUN_0055c07f(U32 unitClass)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00628225(this);
}

void EEPlayer::FUN_0055c0a2(U32 unitClass)
{
    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
        mUpgrades[unitClass]->FUN_00628285(this);
}

void EEPlayer::FUN_0055c0c5()
{
    for (S32 i = 0; i < kAirTrafficKinds; i++)
        mAirTrafficControls[i]->FUN_0054401a();
}

void EEPlayer::FUN_0055c0e0(U32 unitClass, U32 improvement, bool isLess)
{
    EEUnitClass *theClass = EEUnitClass::DAT_009418a0[unitClass];
    EEUnitClassUpgrade *upgrade = GetUpgrade(unitClass);
    S32 was = 0;
    bool isUnits;
    EEUnit *unit;

    if (theClass != NULL && upgrade != NULL) {
        switch (improvement) {
        case 8:
            if (theClass->mFlightTime > 0)
                was = upgrade->mFlightTime;
            else
                was = upgrade->mPower;
            isUnits = true;
            break;
        case 9:
            was = upgrade->mHitPoints;
            isUnits = true;
            break;
        case 11:
            for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                if (unit->mClass->GetIndex() == unitClass)
                    unit->mComplexUnit->FUN_005f34b5();
            isUnits = true;
            break;
        default:
            isUnits = false;
            break;
        }
        upgrade->FUN_0062792b(improvement, isLess ? -1 : 1);
        if (isUnits == true)
            switch (improvement) {
            case 8:
                if (was != 0) {
                    if (theClass->mFlightTime > 0) {
                        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            if (unit->mClass->GetIndex() == unitClass) {
                                EEComplexUnit *complexUnit = unit->mComplexUnit;
                                S32 value = (S32)((KEPT)complexUnit->mFlightTime / (U32)was * upgrade->mFlightTime);

                                if (complexUnit->mFlightTime != value)
                                    complexUnit->mFlightTime = value;
                            }
                    } else
                        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                            if (unit->mClass->GetIndex() == unitClass) {
                                EEComplexUnit *complexUnit = unit->mComplexUnit;
                                S32 value = (S32)((KEPT)complexUnit->mPower / (U32)was * upgrade->mPower);

                                if (complexUnit->mPower != value)
                                    complexUnit->mPower = value;
                            }
                }
                break;
            case 9:
                if (was != 0)
                    for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                        if (unit->mClass->GetIndex() == unitClass) {
                            S32 hitPoints = unit->mHitPoints;

                            if (hitPoints > 0 && (unit->mComplexUnit == NULL || unit->mComplexUnit->mUnknown340 == true))
                                unit->FUN_00616f30(
                                    (S32)URoundUp((KEPT)hitPoints / (U32)was * upgrade->mHitPoints));
                        }
                break;
            case 11:
                for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                    if (unit->mClass->GetIndex() == unitClass)
                        unit->mComplexUnit->FUN_005f3467();
                break;
            }
    }
}

void EEPlayer::FUN_0055c315(EEUnit *unit)
{
    if (!EEWorld::DAT_00918300.mUnknownb98 && EEWorld::DAT_00918300.mUnknownb97) {
        if (unit->mComplexUnit != NULL) {
            if (unit->mClass->mField_224 == 27)
                mUnknownb24++;
#ifdef PORT
            if (unit->mClass->mIndex == 787)
                mTeleporters++;
#endif
            if (!unit->FUN_005f3487())
                FUN_00554f11(unit->mComplexUnit);
            FUN_00554bfd(unit->mComplexUnit);
#ifdef PORT
            Explore(this, unit);
#endif
        }
        if (!unit->FUN_005f3487() && (unit->mClass->mField_37c || unit->mClass->mClassType == 25))
            DAT_00917bc8.FUN_004288a7(unit, false);
    }
}

void EEPlayer::FUN_0055c397(EEUnit *unit, bool)
{
    mUnknownb10 -= unit->mClass->FUN_00605692();
    if (!unit->mClass->Slot54() || unit->mComplexUnit->mUnknown340) {
        mUnknownb0c -= unit->mClass->mField_320;
        if (unit->mClass->mField_246
            && (unit->mComplexUnit == NULL
                || (unit->mComplexUnit->mUnknown1cc == NULL
                    && (!unit->mClass->Slot54() || unit->mComplexUnit->mUnknown340))))
            mUnknownb14--;

        EETechTreeNode *technology = unit->FUN_0040dce7();

        if (technology != NULL && technology->mData->mKind == 4)
            FUN_00559fb9(unit->mComplexUnit);
#ifdef PORT
        if (unit->mClass->Slot54() && unit->mClass->mField_246 && --mConquestb78 == 0)
            EndCamouflage(this);
#endif
    }
    if (unit->mComplexUnit != NULL && !EEWorld::DAT_00918300.mUnknownb99)
        FUN_00559eca(unit->mComplexUnit);
    if (unit->mComplexUnit != NULL)
        FUN_00559cfa(unit->mComplexUnit);
    if (unit->mComplexUnit != NULL && unit->mComplexUnit->mClass->mField_224 == 27 && mUnknownb24 > 0)
        mUnknownb24--;
#ifdef PORT
    if (unit->mClass->mIndex == 787)
        mTeleporters--;
#endif
    if (unit->mClass->mIsInSet9 && unit->mLink != NULL && !unit->mComplexUnit->mUnknown340)
        FUN_00559fa6(unit->mComplexUnit);

    S32 index = unit->mClass->GetIndex();

    if (mTechTree->FUN_004019a1(1074)->FUN_005befcb(index) && --mUnknownb18 == 0) {
        if (gUserInterfaceThread != NULL)
            gUserInterfaceThread->FUN_00661fd4();
        mTechTree->FUN_004019a1(1053)->mUnknown1d = true;
#ifdef PORT
        GetSmallCenter()->mUnknown1d = false;
#else
        mTechTree->FUN_004019a1(1028)->mUnknown1d = false;
#endif
    }
    if (unit->mClass->GetIndex() == 37)
        FUN_0055c00e();
    if ((!EEWorld::DAT_00918300.mUnknownb99 && unit->mClass->mField_37c) || unit->mClass->mClassType == 25) {
        DAT_00917bc8.FUN_004288a7(unit, true);
        if (unit->mClass->mUnknown619 && EEWorld::DAT_00918300.mUnknownb97) {
            if (unit->mResourceAmount != 0)
                unit->mResourceAmount = 0;
            DAT_00917bc8.FUN_004285c6(unit);
        }
    }
}

bool EEPlayer::FUN_0055c5bb(U32 unit)
{
    std::vector<U32>::iterator at = std::find(mUnknown8c8.begin(), mUnknown8c8.end(), unit);

    return at != mUnknown8c8.end();
}

void EEPlayer::FUN_0055c618()
{
    FUN_0055bb9f(NULL, true);
    mSelection->FUN_005f6dfc();
}

void EEPlayer::FUN_0055c7c0()
{
    for (S32 i = mTowns.size() - 1; i >= 0; i--) {
        EETown *town = mTowns[i];

        if (town != NULL && town->GetPatrolGroup() == NULL)
            town->FUN_004a7054();
    }
}

void EEPlayer::FUN_0055c802()
{
    std::map<U32, EEQueuedImprovement>::iterator at;
    U32 i;
    float time = gPhysicsThread->mTickTime;
    S32 milliseconds = gPhysicsThread->mTickMilliseconds;

    if (milliseconds <= 0)
        milliseconds = 0;
    if (mUnknown9d8 != NULL && mUnknown9d8->GetReferenceCount() == 1)
        FUN_0055bb9f(NULL, true);
    if (mUnknown9dc != NULL && mUnknown9dc->GetReferenceCount() == 1)
        FUN_0055bb7c(NULL);
    mSelection->FUN_005f912f();
    mPredictedSelection->FUN_005f912f();
    for (i = 0; i < kSavedGroupCount; i++)
        mSavedGroups[i]->FUN_005f912f();

    U32 count = FUN_00547df5();

    for (i = 0; i < count; i++)
        mUnknown834[i]->FUN_005f912f();
    for (S32 j = mHerds.size() - 1; j >= 0; j--) {
        U32 now = gPhysicsThread->mTime;
        EEHerd *herd = mHerds[j];

        if (herd->mUnknownd4 <= now && herd->mUnknownf9)
            herd->FUN_0049e158(now);
        if (mHerds[j]->mUnknownc4 == 11)
            FUN_00557535(mHerds[j], false);
    }
    FUN_0055c0c5();
    mEvents.FUN_0055f4f7(this, time);
    for (at = mQueuedImprovements.begin(); at != mQueuedImprovements.end();) {
        if ((*at).second.mUnknown0 == 0.0f) {
            if (!FUN_0055a5cc((*at).first))
                ++at;
            else
                at = mQueuedImprovements.erase(at);
        } else {
            (*at).second.mUnknown0 -= gPhysicsThread->GetTickTime();
            if (mUnknownb41 && (*at).second.mUnknown0 > 1.0f)
                (*at).second.mUnknown0 = 1.0f;
            if ((*at).second.mUnknown0 <= 0.0f) {
                FUN_0055c0e0((*at).first, (*at).second.mUnknown4.front(), false);
                (*at).second.mUnknown4.erase((*at).second.mUnknown4.begin());
                (*at).second.mUnknown0 = 0.0f;
                if (!FUN_0055a5cc((*at).first))
                    ++at;
                else
                    at = mQueuedImprovements.erase(at);
            } else
                ++at;
        }
    }
    if (mUnknownb42 == true) {
        KEPT left = mUnknowna40 - milliseconds;

        if (left <= 0.0f) {
            S32 least = DAT_00917bb0.GetField_10(37);
            S32 most = DAT_00917bb0.GetField_10(37);
            S32 epoch = mTechTree->GetCurrentEpoch();
            S32 step = DAT_00917bb0.GetField_10(52);
            S32 hitPoints = (S32)(epoch / step * DAT_00917bb0.GetField_0(51) * most) + least;

            for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                if (mUnknown9c8->FUN_0052bfa4(unit->mClass->GetIndex()) == true) {
                    S32 now = unit->mHitPoints;
                    S32 all = unit->mUpgrade->GetHitPoints();
                    S32 then = now + hitPoints;

                    if (then > all)
                        then = all;
                    if (now > 0)
                        unit->FUN_00616f30(then);
                }
            left = DAT_0082d128;
        }
        mUnknowna40 = left;
    }
}

void EEPlayer::FUN_0055cba4(EEPlayer *player)
{
    std::vector<EEComplexUnit *>::iterator at;

    for (at = player->mUnknown8f8.mItems.begin(); at != player->mUnknown8f8.mItems.end(); ++at)
        (*at)->mUnknown31c = gPhysicsThread->mTime;
    for (at = mUnknown8f8.mItems.begin(); at != mUnknown8f8.mItems.end(); ++at)
        (*at)->mUnknown31c = gPhysicsThread->mTime;
}

void EEPlayer::FUN_0055cc03()
{
    SPEND(12, kNoItems.size());
    mUnknownb24 = 0;
    mUnknownb28 = 0;
#ifdef PORT
    mTeleporters = 0;
#endif
    for (EEUnit *other = (EEUnit *)mFirstUnit; other != NULL; other = (EEUnit *)other->mNext) {
        EEComplexUnit *unit = other->mComplexUnit;

        if (unit != NULL && unit->mHitPoints > 0) {
            if (unit->mClass->mField_224 == 27)
                mUnknownb24++;
#ifdef PORT
            if (unit->mClass->mIndex == 787)
                mTeleporters++;
#endif
            if (unit->mUnknown25c != kNoTechnology) {
                EETechTreeNode *technology = mTechTree->FUN_004019a1(unit->mUnknown25c);

                if (technology != NULL && technology->GetMadeObject() > 0) {
                    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[technology->GetMadeObject()];

                    if (unitClass != NULL && unitClass->mField_224 == 27)
                        mUnknownb28++;
                }
            }
            for (S32 i = unit->FUN_0049290c() - 1; i >= 0; i--) {
                EETechTreeNode *technology = mTechTree->FUN_004019a1(unit->GetQueued(i));

                if (technology != NULL && technology->GetMadeObject() > 0) {
                    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[technology->GetMadeObject()];

                    if (unitClass != NULL && unitClass->mField_224 == 27)
                        mUnknownb28++;
                }
            }
        }
    }
}

// Three times nearly the same, for the versions before 0.215, before 0.225 and
// from then on: what's new is at the end.
S32 EEPlayer::FUN_0055fc01(U32 major, U32 minor, FSFile &file)
{
    S32 result = keseOK;
    std::vector<S32> unused;
    U32 i;
    U32 count = 0;
    U32 size;
    U32 unitClass;
    U32 goalID = 0;
    U32 ignored;
    S32 rows = 0;
    S32 columns = 0;
    S32 id;
    bool isThere;

    if (major == 0 && minor < 215) {
        for (i = 0; i < 10 && result == keseOK; i++)
            result = file.Read(mUnknowna44[i]);
        file.Read(count);
        result = file.Read(size);

        EEUnitClassUpgrade *theDummyUpgrade = NULL;

        for (i = 0; i < kUnitClassCount; i++)
            if (EEUnitClass::DAT_009418a0[i] != NULL) {
                theDummyUpgrade = new EEUnitClassUpgrade(EEUnitClass::DAT_009418a0[i]);
                break;
            }
        VERIFY(3991, theDummyUpgrade != NULL);
        if (result == keseOK)
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(unitClass);
                if (result == keseOK) {
                    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
                        mUpgrades[unitClass]->FUN_00627c45(0, minor, file);
                    else
                        result = theDummyUpgrade->FUN_00627c45(0, minor, file);
                }
            }
        delete theDummyUpgrade;
        RTSPlayer::FUN_0055fc01(0, minor, file);
        result = file.Read(goalID);
        if (result == keseOK)
            EEUnitGoal::DAT_009424d8 = goalID;
        delete mTechTree;
        mTechTree = NULL;
        result = file.Read(isThere);
        if (result == keseOK) {
            if (isThere) {
                mTechTree = new EETechTree;
                *mTechTree = DAT_00917de8;
                mTechTree->FUN_005bd4e4(mPlayerNumber);
                mTechTree->FUN_005bc93e(this);
                result = mTechTree->FUN_005bc1f2(0, minor, file);
            }
            if (result == keseOK) {
                result = file.Read(mUnknownb0c);
                if (result == keseOK) {
                    result = file.Read(count);
                    if (result == keseOK) {
                        for (i = 0; i < count && result == keseOK; i++)
                            result = file.Read(mResources[i]);
                        if (result == keseOK) {
                            result = file.Read(count);
                            if (result == keseOK && count > 0) {
                                mPatrolGroups.clear();
                                for (i = 0; i < count && result == keseOK; i++) {
                                    EEPPatrolGroup *group = new EEPPatrolGroup;

                                    result = group->FUN_005529cd(0, minor, file);
                                    if (result == keseOK)
                                        FUN_005545c9(group);
                                    group->Dereference();
                                }
                            }
                        }
                    }
                }
            }
        }
        mStatistics.FUN_0055de34(0, minor, file);
        file.Read(mUnknownb10);
        result = file.Read(mUnknownb14);
        for (count = 0; count < kPlayerCount && result == keseOK; count++) {
            result = file.Read(mIsEnemy[count]);
            if (result == keseOK)
                result = file.Read(mUnknownb2c[count]);
        }
        if (result == keseOK) {
            result = file.Read(i);
            if (result == keseOK) {
                for (count = 0; count < i && result == keseOK; count++)
                    result = mAirTrafficControls[count]->FUN_005435df(0, minor, file);
                if (result == keseOK) {
                    result = mSelection->FUN_005f667d(0, minor, file);
                    if (result == keseOK) {
                        result = file.Read(mUnknowna28);
                        if (result == keseOK) {
                            result = file.Read(ignored);
                            if (result == keseOK) {
                                result = file.Read(mUnknownb3f);
                                if (result == keseOK) {
                                    result = file.Read(mUnknown9e0);
                                    if (result == keseOK)
                                        result = mUnknown468.FUN_00521b50(0, minor, file);
                                }
                            }
                        }
                    }
                }
            }
        }
        for (i = 0; i < kSavedGroupCount; i++)
            if (result == keseOK)
                result = mSavedGroups[i]->FUN_005f667d(0, minor, file);
        if (result != keseOK)
            goto done;
        result = mUnknown7ac.Load(file);
        if (result != keseOK)
            goto done;
        result = file.Read(size);
        if (result != keseOK)
            goto done;
        for (count = 0; count < size; count++) {
            result = file.Read(unitClass);
            if (result == keseOK) {
                result = file.Read(mQueuedImprovements[unitClass].mUnknown0);
                if (result == keseOK)
                    result = FUN_0047bc46(file, mQueuedImprovements[unitClass].mUnknown4, UString("Queued Improvements"));
            }
        }
        if (result != keseOK)
            goto done;
        result = file.Read(count);
        if (result != keseOK)
            goto done;
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(id);
            if (result == keseOK)
                mUnknown8b8.push_back(id);
        }
        if (result != keseOK)
            goto done;
        count = 0;
        result = file.Read(count);
        if (result != keseOK)
            goto done;
        mHerds.resize(count, NULL);
        for (i = 0; i < count && result == keseOK; i++) {
            mHerds[i] = new EEHerd;
            result = mHerds[i]->FUN_0049e277(0, minor, file);
        }
        if (result != keseOK)
            goto done;
        result = file.Read(rows);
        if (result != keseOK)
            goto done;
        result = file.Read(columns);
        for (i = 0; i < (U32)rows; i++)
            for (count = 0; count < (U32)columns && result == keseOK; count++)
                result = file.Read(mUnknownab8[i][count]);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknowna30);
        if (result != keseOK)
            goto done;
        result = mEvents.FUN_0055f047(0, minor, file);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknowna3c);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknowna40);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb44);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb45);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb46);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb47);
    } else if (major == 0 && minor < 225) {
        for (i = 0; i < 10 && result == keseOK; i++)
            result = file.Read(mUnknowna44[i]);
        file.Read(count);
        result = file.Read(size);

        EEUnitClassUpgrade *theDummyUpgrade = NULL;

        for (i = 0; i < kUnitClassCount; i++)
            if (EEUnitClass::DAT_009418a0[i] != NULL) {
                theDummyUpgrade = new EEUnitClassUpgrade(EEUnitClass::DAT_009418a0[i]);
                break;
            }
        VERIFY(4319, theDummyUpgrade != NULL);
        if (result == keseOK)
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(unitClass);
                if (result == keseOK) {
                    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
                        mUpgrades[unitClass]->FUN_00627c45(0, minor, file);
                    else
                        result = theDummyUpgrade->FUN_00627c45(0, minor, file);
                }
            }
        delete theDummyUpgrade;
        RTSPlayer::FUN_0055fc01(0, minor, file);
        result = file.Read(goalID);
        if (result == keseOK)
            EEUnitGoal::DAT_009424d8 = goalID;
        delete mTechTree;
        mTechTree = NULL;
        result = file.Read(isThere);
        if (result == keseOK) {
            if (isThere) {
                mTechTree = new EETechTree;
                *mTechTree = DAT_00917de8;
                mTechTree->FUN_005bd4e4(mPlayerNumber);
                mTechTree->FUN_005bc93e(this);
                result = mTechTree->FUN_005bc1f2(0, minor, file);
            }
            if (result == keseOK) {
                result = file.Read(mUnknownb0c);
                if (result == keseOK) {
                    result = file.Read(count);
                    if (result == keseOK) {
                        for (i = 0; i < count && result == keseOK; i++)
                            result = file.Read(mResources[i]);
                        if (result == keseOK) {
                            result = file.Read(count);
                            if (result == keseOK && count > 0) {
                                mPatrolGroups.clear();
                                for (i = 0; i < count && result == keseOK; i++) {
                                    EEPPatrolGroup *group = new EEPPatrolGroup;

                                    result = group->FUN_005529cd(0, minor, file);
                                    if (result == keseOK)
                                        FUN_005545c9(group);
                                    group->Dereference();
                                }
                            }
                        }
                    }
                }
            }
        }
        mStatistics.FUN_0055de34(0, minor, file);
        file.Read(mUnknownb10);
        result = file.Read(mUnknownb14);
        for (count = 0; count < kPlayerCount && result == keseOK; count++) {
            result = file.Read(mIsEnemy[count]);
            if (result == keseOK)
                result = file.Read(mUnknownb2c[count]);
        }
        if (result == keseOK) {
            result = file.Read(i);
            if (result == keseOK) {
                for (count = 0; count < i && result == keseOK; count++)
                    result = mAirTrafficControls[count]->FUN_005435df(0, minor, file);
                if (result == keseOK) {
                    result = mSelection->FUN_005f667d(0, minor, file);
                    if (result == keseOK) {
                        result = file.Read(mUnknowna28);
                        if (result == keseOK) {
                            result = file.Read(ignored);
                            if (result == keseOK) {
                                result = file.Read(mUnknownb3f);
                                if (result == keseOK) {
                                    result = file.Read(mUnknown9e0);
                                    if (result == keseOK)
                                        result = mUnknown468.FUN_00521b50(0, minor, file);
                                }
                            }
                        }
                    }
                }
            }
        }
        for (i = 0; i < kSavedGroupCount; i++)
            if (result == keseOK)
                result = mSavedGroups[i]->FUN_005f667d(0, minor, file);
        if (result != keseOK)
            goto done;
        result = mUnknown7ac.Load(file);
        if (result != keseOK)
            goto done;
        result = file.Read(size);
        if (result != keseOK)
            goto done;
        for (count = 0; count < size; count++) {
            result = file.Read(unitClass);
            if (result == keseOK) {
                result = file.Read(mQueuedImprovements[unitClass].mUnknown0);
                if (result == keseOK)
                    result = FUN_0047bc46(file, mQueuedImprovements[unitClass].mUnknown4, UString("Queued Improvements"));
            }
        }
        if (result != keseOK)
            goto done;
        result = file.Read(count);
        if (result != keseOK)
            goto done;
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(id);
            if (result == keseOK)
                mUnknown8b8.push_back(id);
        }
        if (result != keseOK)
            goto done;
        count = 0;
        result = file.Read(count);
        if (result != keseOK)
            goto done;
        mHerds.resize(count, NULL);
        for (i = 0; i < count && result == keseOK; i++) {
            mHerds[i] = new EEHerd;
            result = mHerds[i]->FUN_0049e277(0, minor, file);
        }
        if (result != keseOK)
            goto done;
        result = file.Read(rows);
        if (result != keseOK)
            goto done;
        result = file.Read(columns);
        for (i = 0; i < (U32)rows; i++)
            for (count = 0; count < (U32)columns && result == keseOK; count++)
                result = file.Read(mUnknownab8[i][count]);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknowna30);
        if (result != keseOK)
            goto done;
        result = mEvents.FUN_0055f047(0, minor, file);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknowna3c);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknowna40);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb44);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb45);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb46);
        if (result != keseOK)
            goto done;
        result = file.Read(mUnknownb47);
        if (result != keseOK)
            goto done;
        count = 0;
        result = file.Read(count);
        if (result != keseOK)
            goto done;
        mUnknown7bc.resize(count, NULL);
        for (i = 0; i < count && result == keseOK; i++) {
            mUnknown7bc[i] = new EEWUnitsOffMapInfo;
            result = mUnknown7bc[i]->FUN_00553b72(0, minor, file);
        }
    } else {
        for (i = 0; i < 10 && result == keseOK; i++)
            result = file.Read(mUnknowna44[i]);
        file.Read(count);
        result = file.Read(size);

        EEUnitClassUpgrade *theDummyUpgrade = NULL;

        for (i = 0; i < kUnitClassCount; i++)
            if (EEUnitClass::DAT_009418a0[i] != NULL) {
                theDummyUpgrade = new EEUnitClassUpgrade(EEUnitClass::DAT_009418a0[i]);
                break;
            }
        VERIFY(4667, theDummyUpgrade != NULL);
        if (result == keseOK)
            for (i = 0; i < count && result == keseOK; i++) {
                result = file.Read(unitClass);
                if (result == keseOK) {
                    if (unitClass < kUnitClassCount && mUpgrades[unitClass] != NULL)
                        mUpgrades[unitClass]->FUN_00627c45(major, minor, file);
                    else
                        result = theDummyUpgrade->FUN_00627c45(major, minor, file);
                }
            }
        delete theDummyUpgrade;
        RTSPlayer::FUN_0055fc01(major, minor, file);
        result = file.Read(goalID);
        if (result == keseOK)
            EEUnitGoal::DAT_009424d8 = goalID;
        delete mTechTree;
        mTechTree = NULL;
        result = file.Read(isThere);
        if (result == keseOK) {
            if (isThere) {
                mTechTree = new EETechTree;
                *mTechTree = DAT_00917de8;
                mTechTree->FUN_005bd4e4(mPlayerNumber);
                mTechTree->FUN_005bc93e(this);
                result = mTechTree->FUN_005bc1f2(major, minor, file);
            }
            if (result == keseOK) {
                result = file.Read(mUnknownb0c);
                if (result == keseOK) {
                    result = file.Read(count);
                    if (result == keseOK) {
                        for (i = 0; i < count && result == keseOK; i++)
                            result = file.Read(mResources[i]);
                        if (result == keseOK) {
                            result = file.Read(count);
                            if (result == keseOK && count > 0) {
                                mPatrolGroups.clear();
                                for (i = 0; i < count && result == keseOK; i++) {
                                    EEPPatrolGroup *group = new EEPPatrolGroup;

                                    result = group->FUN_005529cd(major, minor, file);
                                    if (result == keseOK)
                                        FUN_005545c9(group);
                                    group->Dereference();
                                }
                            }
                        }
                    }
                }
            }
        }
        mStatistics.FUN_0055de34(major, minor, file);
        file.Read(mUnknownb10);
        result = file.Read(mUnknownb14);
        for (count = 0; count < kPlayerCount && result == keseOK; count++) {
            result = file.Read(mIsEnemy[count]);
            if (result == keseOK)
                result = file.Read(mUnknownb2c[count]);
        }
        if (result == keseOK) {
            result = file.Read(i);
            if (result == keseOK) {
                for (count = 0; count < i && result == keseOK; count++)
                    result = mAirTrafficControls[count]->FUN_005435df(major, minor, file);
                if (result == keseOK) {
                    result = mSelection->FUN_005f667d(major, minor, file);
                    if (result == keseOK) {
                        result = file.Read(mUnknowna28);
                        if (result == keseOK) {
                            result = file.Read(ignored);
                            if (result == keseOK) {
                                result = file.Read(mUnknownb3f);
                                if (result == keseOK) {
                                    result = file.Read(mUnknown9e0);
                                    if (result == keseOK)
                                        result = mUnknown468.FUN_00521b50(major, minor, file);
                                }
                            }
                        }
                    }
                }
            }
        }
        for (i = 0; i < kSavedGroupCount; i++)
            if (result == keseOK)
                result = mSavedGroups[i]->FUN_005f667d(major, minor, file);
        if (result != keseOK)
            goto loaded;
        result = mUnknown7ac.Load(file);
        if (result != keseOK)
            goto loaded;
        result = file.Read(size);
        if (result != keseOK)
            goto loaded;
        for (count = 0; count < size; count++) {
            result = file.Read(unitClass);
            if (result == keseOK) {
                result = file.Read(mQueuedImprovements[unitClass].mUnknown0);
                if (result == keseOK)
                    result = FUN_0047bc46(file, mQueuedImprovements[unitClass].mUnknown4, UString("Queued Improvements"));
            }
        }
        if (result != keseOK)
            goto loaded;
        result = file.Read(count);
        if (result != keseOK)
            goto loaded;
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(id);
            if (result == keseOK)
                mUnknown8b8.push_back(id);
        }
        if (result != keseOK)
            goto loaded;
        count = 0;
        result = file.Read(count);
        if (result != keseOK)
            goto loaded;
        mHerds.resize(count, NULL);
        for (i = 0; i < count && result == keseOK; i++) {
            mHerds[i] = new EEHerd;
            result = mHerds[i]->FUN_0049e277(major, minor, file);
        }
        if (result != keseOK)
            goto loaded;
        result = file.Read(rows);
        if (result != keseOK)
            goto loaded;
        result = file.Read(columns);
        for (i = 0; i < (U32)rows; i++)
            for (count = 0; count < (U32)columns && result == keseOK; count++)
                result = file.Read(mUnknownab8[i][count]);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknowna30);
        if (result != keseOK)
            goto loaded;
        result = mEvents.FUN_0055f047(major, minor, file);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknowna3c);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknowna40);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknownb44);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknownb45);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknownb46);
        if (result != keseOK)
            goto loaded;
        result = file.Read(mUnknownb47);
        if (result != keseOK)
            goto loaded;
        count = 0;
        result = file.Read(count);
        if (result != keseOK)
            goto loaded;
        mUnknown7bc.resize(count, NULL);
        for (i = 0; i < count && result == keseOK; i++) {
            mUnknown7bc[i] = new EEWUnitsOffMapInfo;
            result = mUnknown7bc[i]->FUN_00553b72(major, minor, file);
        }
        if (result != keseOK)
            goto loaded;
        count = 0;
        result = file.Read(count);
        if (result != keseOK)
            goto loaded;
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(id);
            if (result == keseOK)
                mUnknown90c.push_back(id);
        }
#ifdef PORT
        if (IsConquestFile(major, minor)) {
            if (result == keseOK)
                result = file.Read(mConquestae8);
            for (i = 0; i < 5 && result == keseOK; i++)
                result = file.Read(mConquestb50[i]);
            for (i = 0; i < 5 && result == keseOK; i++)
                result = file.Read(mConquestb64[i]);
            if (result == keseOK)
                result = file.Read(mConquestb78);
            if (result == keseOK)
                result = file.Read(mConquestaec);
        }
#endif
    loaded:
        if (major == 0 && minor < 226) {
            mUnknown8f8.LetGo();
            mUnknown8f8.mItems.clear();
        }
    }
done:
    return result;
}

S32 EEPlayer::FUN_0055fd9b(U32 major, U32 minor)
{
    S32 result = keseOK;
    std::vector<U32> improvements;
    std::vector<S32> unused;
    std::map<U32, EEQueuedImprovement>::iterator at;
    EEUnit *unit;
    U32 i;
    S32 j;

    mUnknown468.FUN_00521d1a(this, major, minor);
    RTSPlayer::FUN_0055fd9b(major, minor);
    for (i = 0; i < mPatrolGroups.size(); i++)
        mPatrolGroups[i]->FUN_00552ae1(major, minor);
    for (j = 0; j < kAirTrafficKinds; j++)
        result = mAirTrafficControls[j]->FUN_00543b3a(major, minor);
    mUnknown8c8.clear();
    if (mPlayerNumber >= 1)
        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mComplexUnit != NULL)
                FUN_00554f11(unit->mComplexUnit);
    if (!mUnknown468.FUN_00521b09() && mUnknown468.FUN_004aab0a() > 0)
        result = FUN_00667a8a(true);
    for (i = 0; i < mUnknown8b8.size(); i++) {
        unit = EEWorld::DAT_00918300.GetUnit(mUnknown8b8[i]);
        if (unit != NULL && unit->mLink != NULL)
            mUnknown8a4.Add(unit->mComplexUnit);
    }
    mUnknown8b8.clear();
    for (i = 0; i < mUnknown90c.size(); i++) {
        unit = EEWorld::DAT_00918300.GetUnit(mUnknown90c[i]);
        if (unit != NULL && unit->mLink != NULL)
            mUnknown8f8.Add(unit->mComplexUnit);
    }
    mUnknown90c.clear();
    FUN_005554fb();
    if (result == keseOK)
        mSelection->FUN_005f6f62(major, minor);
    for (j = 0; j < kSavedGroupCount; j++)
        mSavedGroups[j]->FUN_005f6f62(major, minor);
    for (i = 0; i < mHerds.size(); i++)
        mHerds[i]->FUN_0049e6df(major, minor);
    FUN_00556d0d();
    result = mEvents.FUN_0055f396(this, major, minor);
    for (at = mQueuedImprovements.begin(); at != mQueuedImprovements.end();) {
        improvements.clear();
        improvements = (*at).second.mUnknown4;
        (*at).second.mUnknown4.clear();
        for (i = 0; i < improvements.size(); i++)
            FUN_005544d8((*at).first, improvements[i], false, true);
        if ((*at).second.mUnknown4.size() > 0)
            ++at;
        else
            at = mQueuedImprovements.erase(at);
    }
    mPredictedSelection->FUN_005f92ff(mSelection);
    mTechTree->FUN_004019a1(1053)->mUnknown1d = mUnknownb18 == 0;
#ifdef PORT
    GetSmallCenter()->mUnknown1d = mUnknownb18 > 0;
#else
    mTechTree->FUN_004019a1(1028)->mUnknown1d = mUnknownb18 > 0;
#endif
    for (j = mTowns.size() - 1; j >= 0; j--)
        if (mTowns[j] != NULL && mTowns[j]->GetPatrolGroup() == NULL)
            mTowns[j]->FUN_004a7054();
    if (major == 0 && minor < 215) {
        for (unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mTileX == kOffTheMap)
                FUN_00554b86(unit);
    } else
        for (j = mUnknown7bc.size() - 1; j >= 0; j--) {
            mUnknown7bc[j]->FUN_00553bd8(major, minor);

            EEWUnitsOffMapInfo *info = mUnknown7bc[j];

            if (info->mUnit == NULL) {
                mUnknown7bc.erase(mUnknown7bc.begin() + j);
                delete info;
            }
        }
    FUN_0055cc03();
    return result;
}

void EEPlayer::FUN_0055a781(bool unknown1)
{
    std::vector<S32> objects;
    std::vector<S32> ids;
    S32 start = mTechTree->GetStartEpoch();
    S32 end = mTechTree->GetEndEpoch();
    FSMemoryFile file;
    U32 i;

    mTechTree->FUN_005bbad8(&ids);
    for (i = 0; i < ids.size(); i++) {
        EETechTreeNode *technology = mTechTree->FUN_004019a1(ids[i]);

        if (technology != NULL && technology->mUnknown1f == true)
            objects.push_back(technology->GetMadeObject());
    }
    mTechTree->FUN_005bc632(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, file);
    EEWorld::DAT_00918300.FUN_00530d4b();
    FUN_0055a736();
    FUN_0055a912();
    file.SetPosition(0, 0, false);
    if (mTechTree->FUN_005bc1f2(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, file) == keseOK) {
        mTechTree->FUN_005bc8f6(start, end);
        mTechTree->FUN_005bc173(true, !unknown1);
    }
    for (i = 0; i < objects.size(); i++)
        FUN_0055c0a2(objects.begin()[i]);
}

void EEPlayer::FUN_0055a912()
{
    for (U32 i = 0; i < kUnitClassCount; i++) {
        EEUnitClassUpgrade *upgrade = *(mUpgrades.begin() + i);

        if (upgrade != NULL) {
            S32 flightTime = upgrade->mFlightTime;
            S32 hitPoints = upgrade->mHitPoints;
            S32 areaEffect = upgrade->mField_2f0[0];

            upgrade->FUN_00627942();
            if (hitPoints != upgrade->mHitPoints || flightTime != upgrade->mFlightTime
                || areaEffect != upgrade->mField_2f0[0])
                for (EEUnit *unit = (EEUnit *)mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
                    if (unit->mClass->GetIndex() == upgrade->GetUnitClass()->GetIndex()) {
                        EEComplexUnit *complexUnit = unit->mComplexUnit;

                        if (hitPoints != upgrade->mHitPoints
                            && (complexUnit == NULL || complexUnit->mUnknown340 == true)) {
                            S32 now = (S32)URoundUp((KEPT)unit->mHitPoints / hitPoints * upgrade->mHitPoints);

                            if (now > 0)
                                unit->FUN_00616f30(now);
                        }
                        if (complexUnit != NULL) {
                            if (flightTime != upgrade->mFlightTime) {
                                S32 now = (S32)URoundUp((KEPT)complexUnit->mFlightTime / flightTime * upgrade->mFlightTime);

                                if (now > 0 && complexUnit->mFlightTime != now)
                                    complexUnit->mFlightTime = now;
                            }
                            if (areaEffect != upgrade->mField_2f0[0])
                                complexUnit->FUN_005f17af();
                        }
                    }
        }
    }
    mUnknown468.FUN_00521c9c(mUnknown468.FUN_00672f8e(), mPlayerNumber, false);
}

S32 EEPlayer::FUN_0055fdc0(U32 major, U32 minor, FSFile &file)
{
    S32 result = keseOK;
    std::map<U32, EEQueuedImprovement>::iterator at;
    std::vector<S32> unused;
    std::vector<EEComplexUnit *>::iterator unit;
    U32 i;
    U32 count;
    U32 value;
    U32 slots;
    U32 id;
    S32 j;

    for (i = 0; i < 10 && result == keseOK; i++)
        result = file.Write(mUnknowna44[i]);
    count = 0;
    for (i = 0; i < mUpgrades.size(); i++)
        if (mUpgrades[i] != NULL)
            count++;
    file.Write(count);
    slots = 16;
    result = file.Write(slots);
    if (result == keseOK)
        for (count = 0; count < mUpgrades.size() && result == keseOK; count++)
            if (mUpgrades[count] != NULL) {
                result = file.Write(count);
                if (result == keseOK)
                    result = mUpgrades[count]->FUN_00627e8f(major, minor, file);
            }
    RTSPlayer::FUN_0055fdc0(major, minor, file);
    value = EEUnitGoal::DAT_009424d8;
    result = file.Write(value);
    if (result == keseOK) {
        bool isThere = mTechTree != NULL;

        result = file.Write(isThere);
        if (result == keseOK) {
            if (mTechTree != NULL)
                result = mTechTree->FUN_005bc632(major, minor, file);
            if (result == keseOK) {
                result = file.Write(mUnknownb0c);
                if (result == keseOK) {
                    count = 7;
                    result = file.Write(count);
                    if (result == keseOK) {
                        if (count > 0)
                            for (i = 0; i < count && result == keseOK; i++)
                                result = file.Write(mResources[i]);
                        if (result == keseOK) {
                            count = 0;
                            for (j = mPatrolGroups.size() - 1; j >= 0; j--)
                                if (mPatrolGroups[j] != NULL && !mPatrolGroups[j]->mUnknown1d)
                                    count++;
                            result = file.Write(count);
                            if (result == keseOK && count > 0)
                                for (j = mPatrolGroups.size() - 1; j >= 0 && result == keseOK; j--)
                                    if (mPatrolGroups[j] != NULL && !mPatrolGroups[j]->mUnknown1d)
                                        result = mPatrolGroups[j]->FUN_00552bd3(major, minor, file);
                        }
                    }
                }
            }
        }
    }
    mStatistics.FUN_0055df33(major, minor, file);
    file.Write(mUnknownb10);
    file.Write(mUnknownb14);
    for (count = 0; count < kPlayerCount; count++) {
        file.Write(mIsEnemy[count]);
        file.Write(mUnknownb2c[count]);
    }
    count = kAirTrafficKinds;
    result = file.Write(count);
    if (result != keseOK)
        goto done;
    for (i = 0; i < kAirTrafficKinds && result == keseOK; i++)
        result = mAirTrafficControls[i]->FUN_00543cf3(major, minor, file);
    if (result != keseOK)
        goto done;
    result = mSelection->FUN_005f6fea(major, minor, file);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknowna28);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknownb18);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknownb3f);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknown9e0);
    if (result != keseOK)
        goto done;
    result = mUnknown468.FUN_00521df2(file);
    if (result != keseOK)
        goto done;
    for (i = 0; i < kSavedGroupCount; i++)
        if (result == keseOK)
            result = mSavedGroups[i]->FUN_005f6fea(major, minor, file);
    if (result != keseOK)
        goto done;
    result = mUnknown7ac.Save(file);
    if (result != keseOK)
        goto done;
    value = mQueuedImprovements.size();
    result = file.Write(value);
    if (result != keseOK)
        goto done;
    for (at = mQueuedImprovements.begin(); at != mQueuedImprovements.end(); ++at) {
        result = file.Write((*at).first);
        if (result == keseOK) {
            result = file.Write((*at).second.mUnknown0);
            if (result == keseOK)
                result = FUN_0047bce4(file, (*at).second.mUnknown4, UString("Queued Improvements"));
        }
    }
    if (result != keseOK)
        goto done;
    value = mUnknown8a4.mItems.size();
    result = file.Write(value);
    if (result != keseOK)
        goto done;
    for (unit = mUnknown8a4.mItems.begin(); unit != mUnknown8a4.mItems.end(); ++unit) {
        i = (*unit)->GetUnitID();
        result = file.Write(i);
    }
    if (result != keseOK)
        goto done;
    count = mHerds.size();
    result = file.Write(count);
    if (result != keseOK)
        goto done;
    for (i = 0; i < count && result == keseOK; i++)
        result = mHerds[i]->FUN_0049ebf2(major, minor, file);
    if (result != keseOK)
        goto done;
    value = 2;
    result = file.Write(value);
    if (result != keseOK)
        goto done;
    value = 5;
    result = file.Write(value);
    for (j = 0; j < 2; j++)
        for (count = 0; count < 5 && result == keseOK; count++)
            result = file.Write(mUnknownab8[j][count]);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknowna30);
    if (result != keseOK)
        goto done;
    result = mEvents.FUN_0055f42e(major, minor, file);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknowna3c);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknowna40);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknownb44);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknownb45);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknownb46);
    if (result != keseOK)
        goto done;
    result = file.Write(mUnknownb47);
    if (result != keseOK)
        goto done;
    count = mUnknown7bc.size();
    result = file.Write(count);
    if (result != keseOK)
        goto done;
    for (i = 0; i < count && result == keseOK; i++)
        result = mUnknown7bc[i]->FUN_00553bfe(major, minor, file);
    if (result != keseOK)
        goto done;
    count = mUnknown8f8.mItems.size();
    result = file.Write(count);
    if (result != keseOK)
        goto done;
    for (unit = mUnknown8f8.mItems.begin(); unit != mUnknown8f8.mItems.end() && result == keseOK; ++unit) {
        id = (*unit)->GetUnitID();
        result = file.Write(id);
    }
#ifdef PORT
    if (IsConquestFile(major, minor)) {
        if (result == keseOK)
            result = file.Write(mConquestae8);
        for (i = 0; i < 5 && result == keseOK; i++)
            result = file.Write(mConquestb50[i]);
        for (i = 0; i < 5 && result == keseOK; i++)
            result = file.Write(mConquestb64[i]);
        if (result == keseOK)
            result = file.Write(mConquestb78);
        if (result == keseOK)
            result = file.Write(mConquestaec);
    }
#endif
done:
    return result;
}

S32 EEPlayer::FUN_0055b25c(RTSUnit *saved, U32 major, U32 minor, FSFile &file)
{
    EEUnit *unit = (EEUnit *)saved;
    bool isThere = true;
    EEUnitClass *unitClass = unit->mClass;
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    bool isComplex;
    U32 index = unitClass->GetIndex();
    S32 result = file.Write(index);

    if (result == keseOK) {
        isThere = unitClass->GetIndex() != 223;
        result = file.Write(isThere);
        if (isThere) {
            isComplex = complexUnit != NULL;
            result = file.Write(isComplex);
            if (result == keseOK)
                result = unit->FUN_00628e8e(major, minor, file);
        }
    }
    return result;
}

void EEPlayer::FUN_0055c567(EEComplexUnit *unit)
{
    if (unit->mUnknown341)
        unit->mUnknown341 = false;
    if (unit->mGoalQueues[0].mGoals.size() <= 1 && unit->mCitizenBuildQueue.size() == 0 && unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005f6e9e(unit);
}

void EEPlayer::FUN_0055c631()
{
    S32 i;
    SPEND(2, mUnknown894.size());
    for (i = mUnknown894.size() - 1; i >= 0; i--)
        if (!mUnknown894[i]->mUnknown33b) {
            EETown *town = mUnknown894[i]->FUN_005ecb95();

            if (!(town != NULL && town->GetPatrolGroup() != NULL))
                continue;
            EEComplexUnit *point = town->GetPatrolGroup()->FUN_005526e3(mUnknown894[i]->GetTileX(), mUnknown894[i]->GetTileY());

            if (point != NULL) {
                EEPPatrolGroup *patrol = point->mUnknown1c4;

                if (patrol != NULL) {
                    EEActiveGroup *group = new EEActiveGroup(this);

                    group->FUN_005f62fd(mUnknown894[i]);
                    AddActiveGroup(group);
                    group->FUN_005dee09();

                    EEUGPatrol *goal = new EEUGPatrol(patrol, point, true);

                    group->FUN_004c00c2();
                    group->FUN_005dd436(goal, false);
                    group->mUnknown6c = 8013;
                    group->FUN_005dd463();
                }
            }
        }
    FUN_00555c9f();
}

// These do nothing for a person: EEComputerPlayer has them. Where the original
// has them isn't known, as the linker keeps one empty function for all.
void EEPlayer::FUN_0043033e(EEPlayer *, bool)
{
}

void EEPlayer::FUN_004306e8()
{
}

void EEPlayer::FUN_0043d2fd(S32)
{
}

void EEPlayer::FUN_0043d724(EEPlayer *, const U2DPoint<S32> &)
{
}

void EEPlayer::FUN_0043f8e7(S32)
{
}

// (its path isn't known: here, as only EEPlayer has it)
class EEPSuggestRecomputeAllAreaEffects : public EEUUUnitFunctor {
public:
    virtual void FUN_0055c02a(EEComplexUnit *unit) { unit->mUnknowne4.FUN_00664f22(); }
};

void EEPlayer::FUN_0055c00e()
{
    EEPSuggestRecomputeAllAreaEffects functor;
    FUN_00630944(this, &functor, false);
}

// What stands where a new building is goes: to the first of its waypoints that
// is outside, or to the tiles around the building. As in EECCVolcano's
// FUN_004ad368, a unit without a waypoint is moved to every free tile in turn.
void EEPlayer::FUN_0055b4ad(EEUnit *building)
{
    GE3DPoint location;
    GE3DPoint waypoint;
    std::vector<EEComplexUnit *> units;
    GE2DPoint point;
    GERectangle area;
    std::vector<U2DPoint<S32> > tiles;
    GETransformation there(false);
    S32 left = building->mTileX;
    S32 top = building->mTileY;
    EEUnitClass *unitClass = building->mClass;
    S32 size = unitClass->mField_194;
    S32 index = unitClass->mIndex;
    float distance;

#ifdef PORT
    if (index == 826)                           // a robotic farm
        return;
#endif
    if (DAT_00917570.FUN_004a7618(index, 76))
        return;
    S32 right = left + size - 1;
    area.SetBottom((KEPT)(top + size - 1));
    area.SetTop((KEPT)top);
    area.SetLeft((KEPT)left);
    area.SetRight((KEPT)right);
    FUN_0063617e(area, units);
    U32 count = units.size();
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = units[i]->mComplexUnit;
        if (unit == NULL || unit == building || !FUN_0062a829(building, unit))
            continue;
        bool isMoved = false;
        if (unit->GetWaypointCount() > 0)
            while (unit->FUN_005edcf4() == 0) {
                if (unit->FUN_005ec49b(waypoint, distance) != 0)
                    continue;
                point.SetX(waypoint.GetX());
                point.SetY(waypoint.GetY());
                if (!area.Contains(point)) {
                    there = unit->GetLocation();
                    there.SetPosition(waypoint);
                    unit->FUN_005f043b(there, true);
                    isMoved = true;
                    break;
                }
            }
        if (isMoved)
            continue;
        FUN_00630de5(false, left, top, size, tiles, false);
        std::sort(tiles.begin(), tiles.end(), Nearer_004ae039(right, top));
        U32 tileCount = tiles.size();
        for (U32 j = 0; j < tileCount; j++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tiles[j].GetX(), tiles[j].GetY());
            if (tile != NULL && tile->mFirstUnit == NULL && FUN_0062c7c8(tiles[j], unit)) {
                there = unit->GetLocation();
                there.GetPosition(location);
                location.SetX(tiles[j].GetX() + 0.5f);
                location.SetY(tiles[j].GetY() + 0.5f);
                if (EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(tiles[j].GetX(), tiles[j].GetY()))
                    location.SetZ(EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(location.GetX(), location.GetY()));
                there.SetX(location.GetX());
                there.SetY(location.GetY());
                there.SetZ(location.GetZ());
                unit->FUN_005f043b(there, true);
                unit->FUN_005e9770();
                unit->FUN_005efcf0(kStateIdle);
                unit->mClass->FUN_0061ad41(unit);
#ifdef PORT
                if (IsFixed(kFixUnitsMakeWayToTheNearestTile))
                    break;
#endif
            }
        }
    }
}

void EEPlayer::FUN_0055bcea(U32 state)
{
    GEColor color(1.0f, 1.0f, 1.0f);
    UWideString text;
    UWideString format;
    UWideString title;
    UWideString name;

    if (state == 1) {
        if (mUnknowna30 != 1) {
            gResource->GetString(0x7c47, format);
            gResource->GetString(0x7c45, title);
            if (this != EEWorld::DAT_00918300.GetOwnPlayer()) {
                if (Slot74())
                    sprintf(text, (const char *)format, (const char *)mName);
                else {
                    sprintf(name, "%s - (%s)", (const char *)mUnknown468.mName, (const char *)mName);
                    sprintf(text, (const char *)format, (const char *)name);
                }
                gUserInterfaceThread->FUN_00661e91(color, title, text, DAT_00917bb0.mRows[25].field_10 * 2, 0);
            }
        }
    } else if (state == 2) {
        if (mUnknowna30 != 2) {
            gResource->GetString(0x7c46, format);
            gResource->GetString(0x7c45, title);
            if (this != EEWorld::DAT_00918300.GetOwnPlayer()) {
                if (Slot74())
                    sprintf(text, (const char *)format, (const char *)mName);
                else {
                    sprintf(name, "%s - (%s)", (const char *)mUnknown468.mName, (const char *)mName);
                    sprintf(text, (const char *)format, (const char *)name);
                }
                gUserInterfaceThread->FUN_00661e91(color, title, text, DAT_00917bb0.mRows[25].field_10 * 2, 0);
            }
        }
    }
    mUnknowna30 = state;
}

void EEPlayer::FUN_0055cd08(U32 unitClass)
{
    if (mUpgrades[unitClass]->GetClassReferenceCount() == 0) {
        UString *text = new UString;
        sprintf(*text, "The unit %s BUTTONS might not have been preloaded for player %d - have a programmer verify this.\n",
                (const char *)EEUnitClass::FUN_005e7c16(unitClass)->mName, mPlayerNumber);
        mUnknown814.push_back(*text);
        delete text;
    }
}

void EEPlayer::FUN_0055cd84(U32 unitClass)
{
    if (mUpgrades[unitClass]->GetReferenceCount() == 0) {
        UString *text = new UString;
        sprintf(*text, "The unit %s might not have been preloaded for player %d - have a programmer verify this.\n",
                (const char *)EEUnitClass::FUN_005e7c16(unitClass)->mName, mPlayerNumber);
        mUnknown814.push_back(*text);
        delete text;
    }
}

// for the computer's players only
void EEPlayer::FUN_0043f4ed(EEComplexUnit *)
{
}

bool EEPlayer::FUN_0043fee3(EEComplexUnit *)
{
    return false;
}
