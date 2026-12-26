#include "EECCAEExtraDamage.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "DbRows.h"
#include "EEAreaEffectFunctor.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEContagionManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EESoundObject.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

EECCAEExtraDamage::EECCAEExtraDamage() : mCatchTime(0)
{
    mUnitStatus = 0x40;
}

EECCAEExtraDamage::~EECCAEExtraDamage()
{
}

void EECCAEExtraDamage::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
    mRadius = row.field_b4;
    if (row.field_94 > 0) {
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
        mWait = mBeginEffect->mField_8c;
    } else
        mWait = 0;
    if (row.field_98 > 0) {
        mPlaceEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
        mPlaceEffect->Reference();
        mCatchTime = mPlaceEffect->mField_8c + mWait;
    }
    mFunctor = new EEAEExtraDamageFunctor(FUN_004a8a2c(), mField_d1 ? 2 : 3, row.field_cd);
}

void EECCAEExtraDamage::Slot24(EECalamity *calamity)
{
    calamity->mBoolPlaceHolder1 = false;
    calamity->mBoolPlaceHolder2 = false;
}

bool EECCAEExtraDamage::Slot04(EECalamity *calamity)
{
    bool result = false;
    GE3DPoint location;
    S32 effect;
    S32 number = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af420(mFunctor, calamity, NULL);

    if (EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(number) != NULL) {
        calamity->mIntPlaceHolder1 = number;
        if (mBeginEffect != NULL && calamity->mOriginatingUnit != NULL) {
            location = calamity->mTargetLocation;
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(calamity->mOriginatingUnit, location, mBeginEffect, &effect,
                                                             0);
        }
        float loudness;
        float pan;
        float pitch;
        FUN_0062ecd1(mSoundObject->GetField_7c(), location, &loudness, &pan, &pitch, 4.0f);
        calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(mSoundObject->GetSound(), loudness, pan, pitch,
                                                                          mSoundObject->IsLooping(), NULL));
        if (calamity->mSound != NULL)
            calamity->mSound->Dereference();
        result = true;
    }
    return result;
}

void EECCAEExtraDamage::Slot08(EECalamity *theCalamity)
{
    S32 theCalamityHelperID = theCalamity->mIntPlaceHolder1;

    if (theCalamity->mEffectHandle != kNoEffect.mID) {
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(theCalamity->mEffectHandle);
        theCalamity->mEffectHandle = kNoEffect.mID;
    }
    theCalamity->FUN_004a8759();
    theCalamity->FUN_004d9f94();
    if (!EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af484(theCalamityHelperID))
        ESVerify("C:\\sssi development\\Empire Earth\\Calamities\\EECCAEExtraDamage.cpp", 122,
                 "::gWorld.GetContagionManager()->DestroyContagionHelper(theCalamityHelperID)");
}

S32 EECCAEExtraDamage::Slot38(EECalamity *calamity, float milliseconds)
{
    GE3DPoint location;
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, calamity->mIntPlaceHolder1);

    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
    if (calamity->GetTimeAlive() >= (float)mWait && !calamity->mBoolPlaceHolder1) {
        calamity->mBoolPlaceHolder1 = true;
        if (mPlaceEffect != NULL) {
            S32 effect;
            location = calamity->mTargetLocation;
            location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY())
                          + 0.05f);
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mPlaceEffect, &effect);
            calamity->mEffectHandle = effect;
        }
    }
    if (calamity->GetTimeAlive() >= (float)mCatchTime && !calamity->mBoolPlaceHolder2) {
        calamity->mBoolPlaceHolder2 = true;
        FUN_004a9db7(calamity);
    }
    return result;
}
