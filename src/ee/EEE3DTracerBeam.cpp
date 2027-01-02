#define GE3DPOINT_XYZ_IMPORTED

#include "EEE3DTracerBeam.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEColor.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVector.h"
#include "../lle/GEVertexArray.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

#include <vector>
#ifdef PORT
#include "../common/Edition.h"
#include "../aoc/EEPMSpaceship.h"
#include "EEEffectManager.h"
#endif

UString EEE3DTracerBeam::DAT_008d2570("EEE3DTracerBeam-Data");

EEE3DTracerBeam::EEE3DTracerBeam(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(unit, effect, kind, false)
{
    mTarget = target;
    if (mTarget != NULL)
        mTarget->Reference();
    mGraphic = NULL;
    mAges = false;
    mAge = 0.0f;
    mDrawnAge = 0.0f;
    mOffset = 0.0f;
    FUN_004f295f();
}

EEE3DTracerBeam::EEE3DTracerBeam(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(unit, effect, kind, false)
{
    mTarget = NULL;
    mGraphic = NULL;
    mAge = 0.0f;
    mAges = false;
    mDrawnAge = 0.0f;
    mOffset = 0.0f;
    mTargetPoint = target;
    FUN_004f295f();
}

EEE3DTracerBeam::EEE3DTracerBeam(U32 kind) : EEEffect3D(kind)
{
}

EEE3DTracerBeam::~EEE3DTracerBeam()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
}

void EEE3DTracerBeam::FUN_004f295f()
{
    SPEND(6, EEGraphicEffect::DAT_008d1d40.size());
    GE3DPoint point;
    GE3DPoint end;
    GE3DPoint start;
    GETransformation unitTransformation(mUnit->GetComplexUnit()->mModel.GetLocation());
    GETransformation targetTransformation(false);
    GEVector direction;
    EEGraphicObject *graphic = mUnit->FUN_006178fb();
    float targetScale = 1.0f;
    EEComplexUnit *complexUnit = mUnit->GetComplexUnit();
    ModelPoints_00570597 *points = graphic->mWeaponMounts[complexUnit->mAnimation];
    float scale = complexUnit->mModel.GetScale();
    U32 frame = complexUnit->mModel.GetFrame();
    U32 weapon = complexUnit->mUnknown2e8;

    if (mTarget != NULL) {
        targetTransformation = mTarget->GetComplexUnit()->mModel.GetLocation();
        targetScale = mTarget->GetComplexUnit()->mModel.GetScale();
    } else {
        targetTransformation.MakeIdentity();
    }
    if (mEffect->mField_90 == 1) {
        ModelPoints_00570597 *others = complexUnit->FUN_006178fb()->FUN_004d291f(complexUnit->mAnimation, 6);

        if (others != NULL && others->GetCount() != 0) {
            others->FUN_004daa16(unitTransformation, scale);
            others->GetPoint(0)->FUN_004d4ec4(frame, unitTransformation, start);
        }
    } else if (mEffect->mField_90 == 0 && points != NULL && points->GetCount() != 0) {
        points->FUN_004daa16(unitTransformation, scale);
        if (graphic->FUN_0040dd91() > 0) {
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
        unitTransformation.Apply(mUnit->mUpgrade->mGraphic->mAttackPoint, start);
    }
    if (mTarget != NULL) {
        point = mTarget->FUN_006178fb()->mAttackPoint;
        targetTransformation.Apply(point, end);
    } else {
        end = mTargetPoint;
    }
    direction.SetX(end.GetX() - start.GetX());
    direction.SetY(end.GetY() - start.GetY());
    direction.SetZ(end.GetZ() - start.GetZ());
    mLength = direction.GetMagnitude();
    direction.SetX(direction.GetX() * 0.5f);
    direction.SetY(direction.GetY() * 0.5f);
    direction.SetZ(direction.GetZ() * 0.5f);
    start += direction;
    direction.Normalize();

    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    KEPT pitch = UMArcCos(-direction.GetZ()) - kPi / 2.0f;

    GETransformation transformation(false);

    transformation.SetPosition(start);
    transformation.SetOrientationYPR(yaw, pitch, 0.0f);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    SetTransformation(transformation);
}

S32 EEE3DTracerBeam::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnLength = mLength;
        mDrawnOffset = mOffset;
        mDrawnWidth = mWidth;

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithWater][texture].push_back(this);
    }
    return result;
}

S32 EEE3DTracerBeam::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();
    EEGraphicEffect *effect = mEffect;

    mAges = !effect->mField_dc;
    mWidth = effect->GetField_b8();
    mRadius = effect->GetField_7c();
    return result;
}

S32 EEE3DTracerBeam::Slot18()
{
    SPEND(8, EEGraphicEffect::DAT_008d1d40.size());
    std::vector<float> lengths;
    std::vector<float> widths;
    std::vector<float> columns;
    std::vector<float> places;
    GETransformation scaling;
    GETransformation transformation(mTransformation);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GETextureCoordinate coordinate;
    GE3DPoint point;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->mField_7c;
    bool isAdded = mEffect->mField_dd;
    GETransformation scaled(false);
    GETransformation inner(false);
    float left;
    U32 i;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    if (isAdded)
        DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    else
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    EERenderObject::FUN_0050496b();
    model->SetTexture(mGraphic->mTextures[0], screen);
    if (isAdded)
    {
        GE3DPoint place(transformation.GetX(), transformation.GetY(), transformation.GetZ());

        FUN_0050fb71(place, fog, left);
    }
    scaling.SetScale(size, size, size);
    transformation.Apply(scaling, scaled);
    model->SetGraphicsPostModelTransform(scaled);
    for (i = 0; i < model->GetVertexArray(0)->GetSize(); i++) {
        model->GetVertexArray(0)->GetPoint(point, i);
        lengths.push_back(point.GetY());
        widths.push_back(point.GetX());
        point.SetY(point.GetY() * mDrawnLength * 1.15f);
        point.SetX(point.GetX() * mDrawnWidth);
        model->GetVertexArray(0)->SetPoint(point, i);
        model->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);

        float column = coordinate.GetU();

        columns.push_back(column);
        column += mDrawnOffset;
        coordinate.SetU(column);
        model->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }

    S32 j;

    for (j = 0; j < (S32)model->GetSubModelCount(); j++) {
        GEModel *part = model->GetSubModel(j);

        inner = part->GetInternalTransform(0);
        places.push_back(inner.GetY());
        inner.SetY(inner.GetY() * mDrawnLength * 1.15f);
        part->SetInternalTransform(0, inner);
    }
    model->ComputeBoundingVolumes();
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    DAT_00919794->SetFog(fog, screen);
    for (i = 0; i < model->GetVertexArray(0)->GetSize(); i++) {
        model->GetVertexArray(0)->GetPoint(point, i);
        point.SetY(lengths[i]);
        point.SetX(widths[i]);
        model->GetVertexArray(0)->SetPoint(point, i);
        model->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);
        coordinate.SetU(columns[i]);
        model->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
    for (j = 0; j < (S32)model->GetSubModelCount(); j++) {
        GEModel *part = model->GetSubModel(j);

        inner = part->GetInternalTransform(0);
        inner.SetY(places[j]);
        part->SetInternalTransform(0, inner);
    }
    return result;
}

S32 EEE3DTracerBeam::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mTargetID = (U32)-1;
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK) {
        U32 id;

        result = file->Read(id);
        if (result == keseOK) {
            mTargetID = id;
            result = file->Read(mAge);
            if (result == keseOK) {
                result = file->Read(mAges);
                if (result == keseOK) {
                    result = file->Read(mLength);
                    if (result == keseOK) {
                        result = file->Read(mOffset);
                        if (result == keseOK) {
                            result = file->Read(mWidth);
                            if (result == keseOK)
                                result = mTargetPoint.Load(*file);
                        }
                    }
                }
            }
        }
    }
#ifdef PORT
    if (result == keseOK && (major != 0 || minor > 249))
        result = file->Read(mConquestac);
#endif
    return result;
}

S32 EEE3DTracerBeam::FUN_004f9733()
{
    S32 result = EEEffect3D::FUN_004f9733();

    if (result == keseOK && mTargetID != (U32)-1) {
        mTarget = dynamic_cast<EEUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(mTargetID));
        if (mTarget == NULL)
            result = 7;
        else
            mTarget->Reference();
    } else {
        mTarget = NULL;
    }
    return result;
}

S32 EEE3DTracerBeam::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    U32 id = (U32)-1;
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK) {
        if (mTarget != NULL)
            id = mTarget->GetUnitID();
        result = file->Write(id);
        if (result == keseOK) {
            result = file->Write(mAge);
            if (result == keseOK) {
                result = file->Write(mAges);
                if (result == keseOK) {
                    result = file->Write(mLength);
                    if (result == keseOK) {
                        result = file->Write(mOffset);
                        if (result == keseOK) {
                            result = file->Write(mWidth);
                            if (result == keseOK)
                                result = mTargetPoint.Save(*file);
                        }
                    }
                }
            }
        }
    }
#ifdef PORT
    if (result == keseOK && (major != 0 || minor > 249))
        result = file->Write(mConquestac);
#endif
    return result;
}

void EEE3DTracerBeam::FUN_004f9a02(EEUnit *unit, EEUnit *other)
{
    EEEffect3D::FUN_004f9a02(unit, other);
    if (mTarget == unit && !mKeepsUnit) {
        mTarget->FUN_004fcad3();
        mTarget = other;
        mTarget->Reference();
    }
}

S32 EEE3DTracerBeam::Slot4c()
{
    S32 result = keseOK;

    FUN_004f295f();
    float offset = mEffect->GetField_ac() * gPhysicsThread->GetTickTime() / mLength + mOffset;
    mOffset = offset;
    if (offset > 1.0f)
        mOffset -= 1.0f;
    if (mOffset < 0.0f)
        mOffset += 1.0f;
    KEPT width = mEffect->GetField_b0() * gPhysicsThread->GetTickTime() + mWidth;
    mWidth = width;
    if (width > mEffect->GetField_b8())
        mWidth = mEffect->GetField_b4();
    if (mAges) {
        U32 duration = mEffect->mField_8c;

#ifdef PORT
        const float before = mAge;
#endif
        KEPT age = gPhysicsThread->GetTickTime() / duration + mAge;
        mAge = age;
#ifdef PORT
        if (IsConquest() && mEffect->GetField_9c() != NULL && !mHasSparked && age > mEffect->GetField_c4()) {
            GE3DPoint sparks(mTargetPoint);

            if (mTarget != NULL)
                mTarget->GetComplexUnit()->mModel.GetLocation().Apply(mTargetPoint, sparks);
            result = EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(sparks, mEffect->GetField_9c(), NULL);
            mHasSparked = true;
        }
        if (IsConquest() && before <= mEffect->GetField_bc() && mAge >= mEffect->GetField_bc())
            RockShip(mTarget);
#endif
        if (age > 1.0f)
            result = kEffectIsOver;
    }
    return result;
}
