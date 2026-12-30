#include "EEE2DShockwave.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

UString EEE2DShockwave::DAT_008d2290("EEE2DShockwave-Data");

EEE2DShockwave::EEE2DShockwave(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect2D(unit, effect, DAT_008d2664, kEffectShockwave, false), mGraphic(NULL), mAge(0.0f)
{
    mDrawnAge = 0.0f;
}

EEE2DShockwave::EEE2DShockwave(const GE3DPoint &location, EEGraphicEffect *effect)
    : EEEffect2D(NULL, effect, DAT_008d2664, kEffectShockwave, false), mGraphic(NULL), mAge(0.0f), mDrawnAge(0.0f)
{
    FUN_004d8e4f(location);
}

EEE2DShockwave::EEE2DShockwave() : EEEffect2D(DAT_008d2664, kEffectShockwave, false)
{
}

EEE2DShockwave::~EEE2DShockwave()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE2DShockwave::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE2DShockwave::Slot30()
{
    SPEND(3, mPictures.begin());
    GE3DPoint location;

    if (mUnit != NULL) {
        GETransformation transformation(false);

        transformation = mUnit->GetComplexUnit()->mModel.GetLocation();

        EEComplexUnit *unit = mUnit->GetComplexUnit();
        ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(unit->GetAnimation(), 4);
        float scale = unit->mModel.GetScale();
        U32 frame = unit->mModel.GetFrame();

        if (points != NULL) {
            U32 count = points->GetCount();

            if (count != 0) {
                U32 point = URound(FUN_004f8c9c() * count);

                if (point == points->GetCount())
                    point = points->GetCount() - 1;
                points->FUN_004daa16(transformation, scale);
                points->GetPoint(point)->FUN_004d4ec4(frame, transformation, location);
            }
        }
        FUN_004d8e4f(location);
    }
    SetRadius(mEffect->GetField_7c());
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE2DShockwave::Slot18()
{
    GETransformation transformation(false);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEModel *model = mModel;
    GEMaterial *material = model->GetMaterial(0);
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    KEPT power = 1.0f - mDrawnAge;

    power *= power;

    float share = mEffect->mField_dc ? power * power : 1.0f - power * power;
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();

    GETexture *texture = mGraphic->mTextures[0];

    material->SetTexture(texture, screen);

    KEPT size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * share;

    transformation.SetOrientationYPR(EEWorld::DAT_00918300.GetUnknownc4(), 0.0f, 0.0f);
    const GE3DPoint &point = mLocation;

    transformation.SetX(point.GetX());
    transformation.SetY(point.GetY());
    transformation.SetZ(point.GetZ());
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    FUN_0050fb71(point, fog, left);
    if (GetDrawnAge() < 0.5f) {
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    } else {
        KEPT faded = (1.0f - mDrawnAge) * left * 2.0f;

        DAT_00919794->SetAmbientColor(GEColor(faded, faded, faded), screen);
    }
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE2DShockwave::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mAge);

    return result;
}

S32 EEE2DShockwave::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mAge);

    return result;
}

S32 EEE2DShockwave::Slot4c()
{
    S32 result = keseOK;

    KEPT tick = gPhysicsThread->GetUnknown8c() * 1000.0f;

    KEPT age = tick / mEffect->GetField_8c() + mAge;
    mAge = age;
    if (age > 1.0f)
        result = kEffectIsOver;
    return result;
}
