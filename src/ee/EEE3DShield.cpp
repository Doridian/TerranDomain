#include "EEE3DShield.h"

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

UString EEE3DShield::DAT_008d2530("EEE3DShield-Data");

EEE3DShield::EEE3DShield(EEUnit *unit, EEGraphicEffect *effect) : EEEffect3D(unit, effect, kEffectShield, false)
{
    mGraphic = NULL;
}

EEE3DShield::EEE3DShield() : EEEffect3D(kEffectShield)
{
}

EEE3DShield::~EEE3DShield()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

void EEE3DShield::FUN_004ef319()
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

S32 EEE3DShield::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        mDrawnAge = mAge;
        mDrawnOpacity = mOpacity;
        mDrawnOffset = mOffset;
        mDrawnLocation.SetX(mTransformation.GetX());
        mDrawnLocation.SetY(mTransformation.GetY());
        mDrawnLocation.SetZ(mTransformation.GetZ());

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithUnits][texture].push_back(this);
    }
    return result;
}

S32 EEE3DShield::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    mAge = 0.0f;
    mHitPoints = mUnit->mHitPoints;
    mDrawnOpacity = mEffect->GetField_bc();
    mOpacity = mEffect->GetField_bc();
    mIsGoingBack = false;
    mOffset = 0.0f;
    mDrawnOffset = 0.0f;
    FUN_004ef319();
    mRadius = mEffect->GetField_7c();
    return result;
}

S32 EEE3DShield::Slot14()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    std::vector<float> rows;
    GETransformation transformation;
    GETextureCoordinate coordinate;
    U32 screen = DAT_00919428;
    GEModel *model = mGraphic->mModel;
    float size = mEffect->GetField_7c();
    GERasterizer *rasterizer = DAT_00919794;

    if (mEffect->mGraphic != NULL)
        rasterizer->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        rasterizer->SetAlphaTestingRefValue(0.0f, screen);

    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_00504ba4();
    transformation.SetPosition(mDrawnLocation);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);

    U32 i;

    for (i = 0; i < model->GetVertexArray(0)->GetSize(); i++) {
        model->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);

        float row = coordinate.GetV();

        rows.push_back(row);
        row += mDrawnOffset;
        coordinate.SetV(row);
        model->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
    model->PrepareTransforms();
    model->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], screen);

    S32 result;

    if (mDrawnAge >= 0.9f) {
        model->SetOpacity((1.0f - mDrawnAge) * 10.0f);

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    } else {
        model->SetOpacity(mDrawnOpacity);

        bool isOrthographic = DAT_00919461;

        result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);
    }
    model->SetOpacity(1.0f);
    for (i = 0; i < model->GetVertexArray(0)->GetSize(); i++) {
        model->GetVertexArray(0)->GetTextureCoordinate(coordinate, i);
        coordinate.SetV(rows[i]);
        model->GetVertexArray(0)->SetTextureCoordinate(coordinate, i);
    }
    return result;
}

S32 EEE3DShield::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mAge);

    if (result == keseOK) {
        result = file->Read(mOpacity);
        if (result == keseOK) {
            result = file->Read(mHitPoints);
            if (result == keseOK) {
                result = file->Read(mOffset);
                if (result == keseOK && (major > 0 || minor >= 180))
                    result = file->Read(mIsGoingBack);
            }
        }
    }
    return result;
}

S32 EEE3DShield::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mAge);

    if (result == keseOK) {
        result = file->Write(mOpacity);
        if (result == keseOK) {
            result = file->Write(mHitPoints);
            if (result == keseOK) {
                result = file->Write(mOffset);
                if (result == keseOK)
                    result = file->Write(mIsGoingBack);
            }
        }
    }
    return result;
}

S32 EEE3DShield::Slot4c()
{
    S32 result = keseOK;
    float tick = gPhysicsThread->GetTickTime();

    if (mUnit->mHitPoints > 0) {
        mAge += tick / mEffect->GetField_8c();
        if (mIsGoingBack) {
            if (mEffect->mField_b0 > mOffset)
                mIsGoingBack = false;
        } else {
            if (mEffect->mField_b4 < mOffset)
                mIsGoingBack = true;
        }

        if (mIsGoingBack)
            mOffset -= mEffect->GetField_ac() * tick;
        else
            mOffset += mEffect->GetField_ac() * tick;
        if (mAge <= 1.0f) {
            FUN_004ef319();
            if (mHitPoints > mUnit->mHitPoints) {
                mOpacity = mEffect->GetField_c0();
            } else {
                mOpacity = mEffect->GetField_bc() > GetOpacity() - mEffect->GetField_b8() ? mEffect->GetField_bc() : GetOpacity() - mEffect->GetField_b8();
            }
            mHitPoints = mUnit->mHitPoints;
        } else {
            result = kEffectIsOver;
        }
    } else {
        result = kEffectIsOver;
    }
    return result;
}
