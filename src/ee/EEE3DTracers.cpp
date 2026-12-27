#include "EEE3DTracers.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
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

EEE3DTracers::EEE3DTracers(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(NULL, effect, kind, false), mColor(1.0f, 1.0f, 1.0f)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    GE3DPoint start;
    GE3DPoint end;
    GE3DPoint point;
    GETransformation unitTransformation(unit->GetComplexUnit()->mModel.GetLocation());
    GETransformation targetTransformation(target->GetComplexUnit()->mModel.GetLocation());
    GEVector direction;
    EEGraphicObject *graphic = unit->FUN_006178fb();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    U32 animation = complexUnit->mAnimation;
    EEGraphicObject *mounts = unit->FUN_006178fb();
    ModelPoints_00570597 *points = mounts->mWeaponMounts[animation];
    float scale = unit->GetComplexUnit()->mModel.GetScale();
    float targetScale = target->GetComplexUnit()->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    mProgress = 0.0f;
    mGraphic = NULL;
    mDrawnProgress = 0.0f;
    if (points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(unitTransformation, scale);
        if (graphic->GetTurretCount() > 0) {
            GETransformation turn(false);
            U32 turret;

            turn.MakeIdentity();
            if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
                turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
            points->GetPoint(weapon)->FUN_004d4f4b(frame, unitTransformation, turn, start);
        } else {
            points->GetConstPoint(weapon)->FUN_004d4ec4(frame, unitTransformation, start);
        }
        points->FUN_004daa16(targetTransformation, targetScale);
    } else {
        const GE3DPoint &middle = unit->FUN_006178fb()->mAttackPoint;

        unitTransformation.Apply(middle, start);
    }
    point = target->FUN_006178fb()->mAttackPoint;
    targetTransformation.Apply(point, end);
    direction.SetX(end.GetX() - start.GetX());
    direction.SetY(end.GetY() - start.GetY());
    direction.SetZ(end.GetZ() - start.GetZ());
    mPath.SetStart(start);
    mPath.SetDirection(direction);
    direction.Normalize();

    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    float pitch = UMArcCos(-direction.GetZ()) - kPi / 2.0f;

    GETransformation transformation(false);

    transformation.SetPosition(start);
    transformation.SetOrientationYPR(yaw, pitch, 0.0f);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    SetTransformation(transformation);
    mRadius = mEffect->GetField_7c();
    mSpeed = (U32)mEffect->GetField_8c() * 0.00001f / mPath.GetDirection().GetMagnitude();
    mColor = unit->GetPlayer()->mColor;
}

EEE3DTracers::EEE3DTracers(U32 kind) : EEEffect3D(kind)
{
}

EEE3DTracers::~EEE3DTracers()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

S32 EEE3DTracers::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnProgress = mProgress;
        mTransformation.GetPosition(mDrawnLocation);

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE3DTracers::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DTracers::Slot18()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    GETransformation transformation(mTransformation);
    GEModel *model = mGraphic->mModel;
    GEMaterial *material = model->GetMaterial(0);
    U32 screen = DAT_00919428;
    float size = mEffect->GetField_7c();
    bool isColored = mEffect->mField_dc;
    float left;
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    rasterizer = DAT_00919794;

    U32 fog = rasterizer->GetFog(screen);

    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_0050496b();
    if (isColored)
        material->GetColor() = mColor;
    else
        material->SetTexture(mGraphic->mTextures[0], screen);
    FUN_0050fb71(mDrawnLocation, fog, left);
    transformation.SetX(mDrawnLocation.GetX());
    transformation.SetY(mDrawnLocation.GetY());
    transformation.SetZ(mDrawnLocation.GetZ());
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    if (mDrawnProgress >= 0.5f) {
        float faded = (1.0f - mDrawnProgress) * left * 2.0f;

        DAT_00919794->SetAmbientColor(GEColor(faded, faded, faded), screen);
    } else {
        DAT_00919794->SetAmbientColor(GEColor(left, left, left), screen);
    }
    model->PrepareTransforms();

    bool isOrthographic = DAT_00919461;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DTracers::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mProgress);

    if (result == keseOK) {
        result = file->Read(mSpeed);
        if (result == keseOK)
            result = mPath.Load(*file);
    }
    return result;
}

S32 EEE3DTracers::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mProgress);

    if (result == keseOK) {
        result = file->Write(mSpeed);
        if (result == keseOK)
            result = mPath.Save(*file);
    }
    return result;
}

S32 EEE3DTracers::Slot4c()
{
    GETransformation transformation(mTransformation);
    GE3DPoint location;
    S32 result = keseOK;

    mProgress += gPhysicsThread->GetTickTime() * mSpeed;
    if (mProgress <= 1.0f) {
        mPath.GetPointAt(mProgress, location);
        transformation.SetPosition(location);
        SetTransformation(transformation);
    } else {
        result = kEffectIsOver;
    }
    return result;
}

S32 EEE3DShells::Slot14()
{
    GETransformation transformation(mTransformation);
    GEModel *model = mGraphic->mModel;
    GEMaterial *material = model->GetMaterial(0);
    U32 screen = DAT_00919428;
    float size = mEffect->GetField_7c();

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    material->SetTexture(mGraphic->mTextures[0], screen);
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->SetOpacity(mDrawnProgress >= 0.5f ? (1.0f - mDrawnProgress) * 2.0f : 1.0f);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00919461;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    model->SetOpacity(1.0f);
    return result;
}
