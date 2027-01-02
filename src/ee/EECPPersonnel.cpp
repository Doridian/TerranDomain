#include "EECPPersonnel.h"

#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "../lle/URandom.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EECPAttackCommander.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatManager.h"
#include "EECPUMGatherUnitsScreenBase.h"
#include "EECPUnitManager.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EEShuffle.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEAIFOUnitsToKillScoringBase.h"
#include "EEUGLocation.h"
#include "EEUGUnloadTransport.h"
#include "UnitClassRows.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "UReferenceContainer.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#include <algorithm>

// The first of a class: VC6's library finds that one, but the standard lets one find any
#ifdef PORT
static std::multimap<U32, EEComplexUnit *>::iterator FindFirst(std::multimap<U32, EEComplexUnit *> &units, U32 unitClass)
{
    std::multimap<U32, EEComplexUnit *>::iterator at = units.lower_bound(unitClass);
    return at != units.end() && (*at).first == unitClass ? at : units.end();
}
#else
#define FindFirst(units, unitClass) (units).find(unitClass)
#endif

const U32 kPatience = 600000;           // (our name) how long a request waits before what's missing is trained
const S32 kNowhere = -10000;            // (our name) the tile of a unit that's in another
const S32 kUnloadTries = 21;            // (our name)

// (our names) EEComplexUnit::mUnknown324 of what is here: numbers of the strings that a
// developer's build shows, most likely
const U32 kWordWaiting = 290000;
const U32 kWordFree = 290002;
const U32 kWordRequested = 290003;
const U32 kWordInArmy = 290005;
const U32 kWordTaken = 290006;

EECPPersonnelRequest::EECPPersonnelRequest(EECPPersonnel *personnel, U32 number)
{
    mPart = 0.0f;
    mUntil = 0xffffffff;
    mPersonnel = personnel;
    mPresent = 0;
    mContinent = 0;
    mTown = 0;
    mTime = 0;
    mNumber = number;
}

EECPPersonnelRequest::~EECPPersonnelRequest()
{
    FUN_00481bc6();
}

bool EECPPersonnelRequest::FUN_0048166a(EEComplexUnit *unit)
{
    U32 unitClass = unit->mClass->mIndex;
    bool result = false;
    S32 i;

    for (i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i].mUnitID != kAnyUnit && mUnits[i].mUnit == NULL && mUnits[i].mUnitID == (S32)unit->mUnitID) {
            unit->Reference();
            mUnits[i].mUnit = unit;
            mUnits[i].mIsCertain = true;
            mPresent++;
            result = true;
            mPart = (KEPT)mPresent / mUnits.size();
            unit->SetUnknown324(kWordRequested);
            goto taken;
        }
    for (i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i].mUnitClass == unitClass && mUnits[i].mUnit == NULL) {
            unit->Reference();
            mUnits[i].mUnit = unit;
            mUnits[i].mIsCertain = true;
            mPresent++;
            result = true;
            mPart = (KEPT)mPresent / mUnits.size();
            unit->SetUnknown324(kWordRequested);
            goto taken;
        }
taken:
    return result;
}

void EECPPersonnelRequest::FUN_00481857()
{
    std::vector<EEComplexUnit *> units;
    S32 i;

    for (i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i].mUnit != NULL) {
            if (mUnits[i].mUnit->mHitPoints > 0) {
                mUnits[i].mUnit->Reference();
                units.push_back(mUnits[i].mUnit);
            }
            mUnits[i].mUnit->FUN_004fcad3();
        }
    mUnits.clear();
    for (i = units.size() - 1; i >= 0; i--) {
        mPersonnel->FUN_00483c59(units[i]);
        units[i]->FUN_004fcad3();
    }
}

void EECPPersonnelRequest::FUN_0048199a()
{
    EECPUGatherUnitsOfTypeAndTownAndContinent gather;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i].mUnit == NULL && mUnits[i].mUnitClass != 0) {
            if (!mPersonnel->mPlayer->mCivilization->mUnits->FUN_0048eb80(mUnits[i].mUnitClass, 1, mTown, mContinent)) {
                gather.FUN_00481b13();
                gather.mUnitClass = mUnits[i].mUnitClass;
                mPersonnel->mPlayer->mCivilization->mUnits->FUN_0048f18f(gather);
                mPersonnel->mPlayer->mCivilization->mUnits->FUN_0048eb80((*(mUnits.begin() + i)).mUnitClass, 1, gather.mTown, gather.mContinent);
            }
            mUnits.erase(mUnits.begin() + i);
        }
    mPart = 1.0f;
}

void EECPUGatherUnitsOfTypeAndTownAndContinent::FUN_00481b13()
{
    mCount = 0;
    mQueued = 0;
    mContinent = 0;
    mTown = 0;
    mUnitClass = 0;
}

bool EECPUGatherUnitsOfTypeAndTownAndContinent::FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
{
    bool result = false;

    if (unitClass != NULL) {
        result = mUnitClass == unitClass->mIndex;
        if (result) {
            mQueued += queued->mCount;
            mTown = queued->mTown;
            mContinent = queued->mContinent;
        }
    }
    return result;
}

S32 EECPPersonnelRequest::FUN_00481b26(U32 unitClass, S32 count)
{
    S32 result = 0;
    S32 left = count;

    for (S32 i = mUnits.size() - 1; i >= 0 && left > 0; i--)
        if (mUnits[i].mUnitClass == unitClass && mUnits[i].mUnit == NULL) {
            mUnits.erase(mUnits.begin() + i);
            result++;
            left--;
        }
    FUN_00484d5a();
    return result;
}

void EECPPersonnelRequest::FUN_00481bc6()
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i].mUnit != NULL)
            mUnits[i].mUnit->FUN_004fcad3();
    mUnits.clear();
}

S32 EECPPersonnelRequest::FUN_00481c10()
{
    S32 result = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEUnitClass *unitClass;

        if (mUnits[i].mUnit != NULL)
            unitClass = mUnits[i].mUnit->mClass;
        else
            unitClass = EEUnitClass::DAT_009418a0[mUnits[i].mUnitClass];

        if (unitClass != NULL)
            result += unitClass->FUN_00605692();
    }
    return result;
}

S32 EECPPersonnelRequest::FUN_00481c6b()
{
    U2DPoint<S32> nearest;

    if (mTile.GetX() != 0 || mTile.GetY() != 0) {
        EEComputerPlayer *player = mPersonnel->mPlayer;
        EETown *town = player->FUN_0055691a(mTile, nearest);

        if (town != NULL)
            mTown = town->mNumber;
    }
    return mTown;
}

void EECPPersonnelRequest::FUN_00481caa(U32 number, std::vector<U32> &classes, std::vector<U32> &units)
{
    Unit unit;
    S32 i;

    FUN_00481bc6();
    mTime = gPhysicsThread->mTime;
    mNumber = number;
    for (i = classes.size() - 1; i >= 0; i--) {
        unit.mUnitClass = classes[i];
        unit.mIsCertain = false;
        unit.mUnitID = kAnyUnit;
        unit.mUnit = NULL;
        mUnits.push_back(unit);
    }
    for (i = units.size() - 1; i >= 0; i--) {
        unit.mUnitClass = 0;
        unit.mIsCertain = false;
        unit.mUnitID = units[i];
        unit.mUnit = NULL;
        mUnits.push_back(unit);
    }
    if (mUnits.size() > 0)
        mPart = (KEPT)mPresent / mUnits.size();
}

S32 EECPPersonnelRequest::FUN_00481d95(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 count = 0;
    U32 id = 0;
    U32 i;

    if (major == 0 && minor < 222) {
        result = file.Read(count);
        if (result == keseOK) {
            mUnits.resize(count);
            for (i = 0; i < count; i++) {
                if (result == keseOK)
                    result = file.Read(id);
                if (result == keseOK) {
                    mUnits[i].mUnit = (EEComplexUnit *)id;
                    result = file.Read(mUnits[i].mUnitClass);
                }
                if (result == keseOK)
                    result = file.Read((U32 &)mUnits[i].mUnitID);

                S32 &wanted = mUnits[i].mUnitID;

                if (wanted == 0)
                    wanted = kAnyUnit;
                if (result == keseOK)
                    result = file.Read(mUnits[i].mIsCertain);
            }
        }
        if (result == keseOK)
            result = file.Read(mPart);
        if (result == keseOK)
            result = file.Read((S32 &)mNumber);
        if (result == keseOK)
            result = file.Read(mContinent);
        if (result == keseOK)
            result = file.Read(mTown);
        if (result == keseOK)
            result = mTile.Load(file);
        if (result == keseOK)
            result = file.Read(mTime);
    } else {
        result = file.Read(count);
        if (result == keseOK) {
            mUnits.resize(count);
            for (i = 0; i < count; i++) {
                if (result == keseOK)
                    result = file.Read(id);
                if (result == keseOK) {
                    mUnits[i].mUnit = (EEComplexUnit *)id;
                    result = file.Read(mUnits[i].mUnitClass);
                }
                if (result == keseOK)
                    result = file.Read((U32 &)mUnits[i].mUnitID);

                S32 &wanted = mUnits[i].mUnitID;

                if (wanted == 0)
                    wanted = kAnyUnit;
                if (result == keseOK)
                    result = file.Read(mUnits[i].mIsCertain);
            }
        }
        if (result == keseOK)
            result = file.Read(mPart);
        if (result == keseOK)
            result = file.Read((S32 &)mNumber);
        if (result == keseOK)
            result = file.Read(mContinent);
        if (result == keseOK)
            result = file.Read(mTown);
        if (result == keseOK)
            result = mTile.Load(file);
        if (result == keseOK)
            result = file.Read(mTime);
        if (result == keseOK)
            result = file.Read(mUntil);
    }
    return result;
}

void EECPPersonnelRequest::FUN_00482028()
{
    EEComplexUnit *unit = mUnits.back().mUnit;

    if (unit != NULL) {
        if (EECPPersonnel::FUN_00482a7a(unit->mClass))
            mPersonnel->mPlayer->mCombatManager->FUN_004717e1(mUnits.back().mUnit);
        mUnits.back().mUnit->FUN_004fcad3();
    }
    mUnits.pop_back();
}

bool EECPPersonnelRequest::FUN_0048206e(EEComplexUnit *unit)
{
    bool result = false;

    if (unit != NULL)
        for (std::vector<Unit>::iterator i = mUnits.begin(); i != mUnits.end(); ++i)
            if ((*i).mUnit == unit) {
                (*i).mUnit->FUN_004fcad3();
                (*i).mUnit = NULL;
                mPresent--;
                mUnits.erase(i);
                mPart = mUnits.size() > 0 ? (KEPT)mPresent / mUnits.size() : 1.0f;
                result = true;
                break;
            }
    return result;
}

S32 EECPPersonnelRequest::FUN_004820f0(U32 major, U32 minor)
{
    mPresent = 0;
    for (std::vector<Unit>::iterator i = mUnits.begin(); i != mUnits.end();) {
        if ((S32)(*i).mUnit != -1) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)(*i).mUnit));

            if (unit != NULL && EECPCombatManager::FUN_004720bd(unit)) {
                (*i).mUnit = unit;
                unit->Reference();
                unit->SetUnknown324(kWordFree);
                (*i).mIsCertain = true;
                mPresent++;
                ++i;
            } else {
                (*i).mUnit = NULL;
                i = mUnits.erase(i);
            }
        } else if (EECPCombatManager::FUN_00472067((*i).mUnitClass)) {
            (*i).mUnit = NULL;
            ++i;
        } else {
            (*i).mUnit = NULL;
            i = mUnits.erase(i);
        }
    }
    mPart = mUnits.size() > 0 ? (KEPT)mPresent / mUnits.size() : 1.0f;
    FUN_00481c6b();
    if (major == 0 && minor < 222)
        mUntil = mTime + kPatience;
    return keseOK;
}

inline U32 GetSavedID(EEComplexUnit *unit)                  // (our name)
{
    U32 id = unit != NULL ? unit->mUnitID : -1;
    return id;
}

S32 EECPPersonnelRequest::FUN_0048220e(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 count = mUnits.size();
    U32 id;

    result = file.Write(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            id = GetSavedID(mUnits[i].mUnit);
            if (result == keseOK)
                result = file.Write(id);
            if (result == keseOK)
                result = file.Write(mUnits[i].GetUnitClass());
            if (result == keseOK)
                result = file.Write((U32 &)mUnits[i].mUnitID);
            if (result == keseOK)
                result = file.Write(mUnits[i].mIsCertain);
        }
    }
    if (result == keseOK)
        result = file.Write(mPart);
    if (result == keseOK)
        result = file.Write((S32 &)mNumber);
    if (result == keseOK)
        result = file.Write(mContinent);
    if (result == keseOK)
        result = file.Write(mTown);
    if (result == keseOK)
        result = mTile.Save(file);
    if (result == keseOK)
        result = file.Write(mTime);
    if (result == keseOK)
        result = file.Write(mUntil);
    return result;
}

bool EECPPersonnelRequest::FUN_00482344(EEComplexUnit *from, EEComplexUnit *to)
{
    bool result = false;

    for (std::vector<Unit>::iterator i = mUnits.begin(); i != mUnits.end(); ++i)
        if ((*i).mUnit == from) {
            result = true;
            (*i).mUnit->FUN_004fcad3();
            (*i).mUnit = to;
            to->Reference();
            (*i).mUnitClass = to->mClass->mIndex;
            break;
        }
    return result;
}

KEPT EECPPersonnelRequest::FUN_00484d5a()
{
    mPart = mUnits.size() > 0 ? (KEPT)mPresent / mUnits.size() : 0.0f;
    return mPart;
}

EECPPersonnel::EECPPersonnel(EEComputerPlayer *player)
{
    mPlayer = player;
    mNextNumber = 0;
    mNextUpdate = 0;
    mIsBusy = false;
}

EECPPersonnel::~EECPPersonnel()
{
    FUN_004836e8();
}

bool EECPPersonnel::FUN_00482425(EEComplexUnit *unit)
{
    bool result = false;

    if (mPlayer->mUnknownef9 && EEWorld::DAT_00918300.mUnknownb97 && DAT_00917bc8.FUN_00586bc9() != 0
        && FUN_00482a7a(unit->mClass) && !mPlayer->mCombatManager->FUN_00470652(unit) && !mPlayer->mUnknown467 && !mIsBusy) {
        mIsBusy = true;
        if (!DAT_00917bc8.mUnknown130) {
            unit->SetUnknown324(kWordInArmy);
            result = mPlayer->mCombatManager->mAttackCommander->FUN_00450e07(unit);
        } else {
            unit->SetUnknown324(kWordWaiting);
            mWaiting.insert(unit->GetUnitID());
        }
        mIsBusy = false;
    } else {
        unit->SetUnknown324(kWordFree);
        mWaiting.insert(unit->GetUnitID());
    }
    return result;
}

void EECPPersonnel::FUN_00482520()
{
    if (EEWorld::DAT_00918300.mUnknownb97) {
        std::set<U32>::iterator i;

        for (i = mWaiting.begin(); i != mWaiting.end(); ++i) {
            EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(*i));

            if (unit != NULL && unit->mPlayer == mPlayer && !unit->mUnknown341
                && mPlayer->mCombatManager->mAttackCommander->FUN_0045125d(unit) == NULL)
                FUN_00482425(unit);
        }
        mWaiting.clear();
    }
}

void EECPPersonnel::FUN_004825ba(EECPPersonnelRequest *request)
{
    FUN_0048260c(request);
}

void EECPPersonnel::FUN_004825c6(U32 unitClass, S32 count)
{
    std::map<S32, EECPPersonnelRequest *>::iterator i;
    S32 left = count;

    for (i = mRequests.begin(); i != mRequests.end() && left > 0; ++i)
        left -= (*i).second->FUN_00481b26(unitClass, left);
}

// (our name) nothing uses it
struct Unused_0048260c {
    Unused_0048260c() : mCount(0) {}

    std::vector<U32> mItems;
    S32 mCount;
};

void EECPPersonnel::FUN_0048260c(EECPPersonnelRequest *request)
{
    std::multimap<U32, EEComplexUnit *>::iterator at;
    Unused_0048260c unused;
    std::vector<EECPPersonnelRequest::Unit> &wanted = request->mUnits;
    S32 town = request->FUN_00481c6b();

    for (S32 i = wanted.size() - 1; i >= 0; i--) {
        bool isAny = wanted[i].mUnitClass != 0 && wanted[i].mUnitID == kAnyUnit;
        bool isLost = false;
        bool isTaken = false;
        bool isMissing = true;

        if (!isAny && wanted[i].mUnitID != kAnyUnit) {
            for (at = mUnits.begin(); at != mUnits.end();) {
                if ((*at).second->GetUnitID() == (U32)wanted[i].mUnitID) {
                    isTaken = request->FUN_0048166a((*at).second);
                    if (isTaken) {
                        (*at).second->FUN_004fcad3();
                        at = mUnits.erase(at);
                        isMissing = false;
                        continue;
                    }
                }
                ++at;
            }
            if (!isTaken) {
                isMissing = false;

                EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(wanted[i].mUnitID));
                if (unit != NULL) {
                    FUN_0048375a(unit);
                    if (request->FUN_0048166a(unit))
                        FUN_00482425(unit);
                    continue;
                }
                isLost = true;
            }
        }
        if (isMissing && !isLost) {
            if (wanted[i].mUnit != NULL)
                continue;
            at = FindFirst(mUnits, wanted[i].mUnitClass);
            if (at != mUnits.end()) {
                if (request->FUN_0048166a((*at).second)) {
                    (*at).second->FUN_004fcad3();
                    mUnits.erase(at);
                }
                continue;
            }
            if (wanted[i].mIsCertain)
                continue;
            FUN_00483a2b(wanted[i].mUnitClass, town, request->GetContinent());
            wanted[i].mIsCertain = true;
        }
        if (isLost)
            wanted.erase(wanted.begin() + i);
    }
    request->FUN_00484d5a();
}

void EECPPersonnel::FUN_00482908(S32 request)
{
    std::map<S32, EECPPersonnelRequest *>::iterator at = mRequests.find(request);

    if (at != mRequests.end()) {
        EECPPersonnelRequest *old = (*at).second;

        mRequests.erase(at);
        old->FUN_00481857();
        old->Dereference();
    }
}

void EECPPersonnel::FUN_0048294d(U32 time)
{
    std::map<S32, EECPPersonnelRequest *>::iterator i;
    std::multimap<U32, EEComplexUnit *>::iterator j;
    std::vector<EEComplexUnit *> loaded;

    FUN_00482e8a();
    for (i = mRequests.begin(); i != mRequests.end();) {
        EECPPersonnelRequest *request = (*i).second;

        if (request->mUntil <= time) {
            request->FUN_0048199a();
            if (request->FUN_00484d94() == 0) {
                i = mRequests.erase(i);
                request->Dereference();
                continue;
            }
        }
        ++i;
    }
    for (j = mUnits.begin(); j != mUnits.end();) {
        if ((*j).second == NULL)
            j = mUnits.erase(j);
        else {
            if ((*j).second->FUN_0042e347() != 0)
                loaded.push_back((*j).second);
            ++j;
        }
    }
    for (S32 k = loaded.size() - 1; k >= 0; k--) {
        FUN_00483d97(loaded[k]);
        if (loaded[k]->mUnknown341)
            FUN_00483ccb(loaded[k]);
    }
    mNextUpdate = time + 30000;
}

bool EECPPersonnel::FUN_00482a7a(EEUnitClass *unitClass)
{
    bool result = false;

    if (unitClass != NULL)
        result = !unitClass->FUN_00404b37();
#ifdef PORT
    if (result && IsConquest())
        result = !IsShipClass(unitClass->mClassType) && unitClass->mIndex != kAntiMissileBattery;
#endif
    return result;
}

EECPPersonnelRequest *EECPPersonnel::FUN_00482a90()
{
    EECPPersonnelRequest *result = new EECPPersonnelRequest(this, mNextNumber++);

    result->Reference();
    return result;
}

bool EECPPersonnel::FUN_00482aba(EEComplexUnit *unit)
{
    bool result = false;

    if (mRequests.size() != 0)
        for (std::map<S32, EECPPersonnelRequest *>::iterator i = mRequests.begin(); i != mRequests.end(); ++i)
            if ((*i).second->mPart != 1.0f) {
                result = (*i).second->FUN_0048166a(unit);
                if (result)
                    break;
            }
    return result;
}

void EECPPersonnel::FUN_00482b10()
{
    std::vector<EEPlayer *> people;
    std::vector<EEComplexUnit *> old;
    S32 epoch = mPlayer->mTechTree->GetCurrentEpoch();
    EEComplexUnit *unit;
    S32 i;

    for (i = EEWorld::DAT_00918300.mPlayerCount - 1; i > 0; i--)
        if (EEWorld::DAT_00918300.GetPlayer(i) != NULL && EEWorld::DAT_00918300.GetPlayer(i)->Slot74()) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

            people.push_back(player);
        }
    if (people.size() > 0) {
        for (EEUnit *next = (EEUnit *)mPlayer->mFirstUnit; next != NULL; next = (EEUnit *)next->mNext) {
            unit = next->mComplexUnit;
            if (unit != NULL && unit->FUN_0040dce7() != NULL && unit->FUN_0040dce7()->FUN_005be74a() && epoch >= 9) {
                switch (unit->mClass->mIndex) {
                case 11:
                case 14:
                case 16:
                case 17:
                case 25:
                case 54:
                case 64:
                case 96:
                case 105:
                case 107:
                case 139:
                case 142:
                case 144:
                case 309:
                case 311:
                case 312:
                case 368: {
                    bool isUnseen = false;

                    for (i = people.size() - 1; i >= 0 && !isUnseen; i--)
                        isUnseen = unit->mHitPoints > 0 && !FUN_00631b64(unit, people[i], true);
#ifdef PORT
                    for (i = people.size() - 1; i >= 0 && isUnseen; i--)
                        isUnseen = !FUN_00631b64(unit, people[i], true);
#endif
                    if (isUnseen)
                        old.push_back(unit);
                    break;
                }
                }
            }
        }
    }
    for (i = old.size() - 1; i >= 0; i--)
        old[i]->FUN_00616c31(true, false, false);
}

S32 EECPPersonnel::FUN_00482d0a(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 unitClass = 0;
    U32 count = 0;
    U32 i;
    U32 id = 0;
    S32 number = 0;

    result = file.Read(count);
    if (result == keseOK) {
        for (i = 0; i < count; i++) {
            if (result == keseOK)
                result = file.Read(unitClass);
            if (result == keseOK)
                result = file.Read(id);
            mUnits.insert(std::pair<const U32, EEComplexUnit *>(unitClass, (EEComplexUnit *)id));
        }
    }
    if (result == keseOK) {
        count = 0;
        result = file.Read(count);
        if (result == keseOK) {
            for (i = 0; i < count; i++) {
                EECPPersonnelRequest *request = NULL;

                if (result == keseOK)
                    result = file.Read(number);
                if (result == keseOK) {
                    request = new EECPPersonnelRequest(this, number);
                    result = request->FUN_00481d95(major, minor, file);
                    mRequests.insert(std::pair<const S32, EECPPersonnelRequest *>(number, request));
                }
            }
        }
    }
    if (result == keseOK)
        result = file.Read(mNextNumber);
    if (result == keseOK) {
        result = file.Read(count);
        if (result == keseOK) {
            for (i = 0; i < count; i++) {
                if (result == keseOK) {
                    result = file.Read(id);
                    mWaiting.insert(id);
                }
            }
        }
    }
    return result;
}

void EECPPersonnel::FUN_00482e8a()
{
    EEAIFOUnitsToKillForMilitary scoring(mPlayer, 0, 0, 0);
    float share = 0.0f;
    S32 count = 0;

    scoring.mCitizens = FUN_0042d017(mPlayer, &share, &count);
#ifdef PORT
    if (mPlayer->FUN_00556e11(false, false) + (IsConquest() ? 1 : 0) >= mPlayer->FUN_00556ebc(0)) {
#else
    if (mPlayer->FUN_00556e11(false, false) >= mPlayer->FUN_00556ebc(0)) {
#endif
        EECPUGatherTransportUnitsCount gather(mPlayer, true, true);

        mPlayer->mCivilization->mUnits->FUN_0048f18f(gather);
        if (gather.mCount <= 5 && gather.mQueued > scoring.mCitizens) {
            if (count > 6) {
                scoring.mCitizens = (scoring.mCitizens < 0 ? 0 : scoring.mCitizens) + 5;
            } else
                scoring.mSoldiers = mPlayer->FUN_00556e11(false, false) + (scoring.mSoldiers - mPlayer->FUN_00556ebc(0)) + 5;
        }
    }
    scoring.mPopulation = (scoring.mCitizens < 0 ? 0 : scoring.mCitizens) + scoring.mSoldiers;
    if (scoring.mPopulation > 0)
        mPlayer->FUN_00430d40(&scoring, false);
}

EECPPersonnelRequest *EECPPersonnel::FUN_00482f68(std::vector<U32> &classes, std::vector<U32> &units, U16 area)
{
    EECPPersonnelRequest *result = FUN_00482a90();
    EECPCombatManager *combat = mPlayer->mCombatManager;

    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(units[i]));

        if (unit != NULL)
            combat->FUN_00472037(unit, false);
    }
    result->mUntil = gPhysicsThread->mTime + kPatience;
    result->mContinent = area;
    result->FUN_00481caa(result->mNumber, classes, units);
    FUN_004825ba(result);
    mRequests.insert(std::pair<const S32, EECPPersonnelRequest *>(result->mNumber, result));
    return result;
}

EECPPersonnelRequest *EECPPersonnel::FUN_00483038(std::vector<U32> &classes, std::vector<U32> &units, S32 town,
                                                  const U2DPoint<S32> &tile)
{
    EECPPersonnelRequest *result = FUN_00482a90();
    EECPCombatManager *combat = mPlayer->mCombatManager;

    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(units[i]));

        if (unit != NULL)
            combat->FUN_00472037(unit, false);
    }
    result->mUntil = gPhysicsThread->mTime + kPatience;
    result->mTown = town;
    result->mTile = tile;
    result->FUN_00481caa(result->mNumber, classes, units);
    FUN_004825ba(result);
    mRequests.insert(std::pair<const S32, EECPPersonnelRequest *>(result->mNumber, result));
    return result;
}

void EECPPersonnel::FUN_00483114(std::vector<EEReplacedUnit> &units)
{
    std::pair<std::multimap<U32, EEComplexUnit *>::iterator, std::multimap<U32, EEComplexUnit *>::iterator> range;
    U32 unitClass = 0;
    S32 i;

    if (mUnits.size() > 0) {
        for (i = units.size() - 1; i >= 0; i--) {
            if (!mPlayer->GetCombatManager()->FUN_00470823(units[i].mFrom->GetClass()))
                continue;
            if (units[i].mFrom->mPlayer != mPlayer && units[i].mTo->mPlayer != mPlayer)
                continue;
            unitClass = units[i].mTo->mClass->mIndex;
            range = mUnits.equal_range(unitClass);
            for (; range.first != range.second; ++range.first)
                if ((*range.first).second == units[i].mTo) {
                    (*range.first).second->FUN_004fcad3();
                    units[i].mTo->Reference();
                    mUnits.erase(range.first);
                    break;
                }
            unitClass = units[i].mFrom->mClass->mIndex;
            range = mUnits.equal_range(unitClass);
            for (; range.first != range.second; ++range.first)
                if ((*range.first).second == units[i].mFrom) {
                    (*range.first).second->FUN_004fcad3();
                    units[i].mTo->Reference();
                    mUnits.erase(range.first);
                    mUnits.insert(std::pair<U32, EEComplexUnit *>(units[i].mTo->mClass->GetIndex(), units[i].mTo));
                    break;
                }
        }
    }
    for (std::map<S32, EECPPersonnelRequest *>::iterator request = mRequests.begin(); request != mRequests.end(); ++request) {
        for (i = units.size() - 1; i >= 0; i--) {
            if (!mPlayer->GetCombatManager()->FUN_00470823(units[i].mFrom->GetClass()))
                continue;
            if (units[i].mFrom->mPlayer != mPlayer && units[i].mTo->mPlayer != mPlayer)
                continue;
            if ((*request).second->FUN_0048206e(units[i].mTo) && FUN_00482a7a(units[i].mTo->mClass)) {
                mPlayer->mCombatManager->FUN_004717e1(units[i].mTo);
                units[i].mTo->SetUnknown324(kWordTaken);
            }
            (*request).second->FUN_00482344(units[i].mFrom, units[i].mTo);
        }
    }
    for (i = units.size() - 1; i >= 0; i--) {
        S32 classType = units[i].mFrom->mClass->mClassType;

        if (classType != kClassLandCitizen && classType != kClassNavalCitizen && units[i].mTo->mPlayer == mPlayer
            && units[i].mFrom->mPlayer != units[i].mTo->mPlayer
            && mPlayer->GetCombatManager()->FUN_00470823(units[i].mTo->GetClass())
            && !mPlayer->mCombatManager->FUN_0046f4c1(units[i].mFrom, units[i].mTo))
            FUN_00483c59(units[i].mTo);
    }
}

void EECPPersonnel::FUN_004836e8()
{
    std::multimap<U32, EEComplexUnit *>::iterator i;
    std::map<S32, EECPPersonnelRequest *>::iterator j;

    for (i = mUnits.begin(); i != mUnits.end(); ++i)
        (*i).second->FUN_004fcad3();
    mUnits.clear();
    for (j = mRequests.begin(); j != mRequests.end(); ++j)
        (*j).second->Dereference();
    mRequests.clear();
}

bool EECPPersonnel::FUN_0048375a(EEComplexUnit *unit)
{
    std::map<S32, EECPPersonnelRequest *>::iterator i;
    bool result = false;

    for (i = mRequests.begin(); i != mRequests.end(); ++i)
        if ((*i).second->FUN_0048206e(unit))
            result = true;
    return result;
}

S32 EECPPersonnel::FUN_0048379f(U32 major, U32 minor)
{
    std::multimap<U32, EEComplexUnit *>::iterator i;
    std::map<S32, EECPPersonnelRequest *>::iterator j;
    S32 result = keseOK;
    std::map<U32, EEComplexUnit *> known;

    for (i = mUnits.begin(); i != mUnits.end();) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)(*i).second));

        if (unit != NULL) {
            std::map<U32, EEComplexUnit *>::iterator same = known.find(unit->GetUnitID());

            if (same == known.end()) {
                (*i).second = unit;
                unit->Reference();
                ++i;
            } else
                i = mUnits.erase(i);
            known.insert(std::pair<const U32, EEComplexUnit *>(unit->GetUnitID(), unit));
        } else
            i = mUnits.erase(i);
    }
    for (j = mRequests.begin(); j != mRequests.end(); ++j)
        result = (*j).second->FUN_004820f0(major, minor);

    std::map<U32, EEComplexUnit *> wanted;
    std::vector<EEComplexUnit *> unused;

    for (j = mRequests.begin(); j != mRequests.end(); ++j) {
        std::vector<EECPPersonnelRequest::Unit> &units = (*j).second->mUnits;
        bool isChanged = false;

        for (S32 k = units.size() - 1; k >= 0; k--)
            if (units[k].mUnit != NULL) {
                std::map<U32, EEComplexUnit *>::iterator same = wanted.find(units[k].mUnit->GetUnitID());

                if (same == wanted.end())
                    wanted.insert(std::pair<const U32, EEComplexUnit *>(units[k].mUnit->GetUnitID(), units[k].mUnit));
                else {
                    units.erase(units.begin() + k);
                    isChanged = true;
                }
            }
        if (isChanged)
            (*j).second->FUN_00484d5a();
    }
    return result;
}

void EECPPersonnel::FUN_00483a2b(U32 unitClass, S32 town, U16 continent)
{
    mPlayer->mCivilization->mUnits->FUN_0048fb70(unitClass, 1, town, continent);
}

void EECPPersonnel::FUN_00483a4d(EEUnit *unit)
{
    if (!EEWorld::DAT_00918300.mUnknownb98 && !EEWorld::DAT_00918300.mUnknownb99 && !mPlayer->mUnknown467) {
        EEComplexUnit *complexUnit = (EEComplexUnit *)unit;

        if (complexUnit->mClass->FUN_00404b37() && complexUnit->FUN_0042e347() > 0)
            FUN_00483d97(complexUnit);
        if (!complexUnit->mUnknown341 && complexUnit->mPlayer == mPlayer) {
            if (!FUN_00482aba(complexUnit)) {
                complexUnit->Reference();
                mUnits.insert(std::pair<const U32, EEComplexUnit *>(complexUnit->mClass->GetIndex(), complexUnit));
            }
            FUN_00482425(complexUnit);
        }
    }
}

S32 EECPPersonnel::FUN_00483ae4(U32 major, U32 minor, FSFile &file)
{
    std::multimap<U32, EEComplexUnit *>::iterator i;
    std::map<S32, EECPPersonnelRequest *>::iterator j;
    std::set<U32>::iterator k;
    S32 result;
    S32 number;
    U32 count = mUnits.size();

    result = file.Write(count);
    if (result == keseOK) {
        for (i = mUnits.begin(); i != mUnits.end(); ++i) {
            U32 unitClass = (*i).first;

            if (result == keseOK)
                result = file.Write(unitClass);
            if (result == keseOK) {
                U32 id = (*i).second->mUnitID;

                result = file.Write(id);
            }
        }
    }
    if (result == keseOK) {
        count = mRequests.size();
        result = file.Write(count);
        if (result == keseOK) {
            for (j = mRequests.begin(); j != mRequests.end(); ++j) {
                number = (*j).first;

                if (result == keseOK)
                    result = file.Write(number);
                if (result == keseOK)
                    result = (*j).second->FUN_0048220e(major, minor, file);
            }
        }
    }
    if (result == keseOK)
        result = file.Write(mNextNumber);
    if (result == keseOK) {
        count = mWaiting.size();
        result = file.Write(count);
        if (result == keseOK) {
            for (k = mWaiting.begin(); k != mWaiting.end(); ++k)
                if (result == keseOK)
                    result = file.Write(*k);
        }
    }
    return result;
}

void EECPPersonnel::FUN_00483c59(EEComplexUnit *unit)
{
    if (!EEWorld::DAT_00918300.mUnknownb99 && !EEWorld::DAT_00918300.mUnknownb98) {
        if (!FUN_00482aba(unit)) {
            unit->Reference();
            unit->SetFlightTime(unit->mUpgrade->mFlightTime);
            mUnits.insert(std::pair<const U32, EEComplexUnit *>(unit->mClass->GetIndex(), unit));
        }
#ifdef PORT
        // aoc:004881cc: a new battery or carrier goes to a place of its own, unless an army takes it
        if (!FUN_00482425(unit) && IsConquest())
            SendToItsPlace(unit);
#else
        FUN_00482425(unit);
#endif
    }
}

#ifdef PORT
void EECPPersonnel::SendToItsPlace(EEComplexUnit *unit)
{
    EECPBuildManager *build = mPlayer->mCivilization->mBuild;
    S32 classType = unit->mClass->mClassType;
    U2DPoint<S32> place;
    bool isFound = false;

    if (classType == kClassNavalBuilding || classType == kClassSpaceCarrier)
        isFound = build->FindPlaceForCarrier(unit, place);
    else if (unit->mClass->mIndex == kAntiMissileBattery)
        isFound = build->FindPlaceForBattery(unit, place);
    if (isFound) {
        GE3DPoint at((float)place.GetX(), (float)place.GetY(), 0.0f);

        unit->FUN_005f05bd(new EEUGLocation(at, true, false, false, 0.0f, false, 0), false, 0);
        unit->EnterState(kStatePrepareToMove);
    }
}
#endif

bool EECPPersonnel::FUN_00483ccb(EEComplexUnit *unit)
{
    std::multimap<U32, EEComplexUnit *>::iterator at = FindFirst(mUnits, unit->mClass->GetIndex());
    U32 unitClass = unit->mClass->mIndex;
    bool result = at != mUnits.end();

    if (result) {
        while (at != mUnits.end() && (*at).second->mClass->mIndex == unitClass) {
            if ((*at).second == unit) {
                unit->FUN_004fcad3();
                mUnits.erase(at);
                goto taken;
            }
            ++at;
        }
    }
    result = FUN_0048375a(unit);
taken:
    if (result && FUN_00482a7a(unit->mClass)) {
        mPlayer->mCombatManager->FUN_004717e1(unit);
        unit->SetUnknown324(kWordTaken);
    }
    return result;
}

void EECPPersonnel::FUN_00483d97(EEComplexUnit *unit)
{
    EEUGUnloadTransport *unload = NULL;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U16> continents;
    S32 i;

    if (unit->mHitPoints <= 0 || unit->mUnknown33b || unit->mTileX == kNowhere || !unit->mClass->FUN_00404b37()
        || unit->mUnknown6c.size() <= 0 || (unit->mUnknown1ec != NULL && unit->mUnknown1ec->mKind != kGoalLocation))
        return;

    EEAIContinent *there = DAT_00917bc8.FUN_0042c49a(unit);

    if (there == NULL)
        return;
    unload = new EEUGUnloadTransport(unit, unit->GetTileX(), unit->GetTileY(), true);
    if (unit->mClass->mTerrain & kUnitInAir) {
        EEAIContinent *continent = dynamic_cast<EEAIContinent *>(DAT_00917bc8.FUN_00426168(kContinentLand, gPhysicsThread->mRandom));

        if (continent != NULL)
            for (i = kUnloadTries - 1; i >= 0; i--) {
                unload->SetUnloadTile(continent->FUN_004115b4());
                if (unload->FUN_00615cbc())
                    goto found;
            }
#ifdef PORT
    } else if (unit->mClass->mTerrain & (kUnitOnWater | kUnitInSpace)) {
        EEAIContinent *land = NULL;
#else
    } else if (unit->mClass->mTerrain & kUnitOnWater) {
        EEAIContinent *land = NULL;
#endif

        if (there->mKind == kContinentLand)
            land = there;
        else {
            DAT_00917bc8.FUN_0042559f(continents, there->mNumber);
            if (!continents.empty()) {
                FUN_0040cfc7(continents, SHUFFLE_SEED());
                while (!continents.empty()) {
                    if (DAT_00917bc8.FUN_0042c48a(continents.back()) != NULL
                        && DAT_00917bc8.FUN_0042c48a(continents.back())->mKind == kContinentLand) {
                        land = DAT_00917bc8.FUN_0042c48a(continents.back());
                        break;
                    }
                    continents.pop_back();
                }
            }
        }
        if (land == NULL)
            land = there;

#ifdef PORT
        U16 area = DAT_00917bc8.FUN_00425f9f(unit->GetTilePoint(), (unit->mClass->mTerrain & kUnitOnWater) != 0
                                                                       ? 1 : EEAIContinentManager::kFindSpaceAreas);
#else
        U16 area = DAT_00917bc8.FUN_00425f9f(unit->GetTilePoint(), 1);
#endif

        land->FUN_004220cb(area, tiles);
        if (!tiles.empty()) {
            FUN_0040cfc7(tiles, SHUFFLE_SEED());
            for (i = kUnloadTries - 1; i >= 0 && !tiles.empty(); i--) {
                unload->SetUnloadTile(tiles.back());
                if (unload->FUN_00615cbc())
                    goto found;
                tiles.pop_back();
            }
        }
    }
    delete unload;
    return;

found:
    unit->FUN_005f05bd(unload, false, 0);
    unit->FUN_005efcf0(kStatePrepareToMove);
    unit->mClass->FUN_0061ad41(unit);
    if (unit->mCurrentGoal != NULL)
        mPlayer->EEPlayer::FUN_005553de(unit);
}
