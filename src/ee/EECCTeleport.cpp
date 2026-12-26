#define GE3DPOINT_ASSIGN_IMPORTED
#include "EECCTeleport.h"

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
#include "EEActiveGroup.h"
#include "EEPlayer.h"
#include "EEWUnitsOffMapInfo.h"
#include "MinMax.h"

EECCTeleport::EECCTeleport()
{
    mBeginSound = NULL;
    mEndSound = NULL;
    mBeginEffect = NULL;
    mEndEffect = NULL;
    mWait = 0;
    mDistance = 0;
}

EECCTeleport::~EECCTeleport()
{
    mBeginEffect->Dereference();
    mEndEffect->Dereference();
}

void EECCTeleport::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mBeginSound = EESoundObject::FUN_00405a58(row.field_d4);
    mEndSound = EESoundObject::FUN_00405a58(row.field_d8);
    mDamage = row.field_64;
    mDistance = row.field_b4;
    mWait = 2000;
    if (row.field_94 > 0) {
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
        mWait = mBeginEffect->mField_8c;
    }
    if (row.field_98 > 0) {
        mEndEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
        mEndEffect->Reference();
    }
}

void EECCTeleport::Slot24(EECalamity *calamity)
{
    calamity->mBoolPlaceHolder1 = false;
    calamity->mBoolPlaceHolder2 = false;
}

void EECCTeleport::Slot28(EEPlayer *player, bool used)
{
    mEndEffect->FUN_004d15a2(used);
    mBeginEffect->FUN_004d15a2(used);
    mBeginSound->FUN_004d49a6();
    mEndSound->FUN_004d49a6();
}

void EECCTeleport::Slot34(EEPlayer *player)
{
    mEndEffect->FUN_004d164b();
    mBeginEffect->FUN_004d164b();
    mBeginSound->FUN_004d4aee();
    mEndSound->FUN_004d4aee();
}

bool EECCTeleport::Slot04(EECalamity *calamity)
{
    bool result = false;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source != NULL && source->mHitPoints > 0) {
        source->mComplexUnit->FUN_005f01cf(true);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(source, mBeginEffect, NULL, 0, 0, 0);
        calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
            mBeginSound->GetSound(), mBeginSound->GetField_7c(), 0.0f, 1.0f, mBeginSound->IsLooping(), NULL));
        if (calamity->mSound != NULL)
            calamity->mSound->Dereference();
        result = true;
    }
    return result;
}

void EECCTeleport::Slot08(EECalamity *calamity)
{
    calamity->mOriginatingUnit->mComplexUnit->FUN_005f01cf(false);
    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
}

S32 EECCTeleport::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (mBeginSound != NULL)
        FUN_004a8874(calamity, mBeginSound, -1.0f, 15.0f, true);
    if (mEndSound != NULL)
        FUN_004a8874(calamity, mEndSound, -1.0f, 15.0f, false);
    if (source->mHitPoints > 0) {
        if (calamity->GetTimeAlive() >= (float)mWait && !calamity->mBoolPlaceHolder1) {
            FUN_004ac57d(calamity);
            calamity->mBoolPlaceHolder1 = true;
        }
        if (calamity->GetTimeAlive() >= mDuration - mWait && !calamity->mBoolPlaceHolder2) {
            if (calamity->mOriginatingUnit != NULL)
                FUN_004ac2d8(calamity);
            calamity->mBoolPlaceHolder2 = true;
        }
    } else
        result = kCalamityIsOver;
    return result;
}

void EECCTeleport::FUN_004ac57d(EECalamity *calamity)
{
    U2DPoint<float> place;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source != NULL && source->mHitPoints > 0) {
        EEComplexUnit *unit = source->mComplexUnit;
        unit->FUN_005f01cf(true);
        place.SetX(unit->GetLocation().GetX());
        place.SetY(unit->GetLocation().GetY());
        unit->FUN_004ac71b(place);
        unit->FUN_005ef8a8();
        EEWUnitsOffMapInfo *info = unit->GetPlayer()->FUN_005570af(unit);
        if (info != NULL)
            info->mUnknown14 = 4;
    }
}

void EECCTeleport::FUN_004ac2d8(EECalamity *calamity)
{
    GETransformation location;
    GE3DPoint target;
    GE3DPoint from;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source == NULL || source->mHitPoints <= 0)
        return;
    calamity->FUN_004a855d(gSoundManager->PlayAndReturnReferencedNode(
        mEndSound->GetSound(), mEndSound->GetField_7c(), 0.0f, 1.0f, mEndSound->IsLooping(), NULL));
    if (calamity->mSound2 != NULL)
        calamity->mSound2->Dereference();

    EEComplexUnit *unit = source->mComplexUnit;
    target = calamity->mTargetLocation;
    S32 x = UMFloor(target.GetX());
    S32 y = UMFloor(target.GetY());
    S32 size = unit->mClass->mField_194;
    if (FUN_0062e201(from, unit, NULL, x, y, size, mDistance, true, true, false, false, location,
                     NULL)) {
        unit->FUN_005f043b(location, true);
        if (unit->mActiveGroup != NULL)
            unit->mActiveGroup->FUN_005df33d(unit, GE3DPoint(location));
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(source, mEndEffect, NULL, 0, 0, 0);
        unit->FUN_00616f30(EE_MAX(1, URound(unit->mHitPoints * mDamage)));
        unit->FUN_005f01cf(false);
    } else {
        x = UMFloor(unit->mUnknowndc.GetX());
        y = UMFloor(unit->mUnknowndc.GetY());
        size = unit->mClass->mField_194;
        if (FUN_0062e201(from, unit, NULL, x, y, size, mDistance, true, true, false, false,
                         location, NULL)) {
            unit->FUN_005f043b(location, true);
            if (unit->mActiveGroup != NULL)
                unit->mActiveGroup->FUN_005df33d(unit, GE3DPoint(location.GetX(), location.GetY(), location.GetZ()));
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(source, mEndEffect, NULL, 0, 0, 0);
            unit->FUN_00616f30(EE_MAX(1, URound(unit->mHitPoints * mDamage)));
            unit->FUN_005f01cf(false);
        } else
            unit->FUN_00616c31(true, false, false);
    }
}

bool EECCTeleport::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
    bool result = !EEWorld::DAT_00918300.FUN_004ac74e(x, y);
    if (result)
        result = EEWorld::DAT_00918300.GetMap()->FUN_0051871b(x, y, 2);
    return result;
}
