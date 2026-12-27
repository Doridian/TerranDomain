#include "EEE3DVolcano.h"

#include "../lle/FSFile.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/URandom.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

EEE3DVolcano::EEE3DVolcano(GE3DPoint location, EEGraphicEffect *effect) : EEEffect3D(NULL, effect, kEffectVolcano, false)
{
    mArea = GERectangle(location.GetX() - 3.0f, location.GetY() + 3.0f, location.GetX() + 3.0f, location.GetY() - 3.0f);
    mCenter.SetX(mArea.GetWidth() * 0.5f + mArea.GetLeft());
    mCenter.SetY(mArea.GetHeight() * 0.5f + mArea.GetTop() + 1.0f);
    mGrown = 0.0f;
    mIsGrown = false;
    mIsDrawnGrown = false;
    mUntilShake = 0;
    mTimeLeft = 0;
}

EEE3DVolcano::EEE3DVolcano() : EEEffect3D(kEffectVolcano)
{
}

EEE3DVolcano::~EEE3DVolcano()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    mModel->Dereference();
}

S32 EEE3DVolcano::FUN_004f8512(List *lists)
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    static URandom random;
    EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin(), EEGraphicEffect::DAT_008d1d40.begin();
    GE3DPoint point;
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        if (!mIsDrawnGrown) {
            if (mUntilShake > (S32)mEffect->GetField_88()) {
                mUntilShake = 0;
                point.SetX(mCenter.GetX());
                point.SetY(mArea.GetTop() - 0.2f);
                point.SetZ(mCenter.GetZ());

                float shake = mEffect->mField_78;
                float nearness = 1.0f / mCenter.DistanceToSquared(point);

                for (U32 i = 0; i < mModel->GetVertexArray(0)->GetSize(); i++) {
                    mModel->GetVertexArray(0)->GetPoint(point, i);
                    mCenter.SetZ(mPoints[i].GetZ());

                    float amount = 1.0f - mCenter.DistanceToSquared(mPoints[i]) * nearness;

                    amount = amount >= 1.0f ? 1.0f : amount <= 0.0f ? 0.0f : amount;
                    point.SetX(mPoints[i].GetX() + (random.Generate() * 2.0f - 1.0f) * (1.0f - mGrown) * amount * shake);
                    point.SetY(mPoints[i].GetY() + (random.Generate() * 2.0f - 1.0f) * (1.0f - mGrown) * amount * shake);
                    point.SetZ(mPoints[i].GetZ() * (1.0f - mGrown) + mHeights[i] * mGrown);
                    mModel->GetVertexArray(0)->SetPoint(point, i);
                }
            } else {
                for (U32 i = 0; i < mModel->GetVertexArray(0)->GetSize(); i++) {
                    mModel->GetVertexArray(0)->GetPoint(point, i);
                    point.SetZ(mPoints[i].GetZ() * (1.0f - mGrown) + mHeights[i] * mGrown);
                    mModel->GetVertexArray(0)->SetPoint(point, i);
                }
            }
            mModel->ComputeBoundingVolumes();
            mModel->ComputeModelNormals();
            if (mGrown == 1.0f)
                mIsDrawnGrown = true;
        }

        GETexture *texture = mEffect->GetTexture(DAT_00919428);

        lists[kEffectsWithTerrain][texture].push_back(this);
    }
    return result;
}

S32 EEE3DVolcano::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK)
        result = FUN_004f494b();
    return result;
}

S32 EEE3DVolcano::Slot10()
{
    U32 screen = DAT_00919428;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    EERenderObject::DAT_008d2768.SetDepthRange(0.0f, 1.0f);
    DAT_00919794->SetViewport(EERenderObject::DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    EERenderObject::FUN_005049d6();

    bool isOrthographic = DAT_00919461;
    S32 result = DAT_00919794->Draw(mModel, screen, 1.0f, isOrthographic);

    EERenderObject::DAT_008d2768.SetDepthRange(0.0f, 0.0f);
    DAT_00919794->SetViewport(EERenderObject::DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    return result;
}

S32 EEE3DVolcano::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mIsDrawnGrown = false;

    S32 result = mArea.Load(*file);

    if (result == keseOK) {
        result = mCenter.Load(*file);
        if (result == keseOK) {
            result = file->Read(mGrown);
            if (result == keseOK) {
                result = file->Read(mTimeLeft);
                if (result == keseOK) {
                    result = file->Read(mUntilShake);
                    if (result == keseOK)
                        result = file->Read(mIsGrown);
                }
            }
        }
    }
    return result;
}

S32 EEE3DVolcano::FUN_004f9733()
{
    S32 result = EEEffect3D::FUN_004f9733();

    if (result == keseOK)
        result = FUN_004f494b();
    return result;
}

S32 EEE3DVolcano::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = mArea.Save(*file);

    if (result == keseOK) {
        result = mCenter.Save(*file);
        if (result == keseOK) {
            result = file->Write(mGrown);
            if (result == keseOK) {
                result = file->Write(mTimeLeft);
                if (result == keseOK) {
                    result = file->Write(mUntilShake);
                    if (result == keseOK)
                        result = file->Write(mIsGrown);
                }
            }
        }
    }
    return result;
}

S32 EEE3DVolcano::Slot4c()
{
    S32 result = keseOK;
    S32 time = URound(gPhysicsThread->GetTickTime());

    if (time <= 0)
        time = 1;
    if (!mIsGrown) {
        mGrown = gPhysicsThread->GetTickTime() / mEffect->GetField_84() + mGrown;
        mUntilShake += time;
        if (mGrown >= 1.0f) {
            mGrown = 1.0f;
            mTimeLeft = mEffect->GetField_8c() + mEffect->GetField_84();
            mIsGrown = true;
        }
    } else {
        mTimeLeft -= time;
        if (mTimeLeft < (S32)mEffect->GetField_84()) {
            mIsDrawnGrown = false;
            mGrown = (float)mTimeLeft / mEffect->GetField_84();
        }
        if (mTimeLeft < 0)
            result = kEffectIsOver;
    }
    return result;
}
