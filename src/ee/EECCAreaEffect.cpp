#define GE3DPOINT_ASSIGN_IMPORTED
#include "EECCAreaEffect.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "DbRows.h"
#include "EEAEManager.h"
#include "EEAreaEffectFunctor.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEContagionManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

EECCAreaEffect::EECCAreaEffect()
{
    mPlaceEffect = NULL;
    mBeginEffect = NULL;
    mUnitEffect = NULL;
    mFunctor = NULL;
    mDamage = 0;
    mWait = 0;
    mRadius = 0;
    mSoundObject = NULL;
}

EECCAreaEffect::~EECCAreaEffect()
{
    if (mPlaceEffect != NULL)
        mPlaceEffect->Dereference();
    if (mBeginEffect != NULL)
        mBeginEffect->Dereference();
    if (mUnitEffect != NULL)
        mUnitEffect->Dereference();
    delete mFunctor;
    mFunctor = NULL;
}

void EECCAreaEffect::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    if (row.field_d4 != 0)
        mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
    mRadius = row.field_b4;
    mDamage = row.field_b8;
    U32 interval = row.field_bc;
    if (row.field_94 != 0) {
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
        mWait = mBeginEffect->mField_8c;
    } else
        mWait = 600;
    if (row.field_98 != 0) {
        mPlaceEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
        mPlaceEffect->Reference();
    }
    if (row.field_9c != 0) {
        mUnitEffect = EEGraphicEffect::FUN_00404c83(row.field_9c);
        mUnitEffect->Reference();
    }
    mFunctor = new EEAreaEffectFunctor(mPlaceEffect, mUnitEffect, mDamage, interval, FUN_004a8a2c(), mField_d1 ? 2 : 3);
}

void EECCAreaEffect::Slot28(EEPlayer *player, bool used)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d15a2(used);
    if (mPlaceEffect != NULL)
        mPlaceEffect->FUN_004d15a2(used);
    if (mUnitEffect != NULL)
        mUnitEffect->FUN_004d15a2(used);
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
}

void EECCAreaEffect::Slot34(EEPlayer *player)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d164b();
    if (mPlaceEffect != NULL)
        mPlaceEffect->FUN_004d164b();
    if (mUnitEffect != NULL)
        mUnitEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

bool EECCAreaEffect::Slot04(EECalamity *calamity)
{
    bool result = false;
    GE3DPoint source;
    GE3DPoint location;

    if (mBeginEffect != NULL && calamity->mOriginatingUnit != NULL) {
        FUN_004ab59a(calamity, source);
        location = calamity->mTargetLocation;
        S32 y = UMFloor(source.GetY());
        S32 x = UMFloor(source.GetX());
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
        if (!tile->GetIsFlat())
            location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY()));
        else
            location.SetZ(0.0f);
        S32 effect;
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(calamity->mOriginatingUnit, location, mBeginEffect, &effect, 0);
        calamity->mEffectHandle = effect;
        if (mSoundObject != NULL) {
            calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
                mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
            if (calamity->mSound != NULL)
                calamity->mSound->Dereference();
        }
        result = true;
    }
    return result;
}

void EECCAreaEffect::Slot08(EECalamity *theCalamity)
{
    S32 theCalamityHelperID = theCalamity->mIntPlaceHolder1;

    if (theCalamity->mEffectHandle != kNoEffect.mID) {
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(theCalamity->mEffectHandle);
        theCalamity->mEffectHandle = kNoEffect.mID;
    }
    theCalamity->FUN_004a8759();
    theCalamity->FUN_004d9f94();
    if (!EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af484(theCalamityHelperID))
        ESVerify("C:\\sssi development\\Empire Earth\\Calamities\\EECCAreaEffect.cpp", 143,
                 "::gWorld.GetContagionManager()->DestroyContagionHelper(theCalamityHelperID)");
}

S32 EECCAreaEffect::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result;
    if (calamity->mBoolPlaceHolder1)
        result = EECalamityClass::FUN_004a8815(calamity, milliseconds, calamity->mIntPlaceHolder1);
    else
        result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);
    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
    if (calamity->GetTimeAlive() >= (float)mWait && !calamity->mBoolPlaceHolder1) {
        S32 number = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af420(mFunctor, calamity, NULL);
        EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(number);
        calamity->mIntPlaceHolder1 = number;
        FUN_004a9db7(calamity);
        calamity->mBoolPlaceHolder1 = true;
    }
    return result;
}

EEContagionFunctor *EECCAreaEffect::Slot0c()
{
    return mFunctor;
}

void EECCAreaEffect::FUN_004a9aa2(EECalamity *calamity, std::vector<U2DPoint<S32> > &tiles)
{
    GE3DPoint location;
    std::vector<U2DPoint<S32> > all;

    EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(calamity->GetIntPlaceHolder1());
    location = calamity->mTargetLocation;
    S32 x = UMFloor(location.GetX());
    S32 y = UMFloor(location.GetY());
    FUN_006355cc(x, y, mRadius, true, all);
    for (std::vector<U2DPoint<S32> >::iterator tile = all.begin(); tile != all.end(); ++tile)
        if (EEWorld::DAT_00918300.GetMap()->GetTile(tile->GetX(), tile->GetY()) != NULL
            && !(mField_d1 && DAT_00917548.FUN_00663ca0(3, tile->GetX(), tile->GetY(), calamity->mPlayerNumber)))
            tiles.push_back(*tile);
}

void EECCAreaEffect::FUN_004a9db7(EECalamity *calamity)
{
    std::vector<EEComplexUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    GE3DPoint location;
    GE2DPoint center;

    location = calamity->mTargetLocation;
    FUN_004a9aa2(calamity, tiles);
    center.SetX(location.GetX());
    center.SetY(location.GetY());
    FUN_00636262(center, (float)mRadius, units);
    EEContagionHelper *helper = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(calamity->GetIntPlaceHolder1());
    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = units[i];
        if (DAT_00917570.FUN_004a7618(unit->GetClass()->GetIndex(), FUN_004a8a2c())) {
            EEPlayer *player = unit->GetPlayer();
            EEPlayer *owner = calamity->GetOriginatingUnit() != NULL ? calamity->GetOriginatingUnit()->GetPlayer() : EEWorld::DAT_00918300.GetPlayer(0);
            if (owner->IsEnemy(player))
                helper->FUN_004aea34(unit, true);
        }
    }
}

bool EECCAreaEffect::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
    U32 distance = (mRadius + 1) / 2;
    return EEWorld::DAT_00918300.GetMap()->FUN_0051871b(x, y, distance);
}
