#include "EECCFire.h"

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

EECCFire::EECCFire()
{
    mDuration = 0.0f;
    mBeginEffect = NULL;
    mSpreadEffect = NULL;
    mFunctor = NULL;
    mFirstDamage = 0;
    mReach = 0.0f;
    mProbability = 0.0f;
    mUnitStatus = 4;
}

EECCFire::~EECCFire()
{
    delete mFunctor;
    mFunctor = NULL;
    if (mBeginEffect != NULL)
        mBeginEffect->Dereference();
    if (mSpreadEffect != NULL)
        mSpreadEffect->Dereference();
}

void EECCFire::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
#ifdef PORT
    if (row.field_94 > 0) {                 // The Art of Conquest's burning arrows have none
        mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
        mBeginEffect->Reference();
    }
#else
    mBeginEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
    mBeginEffect->Reference();
#endif
    mSpreadEffect = EEGraphicEffect::FUN_00404c83(row.field_98);
    mSpreadEffect->Reference();
    mFirstDamage = row.field_b8;
    mDamage = row.field_bc;
    U32 interval = row.field_c0;
    mReach = row.field_64;
    mProbability = row.field_68;
    mFunctor = new EEFireFunctor(mSpreadEffect, mFirstDamage, mReach, mProbability, mDamage, interval, FUN_004a8a2c(),
                                 mField_d1 ? 2 : 3);
}

void EECCFire::Slot28(EEPlayer *player, bool used)
{
#ifdef PORT
    if (mBeginEffect != NULL)
#endif
    mBeginEffect->FUN_004d15a2(used);
    mSpreadEffect->FUN_004d15a2(used);
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
}

void EECCFire::Slot34(EEPlayer *player)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d164b();
    if (mSpreadEffect != NULL)
        mSpreadEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

bool EECCFire::Slot04(EECalamity *calamity)
{
    bool result = false;
    EEComplexUnit *unit = NULL;

    if (calamity->FUN_004a8058(unit)) {
#ifdef PORT
        if (mBeginEffect != NULL)
#endif
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mBeginEffect, NULL, 0, 0, 0);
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

void EECCFire::Slot24(EECalamity *calamity)
{
    EEComplexUnit *unit = NULL;

    calamity->FUN_004a8058(unit);
    calamity->mIntPlaceHolder1 = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af420(mFunctor, calamity, unit);
}

void EECCFire::Slot08(EECalamity *theCalamity)
{
    S32 theCalamityHelperID = theCalamity->mIntPlaceHolder1;

    theCalamity->FUN_004a8759();
    theCalamity->FUN_004d9f94();
    if (!EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af484(theCalamityHelperID))
        ESVerify("C:\\sssi development\\Empire Earth\\Calamities\\EECCFire.cpp", 112,
                 "::gWorld.GetContagionManager()->DestroyContagionHelper(theCalamityHelperID)");
}

EEContagionFunctor *EECCFire::Slot0c()
{
    return mFunctor;
}

S32 EECCFire::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 number = calamity->mIntPlaceHolder1;

    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
    return EECalamityClass::FUN_004a8815(calamity, milliseconds, number);
}

bool EECCFire::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    return mFunctor->FUN_004aac7c(target);
}
