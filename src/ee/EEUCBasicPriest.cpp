#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUCBasicPriest.h"

#include "../lle/SESoundManager.h"
#include "../lle/URandom.h"
#include "Class_0052aa81.h"
#include "DbFamily.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Powers.h"
#include "EETechTree.h"
#include "UnitClassRows.h"
#endif

const U32 kEffectConversion = 94;
const S32 kPowerTime = 5000;                    // how long it takes to get more power

// whether a try to convert works (our name)
inline bool IsLucky(float ease, float resistance, float percent)
{
    return gPhysicsThread->mRandom.Generate() <= (1.0f - resistance) * ease * percent;
}

S32 EEUCBasicPriest::FUN_005ffeea(EEComplexUnit *unit)
{
    S32 most = DAT_00917bb0.GetField_10(46);

    return max(min(most, unit->mUpgrade->mPower), 0);
}

void EEUCBasicPriest::FUN_005fff1b(EEComplexUnit *unit)
{
    if (unit->GetPower() >= FUN_005ffeea(unit)) {
        EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
        EEUnit *target = goal->mTargetUnit;
        if (target->GetPlayer() != unit->GetPlayer()
            && unit->GetPlayer()->mIsEnemy[target->GetPlayer()->mPlayerNumber]) {
            if (unit->mUnknown2bc == -1) {
                U32 effect;
                if (EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(target, EEGraphicEffect::FUN_00404c83(kEffectConversion),
                                                                     &effect, 0, 0, 0) == 0)
                    unit->SetUnknown2bc(effect);
#ifdef PORT
                StartTowerEffects(unit);
#endif
            }
            if (!EEWorld::DAT_00918300.mUnknownba0
                && gPhysicsThread->mTime - unit->mUnknown300 >= (U32)mField_394) {
                S32 passed = (S32)(gPhysicsThread->mUnknown8c * -1000.0f);
                U32 time = unit->mUnknown2b8 - passed;
                if (time >= 1000) {
                    // each second it may work
#ifdef PORT
                    float kept = target->GetUpgrade()->GetField_240();
                    if (kept == 1.0f && target->mClass->mIndex == kTownCenter && CanAdapt(unit, target))
                        kept = 0.99f;
                    if (IsLucky(target->GetPlayer()->GetUnknowna34(), kept,
#else
                    if (IsLucky(target->GetPlayer()->GetUnknowna34(), target->GetUpgrade()->GetField_240(),
#endif
                                unit->GetUpgrade()->GetConversionPercent())
                        && (target->mLink == NULL || !IS_UNTOUCHABLE(target->mComplexUnit)))
                        FUN_006000c6(unit, target);
                    else
                        unit->SetUnknown2b8(time - 1000);
                } else
                    unit->SetUnknown2b8(time);
            }
        } else {
            unit->FUN_005e9641();
            unit->FUN_005eae25(0);
#ifdef PORT
            EndTowerEffects(unit);
#endif
            if (unit->mCurrentGoal == NULL)
                unit->FUN_005efcf0(kStateIdle);
            FUN_0061ad41(unit);
        }
    }
}

void EEUCBasicPriest::FUN_006000c6(EEComplexUnit *unit, EEUnit *target)
{
    std::vector<EEComplexUnit *> units;
    GE3DPoint location;
    EEPlayer *player = target->GetPlayer();

    unit->FUN_005e9641();
#ifdef PORT
    EndTowerEffects(unit);
#endif
    EEComplexUnit *converted = FUN_00638670(target, unit->GetPlayer()->GetPlayerNumber(), true);
    EEUnitClassUpgrade *upgrade = converted->mUpgrade;
    if (unit->GetPlayer()->mUnknownb3d == true) {
        // those around it, too
        converted->mModel.GetLocation().GetPosition(location);
        FUN_00635f39(location, DAT_00917bb0.mRows[35].field_0, units);
        for (S32 i = units.size() - 1; i >= 0; i--) {
            EEUnit *other = At(units, i);
            bool isImmune;
            if (other->GetComplexUnit() != NULL && other->GetTile()->FUN_0044e46e(unit->GetPlayer()) == true
                && FUN_00600381(unit, other->GetComplexUnit(), &isImmune))
                FUN_00638670(other, unit->GetPlayer()->GetPlayerNumber(), true);
        }
    }
    unit->SetPower(unit->mPower - FUN_005ffeea(unit));
    unit->SetUnknown300(0);
    EESoundObject *sound = upgrade->mField_150;
    if (sound != NULL) {
        EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();
        if (unit->mPlayer == own || player == own)
            gSoundManager->Play(sound->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
}

void EEUCBasicPriest::FUN_0061ad41(EEComplexUnit *unit)
{
    unit->FUN_005e9641();
    unit->FUN_005e974d();
#ifdef PORT
    EndTowerEffects(unit);
#endif
    switch (unit->GetState()) {
    case kStateConvertEnemyUnit:
        unit->SetPhysicsAction(1);
        unit->SetUnknown2ac(0);
        unit->FUN_005efd6d(9, -1, false);
        if (unit->mUnknown300 == 0) {
            unit->SetUnknown300(gPhysicsThread->mTime);
            unit->SetUnknown2b8(0);
            EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
            EEUnit *target = goal->mTargetUnit;
            U2DPoint<S32> from = unit->GetTilePoint();
            EEPlayer *player = target->GetPlayer();
            player->mEvents.FUN_0055edd2(target->GetTilePoint(), from, 1, player, -1, false);
        }
        unit->FUN_005e9770();
        break;
    case kStateWaitForReload:
        unit->SetPhysicsAction(3);
        break;
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

bool EEUCBasicPriest::FUN_00600381(EEComplexUnit *unit, EEUnit *target, bool *isProtected)
{
    S32 needed = FUN_005ffeea(unit);
    bool result = false;
    EEUnitClass *targetClass = target->mClass;
    EEUnitClassUpgrade *targetUpgrade = target->mUpgrade;
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;

    if (target->GetPlayer() != unit->GetPlayer()
        && unit->GetPlayer()->mIsEnemy[target->GetPlayer()->mPlayerNumber] && upgrade->mConversionPercent > 0.0f
        && !IS_UNTOUCHABLE((EEComplexUnit *)target)) {
        S32 ammo;
        S32 family;
#ifdef PORT
        if ((targetUpgrade->mField_240 < 1.0f || (targetClass->mIndex == kTownCenter && CanAdapt(unit, target)))
            && target->mHitPoints > 0
#else
        if (targetUpgrade->mField_240 < 1.0f && target->mHitPoints > 0
#endif
            && (ammo = mAmmoType, family = targetClass->mFamily, targetClass->FUN_00605664())
            && DAT_008d200c[family][ammo] != 0.0f
#ifdef PORT
            && (!(targetClass->mClassType == mClassType
                  || (mClassType == kClassPriestTower && targetClass->mClassType == kClassLandPriest))
                || upgrade->mConvertPriest)
            && unit->mPower >= needed
#else
            && (targetClass->mClassType != mClassType || upgrade->mConvertPriest) && unit->mPower >= needed
#endif
#ifdef PORT
            && (!targetClass->Slot54() || upgrade->mConvertBuilding
                || (CanAdapt(unit, target) && unit->GetPlayer()->mTechTree->GetCurrentEpoch() >= 2))) {
#else
            && (!targetClass->Slot54() || upgrade->mConvertBuilding)) {
#endif
            result = true;
            if (!unit->mClass->mIsInSet38 && !target->mClass->mIsInSet38) {
                *isProtected = ((EEComplexUnit *)target)->FUN_005ec271(4);
                result = !*isProtected;
            }
        } else
            result = false;
    }
#ifdef PORT
    if (result && mClassType == kClassPriestTower)          // it can't go nearer
        result = unit->GetIsWithin((EEComplexUnit *)target, upgrade->mRange * upgrade->mRange);
#endif
    return result;
}

void EEUCBasicPriest::FUN_00621605(EEPlayer *player)
{
    EEGraphicEffect::FUN_00404c83(kEffectConversion)->FUN_004d15a2(false);
    EEUnitClass::FUN_00621605(player);
}

S32 EEUCBasicPriest::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    EEUGAttackUnit *goal;
    bool isProtected;

    switch (trigger) {
    case kTriggerEnemyUnitConverted:
        if (unit->GetCurrentGoal() != NULL) {
            goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
            if (goal != NULL) {
                EEPlayer *player = goal->mTargetUnit->GetPlayer();
                if (player == unit->GetPlayer() || !unit->GetPlayer()->mIsEnemy[player->mPlayerNumber])
                    result = 1;
            }
        }
        break;
    case kTriggerGoalIsConversion:
        if (unit->GetCurrentGoal() != NULL) {
            goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
#ifdef PORT
            if (goal != NULL && IsToConvert(unit, goal))
#else
            if (goal != NULL)
#endif
                result = 1;
        }
        break;
#ifdef PORT
    case kTriggerGoalIsNotConversion:
        if (!IsConquest())
            return EEUnitClass::FUN_0061b677(unit, trigger);
        goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
        result = goal == NULL || !IsToConvert(unit, goal);
        break;
#endif
    case kTriggerConvertGoalStillValid:
        if (unit->GetCurrentGoal() != NULL) {
            goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
            if (goal != NULL) {
                EEUnit *target = goal->mTargetUnit;
                if (target != NULL) {
                    if (target->mLink == NULL || !IS_UNTOUCHABLE(goal->mTargetUnit->mComplexUnit))
                        result = 1;
                }
            }
        }
        break;
    case kTriggerHasEnoughManaForConversion:
        if (unit->mUnknown1dc != NULL) {
            if (unit->GetPower() >= FUN_005ffeea(unit->mUnknown1dc))
                result = 1;
        }
        break;
    case kTriggerAttackerIsLegalConversionTarget:
        if (unit->mUnknown1dc != NULL) {
            if (FUN_00600381(unit, unit->mUnknown1dc, &isProtected))
                result = 1;
        }
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

void EEUCBasicPriest::FUN_00623dff(EEPlayer *player)
{
    EEGraphicEffect::FUN_00404c83(kEffectConversion)->FUN_004d164b();
    EEUnitClass::FUN_00623dff(player);
}

void EEUCBasicPriest::FUN_00604e69(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    unit->SetUnknown29c(unit->mHitPoints);
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap) {
        mPhysicsModel->FUN_00549f82(unit);
        unit->FUN_0060086a();
        unit->FUN_005fe930();
    }
    FUN_00606844(unit);
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    FUN_00625842(unit);
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    if (mIsInSet81) {
        unit->FUN_00600822();
        EEUnitGoal *goal = unit->mCurrentGoal;
        if (goal != NULL && goal->mKind == kGoalHealUnit)
            goal->FUN_0060d7a5(unit);
    }
    if (REGENERATION(unit, this) != 0)
        FUN_00625b47(unit);
    FUN_006048ab(unit);
    if (mField_38c > 0 && !EEWorld::DAT_00918300.mUnknownba0) {
        S32 left = unit->mUnknown2cc - gPhysicsThread->mTickMilliseconds;
        if (left <= 0) {
            S32 power = unit->GetUpgrade()->GetField_38c() + unit->GetPower();
            S32 most = unit->GetUpgrade()->GetPower();
            unit->SetPower(SMALLER(power, most));
            left = kPowerTime;
        }
        unit->SetUnknown2cc(left);
    }
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateWaitForReload:
        FUN_0062405b(unit, passed, frame);
        break;
    case kStateConvertEnemyUnit:
        FUN_005fff1b(unit);
        return;
    case kStateResourcesRotting:
        return;
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
    unit->SetUnknown300(0);
    unit->FUN_005e9641();
#ifdef PORT
    EndTowerEffects(unit);
#endif
}

void EEUCBasicPriest::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

#ifndef EEUCBasicPriest                  // EEUCBuildingAsPriest.cpp defines it
void EEComplexUnit::FUN_00600822()
{
    KEPT left = mUnknown22c;

    if (left > 0.0f) {
        left -= gPhysicsThread->mTickTime * 0.001f;
        if (left < 0.0f)
            left = 0.0f;
        SetUnknown22c(left);
    }
}

void EEComplexUnit::FUN_0060086a()
{
    if (FUN_006178fb()->FUN_0040dd91() != 0)
        mClass->FUN_0062428c(this);
}
#endif

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCBasicPriest::Slot10()
{
    return true;
}

void EEUCBasicPriest::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
}
