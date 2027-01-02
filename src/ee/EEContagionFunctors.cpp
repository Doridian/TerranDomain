#include "EEContagionFunctors.h"

#include "../lle/UFloat.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEEDamagedEffect.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEWorld.h"

EEFireFunctor::EEFireFunctor(EEGraphicEffect *effect, S32 firstDamage, float reach, float probability, S32 damage,
                             U32 interval, S32 unitSet, S32 damageKind)
{
    mFirstDamage = firstDamage;
    mReach = reach;
    mProbability = probability;
    mDamage = damage;
    mEffect = effect;
    mEffect->Reference();
    mInterval = interval;
    mUnitSet = unitSet;
    mDamageKind = damageKind;
}

EEFireFunctor::~EEFireFunctor()
{
    mEffect->Dereference();
}

bool EEFireFunctor::FUN_004a75f6(S32 classType, U32 unitClass)
{
    bool result = false;
    if (DAT_00917570.FUN_004a7618(unitClass, Slot0c()))
        result = true;
    return result;
}

void EEFireFunctor::Slot24(float milliseconds, EECalamity *calamity)
{
    calamity->mDiscreteUpdateTime = (KEPT)mInterval;
    calamity->mTimeElapsedSinceLastUpdate += milliseconds;
    mSteps = calamity->FUN_004a8017();
}

void EEFireFunctor::Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (complexUnit != NULL)
        complexUnit->SetUnknown334(false);
    if (mSteps > 0) {
        S32 damage = mDamage * mSteps;

        if (complexUnit == NULL || complexUnit->mUnknown1cc == NULL || complexUnit->GetFirstPart() == complexUnit)
            unit->FUN_006172bc(source, damage, calamity->mPlayerNumber, mDamageKind);
    }
}

void EEFireFunctor::Slot28(EEComplexUnit *unit, EECalamity *calamity)
{
    EEComplexUnit *source = calamity->mOriginatingUnit;
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    KEPT part = mFirstDamage * 0.01f;
    S32 damage = URound(part * unit->mUpgrade->mHitPoints);

    if (complexUnit != NULL)
        complexUnit->SetUnknown334(false);
#ifdef PORT
    if (IsConquest() && complexUnit != NULL) {
        if (complexUnit->mUnknown30c == 0)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(complexUnit, mEffect, &complexUnit->mUnknown30c, 0, 0, 0);
    } else
#endif
    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(complexUnit, mEffect, 0, 0, 0, 0);
    if (complexUnit == NULL || complexUnit->mUnknown1cc == NULL || complexUnit->GetFirstPart() == complexUnit)
        unit->FUN_006172bc(source, damage, calamity->mPlayerNumber, mDamageKind);
}

void EEFireFunctor::Slot2c(EEComplexUnit *unit, EECalamity *calamity)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    if (complexUnit != NULL)
        complexUnit->SetUnknown334(unit->mClass->mField_248);
#ifdef PORT
    if (IsConquest() && complexUnit != NULL && complexUnit->mUnknown30c != 0) {
        EEEffect *effect = EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(complexUnit->mUnknown30c);

        if (effect != NULL && effect->mKind == kEffectDamagedEffect)
            ((EEEDamagedEffect *)effect)->End();
        else if (effect != NULL)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(complexUnit->mUnknown30c);
        complexUnit->mUnknown30c = 0;
    }
#endif
}

EELeprosyFunctor::EELeprosyFunctor(S32 damage, U32 interval, S32 unitSet, S32 damageKind)
    : mDamage(damage), mInterval(interval), mUnitSet(unitSet), mSteps(0)
{
    mDamageKind = damageKind;
}

EELeprosyFunctor::~EELeprosyFunctor()
{
}

bool EELeprosyFunctor::FUN_004a75f6(S32 classType, U32 unitClass)
{
    bool result = false;
    if (DAT_00917570.FUN_004a7618(unitClass, Slot0c()))
        result = true;
    return result;
}

void EELeprosyFunctor::Slot28(EEComplexUnit *unit, EECalamity *calamity)
{
    if (unit->mClass->mField_2a0 != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, unit->mClass->mField_2a0, 0, 0, 0, 0);
}

void EELeprosyFunctor::Slot24(float milliseconds, EECalamity *calamity)
{
    calamity->mDiscreteUpdateTime = (KEPT)mInterval;
    calamity->mTimeElapsedSinceLastUpdate += milliseconds;
    mSteps = calamity->FUN_004a8017();
}

void EELeprosyFunctor::Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity)
{
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (mSteps > 0) {
        S32 damage = mDamage * mSteps;
        S32 most = unit->mHitPoints - 1;

        if (damage >= most)
            damage = most;
        if (damage > 1)
            unit->FUN_006172bc(source, damage, calamity->mPlayerNumber, mDamageKind);
    }
}

EEPlagueFunctor::EEPlagueFunctor(float reach, float probability, S32 damage, U32 interval, S32 unitSet, S32 damageKind)
{
    mReach = reach;
    mDamage = damage;
    mProbability = probability;
    mInterval = interval;
    mUnitSet = unitSet;
    mDamageKind = damageKind;
}

EEPlagueFunctor::~EEPlagueFunctor()
{
}

bool EEPlagueFunctor::FUN_004a75f6(S32 classType, U32 unitClass)
{
    bool result = false;
    if (DAT_00917570.FUN_004a7618(unitClass, Slot0c()))
        result = true;
    return result;
}

void EEPlagueFunctor::Slot24(float milliseconds, EECalamity *calamity)
{
    calamity->mDiscreteUpdateTime = (KEPT)mInterval;
    calamity->mTimeElapsedSinceLastUpdate += milliseconds;
    mSteps = calamity->FUN_004a8017();
}

void EEPlagueFunctor::Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity)
{
    if (mSteps > 0)
        unit->FUN_006172bc(calamity->mOriginatingUnit, mDamage * mSteps, calamity->mPlayerNumber, mDamageKind);
    if (unit->mComplexUnit != NULL)
        unit->mComplexUnit->SetUnknown334(false);
}

void EEPlagueFunctor::Slot28(EEComplexUnit *unit, EECalamity *calamity)
{
    if (unit->mClass->mField_2a4 != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, unit->mClass->mField_2a4, 0, 0, 0, 0);
    if (unit->mComplexUnit != NULL)
        unit->mComplexUnit->SetUnknown334(false);
}

void EEPlagueFunctor::Slot2c(EEComplexUnit *unit, EECalamity *calamity)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    if (complexUnit != NULL)
        complexUnit->SetUnknown334(unit->mClass->mField_248);
}
