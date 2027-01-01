#include "EESelectedGroup.h"

#include "../lle/FSFile.h"
#include "../lle/TMTimer.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMath.h"
#include "EEAEManager.h"
#include "EEAIContinentManager.h"
#include "EEAreaEffect.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESavedGroup.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>

static bool DAT_009416c8;               // whether an effect's reach is shown

const float kHurt = 0.1f;               // a share of the hit points
const U32 kUnitClass66 = 66;            // the wonder whose reach isn't shown

bool EESGUnitSorter::operator()(EEComplexUnit *const &left, EEComplexUnit *const &right) const
{
    return FUN_005f91bc(left, right);
}

bool EESGUnitSorter::FUN_005f91bc(EEComplexUnit *const &left, EEComplexUnit *const &right) const
{
    EEUnitClass *leftClass = left->mClass;
    EEUnitClass *rightClass = right->mClass;
    EEUnitClassUpgrade *leftUpgrade = left->mUpgrade;
    EEUnitClassUpgrade *rightUpgrade = right->mUpgrade;
    KEPT leftShare = (KEPT)left->mHitPoints / leftUpgrade->mHitPoints;
    KEPT rightShare = (KEPT)right->mHitPoints / rightUpgrade->mHitPoints;
    bool isLeftHurt = leftShare <= kHurt;
    bool isRightHurt = rightShare <= kHurt;

    bool isBefore;

    if (leftClass == rightClass) {
        if (!isLeftHurt && isRightHurt == true)
            isBefore = true;
        else if (isLeftHurt == true && !isRightHurt)
            isBefore = false;
        else
            isBefore = left->mUnitID < right->mUnitID;
    } else if (leftUpgrade->GetRange() < rightUpgrade->GetRange()) {
        isBefore = true;
    } else if (leftUpgrade->GetRange() > rightUpgrade->GetRange()) {
        isBefore = false;
    } else if (!leftClass->mField_3b0 && !rightClass->mField_3b0) {
        if (leftUpgrade->GetField_e8() < rightUpgrade->GetField_e8())
            isBefore = true;
        else if (leftUpgrade->GetField_e8() > rightUpgrade->GetField_e8())
            isBefore = false;
        else
            isBefore = leftClass->mIndex < rightClass->mIndex;
    } else {
        if (leftUpgrade->GetAttack() > rightUpgrade->GetAttack())
            isBefore = true;
        else if (leftUpgrade->GetAttack() < rightUpgrade->GetAttack())
            isBefore = false;
        else
            isBefore = leftClass->mIndex < rightClass->mIndex;
    }
    return isBefore;
}

EESelectedGroup::~EESelectedGroup()
{
    EESelectedGroup::FUN_005f6dfc();
}

EESelectedGroup &EESelectedGroup::FUN_005f92ff(EESelectedGroup *other)
{
    EEGroup::operator=(*other);
    mIsUnsorted = other->mIsUnsorted;
    mSavedGroup = other->mSavedGroup;
    mChanged = TMGetTime();
    return *this;
}

void EESelectedGroup::FUN_005f9329(EEComplexUnit *unit, bool isUnsorted)
{
    EEGroup::FUN_005f62fd(unit);
    if (isUnsorted)
        mIsUnsorted = true;
    if (mPlayer == EEWorld::DAT_00918300.GetOwnPlayer()) {
        gUserInterfaceThread->FUN_00662165();
        FUN_005f98c7(unit);
    }
    mChanged = TMGetTime();
}

void EESelectedGroup::FUN_005f62fd(EEComplexUnit *unit)
{
    FUN_005f9383(unit, true);
}

void EESelectedGroup::FUN_005f9383(EEComplexUnit *unit, bool isUnsorted)
{
    if (unit->mIsValid && !FUN_005f6507(unit)) {
        FUN_005f9329(unit, isUnsorted);
        mSavedGroup = NULL;
    }
}

void EESelectedGroup::FUN_005f93b0(EESavedGroup *group, bool isKept)
{
    U32 i;

    FUN_005f652a(group);
    for (i = 0; i < kSavedGroupCount; i++)
        if (mPlayer->mSavedGroups[i] == group)
            break;
    if (isKept)
        mSavedGroup = group;
    else
        mSavedGroup = NULL;
    mChanged = TMGetTime();
}

unsigned short EESelectedGroup::FUN_005f93f3()
{
    std::map<unsigned short, U32> counts;
    U32 count;
    U32 i;

    for (i = 0, count = FUN_0055d82a(); i < count; i++) {
        unsigned short area = DAT_00917bc8.FUN_0041e111(FUN_0055d81b(i));
        counts[area] = counts[area] + 1;
    }
    // compares the areas before the counts
    if (counts.size() == 1)
        return (*counts.begin()).first;
#ifdef PORT
    unsigned short area = 0;
    U32 most = 0;

    for (std::map<unsigned short, U32>::iterator at = counts.begin(); at != counts.end(); ++at)
        if ((*at).second > most) {
            most = (*at).second;
            area = (*at).first;
        }
    return area;
#else
    return (*std::max_element(counts.begin(), counts.end())).first;
#endif
}

S32 EESelectedGroup::FUN_005f667d(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEGroup::FUN_005f667d(major, minor, file);

    if (result == keseOK) {
        U32 number;
        result = file.Read(number);
        mSavedGroup = (EESavedGroup *)number;
    }
    return result;
}

void EESelectedGroup::FUN_005f6dfc()
{
    EEGroup::FUN_005f6dfc();
    mIsUnsorted = false;
    FUN_005f969d();
    mChanged = TMGetTime();
}

void EESelectedGroup::FUN_005f6e9e(EEComplexUnit *unit)
{
    EEGroup::FUN_005f6e9e(unit);
    FUN_005f98c7(unit);
    if (mPlayer == EEWorld::DAT_00918300.GetOwnPlayer())
        gUserInterfaceThread->FUN_00662165();
    mSavedGroup = NULL;
    mChanged = TMGetTime();
}

S32 EESelectedGroup::FUN_005f6f62(U32 major, U32 minor)
{
    S32 result = EEGroup::FUN_005f6f62(major, minor);

    if ((S32)mSavedGroup == -1)
        mSavedGroup = NULL;
    else
        mSavedGroup = mPlayer->mSavedGroups[(S32)mSavedGroup];
    FUN_005f969d();
    return result;
}

S32 EESelectedGroup::FUN_005f6fea(U32 major, U32 minor, FSFile &file) const
{
    U32 number = (U32)-1;
    S32 result = EEGroup::FUN_005f6fea(major, minor, file);

    if (result == keseOK) {
        for (U32 i = 0; i < kSavedGroupCount; i++)
            if (mPlayer->mSavedGroups[i] == mSavedGroup)
                number = i;
        result = file.Write(number);
    }
    return result;
}

void EESelectedGroup::FUN_005f95d3()
{
    if (mIsUnsorted) {
        FUN_005f9c29(EESGUnitSorter());
        mIsUnsorted = false;
    }
}

void EESelectedGroup::FUN_005f912f()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        if (FUN_0055d81b(i)->mIsValid != true && FUN_0055d81b(i)->mTile == NULL
            && (FUN_0055d81b(i)->mClass->mClassType != kClassAirplane || FUN_0055d81b(i)->mUnknown1d8 == NULL))
            FUN_005f6e9e(FUN_0055d81b(i));
        else
            i++;
    }
    if (mRequests.size() > 0)
        FUN_005f7699();
    if (FUN_0055d82a() > 0)
        FUN_005f969d();
}

void EESelectedGroup::FUN_005f969d()
{
    std::vector<U2DRectangle<S32> > areas;
    float reach = 1.0f;
    bool isFound = false;
    U2DRectangle<S32> area;
    U32 unitClass = 0;

    if (EEWorld::DAT_00918300.GetOwnPlayer() != NULL
        && this == EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection) {
        for (U32 i = 0; i < FUN_0055d82a(); i++) {
            EEComplexUnit *unit = FUN_0055d81b(i);
            if (unit->mClass->mClassType == kClassBuilding && unit->mUnknown340) {
                U32 index = unit->mClass->mIndex;
                if (index != kUnitClass66) {
                    for (S32 j = 0; j < 4; j++) {
                        U32 effect = unit->mUpgrade->GetField_2f0(j);
                        if (effect > 0) {
                            isFound = true;
                            unitClass = index;
                            reach = DAT_00917548.GetAreaEffect(effect)->GetReach() * unit->mUpgrade->GetUnknown84();
                            break;
                        }
                    }
                    if (isFound)
                        break;
                }
            }
        }
        if (!isFound) {
            if (DAT_009416c8 == true) {
                EEWorld::DAT_00918300.GetMap()->FUN_00517f12();
                DAT_009416c8 = false;
            }
        } else {
            for (EEUnit *other = (EEUnit *)EEWorld::DAT_00918300.GetOwnPlayer()->mFirstUnit; other != NULL;
                 other = (EEUnit *)other->mNext) {
                if (other->mClass->mIndex == unitClass) {
                    EEComplexUnit *unit = other->GetComplexUnit();
                    if (unit->mUnknown340) {
                        area.SetLeft(UMFloor(unit->mModel.GetLocation().GetX() - reach));
                        area.SetRight(UMFloor(unit->mModel.GetLocation().GetX() + reach));
                        area.SetTop(UMFloor(unit->mModel.GetLocation().GetY() - reach));
                        area.SetBottom(UMFloor(unit->mModel.GetLocation().GetY() + reach));
                        areas.push_back(area);
                    }
                }
            }
            EEWorld::DAT_00918300.GetMap()->FUN_005191ec(areas);
            DAT_009416c8 = true;
        }
    }
}

void EESelectedGroup::FUN_005f98c7(EEComplexUnit *unit)
{
    if (unit->mClass->mClassType == kClassBuilding)
        FUN_005f969d();
}

void EESelectedGroup::FUN_005f9c29(EESGUnitSorter sorter)
{
    std::sort(mUnits.begin(), mUnits.end(), sorter);
}
