#include "EEE3DParticleEmitter.h"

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

UString EEE3DParticleEmitter::DAT_008d24f0("EEE3DParticleEmitter");

EEE3DParticleEmitter::EEE3DParticleEmitter(const GE3DPoint &location, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(NULL, effect, kind, false)
{
    GETransformation transformation;

    mSound = NULL;
    transformation.SetPosition(location);
    SetTransformation(transformation);
    mWeapon = 0;
    mIsNew = true;
}

EEE3DParticleEmitter::EEE3DParticleEmitter(const GE3DLine &path, EEGraphicEffect *effect, U32 kind)
    : EEEffect3D(NULL, effect, kind, false)
{
    GETransformation transformation;

    mSound = NULL;
    transformation.SetPosition(path.GetStart());
    SetTransformation(transformation);
    mVelocity = path.GetDirection();
    mWeapon = 0;
    mIsNew = true;
}

EEE3DParticleEmitter::EEE3DParticleEmitter(EEUnit *unit, EEGraphicEffect *effect, U32 kind, U32 weapon)
    : EEEffect3D(unit, effect, kind, false)
{
    GETransformation transformation(false);
    EEComplexUnit *complexUnit = unit->GetComplexUnit();

    mSound = NULL;
    mWeapon = weapon;
    if (complexUnit != NULL) {
        if (!mEffect->mField_dc)
            transformation = complexUnit->mModel.GetLocation();
    } else {
        S32 x = unit->GetTileX();
        S32 y = unit->GetTileY();
        GE3DPoint location;

        location.SetX(unit->mClass->mField_194 * 0.5f + x);
        location.SetY(unit->mClass->mField_194 * 0.5f + y);
        if (EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetIsValidTile(unit->GetTileX(), unit->GetTileY()))
            location.SetZ(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY()));
        else
            location.SetZ(0.0f);
        transformation.MakeIdentity();
        transformation.SetPosition(location);
    }
    SetTransformation(transformation);
    mIsNew = true;
}

EEE3DParticleEmitter::EEE3DParticleEmitter(U32 kind) : EEEffect3D(kind)
{
    mSound = NULL;
    mWeapon = 0;
    mIsNew = true;
}

EEE3DParticleEmitter::~EEE3DParticleEmitter()
{
    FUN_004ecdb7();
}

S32 EEE3DParticleEmitter::FUN_004ec4f0(float seconds, GE3DPoint &location)
{
    S32 result = keseOK;
    GEVector force(0.0f, 0.0f, -mEffect->GetField_c8());
    GEVector wind = EEWorld::DAT_00918300.mWind;
    GEVector normal;
    float friction = -mEffect->GetField_d4();
    GEVector slow;

    mVelocity.Scale(friction, slow);

    force += slow;
    mVelocity.SetX(force.GetX() * seconds + mVelocity.GetX());
    mVelocity.SetY(force.GetY() * seconds + mVelocity.GetY());
    mVelocity.SetZ(force.GetZ() * seconds + mVelocity.GetZ());

    float moveX = mVelocity.GetX() * seconds;
    float driftX = mEffect->GetField_cc() * wind.GetX() * seconds;

    location.SetX(driftX + moveX + mTransformation.GetX());

    float moveY = mVelocity.GetY() * seconds;
    float driftY = mEffect->GetField_cc() * wind.GetY() * seconds;

    location.SetY(driftY + moveY + mTransformation.GetY());

    float moveZ = mVelocity.GetZ() * seconds;
    float driftZ = mEffect->GetField_cc() * wind.GetZ() * seconds;
    float rise = mEffect->GetField_b8() * seconds;

    location.SetZ(driftZ + rise + moveZ + mTransformation.GetZ());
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

                    float bounce = normal.DotProduct(mVelocity) * (-1.0f - mEffect->GetField_d0())
                                   / normal.DotProduct(normal);

                    mVelocity.SetX(normal.GetX() * bounce + mVelocity.GetX());
                    mVelocity.SetY(normal.GetY() * bounce + mVelocity.GetY());
                    mVelocity.SetZ(normal.GetZ() * bounce + mVelocity.GetZ());
                }
            }
        } else {
            result = kEffectIsOver;
        }
    }
    return result;
}

S32 EEE3DParticleEmitter::Slot30()
{
    mTime = 0.0f;
    mUntilNext = 0.0f;
    return keseOK;
}

S32 EEE3DParticleEmitter::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);

    S32 result = mVelocity.Load(*file);

    if (result == keseOK) {
        result = file->Read(mTime);
        if (result == keseOK) {
            result = file->Read(mUntilNext);
            if (result == keseOK)
                result = file->Read(mWeapon);
        }
    }
    return result;
}

S32 EEE3DParticleEmitter::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = mVelocity.Save(*file);

    if (result == keseOK) {
        result = file->Write(mTime);
        if (result == keseOK) {
            result = file->Write(mUntilNext);
            if (result == keseOK)
                result = file->Write(mWeapon);
        }
    }
    return result;
}

S32 EEE3DParticleEmitter::Slot4c()
{
    EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size(), EEGraphicEffect::DAT_008d1d40.size();
    GE3DLine path;
    GE3DPoint location;
    S32 result = keseOK;
    GETransformation transformation(false);
    GETransformation turned(false);
    GEVector up(0.0f, 0.0f, 1.0f);
    GEVector direction;
    float tick = gPhysicsThread->GetUnknown8c() * 1000.0f;
    float seconds = tick * 0.001f;

    mTime += tick;
    if (mUnit != NULL) {
        EEComplexUnit *unit = mUnit->GetComplexUnit();

        if (unit != NULL) {
            if (mEffect->mField_dc) {
                transformation = unit->mModel.GetLocation();

                EEGraphicObject *graphic = mUnit->FUN_006178fb();
                ModelPoints_00570597 *points = graphic->FUN_004d291f(unit->GetAnimation(), mEffect->GetField_70());

                if (mEffect->mField_70 != 21 && points != NULL) {
                    float scale = unit->mModel.GetScale();
                    U32 frame = unit->mModel.GetFrame();

                    points->FUN_004daa16(transformation, scale);
                    if (graphic->GetTurretCount() > 0) {
                        GETransformation turn(false);
                        U32 turret;

                        turn.MakeIdentity();
                        result = graphic->FUN_004d2979(points->GetPoint(mWeapon)->GetModel(), turret);
                        if (result == keseOK)
                            turn.SetOrientationYPR(unit->GetTurretAngle(turret), 0.0f, 0.0f);
                        points->GetPoint(mWeapon)->FUN_004d4f4b(frame, transformation, turn, location);
                    } else {
                        points->GetPoint(mWeapon)->FUN_004d4ec4(frame, transformation, location);
                    }
                } else {
                    transformation.GetPosition(location);
                }
            } else {
                result = FUN_004ec4f0(seconds, location);
                transformation = mTransformation;
            }
            if (mEffect->mField_dd) {
                if (unit->GetState() == kStateDead)
                    result = kEffectIsOver;
            } else if (mEffect->mField_e0) {
                if (unit->GetHitPoints() <= 0 || mTime > (U32)mEffect->mField_8c)
                    result = kEffectIsOver;
            } else {
                if (mTime > (U32)mEffect->mField_8c)
                    result = kEffectIsOver;
            }
        } else {
            transformation.MakeIdentity();
            if (mEffect->mField_dc)
                mTransformation.GetPosition(location);
            else
                result = FUN_004ec4f0(seconds, location);
            if (mEffect->mField_dd) {
                if (mUnit->GetHitPoints() <= 0)
                    result = kEffectIsOver;
            } else if (mEffect->mField_e0) {
                if (mUnit->GetHitPoints() <= 0 || mTime > (U32)mEffect->mField_8c)
                    result = kEffectIsOver;
            } else {
                if (mTime > (U32)mEffect->mField_8c)
                    result = kEffectIsOver;
            }
        }
    } else {
        transformation.MakeIdentity();
        result = FUN_004ec4f0(seconds, location);
        if (mTime > (U32)mEffect->mField_8c)
            result = kEffectIsOver;
    }
    if (result != kEffectIsOver) {
        transformation.SetPosition(location);
        SetTransformation(transformation);
        if (mEffect->mGraphic != NULL) {
            FUN_004ece06(FUN_0053bfa4(location, mEffect->mGraphic, 0, mSound, 0, mIsNew));
            if (mSound != NULL)
                mSound->Dereference();
        }
        mUntilNext -= tick;
        if (mUntilNext <= 0.0f) {
            U32 count = mEffect->mField_98;

            for (; count > 0; count--) {
                GE3DPoint start;

                start = location;
                start.SetX(start.GetX() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_d8());
                start.SetY(start.GetY() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_d8());
                if (!mEffect->mField_df)
                    start.SetZ(start.GetZ() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_d8());

                float pitch = mEffect->GetField_ac() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_b0();
                float yaw = mEffect->GetField_b4() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_b8();
                float speed = mEffect->GetField_bc() + (0.5f - FUN_004f8c9c()) * mEffect->GetField_c0();
                turned = transformation;
                turned.Revolve(yaw, pitch, 0.0f);
                turned.Apply(up, direction);
                direction.Scale(speed, direction);
                path.SetStart(start);
                path.SetDirection(direction);
                result = EEWorld::DAT_00918300.GetEffects()->FUN_004fbb82(path, mEffect->GetField_9c(), NULL);
            }

            S32 least = mEffect->mField_90;
            S32 range = mEffect->mField_94;

            mUntilNext = (0.5f - FUN_004f8c9c()) * range + least;
        }
    }
    mIsNew = false;
    return result;
}

void EEE3DParticleEmitter::FUN_004ecddc()
{
    if (mSound != NULL)
        mSound->Dereference();
    mSound = NULL;
}

void EEE3DParticleEmitter::FUN_004ece06(SESMInstanceNode *sound)
{
    if (sound != mSound) {
        FUN_004ecddc();
        mSound = sound;
        if (mSound != NULL)
            mSound->Reference();
    }
}

void EEE3DParticleEmitter::FUN_004ecdb7()
{
    if (mSound != NULL) {
        gSoundManager->Stop(mSound, false);
        FUN_004ecddc();
    }
}
