#include "EEUnitClassUpgrade.h"

#include "../lle/FSFileSpec.h"
#include "../lle/UMath.h"
#include "EEAEManager.h"
#include "EEButtonObject.h"
#include "EEDatabase.h"
#include "EEGraphicObject.h"
#include "EESoundObject.h"

#include <math.h>
#include <stdio.h>
#include <windows.h>

static U32 DAT_009424b8;               // which of the two is next: one after the other, whoever asks
static U32 DAT_009424bc;

static Class_004cfb95 DAT_009424b4;
static Class_004cfb95 DAT_009424b0;

EEUnitClassUpgrade::EEUnitClassUpgrade(EEUnitClass *unitClass)
{
    mUnitClass = unitClass;
    mName = "";
    mReferenceCount = 0;
    mClassReferenceCount = 0;
    mIsLoading = false;
    mIsClassLoading = false;
    FUN_00627942();
}

EEUnitClassUpgrade::~EEUnitClassUpgrade()
{
    S32 i;

    if (mReferenceCount > 0) {
        for (i = 0; i < 2; i++) {
            if (mField_154[i] != NULL)
                mField_154[i]->FUN_004d4aee();
        }
        for (i = 0; i < 2; i++) {
            if (mField_15c[i] != NULL)
                mField_15c[i]->FUN_004d4aee();
        }
        if (mField_164 != NULL)
            mField_164->FUN_004d4aee();
        if (mField_150 != NULL)
            mField_150->FUN_004d4aee();
        if (mGraphic != NULL)
            mGraphic->FUN_004d343b();
    }
}

void EEUnitClassUpgrade::FUN_00627855(EEUnitClassUpgrade *from)
{
    mImprovement.FUN_006267ee(from, from->FUN_006278d8());
}

void EEUnitClassUpgrade::FUN_00627872(FSFileSpec &file)
{
    UWideString name;

    if (mReferenceCount > 0)
        fprintf(file, "\t%s has a media count of %d\n", (const char *)mUnitClass->mName, mReferenceCount);
}

EESoundObject *EEUnitClassUpgrade::FUN_006278b7(U32 index)
{
    if (index == -1) {
        index = DAT_009424b8;
        DAT_009424b8 = DAT_009424b8 - 1 & 1;
    }
    return mField_154[index];
}

EEUnitClassImprovement *EEUnitClassUpgrade::FUN_006278d8()
{
    return &mImprovement;
}

EESoundObject *EEUnitClassUpgrade::FUN_006278dc(U32 index)
{
    if (index == -1) {
        index = DAT_009424bc;
        DAT_009424bc = DAT_009424bc - 1 & 1;
    }
    return mField_15c[index];
}

void EEUnitClassUpgrade::FUN_006278fd(UWideString &text, U32 kind, S32 level)
{
    mImprovement.FUN_0062695f(this, level, kind, text);
}

void EEUnitClassUpgrade::FUN_00627915(UWideString &text, U32 kind)
{
    mImprovement.FUN_00626e74(mUnitClass, kind, text);
}

void EEUnitClassUpgrade::FUN_0062792b(U32 kind, S32 count)
{
    mImprovement.FUN_00627078(mUnitClass, this, kind, count);
}

void EEUnitClassUpgrade::FUN_00627942()
{
    S32 i;

    mButton = mUnitClass->mButton;
    FUN_00627fed(mUnitClass->mGraphic);
    for (i = 0; i < 2; i++)
        FUN_00627ebb(mUnitClass->mField_154[i], i);
    FUN_00627f25(mUnitClass->mField_150);
    FUN_00627f89(mUnitClass->mField_164);
    for (i = 0; i < 2; i++)
        FUN_006281bb(mUnitClass->mField_15c[i], i);
    for (i = 0; i < 7; i++)
        mTimes[i] = mUnitClass->mTimes[i];
    mField_e8 = mUnitClass->GetField_e8();
    FUN_0062814d(mUnitClass->GetRange());
    mAreaEffect = mUnitClass->GetAreaEffect();
    mLineOfSight = mUnitClass->GetLineOfSight();
    mAcceleration = mUnitClass->GetAcceleration();
    mSpeed = mUnitClass->GetSpeed();
    mAngularAcceleration = mUnitClass->GetAngularAcceleration();
    mMaxAngularVelocity = mUnitClass->GetMaxAngularVelocity();
    mTurretMaxAngularVelocity = mUnitClass->GetTurretMaxAngularVelocity();
    for (i = 0; i < kArmorCount; i++)
        mArmor[i] = mUnitClass->mArmor[i];
    mReloadTime = mUnitClass->mReloadTime;
    mAttack = mUnitClass->mAttack;
    mWorkRate = mUnitClass->mWorkRate;
    mFlightTime = mUnitClass->mFlightTime;
    mField_38c = mUnitClass->mField_38c;
    mLeadership = mUnitClass->mLeadership;
    mMaxObjectsCarried = mUnitClass->mMaxObjectsCarried;
    mRepairRate = mUnitClass->mRepairRate;
    mHitPoints = mUnitClass->mHitPoints;
    mCarryAmount = mUnitClass->mCarryAmount;
    mHealingPoints = mUnitClass->mHealingPoints;
    mField_219 = mUnitClass->mField_219;
    mBuildOnElevation = mUnitClass->mBuildOnElevation;
    mConvertBuilding = mUnitClass->mConvertBuilding;
    mConvertPriest = mUnitClass->mConvertPriest;
    mField_240 = mUnitClass->GetField_240();
    mConversionPercent = mUnitClass->GetConversionPercent();
    mUnknown90 = mUnitClass->GetUnknown444();
    mUnknown94 = mUnitClass->GetUnknown44c();
    mUnknown84 = mUnitClass->GetUnknown428();
    mPower = mUnitClass->mPower;
    if (mAcceleration < mSpeed)
        mUnknownbc = mAcceleration;
    else
        mUnknownbc = mSpeed;
    mPerAcceleration = 1.0f / mAcceleration;
    mPerAngularAcceleration = 1.0f / mAngularAcceleration;
    mPerMaxAngularVelocity = 1.0f / mMaxAngularVelocity;
    mPerSpeed = 1.0f / mSpeed;
    mPerTurretMaxAngularVelocity = 1.0f / mTurretMaxAngularVelocity;
    mImprovement.FUN_00627412(mUnitClass, this);
    for (i = 0; i < 4; i++)
        mField_2f0[i] = mUnitClass->GetField_2f0(i);
    mField_350 = mUnitClass->mField_350;
    mUnknown160 = true;
    mUnknownf8 = 0.5f;
#ifdef PORT
    mCanEnter = 0;
    for (U32 terrain = 0; terrain < sizeof(mUnitClass->mCanEnter); terrain++)
        SetCanEnter(terrain, mUnitClass->mCanEnter[terrain]);
    if (mUnitClass->mField_3ac)
        SetCanEnter(kThroughWoods, true);
    mRegeneration = mUnitClass->mField_1e4;
#endif
}

S32 EEUnitClassUpgrade::FUN_00627c45(U32 major, U32 minor, FSFile &file)
{
    S32 result = mName.Load(file);

    if (result == keseOK)
        result = mImprovement.FUN_00627452(mUnitClass, this, major, minor, file);
    return result;
}

void EEUnitClassUpgrade::FUN_00627c75(EEPlayer *player)
{
    DAT_009424b0.Enter();
    if (mClassReferenceCount == 0) {
        mClassReferenceCount = 1;
        mIsClassLoading = true;
        DAT_009424b0.Leave();
        mUnitClass->FUN_00621544(player);
        DAT_009424b0.Enter();
        mIsClassLoading = false;
    } else {
        mClassReferenceCount++;
        DAT_009424b0.Leave();
        while (mIsClassLoading == true)
            Sleep(1);
        DAT_009424b0.Enter();
    }
    DAT_009424b0.Leave();
}

void EEUnitClassUpgrade::FUN_00627d0f(EEPlayer *player, unsigned char which)
{
    DAT_009424b4.Enter();
    if (mReferenceCount == 0) {
        mReferenceCount = 1;
        mIsLoading = true;
        DAT_009424b4.Leave();
        if (which & kUpgradeMedia74 && mField_154[0] != NULL && mField_154[0]->FUN_004d49a6() != keseOK)
            mField_154[0] = NULL;
        if (which & kUpgradeMedia78 && mField_154[1] != NULL && mField_154[1]->FUN_004d49a6() != keseOK)
            mField_154[1] = NULL;
        if (which & kUpgradeMedia7c && mField_15c[0] != NULL && mField_15c[0]->FUN_004d49a6() != keseOK)
            mField_15c[0] = NULL;
        if (which & kUpgradeMedia80 && mField_15c[1] != NULL && mField_15c[1]->FUN_004d49a6() != keseOK)
            mField_15c[1] = NULL;
        if (which & kUpgradeMedia70 && mField_164 != NULL && mField_164->FUN_004d49a6() != keseOK)
            mField_164 = NULL;
        if (which & kUpgradeMedia6c && mField_150 != NULL && mField_150->FUN_004d49a6() != keseOK)
            mField_150 = NULL;
        if (which & kUpgradeMediaGraphic && mGraphic != NULL)
            mGraphic->FUN_004d29bc();
        mButton->FUN_004cfdcd();
        for (S32 i = 0; i < 4; i++)
            DAT_00917548.FUN_00663cd4(mField_2f0[i]);
        mUnitClass->FUN_00621605(player);
        DAT_009424b4.Enter();
        mIsLoading = false;
    } else {
        mReferenceCount++;
        DAT_009424b4.Leave();
        while (mIsLoading == true)
            Sleep(1);
        DAT_009424b4.Enter();
    }
    DAT_009424b4.Leave();
}

S32 EEUnitClassUpgrade::FUN_00627e8f(U32 major, U32 minor, FSFile &file)
{
    S32 result = mName.Save(file);

    if (result == keseOK)
        result = mImprovement.FUN_0062769b(major, minor, file);
    return result;
}

void EEUnitClassUpgrade::FUN_00627ebb(EESoundObject *sound, S32 index)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount > 0 && mField_154[index] != NULL)
        mField_154[index]->FUN_004d4aee();
    mField_154[index] = sound;
    if (mReferenceCount > 0 && sound != NULL)
        sound->FUN_004d49a6();
    DAT_009424b4.Leave();
}

void EEUnitClassUpgrade::FUN_00627f25(EESoundObject *sound)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount > 0 && mField_150 != NULL)
        mField_150->FUN_004d4aee();
    mField_150 = sound;
    if (mReferenceCount > 0 && sound != NULL)
        sound->FUN_004d49a6();
    DAT_009424b4.Leave();
}

void EEUnitClassUpgrade::FUN_00627f89(EESoundObject *sound)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount > 0 && mField_164 != NULL)
        mField_164->FUN_004d4aee();
    mField_164 = sound;
    if (mReferenceCount > 0 && sound != NULL)
        sound->FUN_004d49a6();
    DAT_009424b4.Leave();
}

void EEUnitClassUpgrade::FUN_00627fed(EEGraphicObject *graphic)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount > 0 && mGraphic != NULL)
        mGraphic->FUN_004d343b();
    mGraphic = graphic;
    if (mReferenceCount > 0 && graphic != NULL)
        graphic->FUN_004d29bc();
    DAT_009424b4.Leave();
}

void EEUnitClassUpgrade::FUN_00628051(float speed)
{
    KEPT factor = speed / mUnitClass->GetSpeed();

    mSpeed = speed;
    mAcceleration = mUnitClass->GetAcceleration() * factor;
    mAngularAcceleration = mUnitClass->GetAngularAcceleration() * factor;
    mMaxAngularVelocity = mUnitClass->GetMaxAngularVelocity() * factor;
    mTurretMaxAngularVelocity = mUnitClass->GetTurretMaxAngularVelocity() * factor;
    mPerAcceleration = 1.0f / mAcceleration;
    mPerAngularAcceleration = 1.0f / mAngularAcceleration;
    mPerMaxAngularVelocity = 1.0f / mMaxAngularVelocity;
    mPerSpeed = 1.0f / speed;
    mPerTurretMaxAngularVelocity = 1.0f / mTurretMaxAngularVelocity;
}

void EEUnitClassUpgrade::FUN_006280e9(EEButtonObject *button)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount > 0 && mButton != NULL)
        mButton->FUN_004d031c();
    mButton = button;
    if (mReferenceCount > 0 && button != NULL)
        button->FUN_004cfdcd();
    DAT_009424b4.Leave();
}

void EEUnitClassUpgrade::FUN_0062814d(float range)
{
    KEPT cosine = UMCos(0.7853982f);           // 45 degrees

    mRange = range;
    EEUnitClass *projectile = mUnitClass->mField_dc;
    if (projectile != NULL) {
        if (projectile->mClassType == kClassBomb)
            mUnknownc0 = projectile->GetSpeed();
        else
            mUnknownc0 = (KEPT)sqrt(projectile->GetAcceleration() * range / (2.0f * (cosine * cosine)));
    } else
        mUnknownc0 = 0.0f;
}

void EEUnitClassUpgrade::FUN_006281bb(EESoundObject *sound, S32 index)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount > 0 && mField_15c[index] != NULL)
        mField_15c[index]->FUN_004d4aee();
    mField_15c[index] = sound;
    if (mReferenceCount > 0 && sound != NULL)
        sound->FUN_004d49a6();
    DAT_009424b4.Leave();
}

void EEUnitClassUpgrade::FUN_00628225(EEPlayer *player)
{
    while (mIsClassLoading == true)
        Sleep(1);
    DAT_009424b0.Enter();
    if (mClassReferenceCount == 1) {
        mClassReferenceCount = 0;
        mUnitClass->FUN_00623d3e(player);
    } else
        mClassReferenceCount--;
    DAT_009424b0.Leave();
}

void EEUnitClassUpgrade::FUN_00628285(EEPlayer *player)
{
    S32 i;

    while (mIsLoading == true)
        Sleep(1);
    DAT_009424b4.Enter();
    if (mReferenceCount != 0) {
        if (mReferenceCount == 1) {
            mReferenceCount = 0;
            for (i = 0; i < 2; i++) {
                if (mField_154[i] != NULL)
                    mField_154[i]->FUN_004d4aee();
            }
            for (i = 0; i < 2; i++) {
                if (mField_15c[i] != NULL)
                    mField_15c[i]->FUN_004d4aee();
            }
            if (mField_164 != NULL)
                mField_164->FUN_004d4aee();
            if (mField_150 != NULL)
                mField_150->FUN_004d4aee();
            if (mGraphic != NULL)
                mGraphic->FUN_004d343b();
            mButton->FUN_004d031c();
            for (i = 0; i < 4; i++)
                DAT_00917548.FUN_00663d94(mField_2f0[i]);
            mUnitClass->FUN_00623dff(player);
        } else
            mReferenceCount--;
    }
    DAT_009424b4.Leave();
}
