#include "EECPExplorationManager.h"

#include "EEAIContinentManager.h"
#include "EECPCombatManager.h"
#include "EECPPersonnel.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EESavedList.h"
#include "EETechTree.h"
#include "EEUGExplore.h"
#include "EEUnitBehavior.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitClassRows.h"
#include "UnitAIWords.h"

#include <algorithm>
#include <map>

const U32 kScoutsPause = 30000;         // ms from an update to the next
const U32 kExplores = 290001;           // EEComplexUnit::mUnknown324
const S32 kTechScoutShips = 2023;       // our names: dbtechtree.id, what the scouts at sea wait for,
const S32 kTechScoutPlanes = 10008;     // and those in the air

EECPExplorationManager::EECPExplorationManager(EEComputerPlayer *player)
{
    mPlayer = player;
    mUnknown2c = false;
    mNextUpdate = 0;
    mIsActive = false;
}

EECPExplorationManager::~EECPExplorationManager()
{
    for (U32 i = 0; i < mRequests.size(); i++) {
        EECPPersonnelRequest *request = mRequests[i];

        if (request != NULL) {
            mPlayer->mCombatManager->GetPersonnel()->FUN_00482908(request->mNumber);
            request->Dereference();
        }
    }
}

void EECPExplorationManager::FUN_0047ac74(S32 where)
{
    std::map<U32, std::vector<U32> *> buildable;
    std::map<U32, std::vector<U32> *>::iterator at;
    std::vector<U32> classes;
    std::vector<U32> units;
    U32 fastest;
    float speed = 0.0f;
    U16 area = 0;
    mPlayer->FUN_00430205(buildable, EEAIFOAcceptableComputerPlayerExplorerUnitScreener(mPlayer));
    if (buildable.size() > 0) {
        for (at = buildable.begin(); at != buildable.end(); ++at) {
            std::vector<U32> &some = *(*at).second;

            if (some.size() > 0)
                for (U32 i = 0; i < some.size(); i++) {
                    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[some[i]];

                    if (unitClass != NULL && unitClass->mClassType != kClassNavalCitizen) {
                        switch (where) {
                        case kInAir:
                            if ((unitClass->mTerrain & kUnitInAir) != 0) {
                                KEPT theSpeed = mPlayer->mUpgrades[unitClass->mIndex]->mSpeed;

                                if (theSpeed > speed) {
                                    speed = theSpeed;
                                    fastest = some[i];
                                }
                            }
                            break;
                        case kAtSea:
                            if ((unitClass->mTerrain & kUnitOnWater) != 0) {
                                KEPT theSpeed = mPlayer->mUpgrades[unitClass->mIndex]->mSpeed;

                                if (theSpeed > speed) {
                                    speed = theSpeed;
                                    fastest = some[i];
                                }
                            }
                            area = DAT_00917bc8.FUN_00425db0(2);
                            break;
#ifdef PORT
                        case kInSpace:
                            if ((unitClass->mTerrain & kUnitInSpace) != 0 && mPlayer->mUpgrades[unitClass->mIndex]->mSpeed > speed) {
                                speed = mPlayer->mUpgrades[unitClass->mIndex]->mSpeed;
                                fastest = some[i];
                            }
                            area = DAT_00917bc8.FUN_00425db0(kContinentSpace);
                            break;
#endif
                        case kOnLand:
#ifdef PORT
                            if ((unitClass->mTerrain & kUnitInSpace) != 0)
                                break;
#endif
                            if ((unitClass->mTerrain & (kUnitInAir | kUnitOnWater)) == 0) {
                                KEPT theSpeed = mPlayer->mUpgrades[unitClass->mIndex]->mSpeed;

                                if (theSpeed > speed) {
                                    speed = theSpeed;
                                    fastest = some[i];
                                }
                            }
                            break;
                        }
                    }
                }
        }
        if (speed > 0.0f) {
            classes.clear();
            classes.push_back(fastest);
            mRequests.push_back(mPlayer->mCombatManager->GetPersonnel()->FUN_00482f68(classes, units, area));
        }
    }
    for (at = buildable.begin(); at != buildable.end(); ++at)
        delete (*at).second;
}

bool EECPExplorationManager::FUN_0047af54(U32 unit)
{
    return std::find(mScouts.begin(), mScouts.end(), unit) != mScouts.end();
}

S32 EECPExplorationManager::FUN_0047afa9(U32 major, U32 minor, FSFile &file)
{
    U32 count;
    U32 number;
    U32 unused;
    S32 result = FUN_0047bc46(file, mScouts, UString("AI"));

    if (result == keseOK) {
        if (major <= 0 && minor <= 32)
            result = file.Read(unused);
        if (result == keseOK) {
            result = file.Read(mUnknown2c);
            if (result == keseOK) {
                result = file.Read(mIsActive);
                if (result == keseOK) {
                    count = 0;
                    result = file.Read(count);
                    mRequests.resize(count, NULL);
                    for (U32 i = 0; i < count; i++) {
                        number = 0;
                        result = file.Read(number);
                        mRequests[i] = (EECPPersonnelRequest *)number;
                    }
                }
            }
        }
    }
    return result;
}

void EECPExplorationManager::FUN_0047b072(std::vector<EEReplacedUnit> &units)
{
    for (S32 i = units.size() - 1; i >= 0; i--)
        if (units[i].mFrom->mPlayer == mPlayer || units[i].mTo->mPlayer == mPlayer) {
            std::vector<U32>::iterator at;

            at = std::find(mScouts.begin(), mScouts.end(), units[i].mFrom->GetUnitID());

            if (at != mScouts.end())
                *at = units[i].mTo->mUnitID;
        }
}

S32 EECPExplorationManager::FUN_0047b157(U32, U32)
{
    for (S32 i = mRequests.size() - 1; i >= 0; i--) {
        EECPPersonnelRequest *request = mPlayer->mCombatManager->GetPersonnel()->FUN_004612ef((U32)mRequests[i]);

        if (request != NULL) {
            request->Reference();
            mRequests[i] = request;
        } else {
            mRequests.erase(mRequests.begin() + i);
        }
    }
    for (S32 j = mScouts.size() - 1; j >= 0; j--) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(mScouts[j]));

        if (unit != NULL)
            unit->SetUnknown324(kExplores);
    }
    return keseOK;
}

S32 EECPExplorationManager::FUN_0047b257(U32, U32, FSFile &file)
{
    U32 count = 0;
    S32 number;
    S32 result = FUN_0047bce4(file, mScouts, UString("AI"));

    if (result == keseOK) {
        result = file.Write(mUnknown2c);
        if (result == keseOK) {
            result = file.Write(mIsActive);
            if (result == keseOK) {
                count = mRequests.size();
                result = file.Write(count);
                for (U32 i = 0; i < count; i++) {
                    number = mRequests[i]->mNumber;
                    result = file.Write(number);
                }
            }
        }
    }
    return result;
}

void EECPExplorationManager::FUN_0047b2f9(EEComplexUnit *unit, bool isKilled)
{
    if (unit != NULL
        && (!isKilled || gPhysicsThread == NULL || gPhysicsThread->FUN_00473b85() == 0
            || gPhysicsThread->FUN_00546478(unit) != 1)) {
        std::vector<U32>::iterator at = std::find(mScouts.begin(), mScouts.end(), unit->GetUnitID());

        if (at != mScouts.end())
            mScouts.erase(at);
    }
}

// (our name) What isn't on land
#ifdef PORT
#define EXCEPT_SPACE | kUnitInSpace
#else
#define EXCEPT_SPACE
#endif

void EECPExplorationManager::FUN_0047b395(U32 time)
{
    bool isResearched = false;
    bool isObsolete = false;
    bool isObsoleteInEditor = false;
    U32 onLand = 0;
    U32 atSea = 0;
    U32 inAir = 0;
    U32 wanted;
    S32 i;

    if (mPlayer->mExplores && mNextUpdate <= time && mIsActive && !mPlayer->mUnknown465) {
        wanted = mPlayer->mLandExplorers;
        if (wanted > 0) {
            for (i = mScouts.size() - 1; i >= 0; i--) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mScouts[i]);

                if (unit != NULL) {
                    if ((unit->mClass->mTerrain & (kUnitInAir | kUnitOnWater EXCEPT_SPACE)) == 0
                        && unit->mClass->mEpoch >= mPlayer->mTechTree->GetCurrentEpoch() - 1)
                        onLand++;
                } else {
                    mScouts.erase(mScouts.begin() + i);
                }
            }
            for (i = mRequests.size() - 1; i >= 0; i--) {
                EECPPersonnelRequest *request = mRequests[i];

                if (request != NULL) {
                    if (!request->FUN_00444767()) {
                        if ((EEUnitClass::DAT_009418a0[request->mUnits[0].mUnitClass]->mTerrain & kUnitOnWater) == 0
                            && (EEUnitClass::DAT_009418a0[request->mUnits[0].mUnitClass]->mTerrain & (kUnitInAir EXCEPT_SPACE)) == 0)
                            onLand++;
                        continue;
                    }
                    request->Dereference();
                }
                mRequests.erase(mRequests.begin() + i);
            }
            if (onLand < wanted)
                FUN_0047ac74(kOnLand);
        }
        wanted = mPlayer->mSeaExplorers;
        mPlayer->mTechTree->GetTechIDState(kTechScoutShips, isResearched, isObsolete, isObsoleteInEditor);
        if (wanted > 0 && isResearched && !isObsolete && DAT_00917bc8.mWaterTileCount > 0) {
            for (i = mScouts.size() - 1; i >= 0; i--) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mScouts[i]);

                if (unit != NULL) {
                    if ((unit->mClass->mTerrain & kUnitOnWater) != 0
                        && unit->mClass->mEpoch >= mPlayer->mTechTree->GetCurrentEpoch() - 1)
                        atSea++;
                } else {
                    mScouts.erase(mScouts.begin() + i);
                }
            }
            for (i = mRequests.size() - 1; i >= 0; i--) {
                EECPPersonnelRequest *request = mRequests[i];

                if (request != NULL) {
                    if (!request->FUN_00444767()) {
                        if ((EEUnitClass::DAT_009418a0[request->mUnits[0].mUnitClass]->mTerrain & kUnitOnWater) != 0)
                            atSea++;
                        continue;
                    }
                    request->Dereference();
                }
                mRequests.erase(mRequests.begin() + i);
            }
            if (atSea < wanted)
                FUN_0047ac74(kAtSea);
        }
#ifdef PORT
        // as many in space as at sea
        if (IsConquest() && DAT_00917bc8.mSpaceTileCount > 0) {
            U32 inSpace = 0;

            mPlayer->mTechTree->GetTechIDState(EEUnitClass::GetTechOf(kSpaceDock), isResearched, isObsolete, isObsoleteInEditor);
            if (isResearched && !isObsolete) {
                for (i = 0; i < (S32)mScouts.size(); i++) {
                    EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mScouts[i]);

                    inSpace += unit != NULL && (unit->mClass->mTerrain & kUnitInSpace) != 0
                               && unit->mClass->mEpoch >= mPlayer->mTechTree->GetCurrentEpoch() - 1;
                }
                for (i = 0; i < (S32)mRequests.size(); i++)
                    inSpace += mRequests[i] != NULL && !mRequests[i]->FUN_00444767()
                               && (EEUnitClass::DAT_009418a0[mRequests[i]->mUnits[0].mUnitClass]->mTerrain & kUnitInSpace) != 0;
                if (inSpace < mPlayer->mSeaExplorers)
                    FUN_0047ac74(kInSpace);
            }
        }
#endif
        wanted = mPlayer->mHasAttacked ? mPlayer->mAirExplorers : 0;
        mPlayer->mTechTree->GetTechIDState(kTechScoutPlanes, isResearched, isObsolete, isObsoleteInEditor);
        if (wanted > 0 && isResearched && !isObsolete) {
            for (i = mScouts.size() - 1; i >= 0; i--) {
                EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mScouts[i]);

                if (unit != NULL && (unit->mClass->mTerrain & kUnitInAir) != 0
                    && unit->mClass->mEpoch >= mPlayer->mTechTree->GetCurrentEpoch() - 1)
                    inAir++;
            }
            for (i = mRequests.size() - 1; i >= 0; i--) {
                EECPPersonnelRequest *request = mRequests[i];

                if (request != NULL) {
                    if (!request->FUN_00444767()) {
                        if ((EEUnitClass::DAT_009418a0[request->mUnits[0].mUnitClass]->mTerrain & kUnitInAir) != 0)
                            inAir++;
                        continue;
                    }
                    request->Dereference();
                }
                mRequests.erase(mRequests.begin() + i);
            }
            if (inAir < wanted)
                FUN_0047ac74(kInAir);
        }
        for (i = mRequests.size() - 1; i >= 0; i--) {
            EECPPersonnelRequest *request = mRequests[i];

            if (request != NULL) {
                if (!request->FUN_00444767()) {
                    if (request->mPart == 1.0f) {
                        EEComplexUnit *unit = request->FUN_00444760();

#ifdef PORT
                        if (unit == NULL) {     // it's gone again: another is asked for the next time
                            mPlayer->mCombatManager->GetPersonnel()->FUN_00482908(request->mNumber);
                            request->Dereference();
                            mRequests.erase(mRequests.begin() + i);
                            continue;
                        }
#endif
                        // an old one goes back to the others
                        if (unit != NULL)
                            for (U32 j = 0; j < mScouts.size(); j++) {
                                EEComplexUnit *old = (EEComplexUnit *)EEWorld::DAT_00918300.GetUnit(mScouts[j]);

                                if (old != NULL && old->mClass->mEpoch < mPlayer->mTechTree->GetCurrentEpoch() - 1) {
                                    old->FUN_005eae25(0);
                                    old->FUN_005efcf0((old->mClass->mTerrain & kUnitInAir) != 0 ? kStateCircle
                                                                                                 : kStateIdle);
                                    old->mClass->FUN_0061ad41(old);
                                    old->SetBehavior(old->mClass->GetBehavior());
                                    mPlayer->mCombatManager->GetPersonnel()->FUN_00483a4d(old);
                                    mScouts.erase(mScouts.begin() + j);
                                    break;
                                }
                            }
                        mScouts.push_back(unit->GetUnitID());
                        request->FUN_00482028();
                        unit->SetUnknown324(kExplores);
                        mPlayer->mCombatManager->GetPersonnel()->FUN_00482908(request->mNumber);
                        request->Dereference();
                        mRequests.erase(mRequests.begin() + i);
                    }
                    continue;
                }
                request->Dereference();
            }
            mRequests.erase(mRequests.begin() + i);
        }
        for (i = mScouts.size() - 1; i >= 0; i--)
            if (mScouts[i] != 0 && EEWorld::DAT_00918300.GetUnit(mScouts[i]) != NULL) {
                EEComplexUnit *unit = (EEComplexUnit *)EEWorld::DAT_00918300.GetUnit(mScouts[i]);

                if (unit->mHitPoints > 0 && unit->mCurrentGoal == NULL
                    && (unit->mUnknown1d8 == NULL || unit->mClass->mField_344 != 0)) {
                    if (mPlayer->mDifficulty == 0)
                        unit->SetBehavior(EEUnitBehavior::DAT_008d2040[0]);
                    else if (mPlayer->mDifficulty == 2)
                        unit->SetBehavior(EEUnitBehavior::DAT_008d2040[3]);
                    unit->FUN_005eae25(0);
                    unit->FUN_005f05bd(new EEUGExplore(false), false, 0);
                    unit->FUN_005efcf0(kStateFindUnexploredArea);
                    unit->mClass->FUN_0061ad41(unit);
                }
            } else {
                mScouts.erase(mScouts.begin() + i);
            }
        mNextUpdate = time + kScoutsPause;
    }
}
