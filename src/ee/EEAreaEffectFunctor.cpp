#include "EEAreaEffectFunctor.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "RTSTile.h"

EEAEExtraDamageFunctor::EEAEExtraDamageFunctor(S32 unitSet, S32 damageKind, bool isOther)
    : EEAreaEffectFunctor(NULL, NULL, 0, 0, unitSet, damageKind), mIsOther(isOther)
{
}

// (it calls its base's destructor itself, which then runs again; it does nothing)
EEAEExtraDamageFunctor::~EEAEExtraDamageFunctor()
{
    EEAreaEffectFunctor::~EEAreaEffectFunctor();
}

void EEAEExtraDamageFunctor::Slot28(EEComplexUnit *unit, EECalamity *calamity)
{
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source == NULL || source->GetPlayer()->IsEnemy(unit->GetPlayer())) {
        EEGraphicEffect *effect = mIsOther ? unit->mClass->mField_2ac : unit->mClass->mField_2b0;

        if (effect != NULL)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, effect, 0, 0, 0, 0);
        unit->mComplexUnit->mUnknown2c8++;
    }
}

void EEAEExtraDamageFunctor::Slot2c(EEComplexUnit *unit, EECalamity *calamity)
{
    unit->mComplexUnit->mUnknown2c8--;
}

EEAreaEffectFunctor::EEAreaEffectFunctor(EEGraphicEffect *placeEffect, EEGraphicEffect *unitEffect, S32 damage,
                                         U32 interval, S32 unitSet, S32 damageKind)
    : mPlaceEffect(placeEffect), mUnitEffect(unitEffect), mDamage(damage), mInterval(interval), mUnitSet(unitSet), mSteps(0)
{
    mDamageKind = damageKind;
}

EEAreaEffectFunctor::~EEAreaEffectFunctor()
{
}

bool EEAreaEffectFunctor::FUN_004a75f6(S32 classType, U32 unitClass)
{
    bool result = false;
    if (DAT_00917570.FUN_004a7618(unitClass, Slot0c()))
        result = true;
    return result;
}

void EEAreaEffectFunctor::Slot28(EEComplexUnit *unit, EECalamity *calamity)
{
    GE3DPoint location;
    location = calamity->mTargetLocation;
    S32 y = UMFloor(location.GetY());
    S32 x = UMFloor(location.GetX());
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);

    location.SetZ(tile->mTerrainType == 1 || tile->mTerrainType == 10
                      ? 0.0f
                      : EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY()));
    if (mPlaceEffect != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(unit, location, mPlaceEffect, NULL, 0);
}

void EEAreaEffectFunctor::Slot24(float milliseconds, EECalamity *calamity)
{
    calamity->mDiscreteUpdateTime = (float)mInterval;
    calamity->mTimeElapsedSinceLastUpdate += milliseconds;
    mSteps = calamity->FUN_004a8017();
}

void EEAreaEffectFunctor::Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity)
{
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (mSteps > 0) {
        S32 damage = URound(mSteps * mDamage * unit->mUpgrade->GetAttack());

        if (damage > 1) {
            if (mUnitEffect != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mUnitEffect, 0, 0, 0, 0);
            unit->FUN_006172bc(source, damage, calamity->mPlayerNumber, mDamageKind);
        }
    }
}
