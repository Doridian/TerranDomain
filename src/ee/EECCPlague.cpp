#include "EECCPlague.h"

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

EECCPlague::EECCPlague()
{
    mDuration = 0.0f;
    mEffect = NULL;
    mFunctor = NULL;
    mDamage = 0;
    mSoundObject = NULL;
    mSoundObject2 = NULL;
    mUnitStatus = 1;
}

EECCPlague::~EECCPlague()
{
    if (mEffect != NULL)
        mEffect->Dereference();
    delete mFunctor;
    mFunctor = NULL;
}

void EECCPlague::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
    mSoundObject2 = EESoundObject::FUN_00405a58(row.field_d8);
    mDamage = row.field_b4;
    float reach = row.field_64;
    float probability = row.field_68;
    U32 interval = row.field_b8;
    mEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
    if (mEffect != NULL)
        mEffect->Reference();
    if (row.classType == 19)
        mUnitStatus = 0x10;
    else
        mUnitStatus = 1;
    mFunctor = new EEPlagueFunctor(reach, probability, mDamage, interval, FUN_004a8a2c(), mField_d1 ? 2 : 3);
}

void EECCPlague::Slot28(EEPlayer *player, bool used)
{
    if (mEffect != NULL)
        mEffect->FUN_004d15a2(used);
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
    if (mSoundObject2 != NULL)
        mSoundObject2->FUN_004d49a6();
}

void EECCPlague::Slot34(EEPlayer *player)
{
    if (mEffect != NULL)
        mEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
    if (mSoundObject2 != NULL)
        mSoundObject2->FUN_004d4aee();
}

bool EECCPlague::Slot04(EECalamity *calamity)
{
    FUN_004ac025(calamity);
    return true;
}

void EECCPlague::Slot24(EECalamity *calamity)
{
    EEComplexUnit *unit = NULL;

    calamity->FUN_004a8058(unit);
    calamity->mIntPlaceHolder1 = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af420(mFunctor, calamity, unit);
}

void EECCPlague::Slot08(EECalamity *theCalamity)
{
    S32 theCalamityHelperID = theCalamity->mIntPlaceHolder1;

    theCalamity->FUN_004a8759();
    theCalamity->FUN_004d9f94();
    if (!EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af484(theCalamityHelperID))
        ESVerify("C:\\sssi development\\Empire Earth\\Calamities\\EECCPlague.cpp", 81,
                 "::gWorld.GetContagionManager()->DestroyContagionHelper(theCalamityHelperID)");
}

EEContagionFunctor *EECCPlague::Slot0c()
{
    return mFunctor;
}

void EECCPlague::FUN_004ac025(EECalamity *calamity)
{
    GE3DPoint from;
    GE3DPoint to;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source != NULL) {
        EEComplexUnit *unit;
        calamity->FUN_004a8058(unit);
        if (mEffect->mField_6c == 35) {
            source->FUN_00616b0c(from);
            unit->FUN_00616b0c(to);
            EEWorld::DAT_00918300.GetEffects()->FUN_004fbc68(from, to, mEffect, NULL);
        } else if (mEffect->mField_6c == 64)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb4df(source, unit, mEffect, NULL);
    }
}

S32 EECCPlague::Slot38(EECalamity *calamity, float milliseconds)
{
    return EECalamityClass::FUN_004a8815(calamity, milliseconds, calamity->mIntPlaceHolder1);
}

bool EECCPlague::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    return mFunctor->FUN_004aac7c(target);
}
