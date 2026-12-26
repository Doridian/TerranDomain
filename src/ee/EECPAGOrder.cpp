#include "EECPAGOrder.h"

#include "../lle/FSFile.h"
#include "EECPAttackCommander.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroup.h"

EECPAGOrder::EECPAGOrder()
{
    mUnit = 0xffffffff;
    mSubGroup = NULL;
    mOther = NULL;
    mUnknown28 = 0;
    mKind = 0;
    mUnknown30 = 0;
    mState = 0;
    mIsSet = false;
}

EECPAGOrder::EECPAGOrder(const EECPAGOrder &other)
{
    mLocation = other.mLocation;
    mUnknown30 = other.mUnknown30;
    mUnit = other.mUnit;
    mUnknown28 = other.mUnknown28;
    mKind = other.mKind;
    mState = other.mState;
    mIsSet = other.mIsSet;
    mSubGroup = NULL;
    mOther = NULL;
    FUN_00441f22(other.mSubGroup);
    FUN_00441f01(other.mOther);
}

EECPAGOrder::~EECPAGOrder()
{
    FUN_00441dc8();
    FUN_00441db2();
}

S32 EECPAGOrder::FUN_00441d0b(U32 major, U32 minor, FSFile &file)
{
    S32 result = mLocation.FUN_0047c5f9(major, minor, file);
    U32 number;

    if (result == keseOK) {
        result = file.Read(number);
        mSubGroup = (EECPAttackSubGroup *)number;       // until FUN_00441dde
    }
    if (result == keseOK) {
        result = file.Read(number);
        mOther = (EECPAttackSubGroup *)number;
    }
    if (result == keseOK)
        result = file.Read(mUnit);
    if (result == keseOK)
        result = file.Read(mUnknown28);
    if (result == keseOK)
        result = file.Read(mKind);
    if (result == keseOK)
        result = file.Read(mState);
    if (result == keseOK)
        result = file.Read(mIsSet);
    if (result == keseOK)
        result = file.Read(mUnknown30);
    return result;
}

void EECPAGOrder::FUN_00441db2()
{
    if (mOther != NULL)
        mOther->Dereference();
    mOther = NULL;
}

void EECPAGOrder::FUN_00441dc8()
{
    if (mSubGroup != NULL)
        mSubGroup->Dereference();
    mSubGroup = NULL;
}

S32 EECPAGOrder::FUN_00441dde(U32 major, U32 minor, EECPAttackGroup *group)
{
    if (mSubGroup != NULL) {
        mSubGroup = group->mCommander->FUN_004512f3((U32)mSubGroup);
        if (mSubGroup != NULL)
            mSubGroup->Reference();
    } else {
        mSubGroup = NULL;
    }
    if (mOther != NULL) {
        mOther = group->mCommander->FUN_004512f3((U32)mOther);
        if (mOther != NULL)
            mOther->Reference();
    } else {
        mOther = NULL;
    }
    return keseOK;
}

S32 EECPAGOrder::FUN_00441e2d(U32 major, U32 minor, FSFile &file)
{
    S32 result = mLocation.FUN_0047c680(major, minor, file);
    U32 number;
    U32 own = mSubGroup != NULL ? mSubGroup->mNumber : 0;

    number = own;
    if (result == keseOK)
        result = file.Write(number);

    U32 other = mOther != NULL ? mOther->mNumber : 0;

    number = other;
    if (result == keseOK)
        result = file.Write(number);
    if (result == keseOK)
        result = file.Write(mUnit);
    if (result == keseOK)
        result = file.Write(mUnknown28);
    if (result == keseOK)
        result = file.Write(mKind);
    if (result == keseOK)
        result = file.Write(mState);
    if (result == keseOK)
        result = file.Write(mIsSet);
    if (result == keseOK)
        result = file.Write(mUnknown30);
    return result;
}

void EECPAGOrder::FUN_00441f01(EECPAttackSubGroup *other)
{
    if (mOther != other) {
        FUN_00441db2();
        mOther = other;
        if (mOther != NULL)
            mOther->Reference();
    }
}

void EECPAGOrder::FUN_00441f22(EECPAttackSubGroup *subGroup)
{
    if (subGroup != mSubGroup) {
        FUN_00441dc8();
        mSubGroup = subGroup;
        if (mSubGroup != NULL)
            mSubGroup->Reference();
    }
}

EECPAGOrder &EECPAGOrder::operator=(const EECPAGOrder &other)
{
    mLocation = other.mLocation;
    mUnit = other.mUnit;
    mUnknown28 = other.mUnknown28;
    mKind = other.mKind;
    mState = other.mState;
    mIsSet = other.mIsSet;
    mUnknown30 = other.mUnknown30;
    FUN_00441f22(other.mSubGroup);
    FUN_00441f01(other.mOther);
    return *this;
}
