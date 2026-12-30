#include "EEE2DParticle.h"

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

UString EEE2DParticle::DAT_008d2248("EEE2DParticle-Data");
UMemoryPool<EEE2DParticle> EEE2DParticle::DAT_008d2208;

EEE2DParticle::EEE2DParticle(U32 kind) : EEEffect2D(NULL, kind, false)
{
    FUN_004fa116(NULL, false);
    FUN_004dddfa();
    SetReferenceCountToZeroWithoutDeleting();
}

EEE2DParticle::~EEE2DParticle()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

void EEE2DParticle::FUN_004dda35(U32 perChunk, U32 maximumChunks)
{
    DAT_008d2208.SetSize(perChunk, maximumChunks, 1);
}

S32 EEE2DParticle::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        result = FUN_004dde48();
        if (result == keseOK) {
            GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

            lists[kEffectsWithWater][texture].push_back(this);
        }
    }
    return result;
}

EEE2DParticle *EEE2DParticle::FUN_004ddab2(EEUnit *unit, EEGraphicEffect *effect)
{
    GE3DPoint location;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    EEE2DParticle *particle = DAT_008d2208.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fa0e9(unit, effect, DAT_008d2668, false);
    particle->FUN_004dddfa();
    if (complexUnit != NULL) {
        const GEPhysicalModel &model = complexUnit->mModel;

        location.SetX(model.GetLocation().GetX());
        location.SetY(model.GetLocation().GetY());
        location.SetZ(model.GetLocation().GetZ());
    } else {
        S32 x = unit->GetTileX();
        S32 y = unit->GetTileY();

        location.SetX(unit->mClass->mField_194 * 0.5f + unit->GetTileX());
        location.SetY(unit->mClass->mField_194 * 0.5f + unit->GetTileY());
        if (EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsValidTile(unit->GetTileX(), unit->GetTileY()))
            location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY()));
        else
            location.SetZ(0.0f);
    }
    particle->FUN_004d8e4f(location);
    particle->mDrawnLocation = location;
    particle->mLastTime = gPhysicsThread->GetUnknown94();
    particle->mDuration = effect->GetField_8c();
    return particle;
}

EEE2DParticle *EEE2DParticle::FUN_004ddbde(const GE3DPoint &location, EEGraphicEffect *effect)
{
    EEE2DParticle *particle = DAT_008d2208.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fa0e9(NULL, effect, DAT_008d2668, false);
    particle->FUN_004dddfa();
    particle->FUN_004d8e4f(location);
    particle->mDrawnLocation = location;
    particle->mLastTime = gPhysicsThread->GetUnknown94();
    particle->mDuration = effect->GetField_8c();
    return particle;
}

EEE2DParticle *EEE2DParticle::FUN_004ddc61(const GE3DLine &path, EEGraphicEffect *effect)
{
    EEE2DParticle *particle = DAT_008d2208.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fa0e9(NULL, effect, DAT_008d2668, false);
    particle->FUN_004dddfa();
    particle->FUN_004d8e4f(path.GetStart());
    particle->mDrawnLocation = path.GetStart();
    particle->mVelocity = path.GetDirection();
    particle->mLastTime = gPhysicsThread->GetUnknown94();
    particle->mDuration = effect->GetField_8c();
    return particle;
}

EEE2DParticle *EEE2DParticle::FUN_004ddcf6()
{
    EEE2DParticle *particle = DAT_008d2208.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fa116(DAT_008d2668, false);
    particle->FUN_004dddfa();
    return particle;
}

void EEE2DParticle::FUN_004ddd2a()
{
    DAT_008d2208.DumpStats(false);
    DAT_008d2208.Clear();
}

void EEE2DParticle::FUN_004f8b6c()
{
    if (mGraphic != NULL) {
        mGraphic->FUN_004d343b();
        mGraphic = NULL;
    }
    EEEffect2D::FUN_004f8b6c();
}

S32 EEE2DParticle::Slot30()
{
    U32 fixed = mEffect->GetField_90();

    mTime = 0.0f;
    mRoll = fixed == 0 ? FUN_004f8c9c() * kTwoPi : 0.0f;
    SetRadius(mEffect->GetField_7c());

    float lowest = mEffect->GetField_b0() - mEffect->GetField_b4();

    mBrightness = FUN_004f8c9c() * (mEffect->GetField_b0() + mEffect->GetField_b4() - lowest) + lowest;
    mBrightness = mBrightness > 0.0f ? mBrightness : 0.0f;
    mBrightness = GetBrightness() < 1.0f ? GetBrightness() : 1.0f;
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

void EEE2DParticle::FUN_004dddfa()
{
    mVelocity = GEVector();
    mDrawnLocation = GE3DPoint();
    mGraphic = NULL;
    mHasMoved = false;
    mAge = 0.0f;
    mTime = 0.0f;
    mRoll = 0.0f;
    mBrightness = 0.0f;
    mLastTime = 0.0f;
    mDuration = 0.0f;
}

S32 EEE2DParticle::FUN_004dde48()
{
    S32 result = keseOK;
    KEPT now = gPhysicsThread->GetUnknown94();
    KEPT tick = now - mLastTime;

    if ((tick < -0.0001f || tick > 0.0001f) && !gPhysicsThread->mUnknowne6) {
        mLastTime = now;
        KEPT time = (float)tick + mTime;
        mTime = time;

        U32 duration = mEffect->GetField_8c();

        if (time <= duration) {
            GEVector force(0.0f, 0.0f, -mEffect->GetField_c8());
            GEVector wind = EEWorld::DAT_00918300.mWind;
            GE3DPoint location = mLocation;
            GEVector slow;
            GEVector normal;
            KEPT theSeconds = (float)tick * 0.001f;
            KEPT &seconds = theSeconds;

            mVelocity.Scale(-mEffect->GetField_d4(), slow);

            force += slow;
            mVelocity.SetX(force.GetX() * seconds + mVelocity.GetX());
            mVelocity.SetY(force.GetY() * seconds + mVelocity.GetY());
#ifdef PORT
            KEPT velocityZ = force.GetZ() * seconds + mVelocity.GetZ();
            mVelocity.SetZ(velocityZ);
#else
            mVelocity.SetZ(force.GetZ() * seconds + mVelocity.GetZ());
#endif

            KEPT moveX = mVelocity.GetX() * seconds;
            KEPT driftX = mEffect->GetField_cc() * wind.GetX() * seconds;
            KEPT moveY = mVelocity.GetY() * seconds;
            KEPT driftY = mEffect->GetField_cc() * wind.GetY() * seconds;
#ifdef PORT
            KEPT moveZ = velocityZ * seconds;
#else
            KEPT moveZ = mVelocity.GetZ() * seconds;
#endif
            KEPT driftZ = mEffect->GetField_cc() * wind.GetZ() * seconds;
            KEPT rise = mEffect->GetField_b8() * seconds;

            location.SetX(driftX + moveX + location.GetX());
            location.SetY(driftY + moveY + location.GetY());
            location.SetZ(driftZ + rise + moveZ + location.GetZ());
            if (mEffect->mField_dd) {
                GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
                U32 y(UMFloorUnsigned(location.GetY()));

                if (!mesh.GetIsValidTile(UMFloorUnsigned(location.GetX()), y)) {
                    result = kEffectIsOver;
                } else {
                    float ground = mesh.GetMeshZ(location.GetX(), location.GetY());

                    if (location.GetZ() <= ground) {
                        mesh.GetMeshNormal(location.GetX(), location.GetY(), normal);
                        if (normal.DotProduct(mVelocity) < 0.0f) {
                            location.SetZ(ground);

                            float bounce = normal.DotProduct(mVelocity) * (-1.0f - mEffect->GetField_d0())
                                           / normal.DotProduct(normal);

                            mVelocity.SetX(normal.GetX() * bounce + mVelocity.GetX());
                            mVelocity.SetY(normal.GetY() * bounce + mVelocity.GetY());
                            mVelocity.SetZ(normal.GetZ() * bounce + mVelocity.GetZ());
                        }
                    }
                }
            }
            if (result == keseOK) {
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

void EEE2DParticle::FUN_004d84a5()
{
    FUN_004f8b6c();
    SetReferenceCountToZeroWithoutDeleting();
    DAT_008d2208.Delete(this);
}

S32 EEE2DParticle::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    EEEffect2D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    if (major <= 0 && minor <= 0xd9) {
        result = mVelocity.Load(*file);
        if (result != keseOK)
            return result;
        result = file->Read(mTime);
        if (result != keseOK)
            return result;
        result = file->Read(mRoll);
        if (result != keseOK)
            return result;
        result = file->Read(mBrightness);
        if (result != keseOK)
            return result;
        mLastTime = 0.0f;
        mDrawnLocation = mLocation;
        mDuration = mEffect->GetField_8c();
        mHasMoved = false;
    } else {
        result = mVelocity.Load(*file);
        if (result != keseOK)
            return result;
        result = file->Read(mTime);
        if (result != keseOK)
            return result;
        result = file->Read(mRoll);
        if (result != keseOK)
            return result;
        result = file->Read(mBrightness);
        if (result != keseOK)
            return result;
        result = file->Read(mLastTime);
        mDrawnLocation = mLocation;
        mDuration = mEffect->GetField_8c();
        mHasMoved = false;
    }
    return result;
}

S32 EEE2DParticle::Slot18()
{
    if (!mEffect->mField_dc) {
        KEPT alphaReference = mEffect->GetAlphaReference();

        FUN_004f931c(mDrawnLocation, GEColor(mEffect->GetField_bc(), mEffect->GetField_c0(), mEffect->GetField_c4()), mRoll,
                     mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mAge,
                     (1.0f - mAge) * mEffect->GetField_ac(), mBrightness, alphaReference);
    } else {
        KEPT alphaReference = mEffect->GetAlphaReference();

        FUN_004f8e65(mDrawnLocation, GEColor(mEffect->GetField_bc(), mEffect->GetField_c0(), mEffect->GetField_c4()), mRoll,
                     mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mAge,
                     (1.0f - mAge) * mEffect->GetField_ac(), mBrightness, alphaReference);
    }
    return keseOK;
}

S32 EEE2DParticle::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    if (mLocation != mDrawnLocation)
        FUN_004d8e4f(mDrawnLocation);
    EEEffect2D::FUN_004f97bc(major, minor, file);

    S32 result = mVelocity.Save(*file);

    if (result == keseOK) {
        result = file->Write(mTime);
        if (result == keseOK) {
            result = file->Write(mRoll);
            if (result == keseOK) {
                result = file->Write(mBrightness);
                if (result == keseOK)
                    result = file->Write(mLastTime);
            }
        }
    }
    return result;
}

S32 EEE2DParticle::Slot4c()
{
    if (gPhysicsThread->GetUnknown94() - mLastTime + mTime <= mDuration) {
        if (mHasMoved) {
            mHasMoved = false;
            FUN_004d8e4f(mDrawnLocation);
        }
        return keseOK;
    }
    return kEffectIsOver;
}
