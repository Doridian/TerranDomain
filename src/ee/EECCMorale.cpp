#include "EECCMorale.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "DbRows.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEContagionFunctors.h"
#include "EEContagionManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

EECCMorale::EECCMorale()
{
    mBeginSound = NULL;
    mSoundObject = NULL;
    mBeginEffect = NULL;
    mWait = 0;
}

EECCMorale::~EECCMorale()
{
    if (mBeginEffect != NULL)
        mBeginEffect->Dereference();
}

void EECCMorale::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mBeginSound = EESoundObject::FUN_00405a58(row.field_d4);
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d8);
    if (row.field_94 > 0) {
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
        mWait = mBeginEffect->mField_8c;
    }
    mIsOther = row.field_cd;
}

void EECCMorale::Slot24(EECalamity *calamity)
{
    calamity->mBoolPlaceHolder1 = false;
}

void EECCMorale::Slot28(EEPlayer *player, bool used)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d15a2(used);
    if (mBeginSound != NULL)
        mBeginSound->FUN_004d49a6();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
}

void EECCMorale::Slot34(EEPlayer *player)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d164b();
    if (mBeginSound != NULL)
        mBeginSound->FUN_004d4aee();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

bool EECCMorale::Slot04(EECalamity *calamity)
{
    bool result = false;
    EEComplexUnit *unit = NULL;
    S32 effect;

    if (calamity->FUN_004a8058(unit)) {
        if (mBeginEffect != NULL && calamity->mOriginatingUnit != NULL) {
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df(calamity->mOriginatingUnit, unit->mComplexUnit, mBeginEffect,
                                                             &effect);
            calamity->mEffectHandle = effect;
        }
        calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
            mBeginSound->GetSound(), mBeginSound->GetField_7c(), 0.0f, 1.0f, mBeginSound->IsLooping(), NULL));
        if (calamity->mSound != NULL)
            calamity->mSound->Dereference();
        result = true;
    }
    return result;
}

void EECCMorale::Slot08(EECalamity *calamity)
{
    EEComplexUnit *unit;

    if (calamity->FUN_004a8058(unit)) {
        if (mIsOther)
            unit->mComplexUnit->mUnknown2c4--;
        else
            unit->mComplexUnit->mUnknown2c8--;
        if (calamity->mEffectHandle != kNoEffect.mID) {
            EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(calamity->mEffectHandle);
            calamity->mEffectHandle = kNoEffect.mID;
        }
    }
    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
}

S32 EECCMorale::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);

    if (calamity->GetTimeAlive() >= (float)mWait) {
        if (mSoundObject != NULL)
            FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
        if (!calamity->mBoolPlaceHolder1) {
            calamity->mBoolPlaceHolder1 = true;
            EEComplexUnit *unit;
            calamity->FUN_004a8058(unit);
            EEGraphicEffect *shown = unit->mClass->mField_2a8;
            if (shown != NULL) {
                S32 effect;
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, shown, &effect, 0, 0, 0);
                if (calamity->mEffectHandle != kNoEffect.mID) {
                    EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(calamity->mEffectHandle);
                    calamity->mEffectHandle = kNoEffect.mID;
                }
                calamity->mEffectHandle = effect;
            }
            if (mIsOther)
                unit->mComplexUnit->mUnknown2c4++;
            else
                unit->mComplexUnit->mUnknown2c8++;
            if (mSoundObject != NULL)
                gSoundManager->Play(mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f,
                                    mSoundObject->IsLooping(), NULL);
        }
    } else
        FUN_004a8874(calamity, mBeginSound, -1.0f, 15.0f, true);
    return result;
}

bool EECCMorale::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    bool result = false;
    if (target->mLink != NULL && DAT_00917570.FUN_004a7618(target->mClass->GetIndex(), FUN_004a8a2c()))
        result = true;
    return result;
}
