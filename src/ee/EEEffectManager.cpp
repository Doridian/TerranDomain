#include "EEEffectManager.h"

#include "../lle/FSFile.h"
#include "Class_0052aa81.h"
#include "EEE2DExhaustTrail.h"
#include "EEE2DExplosion.h"
#include "EEE2DFire.h"
#include "EEE2DFireTrail.h"
#include "EEE2DImpact.h"
#include "EEE2DLightGlow.h"
#include "EEE2DLightning.h"
#include "EEE2DLinearProjectile.h"
#include "EEE2DMarchingIcons.h"
#include "EEE2DMuzzleFlash.h"
#include "EEE2DParticle.h"
#include "EEE2DPlasmaPulse.h"
#include "EEE2DPulseWave.h"
#include "EEE2DShockwave.h"
#include "EEE2DSmokeMuzzleBlast.h"
#include "EEE2DSmokePlume.h"
#include "EEE2DVelocityParticle.h"
#include "EEE2DVortex.h"
#include "EEE2DWaterRipple.h"
#include "EEE2DWinterBreath.h"
#include "EEE3DAdditivePass.h"
#include "EEE3DBlastWave.h"
#include "EEE3DCommandConfirmation.h"
#include "EEE3DDamageSmoke.h"
#include "EEE3DDestructionSmoke.h"
#include "EEE3DDisease.h"
#include "EEE3DEarthquake.h"
#include "EEE3DFarm.h"
#include "EEE3DGoal.h"
#include "EEE3DHurricane.h"
#include "EEE3DIcon.h"
#include "EEE3DLinearProjectile.h"
#include "EEE3DMarchingLine.h"
#include "EEE3DMultiEffect.h"
#include "EEE3DNuclearExplosion.h"
#include "EEE3DParticle.h"
#include "EEE3DParticleEmitter.h"
#include "EEE3DPulseCannonBall.h"
#include "EEE3DRain.h"
#include "EEE3DShield.h"
#include "EEE3DSmokeGenerator.h"
#include "EEE3DSnow.h"
#include "EEE3DTeleport.h"
#include "EEE3DTimeWarp.h"
#include "EEE3DTracerBeam.h"
#include "EEE3DTracers.h"
#include "EEE3DVirus.h"
#include "EEE3DVolcano.h"
#include "EEE3DWaterSplash.h"
#include "EEEDamagedEffect.h"
#include "EEEffect.h"
#include "EEGraphicEffect.h"
#include "EEComplexUnit.h"
#include "EEUnit.h"
#ifdef PORT
#include "../aoc/EEE2DBattlefieldAmbient.h"
#include "../aoc/EEE3DCitizenBeam.h"
#include "../aoc/EEE3DDamageVent.h"
#include "../aoc/EEE3DEnergyWall.h"
#include "../aoc/EEE3DEnergyWave.h"
#include "../aoc/EEE3DScreenFlash.h"
#endif

UString EEEffectManager::DAT_008d26a8("EEEffectManager-Data");
U32 EEEffectManager::DAT_008d26b8;

EEEffectManager::EEEffectManager()
{
    mEffects.clear();
    mEnding.clear();
    mFirst = NULL;
}

EEEffectManager::~EEEffectManager()
{
    FUN_004fbe75();
}

void EEEffectManager::FUN_004fadab(EEEffect *effect, bool isNew)
{
    U32 id;

    if (isNew) {
        id = ++DAT_008d26b8;
        effect->mID = id;
    } else {
        id = effect->mID;
    }
    effect->mNext = mFirst;
    effect->mPrevious = NULL;
    if (mFirst != NULL)
        mFirst->mPrevious = effect;
    mFirst = effect;
    effect->Reference();
    mEffects.insert(std::map<U32, EEEffect *>::value_type(id, effect));
}

S32 EEEffectManager::FUN_004fae07(EEUnit *unit, EEGraphicEffect *effect, U32 *id, bool keepsUnit, U32 weapon, U32 queue)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
        case kEffectExplosion:
            started = new EEE2DExplosion(unit, effect);
            break;
        case kEffectFire:
            started = new EEE2DFire(unit, effect);
            break;
        case kEffectMuzzleFlash:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DMuzzleFlash(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectImpact:
            started = new EEE2DImpact(unit, effect, kEffectImpact);
            break;
        case kEffectImpactBlood:
            started = new EEE2DImpactBlood(unit, effect);
            break;
        case kEffectShockwave:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DShockwave(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectExhaustTrail:
            started = new EEE2DExhaustTrail(unit, effect);
            break;
        case kEffectFireTrail:
            started = new EEE2DFireTrail(unit, effect);
            break;
        case kEffectPlasmaPulse:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DPlasmaPulse(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectLightGlow:
            started = new EEE2DLightGlow(unit, effect, keepsUnit);
            break;
        case kEffectLightning:
            started = new EEE2DLightning(unit, effect);
            break;
        case kEffectCircularMarchingIcons:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DCircularMarchingIcons(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectSquareMarchingIcons:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DSquareMarchingIcons(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectIcon:
            started = new EEE3DIcon(unit, effect, NULL, kEffectIcon);
            break;
        case kEffectBlastWave:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DBlastWave(unit, effect, kEffectBlastWave);
            else
                result = kEffectNotSeen;
            break;
        case kEffectAdditivePass:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DAdditivePass(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectHurricane:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DHurricane(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectDisease:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DDisease(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectDestructionSmoke:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DDestructionSmoke(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectNuclearExplosion:
            started = new EEE3DNuclearExplosion(unit, effect);
            break;
        case kEffectParticle:
            started = EEE2DParticle::FUN_004ddab2(unit, effect);
            break;
        case kEffectDamageSmoke:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DDamageSmoke(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectSmokeGenerator:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DSmokeGenerator(unit, effect, kEffectSmokeGenerator);
            else
                result = kEffectNotSeen;
            break;
        case kEffectFarm:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DFarm(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectPulseWave:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DPulseWave(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectTeleport:
            started = new EEE3DTeleport(unit, effect, kEffectTeleport);
            break;
        case kEffectDamagedEffect:
            started = new EEEDamagedEffect(unit, effect);
            break;
        case kEffectMultiEffect:
            started = new EEE3DMultiEffect(unit, effect, kEffectMultiEffect);
            started->mIsSaved = false;
            break;
        case kEffectParticleEmitter:
            started = new EEE3DParticleEmitter(unit, effect, kEffectParticleEmitter, weapon);
            break;
#ifdef PORT
        case kEffectDamageVent:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DDamageVent(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectEnergyWave:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DEnergyWave(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectScreenFlash:
            if (unit != NULL)
                started = new EEE3DScreenFlash(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectEnergyWall:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DEnergyWall(unit, effect);
            else
                result = kEffectNotSeen;
            break;
#endif
        case kEffectShield:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DShield(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectTimeWarp:
            started = new EEE3DTimeWarp(unit, effect, kEffectTimeWarp);
            break;
        case kEffectCommandConfirmation:
            started = new EEE3DCommandConfirmation(unit, effect, queue, kEffectCommandConfirmation);
            break;
        case kEffectVirus:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DVirus(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        default:
            result = kEffectNotSeen;
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fb4df(EEComplexUnit *unit, EEUnit *target, EEGraphicEffect *effect, U32 *id)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
        case kEffectLinearProjectile:
            if (unit != NULL && unit->GetComplexUnit() != NULL && target != NULL && target->GetComplexUnit() != NULL)
                started = new EEE2DLinearProjectile(unit, target, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectTracerBeam:
            if (unit != NULL && unit->GetComplexUnit() != NULL && target != NULL && target->GetComplexUnit() != NULL)
                started = new EEE3DTracerBeam(unit, target, effect, kEffectTracerBeam);
            else
                result = kEffectNotSeen;
            break;
        case kEffectShells:
            started = new EEE3DShells(unit, target, effect);
            break;
        case kEffectTracers:
            if (unit != NULL && unit->GetComplexUnit() != NULL && target != NULL && target->GetComplexUnit() != NULL)
                started = new EEE3DTracers(unit, target, effect, kEffectTracers);
            else
                result = kEffectNotSeen;
            break;
        case kEffectWinterBreath:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DWinterBreath(unit, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectSmokeMuzzleBlast:
            if (unit != NULL && unit->GetComplexUnit() != NULL && target != NULL && target->GetComplexUnit() != NULL)
                started = new EEE2DSmokeMuzzleBlast(unit, target, effect);
            else
                result = kEffectNotSeen;
            break;
        default:
            result = kEffectNotSeen;
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fb6d4(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, U32 *id, U32 queue)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
#ifdef PORT
        case kEffectCitizenBeam:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DCitizenBeam(unit, target, effect);
            else
                result = kEffectNotSeen;
            break;
#endif
        case kEffectPulseCannonBall:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DPulseCannonBall(unit, target, effect, kEffectPulseCannonBall, 1);
            else
                result = kEffectNotSeen;
            break;
        case kEffectCommandConfirmation:
            started = new EEE3DCommandConfirmation(unit, target, effect, queue, kEffectCommandConfirmation);
            break;
        case kEffectTracerBeam:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE3DTracerBeam(unit, target, effect, kEffectTracerBeam);
            else
                result = kEffectNotSeen;
            break;
        case kEffectLinearProjectile:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DLinearProjectile(unit, target, effect);
            else
                result = kEffectNotSeen;
            break;
        case kEffectSmokeMuzzleBlast:
            if (unit != NULL && unit->GetComplexUnit() != NULL)
                started = new EEE2DSmokeMuzzleBlast(unit, target, effect);
            else
                result = kEffectNotSeen;
            break;
        default:
            result = kEffectNotSeen;
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fb842(const GE3DPoint &location, EEGraphicEffect *effect, U32 *id)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
#ifdef PORT
        case kEffectBattlefieldAmbient:
            started = new EEE2DBattlefieldAmbient(location, effect);
            break;
#endif
        case kEffectSmokePlume:
            started = new EEE2DSmokePlume(location, effect, kEffectSmokePlume);
            break;
        case kEffectLightning:
            started = new EEE2DLightning(location, effect);
            break;
        case kEffectImpact:
            started = new EEE2DImpact(location, effect, kEffectImpact);
            break;
        case kEffectIcon:
            started = new EEE3DIcon(NULL, effect, &location, kEffectIcon);
            break;
        case kEffectShockwave:
            started = new EEE2DShockwave(location, effect);
            break;
        case kEffectVolcano:
            started = new EEE3DVolcano(location, effect);
            break;
        case kEffectWaterSplash:
            started = new EEE3DWaterSplash(location, effect);
            break;
        case kEffectBlastWave:
            started = new EEE3DBlastWave(location, effect, kEffectBlastWave);
            break;
        case kEffectWaterRipple:
            started = new EEE2DWaterRipple(location, effect);
            break;
        case kEffectGoal:
            started = new EEE3DGoal(NULL, effect, &location);
            break;
        case kEffectMultiEffect:
            started = new EEE3DMultiEffect(location, effect, kEffectMultiEffect);
            started->mIsSaved = false;
            break;
        case kEffectParticleEmitter:
            started = new EEE3DParticleEmitter(location, effect, kEffectParticleEmitter);
            break;
        case kEffectVortex:
            started = new EEE2DVortex(location, effect);
            break;
        case kEffectParticle:
            started = EEE2DParticle::FUN_004ddbde(location, effect);
            break;
        case kEffectSolidParticle:
            started = EEE3DParticle::FUN_004eb15d(location, effect);
            break;
        case kEffectSmokeGenerator:
            started = new EEE3DSmokeGenerator(location, effect, kEffectSmokeGenerator);
            break;
        default:
            result = kEffectNotSeen;
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fbb11(const GETransformation &location, EEGraphicEffect *effect, U32 *id)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
        case kEffectWaterRipple:
            started = new EEE2DWaterRipple(location, effect);
            break;
        default:
            result = kEffectNotSeen;
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fbb82(const GE3DLine &line, EEGraphicEffect *effect, U32 *id)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
        case kEffectMultiEffect:
            started = new EEE3DMultiEffect(line, effect, kEffectMultiEffect);
            started->mIsSaved = false;
            break;
        case kEffectParticleEmitter:
            started = new EEE3DParticleEmitter(line, effect, kEffectParticleEmitter);
            break;
        case kEffectParticle:
            started = EEE2DParticle::FUN_004ddc61(line, effect);
            break;
        case kEffectSolidParticle:
            started = EEE3DParticle::FUN_004eb20d(line, effect);
            break;
        case kEffectVelocityParticle:
            started = new EEE2DVelocityParticle(line, effect);
            break;
        default:
            result = kEffectNotSeen;
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fbc68(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect, U32 *id)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
        case kEffectMarchingLine:
            started = new EEE3DMarchingLine(from, to, effect);
            break;
        case kEffectSolidProjectile:
            started = new EEE3DLinearProjectile(from, to, effect);
            break;
        case kEffectEarthquake:
            started = new EEE3DEarthquake(from, to, effect);
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fbd2a(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect, U32 *id)
{
    S32 result = keseOK;
    EEEffect *started = NULL;

    if (effect->GetField_e4() <= DAT_00918ea8.mValues.mEffectDetail) {
        switch (effect->GetField_6c()) {
        case kEffectSnow:
            started = new EEE3DSnow(tiles, effect);
            break;
        case kEffectRain:
            started = new EEE3DRain(tiles, effect);
            break;
        }
        if (started != NULL && result == keseOK) {
            result = started->Slot30();
            FUN_004fadab(started, true);
            if (id != NULL)
                *id = started->mID;
        }
    }
    return result;
}

S32 EEEffectManager::Load(U32 major, U32 minor, FSFile *file)
{
    S32 count;
    U32 kind;
    U32 ending;
    U32 id;
    EEEffect *effect = NULL;
    S32 result = file->Read(DAT_008d26b8);
    U32 last = DAT_008d26b8;

    if (result == keseOK) {
        result = file->Read(count);
        if (result == keseOK) {
            for (S32 i = 0; i < count && result == keseOK; i++) {
                result = file->Read(kind);
                if (result != keseOK)
                    break;
                switch (kind) {
                case kEffectDamagedEffect:
                    effect = new EEEDamagedEffect();
                    break;
                case kEffectSolidParticle:
                    effect = EEE3DParticle::FUN_004eb2d2();
                    break;
                case kEffectParticleEmitter:
                    effect = new EEE3DParticleEmitter(kEffectParticleEmitter);
                    break;
                case kEffectParticle:
                    effect = EEE2DParticle::FUN_004ddcf6();
                    break;
                case kEffectDestructionSmoke:
                    effect = new EEE3DDestructionSmoke();
                    break;
                case kEffectVelocityParticle:
                    effect = new EEE2DVelocityParticle();
                    break;
                case kEffectWaterSplash:
                    effect = new EEE3DWaterSplash();
                    break;
                case kEffectDamageSmoke:
                    effect = new EEE3DDamageSmoke();
                    break;
                case kEffectSmokeGenerator:
                    effect = new EEE3DSmokeGenerator(kEffectSmokeGenerator);
                    break;
                case kEffectExplosion:
                    effect = new EEE2DExplosion();
                    break;
                case kEffectSmokePlume:
                    effect = new EEE2DSmokePlume(kEffectSmokePlume);
                    break;
                case kEffectShockwave:
                    effect = new EEE2DShockwave();
                    break;
                case kEffectFire:
                    effect = new EEE2DFire();
                    break;
                case kEffectMuzzleFlash:
                    effect = new EEE2DMuzzleFlash();
                    break;
                case kEffectImpact:
                    effect = new EEE2DImpact(kEffectImpact);
                    break;
                case kEffectImpactBlood:
                    effect = new EEE2DImpactBlood();
                    break;
                case kEffectExhaustTrail:
                    effect = new EEE2DExhaustTrail();
                    break;
                case kEffectPlasmaPulse:
                    effect = new EEE2DPlasmaPulse();
                    break;
                case kEffectLightGlow:
                    effect = new EEE2DLightGlow();
                    break;
                case kEffectLightning:
                    effect = new EEE2DLightning();
                    break;
                case kEffectFireTrail:
                    effect = new EEE2DFireTrail();
                    break;
                case kEffectSquareMarchingIcons:
                    effect = new EEE2DSquareMarchingIcons();
                    break;
                case kEffectCircularMarchingIcons:
                    effect = new EEE2DCircularMarchingIcons();
                    break;
                case kEffectPulseWave:
                    effect = new EEE2DPulseWave();
                    break;
                case kEffectSmokeMuzzleBlast:
                    effect = new EEE2DSmokeMuzzleBlast();
                    break;
                case kEffectWinterBreath:
                    effect = new EEE2DWinterBreath();
                    break;
                case kEffectLinearProjectile:
                    effect = new EEE2DLinearProjectile();
                    break;
                case kEffectWaterRipple:
                    effect = new EEE2DWaterRipple();
                    break;
                case kEffectEarthquake:
                    effect = new EEE3DEarthquake();
                    break;
                case kEffectTracers:
                    effect = new EEE3DTracers(kEffectTracers);
                    break;
                case kEffectVolcano:
                    effect = new EEE3DVolcano();
                    break;
                case kEffectDisease:
                    effect = new EEE3DDisease();
                    break;
                case kEffectFarm:
                    effect = new EEE3DFarm();
                    break;
                case kEffectHurricane:
                    effect = new EEE3DHurricane();
                    break;
                case kEffectSolidProjectile:
                    effect = new EEE3DLinearProjectile();
                    break;
                case kEffectRain:
                    effect = new EEE3DRain();
                    break;
                case kEffectSnow:
                    effect = new EEE3DSnow();
                    break;
                case kEffectShells:
                    effect = new EEE3DShells();
                    break;
                case kEffectAdditivePass:
                    effect = new EEE3DAdditivePass();
                    break;
                case kEffectNuclearExplosion:
                    effect = new EEE3DNuclearExplosion();
                    break;
                case kEffectIcon:
                    effect = new EEE3DIcon(kEffectIcon);
                    break;
                case kEffectMarchingLine:
                    effect = new EEE3DMarchingLine();
                    break;
                case 17:                        // there is no such effect
                    effect = NULL;
                    break;
                case kEffectGoal:
                    effect = new EEE3DGoal();
                    break;
                case kEffectTeleport:
                    effect = new EEE3DTeleport(kEffectTeleport);
                    break;
                case kEffectTimeWarp:
                    effect = new EEE3DTimeWarp(kEffectTimeWarp);
                    break;
                case kEffectTracerBeam:
                    effect = new EEE3DTracerBeam(kEffectTracerBeam);
                    break;
                case kEffectPulseCannonBall:
                    effect = new EEE3DPulseCannonBall(kEffectPulseCannonBall);
                    break;
#ifdef PORT
                case kEffectBattlefieldAmbient:
                    effect = new EEE2DBattlefieldAmbient();
                    break;
                case kEffectCitizenBeam:
                    effect = new EEE3DCitizenBeam();
                    break;
                case kEffectDamageVent:
                    effect = new EEE3DDamageVent();
                    break;
                case kEffectEnergyWave:
                    effect = new EEE3DEnergyWave();
                    break;
                case kEffectScreenFlash:
                    effect = new EEE3DScreenFlash();
                    break;
                case kEffectEnergyWall:
                    effect = new EEE3DEnergyWall();
                    break;
#endif
                case kEffectShield:
                    effect = new EEE3DShield();
                    break;
                case kEffectVortex:
                    effect = new EEE2DVortex();
                    break;
                case kEffectBlastWave:
                    effect = new EEE3DBlastWave(kEffectBlastWave);
                    break;
                case kEffectVirus:
                    effect = new EEE3DVirus();
                    break;
                }
                if (effect != NULL) {
                    result = effect->FUN_004f8d38(major, minor, file);
                    if (major <= 0 && minor <= 200)
                        FUN_004fadab(effect, effect->mID == DAT_0082c234 || effect->mID > last);
                    else
                        FUN_004fadab(effect, false);
                    effect = NULL;
                }
            }
            if (result == keseOK) {
                result = mGoals.FUN_004e2e19(major, minor, file);
                if (result == keseOK) {
                    result = file->Read(ending);
                    for (U32 i = 0; i < ending && result == keseOK; i++) {
                        result = file->Read(id);
                        if (result == keseOK && id != DAT_0082c234)
                            mEnding.push_back(id);
                    }
                }
            }
        }
    }
    return result;
}

S32 EEEffectManager::FUN_004fbdba()
{
    S32 result = keseOK;
    std::vector<U32>::iterator id = mEnding.begin();

    while (id != mEnding.end()) {
        result = 9;
        if (*id != DAT_0082c234) {
            result = 3;

            std::map<U32, EEEffect *>::iterator effect = mEffects.find(*id);

            if (effect != mEffects.end()) {
                (*effect).second->FUN_004fcad3();
                FUN_004fc7ce((*effect).second);
                mEffects.erase(effect);
                id = mEnding.erase(id);
                continue;
            }
        }
        id++;
    }
    return result;
}

EEEffect *EEEffectManager::FUN_004fbe3e(U32 id)
{
    EEEffect *result = NULL;

    if (id != DAT_0082c234) {
        std::map<U32, EEEffect *>::iterator effect = mEffects.find(id);

        if (effect != mEffects.end())
            result = (*effect).second;
    }
    return result;
}

void EEEffectManager::FUN_004fbe75()
{
    std::map<U32, EEEffect *>::iterator effect = mEffects.begin();

    while (effect != mEffects.end()) {
        (*effect).second->FUN_004fcad3();
        FUN_004fc7ce((*effect).second);
        effect = mEffects.erase(effect);
    }
}

S32 EEEffectManager::FUN_004fbeb2(U32 id)
{
    mEnding.push_back(id);
    return keseOK;
}

S32 EEEffectManager::RepairPointers(U32 major, U32 minor)
{
    std::map<U32, EEEffect *>::iterator effect;
    S32 result = keseOK;

    effect = mEffects.begin();
    while (effect != mEffects.end() && result == keseOK) {
        result = (*effect).second->FUN_004f9733();
        if (result == 7 || (U32)(*effect).second->mEffect->mField_e4 > DAT_00918ea8.mValues.mEffectDetail) {
            (*effect).second->FUN_004fcad3();
            FUN_004fc7ce((*effect).second);
            effect = mEffects.erase(effect);
            result = keseOK;
        } else {
            effect++;
        }
    }
    if (result == keseOK)
        result = mGoals.FUN_00628e89(major, minor);
    return result;
}

void EEEffectManager::FUN_004fc7ce(EEEffect *effect)
{
    if (effect->mPrevious != NULL)
        effect->mPrevious->mNext = effect->mNext;
    if (effect->mNext != NULL)
        effect->mNext->mPrevious = effect->mPrevious;
    if (mFirst == effect)
        mFirst = effect->mNext;
    effect->FUN_004fcad3();
}

S32 EEEffectManager::Save(U32 major, U32 minor, FSFile *file)
{
    std::map<U32, EEEffect *>::iterator effect;
    U32 endingCount = 0;
    S32 count = 0;
    S32 result = file->Write(DAT_008d26b8);

    if (result == keseOK) {
        for (effect = mEffects.begin(); effect != mEffects.end(); effect++)
            if ((*effect).second->mIsSaved)
                count++;
        result = file->Write(count);
        if (result == keseOK) {
            for (effect = mEffects.begin(); effect != mEffects.end(); effect++) {
                if ((*effect).second->mIsSaved) {
                    U32 kind = (*effect).second->mKind;

                    result = file->Write(kind);
                    if (result == keseOK)
                        result = (*effect).second->FUN_004f97bc(major, minor, file);
                }
            }
            if (result == keseOK) {
                endingCount = mEnding.size();
                result = file->Write(endingCount);
                for (U32 i = 0; i < endingCount; i++) {
                    if (result != keseOK)
                        break;
                    result = file->Write(mEnding[i]);
                }
            }
        }
    }
    return result;
}

void EEEffectManager::FUN_004fc92e(EEUnit *unit, EEUnit *other)
{
    for (EEEffect *effect = mFirst; effect != NULL; effect = effect->mNext)
        effect->FUN_004f9a02(unit, other);
}

void EEEffectManager::FUN_004fc94e()
{
    mGoals.FUN_004fd6c5();
    FUN_004fbdba();

    EEEffect *effect = mFirst;

    while (effect != NULL) {
        EEEffect *next = effect->mNext;

        if (effect->Slot4c() == kEffectIsOver) {
            std::map<U32, EEEffect *>::iterator found = mEffects.find(effect->GetID());

            if (found != mEffects.end())
                mEffects.erase(found);
            FUN_004fc7ce(effect);
            effect->FUN_004fcad3();
        }
        effect = next;
    }
}

void EEEffectManager::FUN_004fc9c7(S32 left, S32 top, S32 right, S32 bottom)
{
    EEEffect *effect = mFirst;

    while (effect != NULL) {
        EEEffect *next = effect->mNext;

        effect->FUN_004d84ab(left, top, right, bottom);
        effect = next;
    }
}

const U32 EEEffectManager::DAT_0082c234 = 0;
