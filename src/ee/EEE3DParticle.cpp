#define GERASTERIZER_GETFOG_IMPORTED
#include "EEE3DParticle.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GE3DLine.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEDoppelgangerManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "UnitAIWords.h"

#define kTwoPi 6.2831855f

UString EEE3DParticle::DAT_008d24d8("EEE3DParticle-Data");
UMemoryPool<EEE3DParticle> EEE3DParticle::DAT_008d2498;

EEE3DParticle::EEE3DParticle(U32 kind) : EEEffect3D(kind)
{
    FUN_004fac39();
    FUN_004eb422();
    SetReferenceCountToZeroWithoutDeleting();
}

EEE3DParticle::~EEE3DParticle()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
}

void EEE3DParticle::FUN_004eb0e0(U32 perChunk, U32 maximumChunks)
{
    DAT_008d2498.SetSize(perChunk, maximumChunks, 1);
}

S32 EEE3DParticle::FUN_004f8512(List *lists)
{
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        result = FUN_004eb498();
        if (result == keseOK) {
            GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

            lists[kEffectsWithWater][texture].push_back(this);
        }
    }
    return result;
}

EEE3DParticle *EEE3DParticle::FUN_004eb15d(const GE3DPoint &location, EEGraphicEffect *effect)
{
    GETransformation transformation;
    EEE3DParticle *particle = DAT_008d2498.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fac1c(NULL, effect);
    particle->FUN_004eb422();
    transformation.SetPosition(location);
    particle->SetTransformation(transformation);
    particle->mDrawnLocation = location;
    particle->mLastTime = gPhysicsThread->GetUnknown94();
    particle->mDuration = effect->GetField_8c();
    return particle;
}

EEE3DParticle *EEE3DParticle::FUN_004eb20d(const GE3DLine &path, EEGraphicEffect *effect)
{
    GETransformation transformation;
    EEE3DParticle *particle = DAT_008d2498.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fac1c(NULL, effect);
    particle->FUN_004eb422();
    transformation.SetPosition(path.GetStart());
    particle->SetTransformation(transformation);
    particle->mDrawnLocation = path.GetStart();
    particle->mVelocity = path.GetDirection();
    particle->mLastTime = gPhysicsThread->GetUnknown94();
    particle->mDuration = effect->GetField_8c();
    return particle;
}

EEE3DParticle *EEE3DParticle::FUN_004eb2d2()
{
    EEE3DParticle *particle = DAT_008d2498.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fac39();
    particle->FUN_004eb422();
    return particle;
}

void EEE3DParticle::FUN_004eb2fe()
{
    DAT_008d2498.DumpStats(false);
    DAT_008d2498.Clear();
}

void EEE3DParticle::FUN_004f8b6c()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
    EEEffect3D::FUN_004f8b6c();
}

S32 EEE3DParticle::Slot30()
{
    bool isTurned = mEffect->GetField_90() == 0;

    mTime = 0.0f;
    mYaw = isTurned ? FUN_004f8c9c() * kTwoPi : 0.0f;
    mPitch = isTurned ? FUN_004f8c9c() * kTwoPi : 0.0f;
    mRoll = isTurned ? FUN_004f8c9c() * kTwoPi : 0.0f;
    mRadius = mEffect->GetField_7c();

    float lowest = mEffect->GetField_b0() - mEffect->GetField_b4();

    mBrightness = FUN_004f8c9c() * (mEffect->GetField_b0() + mEffect->GetField_b4() - lowest) + lowest;
    mBrightness = mBrightness > 0.0f ? mBrightness : 0.0f;
    if (GetBrightness() < 1.0f)
        mBrightness = GetBrightness();
    else
        mBrightness = 1.0f;
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

void EEE3DParticle::FUN_004eb422()
{
    mVelocity = GEVector();
    mDrawnLocation.SetX(0.0f);
    mDrawnLocation.SetY(0.0f);
    mDrawnLocation.SetZ(0.0f);
    mGraphic = NULL;
    mAge = 0.0f;
    mHasMoved = false;
    mTime = 0.0f;
    mYaw = 0.0f;
    mPitch = 0.0f;
    mRoll = 0.0f;
    mBrightness = 0.0f;
    mLastTime = 0.0f;
    mDuration = 0.0f;
}

S32 EEE3DParticle::FUN_004eb498()
{
    S32 result = keseOK;
    KEPT now = gPhysicsThread->GetUnknown94();
    KEPT tick = now - mLastTime;

    if (tick < -0.0001f || tick > 0.0001f) {
        mLastTime = now;
        KEPT time = (float)tick + mTime;
        mTime = time;

        U32 duration = mEffect->GetField_8c();

        if (time <= duration) {
            GEVector force(0.0f, 0.0f, -mEffect->GetField_c8());
            GEVector wind = EEWorld::DAT_00918300.mWind;
            GEVector normal;
            GE3DPoint location;

            mTransformation.GetPosition(location);
            KEPT seconds = (float)tick * 0.001f;
            float friction = -mEffect->GetField_d4();
            GEVector slow;

            mVelocity.Scale(friction, slow);

            force += slow;
            mVelocity.SetX(force.GetX() * seconds + mVelocity.GetX());
            mVelocity.SetY(force.GetY() * seconds + mVelocity.GetY());
            KEPT velocityZ = force.GetZ() * seconds + mVelocity.GetZ();
            mVelocity.SetZ(velocityZ);

            KEPT moveX = mVelocity.GetX() * seconds;
            KEPT driftX = mEffect->GetField_cc() * wind.GetX() * seconds;
            KEPT moveY = mVelocity.GetY() * seconds;
            KEPT driftY = mEffect->GetField_cc() * wind.GetY() * seconds;
            KEPT moveZ = velocityZ * seconds;
            KEPT driftZ = mEffect->GetField_cc() * wind.GetZ() * seconds;
            KEPT rise = mEffect->GetField_b8() * seconds;

            location.SetX(driftX + moveX + location.GetX());
            location.SetY(driftY + moveY + location.GetY());
            location.SetZ(driftZ + rise + moveZ + location.GetZ());
            bool isOnMap = true;

            if (mEffect->mField_dd) {
                GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
                U32 y = UMFloorUnsigned(location.GetY());
                U32 x = UMFloorUnsigned(location.GetX());

                if (mesh.GetIsValidTile(x, y)) {
                    float ground = mesh.GetMeshZ(location.GetX(), location.GetY());

                    if (location.GetZ() <= ground) {
                        mesh.GetMeshNormal(location.GetX(), location.GetY(), normal);
                        if (normal.DotProduct(mVelocity) < 0.0f) {
                            location.SetZ(ground);

                            KEPT bounce = normal.DotProduct(mVelocity) * (-1.0f - mEffect->GetField_d0())
                                           / normal.DotProduct(normal);

                            mVelocity.SetX(normal.GetX() * bounce + mVelocity.GetX());
                            mVelocity.SetY(normal.GetY() * bounce + mVelocity.GetY());
                            mVelocity.SetZ(normal.GetZ() * bounce + mVelocity.GetZ());
                        }
                    }
#ifndef PORT                            // off the map it falls on, and there is no ground to jump off
                } else {
                    isOnMap = false;
                }
#else
                }
#endif
            }
            if (isOnMap) {
                mAge = mTime / mEffect->GetField_8c();
                mDrawnLocation = location;
                mHasMoved = true;
            }
        } else {
            result = kEffectIsOver;
        }
    }
    return result;
}

void EEE3DParticle::FUN_004d84a5()
{
    FUN_004f8b6c();
    SetReferenceCountToZeroWithoutDeleting();
    DAT_008d2498.Delete(this);
}

S32 EEE3DParticle::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    if (major <= 0 && minor <= 0xd9) {
        result = mVelocity.Load(*file);
        if (result != keseOK)
            return result;
        result = file->Read(mTime);
        if (result != keseOK)
            return result;
        result = file->Read(mYaw);
        if (result != keseOK)
            return result;
        result = file->Read(mPitch);
        if (result != keseOK)
            return result;
        result = file->Read(mRoll);
        if (result != keseOK)
            return result;
        result = file->Read(mBrightness);
        if (result != keseOK)
            return result;
        mLastTime = 0.0f;
        mTransformation.GetPosition(mDrawnLocation);
        mDuration = mEffect->GetField_8c();
        mHasMoved = false;
    } else {
        result = mVelocity.Load(*file);
        if (result != keseOK)
            return result;
        result = file->Read(mTime);
        if (result != keseOK)
            return result;
        result = file->Read(mYaw);
        if (result != keseOK)
            return result;
        result = file->Read(mPitch);
        if (result != keseOK)
            return result;
        result = file->Read(mRoll);
        if (result != keseOK)
            return result;
        result = file->Read(mBrightness);
        if (result != keseOK)
            return result;
        result = file->Read(mLastTime);
        mTransformation.GetPosition(mDrawnLocation);
        mDuration = mEffect->GetField_8c();
        mHasMoved = false;
    }
    return result;
}

S32 EEE3DParticle::Slot18()
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    GEColor color(mEffect->GetField_bc(), mEffect->GetField_c0(), mEffect->GetField_c4());
    GEModel *model = mGraphic->mModel;
    GEMaterial *material = model->GetMaterial(0);
    float size = mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mAge;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);

    U32 fog = DAT_00919794->GetFog(screen);

    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    if (!mEffect->mField_dc) {
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        EERenderObject::FUN_00504ba4();
        model->SetOpacity((1.0f - mAge) * mEffect->GetField_ac());
        DAT_00919794->SetAmbientColor(GEColor(mBrightness, mBrightness, mBrightness), screen);
    } else {
        float left;

        FUN_0050fb71(mDrawnLocation, fog, left);
        DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
        EERenderObject::FUN_0050496b();
        model->SetOpacity(mEffect->GetField_ac());

        KEPT brightness = (1.0f - mAge) * mBrightness * left;

        DAT_00919794->SetAmbientColor(GEColor(brightness, brightness, brightness), screen);
    }
    model->GetMaterial(0)->SetColor(color);
    material->SetTexture(mGraphic->mTextures[0], screen);

    GETransformation transformation(false);

    transformation.SetOrientationYPR(mYaw, mPitch, mRoll);
    transformation.SetPosition(mDrawnLocation);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    model->SetGraphicsPostModelTransform(transformation);
    model->SetGraphicsScale(size);
    model->PrepareTransforms();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(model, screen, 1.0f, isOrthographic);

    model->GetMaterial(0)->SetColor(GEColor(1.0f, 1.0f, 1.0f));
    model->SetOpacity(1.0f);
    DAT_00919794->SetFog(fog, screen);
    return result;
}

S32 EEE3DParticle::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = mVelocity.Save(*file);

    if (result == keseOK) {
        result = file->Write(mTime);
        if (result == keseOK) {
            result = file->Write(mYaw);
            if (result == keseOK) {
                result = file->Write(mPitch);
                if (result == keseOK) {
                    result = file->Write(mRoll);
                    if (result == keseOK) {
                        result = file->Write(mBrightness);
                        if (result == keseOK)
                            result = file->Write(mLastTime);
                    }
                }
            }
        }
    }
    return result;
}

S32 EEE3DParticle::Slot4c()
{
    if (gPhysicsThread->GetUnknown94() - mLastTime + mTime <= mDuration) {
        if (mHasMoved) {
            GETransformation transformation;

            mHasMoved = false;
            transformation.SetPosition(mDrawnLocation);
            SetTransformation(transformation);
        }
        return keseOK;
    }
    return kEffectIsOver;
}
