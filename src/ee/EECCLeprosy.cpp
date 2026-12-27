#define GE3DPOINT_ASSIGN_IMPORTED
#include "EECCLeprosy.h"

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

EECCLeprosy::EECCLeprosy()
{
    mEffect = NULL;
    mFunctor = NULL;
    mDamage = 0;
    mWait = 0;
    mRadius = 0;
    mUnitStatus = 2;
}

EECCLeprosy::~EECCLeprosy()
{
    if (mEffect != NULL)
        mEffect->Dereference();
    delete mFunctor;
    mFunctor = NULL;
}

void EECCLeprosy::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = EESoundObject::FUN_00405a58(row.field_d4);
    mRadius = row.field_b4;
    mDamage = row.field_b8;
    U32 interval = row.field_bc;
    mEffect = EEGraphicEffect::FUN_00404c83(row.field_94);
    mEffect->Reference();
    mWait = mEffect->mField_8c;
    mFunctor = new EELeprosyFunctor(mDamage, interval, FUN_004a8a2c(), mField_d1 ? 2 : 3);
}

void EECCLeprosy::Slot24(EECalamity *calamity)
{
    calamity->mBoolPlaceHolder1 = false;
}

void EECCLeprosy::Slot28(EEPlayer *player, bool used)
{
    mEffect->FUN_004d15a2(used);
    mSoundObject->FUN_004d49a6();
}

void EECCLeprosy::Slot34(EEPlayer *player)
{
    if (mEffect != NULL)
        mEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

bool EECCLeprosy::Slot04(EECalamity *calamity)
{
    bool result = false;
    S32 number = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af420(mFunctor, calamity, NULL);

    if (EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(number) != NULL) {
        calamity->mIntPlaceHolder1 = number;
        FUN_004ab812(calamity);
        calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
            mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
        if (calamity->mSound != NULL)
            calamity->mSound->Dereference();
        result = true;
    }
    return result;
}

void EECCLeprosy::Slot08(EECalamity *theCalamity)
{
    S32 theCalamityHelperID = theCalamity->mIntPlaceHolder1;

    theCalamity->FUN_004a8759();
    theCalamity->FUN_004d9f94();
    if (!EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af484(theCalamityHelperID))
        ESVerify("C:\\sssi development\\Empire Earth\\Calamities\\EECCLeprosy.cpp", 107,
                 "::gWorld.GetContagionManager()->DestroyContagionHelper(theCalamityHelperID)");
}

EEContagionFunctor *EECCLeprosy::Slot0c()
{
    return mFunctor;
}

S32 EECCLeprosy::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, calamity->mIntPlaceHolder1);

    if (calamity->GetTimeAlive() >= (float)mWait && !calamity->mBoolPlaceHolder1) {
        FUN_004ab91b(calamity);
        calamity->mBoolPlaceHolder1 = true;
    }
    FUN_004a8874(calamity, mSoundObject, -1.0f, 4.0f, true);
    return result;
}

void EECCLeprosy::FUN_004ab5df(EECalamity *calamity, std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > all;
    GE3DPoint location;

    EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(calamity->mIntPlaceHolder1);
    location = calamity->mTargetLocation;
    S32 x = UMFloor(location.GetX());
    S32 y = UMFloor(location.GetY());
    FUN_006355cc(x, y, mRadius, true, all);
    for (std::vector<U2DPoint<S32> >::iterator tile = all.begin(); tile != all.end(); ++tile)
        if (EEWorld::DAT_00918300.GetMap()->GetTile(tile->GetX(), tile->GetY()) != NULL)
            tiles.push_back(*tile);
}

void EECCLeprosy::FUN_004ab812(EECalamity *calamity)
{
    std::vector<U2DPoint<S32> > tiles;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint source;
    GE3DPoint location;

    FUN_004ab5df(calamity, tiles);
    FUN_004ab59a(calamity, source);
    for (std::vector<U2DPoint<S32> >::iterator tile = tiles.begin(); tile != tiles.end(); ++tile) {
        location.SetX(gPhysicsThread->FUN_004446a5() - 0.5f + tile->GetX() + 0.5f);
        location.SetY(gPhysicsThread->mRandom.Generate() - 0.5f + tile->GetY() + 0.5f);
        location.SetZ(map->GetTile(tile->GetX(), tile->GetY())->mHeight);
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbc68(source, location, mEffect, NULL);
    }
}

void EECCLeprosy::FUN_004ab91b(EECalamity *calamity)
{
    std::vector<EEComplexUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    EEGraphicEffect *effect = NULL;
    GE3DPoint location;
    GE2DPoint center;

    units.size();
    location = calamity->mTargetLocation;
    FUN_004ab5df(calamity, tiles);
    center.SetX(location.GetX());
    center.SetY(location.GetY());
    FUN_00636262(center, (float)mRadius, units);
    EEContagionHelper *helper = EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af5a8(calamity->GetIntPlaceHolder1());
    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = units[i];
        if (DAT_00917570.FUN_004a7618(unit->GetClass()->GetIndex(), FUN_004a8a2c())) {
            if (mField_d1 && unit->FUN_005ec289(3, effect)) {
                if (effect != NULL)
                    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, effect, NULL, 0, 0, 0);
            } else
                helper->FUN_004aea34(unit, true);
        }
    }
}

bool EECCLeprosy::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
    U32 distance = (mRadius + 1) / 2;
    return EEWorld::DAT_00918300.GetMap()->FUN_0051871b(x, y, distance);
}
