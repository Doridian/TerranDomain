#include "EECCTimeWarp.h"

#include "../lle/GEOrientation.h"
#include "../lle/GETerrainMesh.h"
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
#include "EEWUnitsOffMapInfo.h"
#include "UnitAIWords.h"

// how the model's colours are while it goes and comes: two that take turns
static const GEColor DAT_008cf8e8(0.484375f, 0.0f, 0.734375f);
static const GEColor DAT_008cf8d8(0.0f, 0.0f, 0.0f);

EECCTimeWarp::EECCTimeWarp()
{
    mBeginEffect = NULL;
    mLeaveEffect = NULL;
    mReturnEffect = NULL;
    mUnitEffect = NULL;
    mWait = 0;
    mDistance = 0;
    mBeginSound = NULL;
    mSoundObject = NULL;
}

EECCTimeWarp::~EECCTimeWarp()
{
    if (mBeginEffect != NULL)
        mBeginEffect->Dereference();
    if (mLeaveEffect != NULL)
        mLeaveEffect->Dereference();
    if (mReturnEffect != NULL)
        mReturnEffect->Dereference();
    if (mUnitEffect != NULL)
        mUnitEffect->Dereference();
}

void EECCTimeWarp::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mBeginSound = EESoundObject::FUN_00405a58(row.field_d4);
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d8);
    mDistance = row.field_b4;
    mWait = row.field_b8;
    if (row.field_94 != 0) {
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
        mLeaveTime = mBeginEffect->mField_8c;
    }
    if (row.field_98 != 0) {
        mLeaveEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
        mLeaveEffect->Reference();
        mWait = mLeaveEffect->mField_8c;
    } else
        mWait = 3000;
    if (row.field_9c != 0) {
        mReturnEffect = EEGraphicEffect::FUN_00404c83(row.field_9c);
        mReturnEffect->Reference();
    }
    if (row.field_a0 != 0) {
        mUnitEffect = EEGraphicEffect::FUN_00404c83(row.field_a0);
        mUnitEffect->Reference();
    }
}

void EECCTimeWarp::Slot24(EECalamity *calamity)
{
    EEComplexUnit *target = NULL;

    if (calamity->FUN_004a8058(target)) {
        EEComplexUnit *unit = target->mComplexUnit;
        if (unit->mTileX != kOffTheMap && unit->mHitPoints > 0) {
            calamity->mTilePlaceHolder1.SetXY(unit->mTileX, unit->mTileY);
            calamity->mBoolPlaceHolder1 = false;
            calamity->mBoolPlaceHolder2 = false;
        } else {
            calamity->mIntPlaceHolder2 = -1;
            calamity->mBoolPlaceHolder1 = true;
            calamity->mBoolPlaceHolder2 = true;
        }
    }
    calamity->mFloatPlaceHolder1 = 0.0f;
}

void EECCTimeWarp::Slot28(EEPlayer *player, bool used)
{
    mBeginEffect->FUN_004d15a2(used);
    mLeaveEffect->FUN_004d15a2(used);
    mReturnEffect->FUN_004d15a2(used);
    mUnitEffect->FUN_004d15a2(used);
    mBeginSound->FUN_004d49a6();
    mSoundObject->FUN_004d49a6();
}

void EECCTimeWarp::Slot34(EEPlayer *player)
{
    mBeginEffect->FUN_004d164b();
    mLeaveEffect->FUN_004d164b();
    mReturnEffect->FUN_004d164b();
    mUnitEffect->FUN_004d164b();
    mBeginSound->FUN_004d4aee();
    mSoundObject->FUN_004d4aee();
}

bool EECCTimeWarp::Slot04(EECalamity *calamity)
{
    EEComplexUnit *target = NULL;
    GE3DPoint location;
    S32 effect;
    bool result = false;

    if (calamity->FUN_004a8058(target)) {
        EEComplexUnit *unit = target->mComplexUnit;
        if (unit->mHitPoints > 0) {
            unit->FUN_005f01cf(true);
            unit->FUN_005f0c73();
            if (mBeginEffect != NULL && calamity->mOriginatingUnit != NULL) {
                unit->FUN_00616b0c(location);
                float z = location.GetZ();
                location.SetZ(z + unit->FUN_005ec90c(true) + 0.2f);
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(calamity->mOriginatingUnit, location, mBeginEffect,
                                                                 &effect, 0);
                calamity->mEffectHandle = effect;
            }
            result = true;
        } else
            calamity->mIntPlaceHolder2 = -1;
    }
    return result;
}

void EECCTimeWarp::Slot08(EECalamity *calamity)
{
    EEComplexUnit *target = NULL;
    EEComplexUnit *unit;

    if (calamity->FUN_004a8058(target) && (unit = target->mComplexUnit) != NULL && unit->mHitPoints > 0) {
        unit->SetUnknown33d(false);
        unit->FUN_005e95d2();
        for (U32 i = 0; i < unit->FUN_004446d3(); i++)
            unit->FUN_005e9664(i);
        unit->FUN_005eae25(0);
        unit->FUN_005f01cf(false);
        if (unit->mClass->GetClassType() == 3)
            unit->FUN_005efcf0(kStateCircle);
        else
            unit->FUN_005efcf0(kStateIdle);
        unit->mClass->FUN_0061ad41(unit);
        if (calamity->mEffectHandle != kNoEffect.mID) {
            EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(calamity->mEffectHandle);
            calamity->mEffectHandle = kNoEffect.mID;
        }
    } else
        calamity->mIntPlaceHolder2 = -1;
    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
}

void EECCTimeWarp::FUN_004acb8a(const GE3DPoint &location, EECalamity *calamity, bool isLeaving)
{
    S32 effect;

    if (isLeaving) {
        if (mLeaveEffect != NULL) {
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mLeaveEffect, &effect);
            calamity->mEffectHandle = effect;
        }
        calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
            mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
        if (calamity->mSound != NULL)
            calamity->mSound->Dereference();
    } else {
        if (mReturnEffect != NULL) {
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mReturnEffect, &effect);
            calamity->mEffectHandle = effect;
        }
        calamity->FUN_004a855d(gSoundManager->PlayAndReturnReferencedNode(
            mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
        if (calamity->mSound2 != NULL)
            calamity->mSound2->Dereference();
    }
}

void EECCTimeWarp::FUN_004acc75(EECalamity *calamity)
{
    GETransformation location;
    GE3DPoint at;
    GE3DPoint from;
    EEComplexUnit *target;

    if (calamity->FUN_004a8058(target)) {
        EEComplexUnit *unit = target->mComplexUnit;
        unit->SetUnknown33d(true);
        S32 size = unit->mClass->mField_194;
        S32 tileY = calamity->mTilePlaceHolder1.GetY();
        if (FUN_0062e201(from, unit, NULL, calamity->mTilePlaceHolder1.GetX(), tileY, size, mDistance, true, true, false,
                         false, location, NULL)) {
            S32 y = UMFloor(location.GetY());
            S32 x = UMFloor(location.GetX());
            bool isOnMap = EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(x, y);
            if (unit->mClass->mTerrain & 1) {
                float z = isOnMap ? EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(location.GetX(), location.GetY()) : 0.0f;
                float above = calamity->mFloatPlaceHolder1;
                location.SetZ(above + z);
            } else if (unit->mClass->mTerrain & 4) {
                if (isOnMap) {
                    GE3DPoint point;
                    location.GetPosition(point);
                    unit->mClass->FUN_00608392(point);
                }
            }
            at.SetXYZ(location.GetX(), location.GetY(), location.GetZ());
            float z = at.GetZ();
            at.SetZ(unit->FUN_005ec90c(true) * 0.5f + z);
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(at, mUnitEffect, NULL);
            at.SetXYZ(location.GetX(), location.GetY(), location.GetZ());
            z = at.GetZ();
            at.SetZ(unit->FUN_005ec90c(true) + z + 0.2f);
            FUN_004acb8a(at, calamity, false);
            float yaw = calamity->mFloatPlaceHolder2;
            location.SetOrientationYPR(yaw, 0.0f, 0.0f);
            unit->FUN_005f043b(location, true);
        } else
            unit->FUN_00616c31(true, false, false);
    }
}

void EECCTimeWarp::FUN_004ace89(EECalamity *calamity)
{
    GE3DPoint location;
    EEComplexUnit *target = NULL;
    GEOrientation orientation;

    if (calamity->FUN_004a8058(target)) {
        EEComplexUnit *unit = target->mComplexUnit;
        if (unit->mTileX != kOffTheMap && unit->mHitPoints > 0) {
            unit->SetUnknown33d(false);
            unit->FUN_00616b0c(location);
            S32 y = UMFloor(location.GetY());
            S32 x = UMFloor(location.GetX());
            float z = EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(x, y)
                          ? EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(location.GetX(), location.GetY())
                          : 0.0f;
            calamity->mFloatPlaceHolder1 = location.GetZ() - z;
            unit->GetLocation().ConvertToOrientation(orientation);
            float yaw = orientation.GetYaw();
            calamity->mFloatPlaceHolder2 = yaw;
            calamity->mTargetLocation = location;
            unit->FUN_005ef8a8();
            EEWUnitsOffMapInfo *info = unit->GetPlayer()->FUN_005570af(unit);
            if (info != NULL)
                info->mUnknown14 = 3;
        } else {
            calamity->mIntPlaceHolder2 = -1;
            calamity->mBoolPlaceHolder1 = true;
            calamity->mBoolPlaceHolder2 = true;
        }
    }
}

S32 EECCTimeWarp::Slot38(EECalamity *calamity, float milliseconds)
{
    GE3DPoint location;
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);
    EEComplexUnit *target;

    calamity->FUN_004a8058(target);
    EEComplexUnit *unit = target->mComplexUnit;
    if (mSoundObject != NULL) {
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, false);
    }
    if (unit->mHitPoints > 0) {
        float leaveTime = (float)mLeaveTime;
        if (calamity->GetTimeAlive() - milliseconds < leaveTime && calamity->GetTimeAlive() >= leaveTime) {
            unit->FUN_00616b0c(location);
            float z = location.GetZ();
            location.SetZ(z + unit->FUN_005ec90c(true) + 0.2f);
            unit->SetUnknown33d(true);
            FUN_004acb8a(location, calamity, true);
        }
        if (calamity->GetTimeAlive() >= (float)mWait && !calamity->mBoolPlaceHolder1) {
            unit->FUN_00616b0c(location);
            float z = location.GetZ();
            location.SetZ(z + unit->FUN_005ec90c(true) * 0.5f);
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mUnitEffect, NULL);
            if (calamity->mEffectHandle != kNoEffect.mID) {
                EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(calamity->mEffectHandle);
                calamity->mEffectHandle = kNoEffect.mID;
            }
            FUN_004ace89(calamity);
            calamity->mBoolPlaceHolder1 = true;
        }
        if (calamity->GetTimeAlive() >= mDuration - mWait && !calamity->mBoolPlaceHolder2) {
            FUN_004acc75(calamity);
            calamity->mBoolPlaceHolder2 = true;
        }
        // what's drawn only: its colours change to and fro, slower and slower
        if (unit->mUnknown33d) {
            calamity->mFloatPlaceHolder1 -= milliseconds;
            if (calamity->mFloatPlaceHolder1 <= 0.0f) {
                if (unit->mUnknown1ac == DAT_008cf8e8)
                    unit->FUN_004ad296(DAT_008cf8d8);
                else
                    unit->FUN_004ad296(DAT_008cf8e8);
                float wait = (float)mWait;
                if (calamity->GetTimeAlive() > wait * 0.5f)
                    calamity->mFloatPlaceHolder1 = wait * 0.025f;
                else if (calamity->GetTimeAlive() > 0.0f)
                    calamity->mFloatPlaceHolder1 = wait * 0.1f;
                else
                    calamity->mFloatPlaceHolder1 = wait * 0.1f;
            }
        }
    } else
        calamity->mIntPlaceHolder2 = -1;
    if (calamity->mIntPlaceHolder2 == -1)
        result = kCalamityIsOver;
    return result;
}

bool EECCTimeWarp::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    bool result = false;
    if (target->mLink != NULL && target != unit
        && DAT_00917570.FUN_004a7618(target->mClass->GetIndex(), FUN_004a8a2c()))
        result = true;
    return result;
}
