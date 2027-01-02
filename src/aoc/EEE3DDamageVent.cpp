#include "EEE3DDamageVent.h"

#include <math.h>


#include "../ee/Class_0052aa81.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEPhysics.h"
#include "../ee/EERenderObject.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitClassUpgrade.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/ModelPoints.h"
#include "../ee/UnitAIWords.h"
#include "../lle/FSFile.h"
#include "../lle/GERasterizer.h"
#include "../lle/UMath.h"

namespace {
const float kLookEach = 2000.0f;                    // ms
// the points of a model's damage trails: where air gets out, and where it goes
const U32 kTrailOut = 5;
const U32 kTrailTo = 56;

// The y axis along the way, x level. The expansion's GETransformation::MakeLookAtTransform (lle-aoc:10034f87), which
// Empire Earth's engine has with a mistake
GETransformation LookAlong(const GE3DPoint &from, const GE3DPoint &to)
{
    GEVector way;
    float elements[4][4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f },
                             { 0.0f, 0.0f, 0.0f, 1.0f } };

    from.ComputeVectorTo(to, way);
    way.Normalize();
    float level = sqrtf(way.GetX() * way.GetX() + way.GetY() * way.GetY());
    if (level > 0.0001f) {
        GEVector right(way.GetY() / level, -way.GetX() / level, 0.0f);
        GEVector up;

        right.CrossProduct(way, up);
        up.Normalize();
        elements[0][0] = right.GetX();
        elements[1][0] = right.GetY();
        elements[2][0] = 0.0f;
        elements[0][1] = way.GetX();
        elements[1][1] = way.GetY();
        elements[2][1] = way.GetZ();
        elements[0][2] = up.GetX();
        elements[1][2] = up.GetY();
        elements[2][2] = up.GetZ();
    } else {
        float sign = way.GetZ() < 0.0f ? -1.0f : 1.0f;

        elements[1][1] = 0.0f;
        elements[2][1] = sign;
        elements[1][2] = -sign;
        elements[2][2] = 0.0f;
    }
    return GETransformation(elements);
}

// the model goes up, this lays it along y (aoc:00840514)
const float kLay[4][4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f, 0.0f },
                           { 0.0f, 0.0f, 0.0f, 1.0f } };
}

EEE3DDamageVent::EEE3DDamageVent(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect3D(unit, effect, kEffectDamageVent, false), mGraphic(NULL), mDrawnCount(0), mUntilLook(0.0f)
{
}

EEE3DDamageVent::EEE3DDamageVent() : EEEffect3D(kEffectDamageVent), mGraphic(NULL), mDrawnCount(0), mUntilLook(0.0f)
{
}

EEE3DDamageVent::~EEE3DDamageVent()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DDamageVent::Slot30()
{
    mGraphic = FUN_004f8ca7();
    mRadius = mEffect->GetField_7c() + mUnit->mClass->mInnerCollisionSphere;
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DDamageVent::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        for (U32 i = 0; i < mVents.size(); i++) {
            Vent &vent = mVents[i];

            vent.mDrawnSize = vent.mSize;
            vent.mDrawnFrame = vent.mFrame;
            vent.mDrawnPlace = vent.mPlace;
            vent.mDrawnTurn = vent.mTurn;
        }
        mDrawnCount = mVents.size();
        lists[kEffectsWithWater][mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID)].push_back(this);
    }
    return result;
}

S32 EEE3DDamageVent::Slot18()
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mGraphic->mModel;
    U32 fog = DAT_00919794->GetFog(screen);
    S32 result = keseOK;

    DAT_00919794->SetAlphaTestingRefValue(mEffect->GetAlphaReference(), screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    if (mEffect->mField_dd)
        DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    else
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    EERenderObject::FUN_0050496b();
    model->SetTexture(mGraphic->mTextures[0], screen);
    for (U32 i = 0; i < mDrawnCount && i < mVents.size(); i++) {
        const Vent &vent = mVents[i];
        GETransformation scale;
        GETransformation place;

        scale.SetScale(vent.mDrawnSize);
        vent.mDrawnPlace.Apply(scale, place);
        model->SetGraphicsPreModelTransform(vent.mDrawnTurn);
        model->SetGraphicsPostModelTransform(place);
        mGraphic->mTextures[0]->SetFrame(vent.mDrawnFrame);
        model->PrepareTransforms();
        result = DAT_00919794->Draw(model, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
    }
    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DDamageVent::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);

    mGraphic = FUN_004f8ca7();
    if (result == keseOK)
        result = mGraphic->FUN_004d29bc();
    return result;
}

void EEE3DDamageVent::Turn(Vent &vent, ModelPoints_00570597 *starts, ModelPoints_00570597 *ends)
{
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    GE3DPoint to(0.0f, 0.0f, 0.0f);

    starts->GetPoint(vent.mPoint)->FUN_004d4d8e(0, from);
    ends->GetPoint(vent.mPoint)->FUN_004d4d8e(0, to);
    LookAlong(from, to).Apply(GETransformation(kLay), vent.mTurn);
}

// One more at a time, at a point that has none
void EEE3DDamageVent::ChangeCount(float health, U32 count, ModelPoints_00570597 *starts, ModelPoints_00570597 *ends)
{
    float most = mEffect->GetField_b0();
    U32 wanted = UMFloor((most - health) * count / most) + 1;

    if (wanted > count)
        wanted = count;
    if (mVents.size() > wanted) {
        mVents.resize(wanted);
    } else if (mVents.size() < wanted) {
        U32 point = FUN_004f8c62(0, count - 1);

        for (U32 i = 0; i < mVents.size();) {
            if (mVents[i].mPoint == point) {
                point = (point + 1) % count;
                i = 0;
            } else {
                i++;
            }
        }

        Vent vent;

        vent.mPoint = point;
        vent.mShare = FUN_004f8c48(mEffect->GetField_b4(), mEffect->GetField_b8());
        vent.mSize = 0.0f;
        vent.mFrame = 0;
        vent.mFrameTime = 0.0f;
        vent.mUntilSparks = 0.0f;
        vent.mDrawnSize = 0.0f;
        vent.mDrawnFrame = 0;
        Turn(vent, starts, ends);
        mVents.push_back(vent);
    }
}

S32 EEE3DDamageVent::Slot4c()
{
    EEComplexUnit *unit = mUnit != NULL ? mUnit->GetComplexUnit() : NULL;

    if (unit == NULL)
        return kEffectIsOver;

    EEGraphicObject *graphic = unit->FUN_006178fb();
    ModelPoints_00570597 *starts = graphic->FUN_004d291f(unit->GetAnimation(), kTrailOut);
    ModelPoints_00570597 *ends = graphic->FUN_004d291f(unit->GetAnimation(), kTrailTo);
    float health = (float)unit->mHitPoints / unit->mUpgrade->mHitPoints;
    float most = mEffect->GetField_b0();

    if (unit->GetState() == kStateDead || health >= most)
        return kEffectIsOver;

    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GETransformation at;

    unit->FUN_00616b0c(location);
    at.SetPosition(location);
    SetTransformation(at);

    U32 count = starts != NULL && ends != NULL ? min(starts->GetCount(), ends->GetCount()) : 0;
    float passed = gPhysicsThread->GetTickTime();

    mUntilLook -= passed;
    if (mUntilLook <= 0.0f) {
        mUntilLook = kLookEach;
        if (count > 0)
            ChangeCount(health, count, starts, ends);
    }

    float size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * ((most - health) / most);
    float step = mEffect->GetField_bc() * passed * 0.001f;
    GETransformation scaled(unit->mModel.GetLocation());

    if (starts != NULL)
        starts->FUN_004daa16(scaled, unit->mModel.GetScale());
    for (U32 i = 0; i < mVents.size(); i++) {
        Vent &vent = mVents[i];
        float wanted = size * vent.mShare;

        if (vent.mPoint >= count)                   // another animation, with fewer
            continue;
        if (vent.mSize < wanted)
            vent.mSize = min(vent.mSize + step, wanted);
        else
            vent.mSize = max(vent.mSize - step, wanted);
        vent.mFrameTime -= passed;
        if (vent.mFrameTime <= 0.0f) {
            vent.mFrame++;
            if (vent.mFrame >= (U32)mGraphic->mFrameCounts[0])
                vent.mFrame = 0;
            vent.mFrameTime = (float)mGraphic->mField_84[0];
        }
        if (mEffect->mField_dc)                     // the model moves its points
            Turn(vent, starts, ends);

        GE3DPoint from(0.0f, 0.0f, 0.0f);
        GE3DPoint to(0.0f, 0.0f, 0.0f);
        GEVector way;

        starts->GetPoint(vent.mPoint)->FUN_004d4ec4(0, scaled, from);
        ends->GetPoint(vent.mPoint)->FUN_004d4ec4(0, scaled, to);
        from.ComputeVectorTo(to, way);
        way.Normalize();
        vent.mPlace = unit->mModel.GetLocation();
        vent.mPlace.SetPosition(from.GetX() + way.GetX() * vent.mSize, from.GetY() + way.GetY() * vent.mSize,
                                from.GetZ() + way.GetZ() * vent.mSize);
        if (mEffect->GetField_9c() != NULL) {
            vent.mUntilSparks -= passed;
            if (vent.mUntilSparks <= 0.0f) {
                float spread = mEffect->GetField_c8();
                GE3DPoint sparks(from.GetX() + (0.5f - FUN_004f8c9c()) * spread, from.GetY() + (0.5f - FUN_004f8c9c()) * spread,
                                 from.GetZ() + (0.5f - FUN_004f8c9c()) * spread);

                vent.mUntilSparks = FUN_004f8c48(mEffect->GetField_c0(), mEffect->GetField_c4());
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(sparks, mEffect->GetField_9c(), NULL);
            }
        }
    }
    return keseOK;
}
