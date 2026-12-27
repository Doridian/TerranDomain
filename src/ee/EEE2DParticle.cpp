#include "EEE2DParticle.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GERasterizer.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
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
            GETexture *texture = mEffect->GetTexture(DAT_00919428);

            lists[kEffectsWithWater][texture].push_back(this);
        }
    }
    return result;
}

EEE2DParticle *EEE2DParticle::FUN_004ddab2(EEUnit *unit, EEGraphicEffect *effect)
{
    GE3DPoint location;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    EEE2DParticle *particle = DAT_008d2208.New();

    if (particle->GetReferenceCount() == 0)
        particle->SetReferenceCountToOne();
    particle->FUN_004fa0e9(unit, effect, DAT_008d2668, false);
    particle->FUN_004dddfa();
    if (complexUnit != NULL) {
        location.SetX(complexUnit->mModel.GetLocation().GetX());
        location.SetY(complexUnit->mModel.GetLocation().GetY());
        location.SetZ(complexUnit->mModel.GetLocation().GetZ());
    } else {
        U32 y = unit->GetTileY();
        U32 x = unit->GetTileX();

        location.SetX(unit->mClass->mField_194 * 0.5f + unit->GetTileX());
        location.SetY(unit->mClass->mField_194 * 0.5f + unit->GetTileY());
        if (mesh.GetIsValidPoint(x, y))
            location.SetZ(mesh.GetMeshZ(location.GetX(), location.GetY()));
        else
            location.SetZ(0.0f);
    }
    particle->FUN_004d8e4f(location);
    particle->mDrawnLocation = location;
    particle->mLastTime = gPhysicsThread->mUnknown94;
    particle->mDuration = (U32)effect->mField_8c;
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
    particle->mLastTime = gPhysicsThread->mUnknown94;
    particle->mDuration = (U32)effect->mField_8c;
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
    particle->mLastTime = gPhysicsThread->mUnknown94;
    particle->mDuration = (U32)effect->mField_8c;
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
    mTime = 0.0f;
    if (mEffect->mField_90 != 0)
        mRoll = 0.0f;
    else
        mRoll = FUN_004f8c9c() * kTwoPi;
    SetRadius(mEffect->GetField_7c());

    float middle = mEffect->GetField_b0();
    float spread = mEffect->GetField_b4();

    mBrightness = FUN_004f8c48(middle - spread, spread + middle);
    mBrightness = mBrightness > 0.0f ? mBrightness : 0.0f;
    mBrightness = mBrightness < 1.0f ? mBrightness : 1.0f;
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
    float tick = gPhysicsThread->mUnknown94 - mLastTime;

    if (tick >= -0.0001f && tick <= 0.0001f)
        return keseOK;
    if (gPhysicsThread->mUnknowne6)
        return keseOK;
    mLastTime = gPhysicsThread->mUnknown94;

    U32 duration = mEffect->mField_8c;

    mTime += tick;
    if (mTime <= duration) {
        GE3DPoint location;
        GEVector normal;
        GEVector wind = EEWorld::DAT_00918300.mWind;
        float seconds = tick * 0.001f;
        float friction = -mEffect->GetField_d4();
        float fall = -mEffect->GetField_c8();

        mVelocity.SetX(mVelocity.GetX() + friction * mVelocity.GetX() * seconds);
        mVelocity.SetY(mVelocity.GetY() + friction * mVelocity.GetY() * seconds);
        mVelocity.SetZ(mVelocity.GetZ() + (fall + friction * mVelocity.GetZ()) * seconds);
        location.SetX(mLocation.GetX() + (mVelocity.GetX() * seconds + wind.GetX() * mEffect->GetField_cc() * seconds));
        location.SetY(mLocation.GetY() + (mVelocity.GetY() * seconds + wind.GetY() * mEffect->GetField_cc() * seconds));
        location.SetZ(mLocation.GetZ() + (mVelocity.GetZ() * seconds + mEffect->GetField_b8() * seconds
                                          + wind.GetZ() * mEffect->GetField_cc() * seconds));
        if (mEffect->mField_dd) {
            GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
            U32 y = UMFloorUnsigned(location.GetY());
            U32 x = UMFloorUnsigned(location.GetX());

            if (mesh.GetIsValidPoint(x, y)) {
                float ground = mesh.GetMeshZ(location.GetX(), location.GetY());

                if (location.GetZ() <= ground) {
                    mesh.GetMeshNormal(location.GetX(), location.GetY(), normal);
                    if (normal.DotProduct(mVelocity) < 0.0f) {
                        location.SetZ(ground);

                        float bounce = (-1.0f - mEffect->GetField_d0()) * normal.DotProduct(mVelocity) / normal.GetMagnitudeSquared();

                        mVelocity.SetX(mVelocity.GetX() + normal.GetX() * bounce);
                        mVelocity.SetY(mVelocity.GetY() + normal.GetY() * bounce);
                        mVelocity.SetZ(mVelocity.GetZ() + normal.GetZ() * bounce);
                    }
                }
            } else {
                result = kEffectIsOver;
            }
        }
        if (result == keseOK) {
            mAge = mTime / (U32)mEffect->mField_8c;
            mDrawnLocation = location;
            mHasMoved = true;
        }
    } else {
        result = kEffectIsOver;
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
    if (major == 0 && minor < 0xda) {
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
    }
    mDrawnLocation = mLocation;
    mDuration = (U32)mEffect->mField_8c;
    mHasMoved = false;
    return result;
}

S32 EEE2DParticle::Slot18()
{
    if (mEffect->mField_dc) {
        float alphaReference = mEffect->GetAlphaReference();

        FUN_004f8e65(mDrawnLocation, GEColor(mEffect->GetField_c0(), mEffect->GetField_c4(), mEffect->GetField_c8()), mRoll,
                     mEffect->GetField_78() + (mEffect->GetField_7c() - mEffect->GetField_78()) * mAge,
                     (1.0f - mAge) * mEffect->GetField_ac(), mBrightness, alphaReference);
    } else {
        float alphaReference = mEffect->GetAlphaReference();

        FUN_004f931c(mDrawnLocation, GEColor(mEffect->GetField_c0(), mEffect->GetField_c4(), mEffect->GetField_c8()), mRoll,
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
    if (gPhysicsThread->mUnknown94 - mLastTime + mTime > mDuration)
        return kEffectIsOver;
    if (mHasMoved) {
        mHasMoved = false;
        FUN_004d8e4f(mDrawnLocation);
    }
    return keseOK;
}
