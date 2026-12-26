#include "EECCHurricane.h"

#include "../lle/UFloat.h"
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
#include "EEPlayer.h"
#include "EEUnitClassUpgrade.h"

EECCHurricane::EECCHurricane()
{
    mUnitEffect = NULL;
    mHitEffect = NULL;
    mBeginEffect = NULL;
    mSoundObject = NULL;
}

EECCHurricane::~EECCHurricane()
{
    if (mUnitEffect != NULL)
        mUnitEffect->Dereference();
    if (mHitEffect != NULL)
        mHitEffect->Dereference();
    if (mBeginEffect != NULL)
        mBeginEffect->Dereference();
}

void EECCHurricane::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    if (row.field_94 != 0) {
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
    }
    if (row.field_98 != 0) {
        mUnitEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
        mUnitEffect->Reference();
    }
    if (row.field_9c != 0) {
        mHitEffect = EEGraphicEffect::FUN_00404c83(row.field_9c);
        mHitEffect->Reference();
    }
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
    mDamage = row.field_b4;
    mEdgeDistance = row.field_c8;
    mInterval = row.field_b8;
    mReach = row.field_64;
    mUnitClass = row.field_b0;
    mIsOnWater = row.field_cd;
}

void EECCHurricane::Slot24(EECalamity *calamity)
{
    calamity->mIntPlaceHolder1 = 0;
}

void EECCHurricane::Slot28(EEPlayer *player, bool used)
{
    mUnitEffect->FUN_004d15a2(used);
    if (mHitEffect != NULL)
        mHitEffect->FUN_004d15a2(used);
    mSoundObject->FUN_004d49a6();
    if (used == true)
        player->FUN_0055cd84(mUnitClass);
    player->FUN_00558cb6(mUnitClass, 0x7f);
    player->FUN_00558c93(mUnitClass);
}

void EECCHurricane::Slot34(EEPlayer *player)
{
    if (mUnitEffect != NULL)
        mUnitEffect->FUN_004d164b();
    if (mHitEffect != NULL)
        mHitEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
    player->FUN_0055c0a2(mUnitClass);
    player->FUN_0055c07f(mUnitClass);
}

bool EECCHurricane::Slot04(EECalamity *calamity)
{
    GE3DPoint location;

    calamity->mHeight = mUnitEffect->GetField_7c();
    if (mBeginEffect != NULL && calamity->mOriginatingUnit != NULL) {
        float height = calamity->mHeight;
        location = calamity->mTargetLocation;
        location.SetZ(height + location.GetZ());
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(calamity->mOriginatingUnit, location, mBeginEffect, NULL, 0);
    }
    return true;
}

bool EECCHurricane::FUN_004aad83(EECalamity *calamity)
{
    GETransformation place;
    bool result = false;
    GE3DPoint location;
    location.Copy(calamity->mTargetLocation);
    float half = EEUnitClass::FUN_005e7c16(mUnitClass)->mField_194 * 0.5f;

    location.SetX(location.GetX() - half);
    location.SetY(location.GetY() - half);
    location.SetZ(calamity->mHeight);
    place.SetPosition(location);
    EEUnit *unit = FUN_004a9492(calamity, mUnitClass, place, -1);
    if (unit != NULL) {
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mUnitEffect, NULL, 0, 0, 0);
        unit->mComplexUnit->FUN_005eff65(true, false, true);
        calamity->FUN_004a8577((EEComplexUnit *)unit);
        result = true;
    }
    return result;
}

void EECCHurricane::Slot2c(EECalamity *calamity)
{
    calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
        mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
    if (calamity->mSound != NULL)
        calamity->mSound->Dereference();
}

void EECCHurricane::Slot08(EECalamity *calamity)
{
    EEComplexUnit *unit = NULL;

    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
    calamity->FUN_004a8058(unit);
    if (unit != NULL) {
        unit->FUN_00616c31(false, false, false);
        unit->GetPlayer()->FUN_00559e80(unit);
        calamity->FUN_004a8577(NULL);
    }
}

S32 EECCHurricane::Slot38(EECalamity *calamity, float milliseconds)
{
    std::vector<EEComplexUnit *> units;
    GE3DPoint location;
    EEPlayer *world = EEWorld::DAT_00918300.GetPlayer(0);
    EEComplexUnit *hurricane = NULL;
    EEGraphicEffect *effect = NULL;

    // no code, but less is inline after it (docs/DECOMPILING.md)
    units.size(), units.size(), units.size(), units.size(), units.size(),
    units.size(), units.size(), units.size(), units.size(), units.size(),
    units.size(), units.size(), units.size(), units.size(), units.size();
    if (mBeginEffect == NULL || calamity->GetTimeAlive() >= (float)(U32)mBeginEffect->mField_8c) {
        if (!calamity->FUN_004a8058(hurricane)) {
            FUN_004aad83(calamity);
            Slot2c(calamity);
        } else
            FUN_004a8874(calamity, mSoundObject, -1.0f, 4.0f, true);
        calamity->FUN_004a8058(hurricane);
        EEComplexUnit *source = hurricane->mComplexUnit;
        source->SetUnknown334(false);
        const GETransformation &there = source->GetLocation();
        location.SetX(there.GetX());
        location.SetY(there.GetY());
        location.SetZ(there.GetZ());
        calamity->mTargetLocation.Copy(location);
        float time = calamity->mIntPlaceHolder1 + milliseconds;
        calamity->mIntPlaceHolder1 = URound(time);
        if (time >= (float)mInterval) {
            S32 steps = URound(time / (float)mInterval);
            if (FUN_00635f39(location, mReach, units) > 0) {
                S32 damage = mDamage * steps;
                for (S32 i = units.size() - 1; i >= 0; i--) {
                    EEComplexUnit *unit = units[i];
                    if (unit->mUnitID == hurricane->mUnitID || !source->GetPlayer()->IsEnemy(unit->GetPlayer()))
                        continue;
                    if (!DAT_00917570.FUN_004a7618(unit->GetClass()->GetIndex(), FUN_004a8a2c())
                        || unit->mHitPoints <= 0)
                        continue;
                    float distance = FUN_006309d0(unit, source);
                    float reach = FUN_00632d7b(unit, source) + mReach;
                    if (reach * reach > distance) {
                        if (mHitEffect->mField_6c == 8)
                            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mHitEffect, NULL, 0, 0, 0);
                        else
                            EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df(source, unit, mHitEffect, NULL);
                        if (unit->GetPlayer() != world) {
                            if (mField_d1 && unit->FUN_005ec289(3, effect)) {
                                if (effect != NULL)
                                    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, effect, NULL, 0, 0, 0);
                            } else
                                unit->FUN_006172bc(hurricane, damage, calamity->mPlayerNumber, mField_d1 ? 2 : 3);
                        }
                    }
                }
            }
            float rest = time - (float)mInterval * (U32)steps;
            calamity->mIntPlaceHolder1 = URound(rest);
        }
    }
    return EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);
}

bool EECCHurricane::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
    std::vector<EEComplexUnit *> units;
    bool result;

    if (mIsOnWater && EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y)->mHeight >= 0.0f)
        result = false;
    else {
        result = EEWorld::DAT_00918300.GetMap()->FUN_0051871b(x, y, mEdgeDistance);
        if (result) {
            EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(mUnitClass);
            float radius = unitClass->mInnerCollisionSphere * 1.5f;
            GE3DPoint location(x + 0.5f, y + 0.5f, 0.0f);
            FUN_00635f39(location, radius, units);
            // none where there is another
            for (S32 i = units.size() - 1; i >= 0; i--)
                if (units[i]->mHitPoints > 0
                    && (units[i]->mClass->GetIndex() == 182 || units[i]->mClass->GetIndex() == 660)) {
                    result = false;
                    break;
                }
        }
    }
    return result;
}
