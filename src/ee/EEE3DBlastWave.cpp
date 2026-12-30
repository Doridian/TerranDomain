#include "EEE3DBlastWave.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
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
#include "UnitAIWords.h"

UString EEE3DBlastWave::DAT_008d2350("EEE3DBlastWave-Data");

EEE3DBlastWave::EEE3DBlastWave(EEUnit *unit, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(unit, effect, kind, false), mGraphic(NULL), mAge(0.0f)
{
    mAges = true;
    mDrawnAge = 0.0f;
    mRadius = mEffect->GetField_7c();
}

EEE3DBlastWave::EEE3DBlastWave(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(NULL, effect, kind, false)
{
    GETransformation transformation;

    transformation.SetX(location.GetX());
    transformation.SetY(location.GetY());
    transformation.SetZ(location.GetZ());
    mGraphic = NULL;
    mAges = true;
    mAge = 0.0f;
    mDrawnAge = 0.0f;
    mRadius = mEffect->GetField_7c();
    SetTransformation(transformation);
}

EEE3DBlastWave::EEE3DBlastWave(U32 kind) : EEEffect3D(kind)
{
}

EEE3DBlastWave::~EEE3DBlastWave()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

void EEE3DBlastWave::FUN_004ef319()
{
    GE3DPoint location;
    GETransformation unitTransformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    float scale = unit->mModel.GetScale();
    U32 frame = unit->mModel.GetFrame();
    ModelPoints_00570597 *points = unit->FUN_006178fb()->FUN_004d291f(unit->GetAnimation(), 18);

    if (points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(unitTransformation, scale);
        points->GetConstPoint(0)->FUN_004d4ec4(frame, unitTransformation, location);

        GETransformation transformation(false);

        transformation = unitTransformation;
        transformation.SetPosition(location);
        SetTransformation(transformation);
    } else {
        SetTransformation(unitTransformation);
    }
}

S32 EEE3DBlastWave::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE3DBlastWave::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (mUnit != NULL)
        FUN_004ef319();
    return result;
}

S32 EEE3DBlastWave::Slot18()
{
    GETransformation transformation(mTransformation);
    GEModel *model = mGraphic->mModel;
    GEMaterial *material = model->GetMaterial(0);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    float size = mEffect->GetField_7c();
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);
    KEPT power = 1.0f - mDrawnAge;

    power *= power;
    if (mEffect->mField_dc) {
        size = power * power * size;
        if (0.1f > size)
            size = 0.1f;
    } else {
        KEPT share = 1.0f - power * power;

        if (0.1f > share)
            share = 0.1f;
        size = share * size;
    }
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();
    material->SetTexture(mGraphic->mTextures[0], screen);

    GE3DPoint location(transformation.GetPosition());

    FUN_0050fb71(location, fog, left);
    transformation.GetPosition(location);
    transformation.SetPosition(location);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    if (GetDrawnAge() >= 0.5f) {
        KEPT faded = (1.0f - mDrawnAge) * left * 2.0f;

        DAT_00919794->SetAmbientColor(GEColor(faded, faded, faded), screen);
    } else {
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    }
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DBlastWave::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK) {
        result = file->Read(mAge);
        if (result == keseOK)
            result = file->Read(mAges);
    }
    return result;
}

S32 EEE3DBlastWave::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK) {
        result = file->Write(mAge);
        if (result == keseOK)
            result = file->Write(mAges);
    }
    return result;
}

S32 EEE3DBlastWave::Slot4c()
{
    S32 result = keseOK;

    if (mUnit != NULL)
        FUN_004ef319();
    if (mAges) {
        KEPT age = gPhysicsThread->GetTickTime() / mEffect->GetField_8c() + mAge;
        mAge = age;
        if (age > 1.0f)
            result = kEffectIsOver;
    }
    return result;
}
