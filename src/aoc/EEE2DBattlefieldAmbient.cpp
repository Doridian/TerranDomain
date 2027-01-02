#include "EEE2DBattlefieldAmbient.h"

#include <math.h>

#include "../common/Edition.h"
#include "../ee/Class_0052aa81.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEPhysics.h"
#include "../ee/EERenderObject.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSMap.h"
#include "../lle/FSFile.h"
#include "../lle/UMath.h"

namespace {
const float kAbove = 0.005f;                        // the ground
const float kEven = 0.03f;                          // heights that differ by less
const float kNear = 0.05f;
// dbobjects: these don't fall on their middle
const S32 kGiraffe = 292;
const S32 kHorse = 373;
}

EEE2DBattlefieldAmbient::EEE2DBattlefieldAmbient(const GE3DPoint &location, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2664, kEffectBattlefieldAmbient, false), mWhat(effect->mField_90), mIsUneven(0),
      mPoint(location), mGraphic(NULL), mAge(0.0f), mDrawnAge(0.0f), mYaw(0.0f), mDrawnSize(0.0f)
{
    RTSMap *map = EEWorld::DAT_00918300.GetMap();

    mSize = effect->GetField_78() + (effect->GetField_7c() - effect->GetField_78()) * FUN_004f8c9c();

    float half = mSize * 0.5f;

    mCorners[0] = GE3DPoint(location.GetX() - half, location.GetY() - half, 0.0f);
    mCorners[1] = GE3DPoint(location.GetX() + half, location.GetY() - half, 0.0f);
    mCorners[2] = GE3DPoint(location.GetX() + half, location.GetY() + half, 0.0f);
    mCorners[3] = GE3DPoint(location.GetX() - half, location.GetY() + half, 0.0f);
    for (U32 i = 0; i < kCorners; i++) {
        float x = mCorners[i].GetX();
        float y = mCorners[i].GetY();

        if (map->GetTile(UMFloor(x), UMFloor(y)) == NULL) {
            mIsUneven = 1;
            break;
        }
        mCorners[i].SetZ(map->GetMeshZ(x, y));
        if (fabsf(mCorners[i].GetZ() - mCorners[0].GetZ()) > kEven)
            mIsUneven = 1;
    }
    if (mIsUneven)
        mAge = 1.0f;                                // it's over at once
    else if (effect->mField_dc)
        mYaw = FUN_004f8c9c() * 6.2831855f;
    mTransformation.SetPosition(location);
}

EEE2DBattlefieldAmbient::EEE2DBattlefieldAmbient()
    : EEEffect2D(DAT_008d2664, kEffectBattlefieldAmbient, false), mWhat(0), mIsUneven(0), mPoint(0.0f, 0.0f, 0.0f),
      mGraphic(NULL), mAge(0.0f), mDrawnAge(0.0f), mYaw(0.0f), mSize(0.0f), mDrawnSize(0.0f)
{
}

EEE2DBattlefieldAmbient::~EEE2DBattlefieldAmbient()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DBattlefieldAmbient::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    FUN_004d8e4f(mPoint);
    SetRadius(mEffect->GetField_7c());
    return result;
}

S32 EEE2DBattlefieldAmbient::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnSize = mEffect->mField_dd && mAge < 0.1f ? mAge * 10.0f * mSize : mSize;     // blood spreads
        lists[kEffectsWithShadows][mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID)].push_back(this);
    }
    return result;
}

S32 EEE2DBattlefieldAmbient::Slot08()
{
    if (mIsUneven)
        return keseOK;

    float left = mDrawnAge >= 0.8f ? (1.0f - mDrawnAge) * 5.0f : 1.0f;

    FUN_004f90d9(GE3DPoint(mTransformation), GEColor(1.0f, 1.0f, 1.0f), mYaw, mDrawnSize, mEffect->GetField_80() * left,
                 mEffect->GetField_ac(), mEffect->GetAlphaReference());
    return keseOK;
}

S32 EEE2DBattlefieldAmbient::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect2D::FUN_004f8d38(major, minor, file);

    mGraphic = FUN_004f8ca7();
    if (result == keseOK)
        result = mGraphic->FUN_004d29bc();
    if (result == keseOK)
        result = mTransformation.Load(*file);
    if (result == keseOK)
        result = file->Read(mAge);
    if (result == keseOK)
        result = mPoint.Load(*file);
    if (result == keseOK)
        result = file->Read(mWhat);
    if (result == keseOK)
        result = file->Read(mYaw);
    if (result == keseOK)
        result = file->Read(mSize);
    if (result == keseOK)
        result = file->Read(mIsUneven);
    for (U32 i = 0; i < kCorners && result == keseOK; i++)
        result = mCorners[i].Load(*file);
    return result;
}

S32 EEE2DBattlefieldAmbient::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect2D::FUN_004f97bc(major, minor, file);

    if (result == keseOK)
        result = mTransformation.Save(*file);
    if (result == keseOK)
        result = file->Write(mAge);
    if (result == keseOK)
        result = mPoint.Save(*file);
    if (result == keseOK)
        result = file->Write(mWhat);
    if (result == keseOK)
        result = file->Write(mYaw);
    if (result == keseOK)
        result = file->Write(mSize);
    if (result == keseOK)
        result = file->Write(mIsUneven);
    for (U32 i = 0; i < kCorners && result == keseOK; i++)
        result = mCorners[i].Save(*file);
    return result;
}

S32 EEE2DBattlefieldAmbient::Slot4c()
{
    mAge += gPhysicsThread->GetUnknown8c() * 1000.0f / mEffect->mField_8c;
    return mAge > 1.0f ? kEffectIsOver : keseOK;
}

bool EEE2DBattlefieldAmbient::IsNear(const GE3DPoint &location, S32 what) const
{
    return mWhat == what && fabsf(location.GetX() - mPoint.GetX()) < kNear && fabsf(location.GetY() - mPoint.GetY()) < kNear;
}

static EEE2DBattlefieldAmbient *FindNear(const GE3DPoint &location, S32 what)
{
    for (EEEffect *effect = EEWorld::DAT_00918300.GetEffects()->GetFirst(); effect != NULL; effect = effect->mNext)
        if (effect->mKind == kEffectBattlefieldAmbient && ((EEE2DBattlefieldAmbient *)effect)->IsNear(location, what))
            return (EEE2DBattlefieldAmbient *)effect;
    return NULL;
}

// The effect or one of those it names, which look different. aoc:004de6a1
static EEGraphicEffect *OneOf(EEGraphicEffect *effect)
{
    U32 count = effect->mField_a4.mEffect != NULL ? 4 : effect->mField_a0.mEffect != NULL ? 3 : effect->mField_9c.mEffect != NULL ? 2 : 1;

    switch (EEEffect::FUN_004f8c62(1, count)) {
    case 2:
        return effect->mField_9c.mEffect;
    case 3:
        return effect->mField_a0.mEffect;
    case 4:
        return effect->mField_a4.mEffect;
    }
    return effect;
}

// aoc:004de66d
static bool ByChance(EEGraphicEffect *effect)
{
    return effect->GetField_b0() >= 1.0f || EEEffect::FUN_004f8c9c() <= effect->GetField_b0();
}

static GE3DPoint Scattered(const GE3DPoint &location, float spread)
{
    float x = location.GetX() + (0.5f - EEEffect::FUN_004f8c9c()) * spread;
    float y = location.GetY() + (0.5f - EEEffect::FUN_004f8c9c()) * spread;

    return GE3DPoint(x, y, location.GetZ());
}

void LeaveMarks(EEComplexUnit *unit, const GE3DPoint &location)
{
    EEGraphicEffect *marks = IsConquest() && DAT_00918ea8.mValues.mBattlefieldMarks ? unit->mClass->mConquestMarks : NULL;

    if (marks == NULL)
        return;
    for (S32 i = 0; i < marks->mField_94; i++) {
        EEGraphicEffect *effect = OneOf(marks);
        GE3DPoint at(location.GetX(), location.GetY(), location.GetZ() + kAbove);

        if (effect == NULL || !ByChance(effect))
            return;
        if (i == 0) {
            EEE2DBattlefieldAmbient *there = FindNear(at, 0);

            if (there != NULL) {
                if (EEEffect::FUN_004f8c9c() >= effect->GetField_b4()) {
                    there->Renew();
                    continue;
                }
                at = Scattered(at, effect->GetField_b8());
            }
        } else {
            at = Scattered(location, marks->GetField_bc());
            if (EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(at.GetX()), UMFloor(at.GetY())) == NULL)
                continue;
            at.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(at.GetX(), at.GetY()) + kAbove);
        }
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(at, effect, NULL);
    }
}

void LeaveBlood(EEComplexUnit *unit)
{
    bool isShown = DAT_00918ea8.mValues.mBattlefieldMarks && DAT_00918ea8.mValues.mShowBlood;
    EEGraphicEffect *blood = IsConquest() && isShown ? unit->mClass->mConquestBlood : NULL;

    if (blood == NULL)
        return;

    EEGraphicEffect *effect = OneOf(blood);
    GE3DPoint location(0.0f, 0.0f, 0.0f);

    if (effect == NULL || !ByChance(effect))
        return;
    unit->FUN_00616b0c(location);
    if (unit->mClass->mIndex == kGiraffe || unit->mClass->mIndex == kHorse) {
        const GETransformation &at = unit->mModel.GetLocation();
        float yaw = UMArcTan2(at.GetElement(1, 0), at.GetElement(0, 0));
        float distance = 0.4f;

        if (unit->mClass->mIndex == kHorse) {
            yaw -= 0.7853982f;
            distance = 0.3f;
        }
        location.SetX(location.GetX() + UMCos(yaw) * distance);
        location.SetY(location.GetY() + UMSin(yaw) * distance);
    }
    location.SetZ(location.GetZ() + kAbove);
    EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, effect, NULL);
}
