#include "EEContagionManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMath.h"
#include "../lle/URandom.h"
#include "../lle/UString.h"
#include "EECalamity.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEContagionFunctor.h"
#include "EEEffectManager.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitsInArea.h"
#include "EmpireEarth.h"

#include <algorithm>

#define OOS "OUT OF SYNCH DUMP:  "

UString EEContagionHelper::DAT_008cf930("ContagionHelperNumUnits-StringID");
UString EEContagionHelper::DAT_008cf918("ContagionHelperUnitID-StringID");
UString EEContagionHelper::DAT_008cf908("ContagionHelperHelperID-StringID");
UString EEContagionHelper::DAT_008cf8f8("ContagionHelperLastSpreadTimeID-StringID");

EEContagionHelper::EEContagionHelper()
{
    mCalamity = NULL;
    mTimeSinceSpread = 0.0f;
    mFunctor = NULL;
}

EEContagionHelper::EEContagionHelper(EEContagionFunctor *functor, EECalamity *calamity)
{
    mTimeSinceLastSpread = 0.0f;
    mNumber = -1;
    mFunctor = functor;
    mTimeSinceSpread = 0.0f;
    mCalamity = calamity;
}

EEContagionHelper::~EEContagionHelper()
{
    for (std::vector<EEComplexUnit *>::iterator unit = mUnits.begin(); unit != mUnits.end();)
        unit = FUN_004aee1a(unit, true);
    mCalamity = NULL;
}

bool EEContagionHelper::FUN_004aea34(EEComplexUnit *unit, bool isNew)
{
    bool result = false;

    std::vector<EEComplexUnit *>::iterator found = std::find(mUnits.begin(), mUnits.end(), unit);

    if (found == mUnits.end() && unit->mHitPoints > 0) {
        unit->Reference();
        if (unit->mComplexUnit != NULL)
            unit->mComplexUnit->mUnknown250 |= mCalamity->mClass->mUnitStatus;
        mUnits.push_back(unit);
        if (isNew)
            mFunctor->Slot28(unit, mCalamity);
        result = true;
    }
    return result;
}

void EEContagionHelper::FUN_004aead2(FILE *file)
{
    fprintf(file, "\n" OOS "Contangion Helper id is %d\n", mNumber);
    fprintf(file, OOS "Contangion Helper time since last spread: %6.6f\n", mTimeSinceLastSpread);
    fprintf(file, OOS "Contangion Helper unit list size is %d\n", (U32)mUnits.size());
    for (U32 i = 0; i < mUnits.size(); i++)
        fprintf(file, OOS "Contangion Helper Unit ID for index %d is #%08x\n", i, GetUnit(i)->mUnitID);
    mCalamity->FUN_004a7dd3(file);
}

U32 EEContagionHelper::FUN_004aeb5c()
{
    U32 sum = 0;
    for (U32 i = 0; i < mUnits.size(); i++)
        sum += GetUnit(i)->mUnitID;
    sum += mCalamity->FUN_004a7f6b();
    float part = mTimeSinceLastSpread;
    return mNumber + *(U32 *)&part + sum;
}

S32 EEContagionHelper::Load(U32 major, U32 minor, FSFile *file)
{
    U32 count = 0;
    U32 id = 0;
    S32 result;
    U32 i;

    if (major == 0 && minor < 231) {
        result = file->Read(count);
        if (result == keseOK) {
            for (i = 0; i < count && result == keseOK; i++) {
                result = file->Read(id);
                mUnitIDs.push_back(id);
            }
        }
        if (result == keseOK)
            result = file->Read(mNumber);
        if (result == keseOK)
            result = file->Read(mTimeSinceLastSpread);
    } else {
        result = file->Read(count);
        if (result == keseOK) {
            for (i = 0; i < count && result == keseOK; i++) {
                result = file->Read(id);
                mUnitIDs.push_back(id);
            }
        }
        if (result == keseOK)
            result = file->Read(mNumber);
        if (result == keseOK)
            result = file->Read(mTimeSinceLastSpread);
        if (result == keseOK)
            result = file->Read(mTimeSinceSpread);
    }
    return result;
}

bool EEContagionHelper::FUN_004aeda3(EEComplexUnit *unit, bool isRid)
{
    bool result = false;
    std::vector<EEComplexUnit *>::iterator found = std::find(mUnits.begin(), mUnits.end(), unit);

    if (found != mUnits.end()) {
        FUN_004aee1a(found, isRid);
        result = true;
    }
    return result;
}

std::vector<EEComplexUnit *>::iterator EEContagionHelper::FUN_004aee1a(std::vector<EEComplexUnit *>::iterator unit,
                                                                       bool isRid)
{
    EEComplexUnit *complexUnit = (*unit)->mComplexUnit;

    if (complexUnit != NULL)
        complexUnit->mUnknown250 &= ~mCalamity->mClass->mUnitStatus;
    if (isRid)
        mFunctor->Slot2c(*unit, mCalamity);
    (*unit)->FUN_004fcad3();
    return mUnits.erase(unit);
}

S32 EEContagionHelper::FUN_004aee76()
{
    EEComplexUnit *unit = NULL;

    for (std::vector<U32>::iterator id = mUnitIDs.begin(); id != mUnitIDs.end(); ++id) {
        unit = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(*id);
        if (unit != NULL && unit->mComplexUnit != NULL)
            unit->mComplexUnit->mUnknown250 |= mCalamity->mClass->mUnitStatus;
#ifdef PORT
        if (unit == NULL)
            continue;
#endif
        unit->Reference();
        mUnits.push_back(unit);
    }
    mUnitIDs.clear();
    return keseOK;
}

S32 EEContagionHelper::Save(U32 major, U32 minor, FSFile *file)
{
    U32 count = mUnits.size();
    S32 result = file->Write(count);

    if (result != keseOK)
        return result;
    for (std::vector<EEComplexUnit *>::iterator unit = mUnits.begin(); unit != mUnits.end(); ++unit) {
        if (result != keseOK)
            return result;
        U32 id = (*unit)->mUnitID;
        result = file->Write(id);
    }
    if (result == keseOK)
        result = file->Write(mNumber);
    if (result == keseOK)
        result = file->Write(mTimeSinceLastSpread);
    if (result == keseOK)
        result = file->Write(mTimeSinceSpread);
    return result;
}

void EEContagionHelper::FUN_004aef75(EECalamity *calamity)
{
    mCalamity = calamity;
}

void EEContagionHelper::FUN_004aef7f(EEContagionFunctor *functor)
{
    mFunctor = functor;
}

void EEContagionHelper::FUN_004aef89(S32 number)
{
    mNumber = number;
}

void EEContagionHelper::FUN_004aeba5(float reach, EEComplexUnit *unit, std::vector<EEComplexUnit *> &units)
{
    GE3DPoint location;
    U2DRectangle<S32> area;

    unit->FUN_00616b0c(location);
    GE2DPoint center;
    location.Get2DPoint(center);
    if (unit->mUnknown1d8 != NULL)
        return;
    S32 left = UMFloor(location.GetX() - reach);
    S32 top = UMFloor(center.GetY() - reach);
    area.SetTop(top);
    area.SetLeft(left);
    S32 right = UMFloor(center.GetX() + reach);
    S32 bottom = UMFloor(center.GetY() + reach);
    area.SetBottom(bottom);
    area.SetRight(right);
    FUN_00488b73(area, units, IsAnyUnit(), true);
}

void EEContagionHelper::FUN_004aef93(float milliseconds)
{
    std::vector<EEComplexUnit *> caught;
    EEComplexUnit *complexUnit = NULL;
    EEGraphicEffect *effect = NULL;
    float probability = mFunctor->Slot14() * (milliseconds * 0.001f);
    std::vector<EEComplexUnit *> around;
    float reach = mFunctor->FUN_004a7428();
    float reachSquared = reach * reach;

    for (std::vector<EEComplexUnit *>::iterator unit = mUnits.begin(); unit != mUnits.end(); ++unit) {
        EEComplexUnit *source = (*unit)->mComplexUnit;
        if (source == NULL)
            continue;
        FUN_004aeba5(reach, source, around);
        for (std::vector<EEComplexUnit *>::iterator other = around.begin(); other != around.end(); ++other) {
            EEComplexUnit *target = *other;
            if (target == NULL)
                continue;
            S32 classType = target->mClass->GetClassType();
            U32 unitClass = target->mClass->GetIndex();
            if (!mFunctor->FUN_004a75f6(classType, unitClass))
                continue;
            if (mFunctor->FUN_004b129c() && target->GetPlayer()->IsEnemy(source->GetPlayer()))
                continue;
            if (gPhysicsThread->mRandom.Generate() <= probability
                && source->GetLocation().DistanceSquaredTo(target->GetLocation()) <= reachSquared)
            {
                EEComplexUnit *one = target;
                caught.push_back(one);
            }
        }
        around.clear();
    }
    for (std::vector<EEComplexUnit *>::iterator one = caught.begin(); one != caught.end(); ++one) {
        EEComplexUnit *unit = *one;
        complexUnit = unit->mComplexUnit;
        std::vector<EEComplexUnit *>::iterator found;
        found = std::find(mUnits.begin(), mUnits.end(), complexUnit);
        if (complexUnit != NULL && found == mUnits.end()) {
            effect = NULL;
            if (mCalamity->mClass->mField_d1 && complexUnit->FUN_005ec289(3, effect)) {
                if (effect != NULL)
                    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(complexUnit, effect, NULL, 0, 0, 0);
            } else
                FUN_004aea34(unit, true);
        }
    }
}

void EEContagionHelper::FUN_004af19e(EEComplexUnit *unit, EEComplexUnit *other)
{
    std::vector<EEComplexUnit *>::iterator found = std::find(mUnits.begin(), mUnits.end(), unit);

    if (found != mUnits.end()) {
        FUN_004aeda3(unit, false);
        FUN_004aea34(other, false);
    }
}

void EEContagionHelper::FUN_004af208(float milliseconds)
{
    U32 interval = mFunctor->Slot18();

    KEPT time = mTimeSinceLastSpread + milliseconds;
    mTimeSinceLastSpread = time;
    bool isDue = interval == 0 || time > interval;
    if (isDue) {
        mTimeSinceLastSpread = time - interval;
        if (!mFunctor->Slot1c())
            FUN_004aef93(mTimeSinceSpread);
        else
            mFunctor->Slot20(mUnits);
        mTimeSinceSpread = 0.0f;
    } else
        mTimeSinceSpread = mTimeSinceSpread + milliseconds;
    mFunctor->Slot24(milliseconds, mCalamity);
    for (std::vector<EEComplexUnit *>::iterator unit = mUnits.begin(); unit != mUnits.end();) {
        if ((*unit)->mHitPoints > 0) {
            mFunctor->Slot30(*unit, milliseconds, mCalamity);
            ++unit;
        } else
            unit = FUN_004aee1a(unit, true);
    }
}

// What a text file would call them; nothing shows them
UString EEContagionManager::DAT_008cf968("NumHelpers-StringID");
UString EEContagionManager::DAT_008cf950("CalamityHelperOffset-StringID");
UString EEContagionManager::DAT_008cf940("HelperFunctorID-StringID");

EEContagionManager::EEContagionManager()
{
    mLastNumber = 0;
}

EEContagionManager::~EEContagionManager()
{
}

S32 EEContagionManager::FUN_004af420(EEContagionFunctor *functor, EECalamity *calamity, EEComplexUnit *unit)
{
    EEContagionHelper *helper = NULL;

    helper = new EEContagionHelper(functor, calamity);
    S32 number = ++mLastNumber;
    helper->FUN_004aef89(number);
    if (unit != NULL)
        helper->FUN_004aea34(unit, true);
    mHelpers.push_back(helper);
    return number;
}

bool EEContagionManager::FUN_004af484(S32 number)
{
    // not while a loaded game's are waiting for their calamities
    if (mCalamityOffsets.empty()) {
        for (std::vector<EEContagionHelper *>::iterator item = mHelpers.begin(); item != mHelpers.end(); ++item) {
            EEContagionHelper *helper = *item;
            if (helper->mNumber == number) {
                delete helper;
                mHelpers.erase(item);
                break;
            }
        }
    }
    return true;
}

void EEContagionManager::FUN_004af4dc(FILE *file)
{
    fprintf(file, "\n" OOS "Contangion Manager Dump\n");
    fprintf(file, "\n" OOS "Contangion Manager Help list size %d\n", (U32)mHelpers.size());
    for (U32 i = 0; i < mHelpers.size(); i++)
        GetHelper(i)->FUN_004aead2(file);
    fprintf(file, OOS "EEContagionManager-Unique Number is %d\n", mLastNumber);
}

EECalamity *EEContagionManager::FUN_004af54e(std::vector<EECalamity *> *calamities, U32 index)
{
    EECalamity *result = NULL;
    if (index < calamities->size())
        result = (*calamities)[index];
    return result;
}

U32 EEContagionManager::FUN_004af573()
{
    U32 sum = 0;
    for (U32 i = 0; i < mHelpers.size(); i++)
        sum += GetHelper(i)->FUN_004aeb5c();
    return mLastNumber + sum;
}

EEContagionHelper *EEContagionManager::FUN_004af5a8(S32 number)
{
    EEContagionHelper *result = NULL;
    for (std::vector<EEContagionHelper *>::iterator helper = mHelpers.begin(); helper != mHelpers.end(); ++helper)
        if ((*helper)->mNumber == number) {
            result = *helper;
            break;
        }
    return result;
}

// Deletes what a list points to and empties it: how many there were
static U32 FUN_004af82b(std::vector<EEContagionHelper *> &items)
{
    U32 count = 0;
    for (std::vector<EEContagionHelper *>::iterator item = items.begin(); item != items.end(); ++item) {
        delete *item;
        count++;
    }
    items.clear();
    return count;
}

S32 EEContagionManager::Load(U32 major, U32 minor, FSFile *file)
{
    U32 count = 0;
    EEContagionHelper *helper = NULL;
    U32 offset;

    FUN_004af82b(mHelpers);
    mCalamityOffsets.clear();
    S32 result = file->Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            result = file->Read(offset);
            if (result == keseOK) {
                helper = new EEContagionHelper;
                helper->Load(major, minor, file);
                mHelpers.push_back(helper);
                mCalamityOffsets.push_back(offset);
            }
        }
    }
    return result;
}

S32 EEContagionManager::FUN_004af67a(std::vector<EECalamity *> *calamities)
{
    std::vector<S32> lost;

    mLastNumber = 0;
    std::vector<U32>::iterator offset = mCalamityOffsets.begin();
    for (std::vector<EEContagionHelper *>::iterator helper = mHelpers.begin(); helper != mHelpers.end(); ++helper) {
        EECalamity *calamity = FUN_004af54e(calamities, *offset);
        if (calamity != NULL) {
            (*helper)->FUN_004aef75(calamity);
            (*helper)->FUN_004aef7f(calamity->mClass->Slot0c());
            (*helper)->FUN_004aee76();
            S32 number = (*helper)->mNumber;
            if (mLastNumber > number)
                number = mLastNumber;
            mLastNumber = number;
        } else {
            S32 number = (*helper)->mNumber;
            lost.push_back(number);
        }
        ++offset;
    }
    mCalamityOffsets.clear();
    for (U32 i = 0; i < lost.size(); i++)
        FUN_004af484(lost[i]);
    return keseOK;
}

S32 EEContagionManager::Save(U32 major, U32 minor, FSFile *file)
{
    U32 count = mHelpers.size();
    U32 offset = 0;
    S32 result = file->Write(count);

    if (result == keseOK) {
        for (std::vector<EEContagionHelper *>::iterator helper = mHelpers.begin();
             helper != mHelpers.end() && result == keseOK; ++helper) {
            EECalamity *calamity = (*helper)->mCalamity;
            if (EECalamityManager::Instance()->FUN_004a8fe3(calamity, offset)) {
                result = file->Write(offset);
                if (result == keseOK)
                    result = (*helper)->Save(major, minor, file);
            } else
                result = 9;
        }
    }
    return result;
}

void EEContagionManager::FUN_004af7da(EEComplexUnit *unit, EEComplexUnit *other)
{
    for (std::vector<EEContagionHelper *>::iterator helper = mHelpers.begin(); helper != mHelpers.end(); ++helper)
        (*helper)->FUN_004af19e(unit, other);
}
