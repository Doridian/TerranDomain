#include "Calamities.h"

#include "Paratroopers.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEModel.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/GETransformation.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "../ee/DbRows.h"
#include "../ee/EEAEManager.h"
#include "../ee/EEActiveGroup.h"
#include "../ee/EECalamity.h"
#include "../ee/EECalamityManager.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEContagionManager.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEMap.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EESoundObject.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUCGate.h"
#include "../ee/EEUGAttackGround.h"
#include "../ee/EEUGAttackUnit.h"
#include "../ee/EEUGCastCalamity.h"
#include "../ee/EEUGLocation.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEUnitClassUpgrade.h"
#include "../ee/EEUnitSet.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSTile.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitClassRows.h"
#include "../ee/UnitFunctions.h"
#include "Powers.h"

#include <algorithm>
#include <vector>

// Rows of the expansion's tables (our names)
const S32 kConscriptionPrice = 1920;        // a technology that only has the price
const S32 kSoldierTechnology = 5005;
const S32 kCloakingTechnology = 1085;
const S32 kConquistadorsSpell = 7020;
const U32 kCloakingArea = 46;               // dbareaeffect
const S32 kArrowFire = 24;                  // dbcalamity: where a flaming arrow hits
const S32 kVolcanoClass = 366;
const S32 kIdleAnimation = 3;
const float kMeteorPitch = -0.70685834f;    // 40.5 degrees down
const float kMeteorHeight = 7.0f;           // above the place, and as far beside it

EECalamityClass *MakeConquestCalamity(S32 classType)
{
    switch (classType) {
    case kCalamitySpecialAttack:
        return new EECCSpecialAttack;
    case kCalamityMindControl:
        return new EECCAEMindControl;
    case kCalamityConscription:
        return new EECCConscription;
    case kCalamityLogicBomb:
        return new EECCLogicBomb;
    case kCalamityDropObject:
        return new EECCDropObject;
    case kCalamityCloaking:
        return new EECCCloaking;
    case kCalamityMeteorStorm:
        return new EECCMeteorStorm;
    case kCalamityLineOfSight:
        return new EECCLineOfSight;
    case kCalamitySpecialLocation:
        return new EECCSpecialLocation;
    }
    return NULL;
}

bool IsCapitalShip(const EEUnitClass *unitClass)
{
    return IsConquest() && (unitClass->mIndex == kCapitalShip || unitClass->mIndex == kYamato);
}

bool IsPilum(const EEComplexUnit *unit)
{
    return unit->mConquest355 && unit->mClass->mIndex == kLegionnaire;
}

// aoc:005fa661
bool IsHacked(const EEComplexUnit *unit)
{
    return unit->mUnknown33b && (unit->mConquest358 == kHaltedByMindControl || unit->mConquest358 == kHaltedByLogicBomb);
}

// in aoc:0061dc35
bool IsHiddenFrom(EEComplexUnit *unit, EEUnit *target)
{
    return target != NULL && target->mComplexUnit != NULL && target->mComplexUnit->IsHidden() && target->mPlayer != unit->mPlayer
           && unit->GetPlayer()->IsEnemy(target->GetPlayer()) && target->mClass->mField_330 == 0;
}

static bool IsInSet(EECalamityClass *calamity, EEUnit *target)
{
    return DAT_00917570.FUN_004a7618(target->mClass->GetIndex(), calamity->FUN_004a8a2c());
}

static void PlayAt(EECalamity *calamity, EESoundObject *sound, const GE3DPoint &location)
{
    float loudness;
    float pan;
    float pitch;

    FUN_0062ecd1(sound->GetField_7c(), location, &loudness, &pan, &pitch, 4.0f);
    calamity->FUN_004a8543(
        gSoundManager->PlayAndReturnReferencedNode(sound->GetSound(), loudness, pan, pitch, sound->IsLooping(), NULL));
    if (calamity->mSound != NULL)
        calamity->mSound->Dereference();
}

static void Begin(EECalamity *calamity, EEGraphicEffect *effect, const GE3DPoint &location)
{
    if (effect != NULL && calamity->mOriginatingUnit != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb6d4(calamity->mOriginatingUnit, location, effect, NULL, 0);
}

static EEGraphicEffect *GetEffect(S32 index)
{
    EEGraphicEffect *effect = index > 0 ? EEGraphicEffect::FUN_00404c83(index) : NULL;

    if (effect != NULL)
        effect->Reference();
    return effect;
}

static EESoundObject *GetSound(S32 index)
{
    return index > 0 ? EESoundObject::FUN_00405a58(index) : NULL;
}

// The special shot

EECCSpecialAttack::EECCSpecialAttack()
{
    mUnitStatus = 4;
}

S32 EECCSpecialAttack::Slot38(EECalamity *calamity, float)
{
    EEComplexUnit *target = NULL;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source != NULL && source->mHitPoints > 0 && calamity->FUN_004a8058(target) && target->mHitPoints > 0) {
        source->FUN_005eae25(0);
        source->FUN_005f05bd(new EEUGAttackUnit(source, target, true), false, 0);
        source->mConquest355 = true;
        source->EnterState(kStateAttackEnemyUnit);
    }
    return kCalamityIsOver;
}

S32 EECCSpecialAttack::FUN_004a8952(EEComplexUnit *unit, UNCHANGED GE3DPoint &location, S32 x, S32 y, bool isCasting, EEUnit *target)
{
    S32 result = EECalamityClass::FUN_004a8952(unit, location, x, y, isCasting, target);

    if (result == 2)
        result = 0;                                 // it isn't magic: nothing protects from it
    if (result == 0 && (target == NULL || !Slot4c(unit, target)))
        result = 1;
    return result;
}

bool EECCSpecialAttack::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    return IsInSet(this, target) && target->mPlayer != unit->mPlayer && unit->GetPlayer()->IsEnemy(target->GetPlayer());
}

// Mind control

EECCAEMindControl::EECCAEMindControl() : mCatchTime(0)
{
    mUnitStatus = 0x80;
}

void EECCAEMindControl::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = GetSound(row.field_d4);
    mRadius = row.field_b4;
    mBeginEffect = GetEffect(row.field_94);
    mWait = mBeginEffect != NULL ? mBeginEffect->mField_8c : 0;
    mPlaceEffect = GetEffect(row.field_98);
    if (mPlaceEffect != NULL)
        mCatchTime = mPlaceEffect->mField_8c + mWait;
    mUnitEffect = GetEffect(row.field_9c);
    mFunctor = new EEAEMindControlFunctor(mUnitEffect, FUN_004a8a2c(), mField_d1 ? 2 : 3);
}

void EECCAEMindControl::Slot24(EECalamity *calamity)
{
    calamity->mBoolPlaceHolder1 = false;
    calamity->mBoolPlaceHolder2 = false;
}

bool EECCAEMindControl::Slot04(EECalamity *calamity)
{
    EEContagionManager *manager = EEWorld::DAT_00918300.FUN_0052e5ed();
    S32 number = manager->FUN_004af420(mFunctor, calamity, NULL);

    if (manager->FUN_004af5a8(number) == NULL)
        return false;
    calamity->mIntPlaceHolder1 = number;
    Begin(calamity, mBeginEffect, calamity->mTargetLocation);
    if (mSoundObject != NULL)
        PlayAt(calamity, mSoundObject, calamity->mTargetLocation);
    return true;
}

void EECCAEMindControl::Slot08(EECalamity *calamity)
{
    if (calamity->mEffectHandle != kNoEffect.mID) {
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(calamity->mEffectHandle);
        calamity->mEffectHandle = kNoEffect.mID;
    }
    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
    EEWorld::DAT_00918300.FUN_0052e5ed()->FUN_004af484(calamity->mIntPlaceHolder1);
}

// How high a place of the ground is, a little above it so that the effect can be seen
static float OnGround(const GE3DPoint &location)
{
    return EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetMeshZ(location.GetX(), location.GetY()) + 0.05f;
}

S32 EECCAEMindControl::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, calamity->mIntPlaceHolder1);

    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
    if (calamity->mTimeAlive >= mWait && !calamity->mBoolPlaceHolder1) {
        calamity->mBoolPlaceHolder1 = true;
        if (mPlaceEffect != NULL) {
            GE3DPoint location(calamity->mTargetLocation);
            U32 effect;
            location.SetZ(OnGround(location));
            EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(location, mPlaceEffect, &effect);
            calamity->mEffectHandle = effect;
        }
    }
    if (calamity->mTimeAlive >= mCatchTime && !calamity->mBoolPlaceHolder2) {
        calamity->mBoolPlaceHolder2 = true;
        FUN_004a9db7(calamity);
    }
    return result;
}

EEAEMindControlFunctor::EEAEMindControlFunctor(EEGraphicEffect *effect, S32 unitSet, S32 damageKind)
    : EEAreaEffectFunctor(NULL, NULL, 0, 0, unitSet, damageKind), mEffect(effect)
{
}

void EEAEMindControlFunctor::Slot28(EEComplexUnit *unit, EECalamity *)
{
    if (mEffect != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mEffect, 0, 0, 0, 0);
    unit->FUN_005f01cf(true, kHaltedByMindControl);
    unit->FUN_005f0c73();
}

void EEAEMindControlFunctor::Slot2c(EEComplexUnit *unit, EECalamity *)
{
    if (unit->mHitPoints <= 0) {
        unit->FUN_005f01cf(false);
        return;
    }
    unit->FUN_005e95d2();
    for (U32 i = 0; i < unit->FUN_004446d3(); i++)
        unit->FUN_005e9664(i);
    unit->FUN_005eae25(0);
    unit->FUN_005f01cf(false);
    unit->EnterState(kStateIdle);
}

// Conscription

bool EECCConscription::Slot04(EECalamity *calamity)
{
    EEComplexUnit *citizen = NULL;
    EEComplexUnit *source = calamity->mOriginatingUnit;

    if (source != NULL && calamity->FUN_004a8058(citizen) && citizen->mHitPoints > 0) {
        EEPlayer *player = source->GetPlayer();
        EETechTreeNode *price = player->mTechTree->FUN_004019a1(kConscriptionPrice);
        if (price != NULL && player->FUN_00557115(price, source->mClass->mIndex, 1)) {
            player->FUN_0055be2c(price, source->mClass->mIndex, 1.0f);
            citizen->FUN_005f077c(kSoldierTechnology);
            BecomeSoldier(citizen, kSoldierTechnology);
        }
    }
    return true;
}

bool EECCConscription::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    return target->mLink != NULL && target != unit && target->mPlayer == unit->mPlayer && IsInSet(this, target);
}

// What is aimed at a building

UnitCalamityWithEffects::UnitCalamityWithEffects()
    : mBeginEffect(NULL), mPlaceEffect(NULL), mUnitEffect(NULL), mSoundObject(NULL)
{
}

UnitCalamityWithEffects::~UnitCalamityWithEffects()
{
    if (mBeginEffect != NULL)
        mBeginEffect->Dereference();
    if (mPlaceEffect != NULL)
        mPlaceEffect->Dereference();
    if (mUnitEffect != NULL)
        mUnitEffect->Dereference();
}

void UnitCalamityWithEffects::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = GetSound(row.field_d4);
    mBeginEffect = GetEffect(row.field_94);
    mPlaceEffect = GetEffect(row.field_98);
    mUnitEffect = GetEffect(row.field_9c);
}

void UnitCalamityWithEffects::Slot28(EEPlayer *, bool used)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d15a2(used);
    if (mPlaceEffect != NULL)
        mPlaceEffect->FUN_004d15a2(used);
    if (mUnitEffect != NULL)
        mUnitEffect->FUN_004d15a2(used);
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
}

void UnitCalamityWithEffects::Slot34(EEPlayer *)
{
    if (mBeginEffect != NULL)
        mBeginEffect->FUN_004d164b();
    if (mPlaceEffect != NULL)
        mPlaceEffect->FUN_004d164b();
    if (mUnitEffect != NULL)
        mUnitEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

void UnitCalamityWithEffects::PlaySound(EECalamity *calamity, const GE3DPoint &location)
{
    if (mSoundObject != NULL)
        PlayAt(calamity, mSoundObject, location);
}

void UnitCalamityWithEffects::StopEffect(EECalamity *calamity)
{
    if (calamity->mEffectHandle != kNoEffect.mID) {
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(calamity->mEffectHandle);
        calamity->mEffectHandle = kNoEffect.mID;
    }
    calamity->FUN_004a8759();
    calamity->FUN_004d9f94();
}

bool UnitCalamityWithEffects::IsEnemysBuilding(EEComplexUnit *unit, EEUnit *target)
{
    return target->mLink != NULL && target->mPlayer != unit->mPlayer && unit->GetPlayer()->IsEnemy(target->GetPlayer())
           && !target->FUN_005f3487() && target->mComplexUnit->mUnknown340 && IsInSet(this, target);
}

// The logic bomb

EECCLogicBomb::EECCLogicBomb() : mWait(0), mCatchTime(0)
{
}

void EECCLogicBomb::Slot20(const DbCalamityRow &row)
{
    UnitCalamityWithEffects::Slot20(row);
    mWait = mBeginEffect != NULL ? mBeginEffect->mField_8c : 600;
    if (mPlaceEffect != NULL)
        mCatchTime = mPlaceEffect->mField_8c + mWait;
}

void EECCLogicBomb::Slot24(EECalamity *calamity)
{
    calamity->mBoolPlaceHolder1 = false;
    calamity->mBoolPlaceHolder2 = false;
}

static float GetModelRadius(EEUnit *unit)
{
    EEGraphicObject *graphic = unit->FUN_006178fb();
    GEModel *model = graphic != NULL ? graphic->GetModel(kIdleAnimation) : NULL;

    return model != NULL ? model->GetBoundingRadius(0) : 0.0f;
}

// Beside the building, where its model ends (aoc:004b21c2)
static GE3DPoint BesideTarget(EECalamity *calamity)
{
    GE3DPoint location(calamity->mTargetLocation);
    EEComplexUnit *target = NULL;

    if (calamity->FUN_004a8058(target)) {
        float radius = GetModelRadius(target);
        location.SetXYZ(location.GetX() + radius, location.GetY() + radius, location.GetZ() + radius);
    }
    return location;
}

bool EECCLogicBomb::Slot04(EECalamity *calamity)
{
    EEComplexUnit *target = NULL;

    if (calamity->FUN_004a8058(target) && IsHacked(target))
        return false;
    GE3DPoint location(BesideTarget(calamity));
    Begin(calamity, mBeginEffect, location);
    PlaySound(calamity, location);
    return true;
}

static bool IsWonder(EEUnit *unit)
{
    EETechTreeNode *node = unit->FUN_0040dce7();
    return node != NULL && node->mData->mKind == kTechWonder;
}

void EECCLogicBomb::Slot08(EECalamity *calamity)
{
    EEComplexUnit *target = NULL;

    // one that it never got to counts already
    if (calamity->FUN_004a8058(target) && calamity->mBoolPlaceHolder2) {
        target->FUN_005f01cf(false);
        target->mClass->FUN_0061ad41(target);
        if (target->mHitPoints > 0 && IsWonder(target))
            target->GetPlayer()->FUN_0055542d(target, false);
    }
    StopEffect(calamity);
}

S32 EECCLogicBomb::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);
    EEEffectManager *effects = EEWorld::DAT_00918300.GetEffects();
    EEComplexUnit *target = NULL;

    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
    if (calamity->mTimeAlive >= mWait && !calamity->mBoolPlaceHolder1) {
        calamity->mBoolPlaceHolder1 = true;
        if (mPlaceEffect != NULL) {
            GE3DPoint location(BesideTarget(calamity));
            location.SetZ(OnGround(location));
            effects->FUN_004fb842(location, mPlaceEffect, NULL);
        }
    }
    if (!calamity->FUN_004a8058(target))
        return result;
    if (calamity->mTimeAlive >= mCatchTime && !calamity->mBoolPlaceHolder2 && target->mHitPoints > 0) {
        calamity->mBoolPlaceHolder2 = true;
        if (mUnitEffect != NULL) {
            GE3DPoint location;
            U32 effect;
            target->FUN_00616b0c(location);
            location.SetZ(location.GetZ() + GetModelRadius(target) * 1.5f);
            effects->FUN_004fb842(location, mUnitEffect, &effect);
            calamity->mEffectHandle = effect;
        }
        target->FUN_005f01cf(true, kHaltedByLogicBomb);
        if (IsWonder(target))
            target->GetPlayer()->FUN_00559fb9(target);
        if (target->mClass->mClassType == kClassGate) {         // it opens, and stays so
            EEUCGate *gate = dynamic_cast<EEUCGate *>(target->mClass);
            target->EnterState(kStateOpen);
            target->SetUnknown228(1.0f);
            gate->FUN_006030ea(target)->SetUnknown228(1.0f);
            gate->FUN_0060310e(target)->SetUnknown228(1.0f);
        } else
            target->FUN_005f0c73();
    }
    return target->mHitPoints > 0 ? result : kCalamityIsOver;
}

bool EECCLogicBomb::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    return IsEnemysBuilding(unit, target) && !target->mComplexUnit->mUnknown33b && target->mClass->mIndex != kVolcanoClass;
}

// The explosives

EECCDropObject::EECCDropObject() : mUnitClass(0)
{
}

void EECCDropObject::Slot20(const DbCalamityRow &row)
{
    UnitCalamityWithEffects::Slot20(row);
    mUnitClass = row.field_b0;
}

bool EECCDropObject::Slot04(EECalamity *calamity)
{
    Begin(calamity, mBeginEffect, calamity->mTargetLocation);
    PlaySound(calamity, calamity->mTargetLocation);
    return true;
}

// Puts a unit that flies to its target where it starts (the end of 004b004f and 004b2795)
static EEComplexUnit *MakeProjectile(S32 unitClass, const GE3DPoint &location, EEPlayer *player, EEComplexUnit *from)
{
    EEUnitClass *projectileClass = EEUnitClass::FUN_005e7c16(unitClass);
    EEUnit *made = projectileClass->FUN_0061ed60(UMFloor(location.GetX()), UMFloor(location.GetY()),
                                                 player->GetPlayerNumber(), false, from);
    if (made == NULL || made->mComplexUnit == NULL)
        return NULL;
    made->mComplexUnit->SetUnknown1c0(projectileClass);
    return made->mComplexUnit;
}

void EECCDropObject::Slot08(EECalamity *calamity)
{
    EEComplexUnit *source = calamity->mOriginatingUnit;
    EEComplexUnit *target = NULL;

    if (source != NULL && source->mHitPoints > 0 && calamity->FUN_004a8058(target)) {
        GE3DPoint location;
        EEUnit *aim = target;
        FUN_00633413(source, aim, location, target);
        EEComplexUnit *bomb = MakeProjectile(mUnitClass, location, source->GetPlayer(), source);
        if (bomb != NULL) {
            bomb->FUN_005f351d(source);
            bomb->FUN_005f05bd(new EEUGAttackUnit(bomb, target, false), false, 0);
            bomb->FUN_0054a55b(0.0f);
            bomb->FUN_006009e7(location);
            bomb->SetCruiseAltitude(location.GetZ());
        }
    }
    StopEffect(calamity);
}

S32 EECCDropObject::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);

    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 15.0f, true);
    return result;
}

bool EECCDropObject::Slot4c(EEComplexUnit *unit, EEUnit *target)
{
    return IsEnemysBuilding(unit, target);
}

// Cloaking

EECCCloaking::EECCCloaking() : mEffect(NULL), mSoundObject(NULL)
{
}

EECCCloaking::~EECCCloaking()
{
    if (mEffect != NULL)
        mEffect->Dereference();
}

void EECCCloaking::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = GetSound(row.field_d4);
    mEffect = GetEffect(row.field_94);
    if (mEffect != NULL)
        mDuration = mEffect->mField_8c;
}

void EECCCloaking::Slot28(EEPlayer *, bool used)
{
    if (mEffect != NULL)
        mEffect->FUN_004d15a2(used);
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
}

void EECCCloaking::Slot34(EEPlayer *)
{
    if (mEffect != NULL)
        mEffect->FUN_004d164b();
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

// Another capitol does the same without paying for it (aoc:004afd37)
static void CloakToo(EECalamity *calamity, EEComplexUnit *capitol)
{
    S32 power = calamity->mClass->FUN_004a8a22();

    if (capitol->mHitPoints <= 0 || (capitol->mCurrentGoal != NULL && capitol->mCurrentGoal->mKind == kGoalCastCalamity))
        return;
    if (capitol->mPower < power)
        capitol->SetPower(power);
    capitol->FUN_005f05bd(new EEUGCastCalamity(capitol, NULL, capitol->mTileX, capitol->mTileY, kCloakingTechnology, true),
                          false, 0);
    capitol->EnterState(kStateCalamityPreCast);
}

// All capitols of its player that are near one that does it (aoc:004afb38)
static void CloakOthers(EECalamity *calamity, EEComplexUnit *capitol, float reach)
{
    std::vector<EEUnit *> all;
    std::vector<EEUnit *> near;

    FUN_006363cd(kCapitol, capitol->GetPlayer()->GetPlayerNumber(), all);
    near.push_back(capitol);
    for (size_t i = 0; i < near.size(); i++) {
        GE3DPoint from;
        near[i]->FUN_00616b0c(from);
        for (size_t j = 0; j < all.size(); j++) {
            GE3DPoint to;
            all[j]->FUN_00616b0c(to);
            if (UMAbs(from.GetX() - to.GetX()) <= reach && UMAbs(from.GetY() - to.GetY()) <= reach
                && std::find(near.begin(), near.end(), all[j]) == near.end())
                near.push_back(all[j]);
        }
    }
    for (size_t i = 1; i < near.size(); i++)
        if (near[i]->mComplexUnit != NULL)
            CloakToo(calamity, near[i]->mComplexUnit);
}

// The player's own capitol goes pale and back while it hides what's around it. aoc:0063978b
void ShowCloaking(EEComplexUnit *unit)
{
    const S32 kPeriod = 2000;                   // ms

    if (unit->mUnknown31c == 0 || unit->mUpgrade->mPower <= 0 || FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer()))
        return;
    S32 at = gPhysicsThread->mTime % kPeriod;
    if (at >= kPeriod / 2)
        at = kPeriod - 1 - at;
    unit->SetUnknown218(at / 3000.0f + 0.2f);
}

static EEAreaEffect *AddCloakingArea(EEComplexUnit *unit)
{
    EEAreaEffect *area = DAT_00917548.FUN_00663a5f(kCloakingArea, unit);

    if (area != NULL) {
        unit->mUnknowne4.FUN_00664def(area);
        area->Dereference();
    }
    return area;
}

// A loaded unit has only the area effects of its class
void EECCCloaking::Slot2c(EECalamity *calamity)
{
    EEComplexUnit *unit = calamity->mOriginatingUnit;

    if (unit != NULL && unit->mHitPoints > 0 && unit->mUnknown31c != 0)
        AddCloakingArea(unit);
}

bool EECCCloaking::Slot04(EECalamity *calamity)
{
    EEComplexUnit *unit = calamity->mOriginatingUnit;
    if (unit == NULL)
        return false;
    EEAreaEffect *area = AddCloakingArea(unit);
    if (area == NULL)
        return false;
    GE3DPoint location;
    float reach = area->FUN_0066497b() * 2.0f;
    unit->FUN_00616b0c(location);
    calamity->SetTargetLocation(location);
    if (mSoundObject != NULL) {
        calamity->FUN_004a8543(gSoundManager->PlayAndReturnReferencedNode(
            mSoundObject->GetSound(), mSoundObject->GetField_7c(), 0.0f, 1.0f, mSoundObject->IsLooping(), NULL));
        if (calamity->mSound != NULL)
            calamity->mSound->Dereference();
    }
    unit->mUnknown31c = 1;
    if (unit->mClass->mIndex == kCapitol)
        CloakOthers(calamity, unit, reach);
    if (mEffect != NULL)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, mEffect, 0, 0, 0, 0);
    return true;
}

void EECCCloaking::Slot08(EECalamity *calamity)
{
    EEComplexUnit *unit = calamity->mOriginatingUnit;

    calamity->FUN_004a8759();
    if (unit == NULL)
        return;
    std::vector<EEAreaEffect *> &effects = unit->mUnknowne4.mItems;
    for (std::vector<EEAreaEffect *>::iterator effect = effects.begin(); effect != effects.end(); ++effect)
        if ((*effect)->mTemplate->mKind == kAreaEffectCloaking) {
            unit->mUnknowne4.FUN_0055d34b(effect);
            break;
        }
    unit->mUnknown31c = 0;
    unit->SetUnknown218(1.0f);
}

S32 EECCCloaking::Slot38(EECalamity *calamity, float milliseconds)
{
    S32 result = EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);

    if (mSoundObject != NULL)
        FUN_004a8874(calamity, mSoundObject, -1.0f, 4.0f, true);
    return result;
}

// Meteors

EECCMeteorStorm::EECCMeteorStorm() : mSoundObject(NULL), mMinWait(0.0f), mMaxWait(0.0f), mSpread(0.0f), mUnitClass(0)
{
}

void EECCMeteorStorm::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mSoundObject = GetSound(row.field_d4);
    mDuration = row.field_8c;
    mUnitClass = row.field_b0;
    mSpread = row.field_64;
    mMinWait = row.field_b8;
    mMaxWait = row.field_bc;
}

void EECCMeteorStorm::Slot24(EECalamity *calamity)
{
    calamity->SetFloatPlaceHolder1(100.0f);         // when the next one comes
    calamity->SetFloatPlaceHolder2(0.0f);           // and its next sound
}

void EECCMeteorStorm::Slot28(EEPlayer *player, bool used)
{
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d49a6();
    if (used)
        player->FUN_0055cd84(mUnitClass);
    player->FUN_00558cb6(mUnitClass, 0x7f);
}

void EECCMeteorStorm::Slot34(EEPlayer *player)
{
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
    player->FUN_0055c0a2(mUnitClass);
}

void EECCMeteorStorm::Slot2c(EECalamity *calamity)
{
    float loudness;
    float pan;
    float pitch;

    if (mSoundObject == NULL)
        return;
    FUN_0062ecd1(mSoundObject->GetField_7c(), calamity->mTargetLocation, &loudness, &pan, &pitch, 4.0f);
    gSoundManager->Play(mSoundObject->GetSound(), loudness, pan, pitch, false, NULL);
}

// aoc:004b2795
void EECCMeteorStorm::DropMeteor(EECalamity *calamity)
{
    const GE3DPoint &center = calamity->mTargetLocation;
    float aside = (0.5f - gPhysicsThread->GetRandomPart()) * mSpread;
    float along = (0.5f - gPhysicsThread->GetRandomPart()) * mSpread;
    GE3DPoint target(center.GetX() + aside, center.GetY() + along, center.GetZ());
    GE3DPoint start(target.GetX(), target.GetY() + kMeteorHeight, center.GetZ() + kMeteorHeight);
    EEComplexUnit *meteor = MakeProjectile(mUnitClass, start, EEWorld::DAT_00918300.GetPlayer(0), calamity->mOriginatingUnit);

    if (meteor == NULL)
        return;
    if (meteor->mClass->mField_27c != NULL)
        EEWorld::DAT_00918300.mEffects->FUN_004fae07(meteor, meteor->mClass->mField_27c, 0, 0, 0, 0);
    meteor->FUN_005f351d(meteor);
    meteor->FUN_005f05bd(new EEUGAttackGround(target, false), false, 0);
    meteor->FUN_005f033a(start, true);
    meteor->SetCruiseAltitude(start.GetZ());

    GETransformation location(meteor->mModel.GetLocation());
    GEVector facing;
    location.Apply(GEVector(0.0f, 1.0f, 0.0f), facing);
    float yaw = UMArcTan2(-facing.GetX(), facing.GetY());
    S32 x;
    S32 y;
    meteor->SetFlightTime(0);
    meteor->mUnknown188 = GEOrientation(yaw, kMeteorPitch, 0.0f);
    meteor->FUN_006009e7(start);
    meteor->FUN_0054a55b(UMCos(kMeteorPitch) * meteor->FUN_0046123f());
    location.SetOrientationYPR(yaw, kMeteorPitch, 0.0f);
    FUN_0063854f(location, meteor, x, y);
}

S32 EECCMeteorStorm::Slot38(EECalamity *calamity, float milliseconds)
{
    calamity->mTimeAlive += milliseconds;
    if (calamity->mTimeAlive >= mDuration)
        return kCalamityIsOver;
    if (calamity->mTimeAlive > calamity->mFloatPlaceHolder1) {
        DropMeteor(calamity);
        calamity->mFloatPlaceHolder1 += (mMaxWait - mMinWait) * gPhysicsThread->GetRandomPart() + mMinWait;
        if (calamity->mTimeAlive > calamity->mFloatPlaceHolder2) {
            Slot2c(calamity);
            calamity->mFloatPlaceHolder2 = gPhysicsThread->FUN_005531a8(500.0f, 2000.0f) + calamity->mTimeAlive;
        }
    }
    return 0;
}

bool EECCMeteorStorm::Slot4c(EEComplexUnit *, S32 x, S32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    return tile != NULL && tile->mTerrainType == kTerrainSpace;
}

// Farther sight

EECCLineOfSight::EECCLineOfSight() : mDistance(0.0f)
{
}

void EECCLineOfSight::Slot20(const DbCalamityRow &row)
{
    FUN_004a87b0(row);
    mDistance = row.field_64;
}

static void SeeFarther(EEComplexUnit *unit, float distance)
{
    unit->FUN_005f34b5();
    unit->mConquest250 += distance;
    unit->FUN_005f3467();
}

bool EECCLineOfSight::Slot04(EECalamity *calamity)
{
    if (calamity->mOriginatingUnit == NULL)
        return false;
    SeeFarther(calamity->mOriginatingUnit, mDistance);
    return true;
}

void EECCLineOfSight::Slot08(EECalamity *calamity)
{
    if (calamity->mOriginatingUnit != NULL && calamity->mOriginatingUnit->mHitPoints > 0)
        SeeFarther(calamity->mOriginatingUnit, -mDistance);
}

S32 EECCLineOfSight::Slot38(EECalamity *calamity, float milliseconds)
{
    return EECalamityClass::FUN_004a8815(calamity, milliseconds, -1);
}

// The radio man's

S32 EECCSpecialLocation::Slot38(EECalamity *calamity, float)
{
    EEComplexUnit *unit = calamity->mOriginatingUnit;

    if (unit != NULL && unit->mHitPoints > 0) {
        unit->FUN_005eae25(0);
        unit->FUN_005f05bd(new EEUGLocation(calamity->mTargetLocation, true, true, false, 0.0f, false, 0), false, 0);
        unit->EnterState(kStateSpecialLocation);
    }
    return kCalamityIsOver;
}

bool EECCSpecialLocation::Slot4c(EEComplexUnit *unit, S32 x, S32 y)
{
    return unit == NULL || unit->mClass->mIndex != kRadioMan || CanDropParatroopers(x, y);
}

// Special shots: the unit's next one is special once the calamity has been cast

bool HasSpecialShot(const EEUnitClass *unitClass)
{
    return IsConquest() && (unitClass->mIndex == kLegionnaire || IsCapitalShip(unitClass));
}

static void EndSpecialShot(EEComplexUnit *unit, EEUnit *target)
{
    // it goes on with its usual weapon, if that does anything to the target
    if (target == NULL || !unit->FUN_004c02a3(target->mClass))
        unit->FUN_005efcf0(kStateIdle);
    unit->mConquest355 = false;
}

// in aoc:006340a7
EEUnitClass *TakeSpecialShot(EEUnitClass *unitClass, EEComplexUnit *unit, EEUnit *target)
{
    EEUnitClass *projectile = unitClass->mField_dc;

    if (!unit->mConquest355)
        return projectile;
    const DbCivPowerRow *power = GetPower(kPowerFlamingArrows);
    if (unitClass->mConquest327 && !HasSpecialShot(unit->mClass) && power != NULL)
        projectile = EEUnitClass::FUN_005e7c16(power->field_aoc_94);
    EndSpecialShot(unit, target);
    return projectile;
}

// in aoc:00631312
void FireSpecialShot(EEUnitClass *unitClass, EEComplexUnit *unit, EEUnit *target, const GE3DPoint &location)
{
    if (!IsCapitalShip(unit->mClass)) {
        unitClass->FUN_0062028b(unit, target, location);
        return;
    }
    ModelPoints_00570597 *mounts = unit->FUN_006178fb()->mWeaponMounts[unit->mAnimation];
    if (mounts != NULL && mounts->GetCount() > 0)
        unit->mUnknown2e8 = mounts->GetCount() - 1;
    if (target != NULL && unitClass->mField_294 != NULL)
        EEWorld::DAT_00918300.mEffects->FUN_004fb4df(unit, target, unitClass->mField_294, NULL);
    unitClass->FUN_0061de61(unit, target);
    EndSpecialShot(unit, target);
}

// in aoc:00619388
void Ignite(EEComplexUnit *arrow, EEUnit *target)
{
    EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(kFlamingArrowsCalamity);
    const DbCivPowerRow *power = GetPower(kPowerFlamingArrows);

    if (calamity != NULL && power != NULL && target->mHitPoints > 0 && IsInSet(calamity, target)
        && gPhysicsThread->GetRandomPart() * 100.0f <= power->field_aoc_7c)
        EECalamityManager::Instance()->FUN_004a8f05(kArrowFire, -1, target->mUnitID, arrow->GetPlayer()->GetPlayerNumber());
}

// Orders (in aoc:004bc483)

bool CastsAtOnce(EEComplexUnit *unit, S32 technology)
{
    return IsConquest() && (unit->mClass->mIndex == kCapitol || technology == kConquistadorsSpell);
}

// aoc:005ef86c: who can't is taken out of the group, and attacks
static void OthersAttack(EEActiveGroup *group, EECalamityClass *calamity, EETechTreeNode *node, EEUnit *target)
{
    EEPlayer *player = group->mPlayer;
    EEActiveGroup *others = NULL;

    for (U32 i = 0; i < group->FUN_0055d82a();) {
        EEComplexUnit *unit = group->FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mClass->mConquest327 && unit->mPower >= calamity->FUN_004a8a22()
            && node->FUN_005befcb(unit->mClass->mIndex)) {
            i++;
            continue;
        }
        group->FUN_005f6e9e(unit);
        if (unit->mHitPoints <= 0 || unit->mUpgrade->mAttack <= 0.0f)
            continue;
        if (others == NULL)
            others = new EEActiveGroup(player);
        others->FUN_005f62fd(unit);
    }
    if (others == NULL)
        return;
    others->FUN_005f707b(group->mFormation);
    others->FUN_005dd436(new EEUGAttackUnit(others->FUN_004039d7(), target, true), false);
    others->mUnknown6c = kStateAttackEnemyUnit;
    player->AddActiveGroup(others);
    others->FUN_005dd463();
    FUN_004b12a2(others, NULL, player->GetPlayerNumber(), kEffectMove, 0);
    if (others->FUN_0055d82a() > 0)
        player->FUN_00558f45(others->FUN_0055d81b(gPhysicsThread->FUN_005531c2(0, others->FUN_0055d82a() - 1)));
}

void CastSpecialAttack(EEPlayer *player, EEComplexUnit *source, EEUnit *target, S32 x, S32 y, S32 technology)
{
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(technology);
    EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
    GE3DPoint location;

    if (calamity->FUN_004a8952(source, location, x, y, true, target) != 0)
        return;
    EEActiveGroup *group = new EEActiveGroup(player);
    group->FUN_005dd18b(player->mSelection, 0, kActiveAll);
    OthersAttack(group, calamity, node, target);
    std::vector<EEComplexUnit *> units;
    for (U32 i = 0; i < group->FUN_0055d82a(); i++)
        units.push_back(group->FUN_0055d81b(i));
    for (size_t i = 0; i < units.size(); i++) {
        EEComplexUnit *unit = units[i];
        group->FUN_005f6e9e(unit);
        unit->FUN_005eae25(0);
        unit->FUN_005f05bd(new EEUGCastCalamity(unit, target, x, y, technology, true), false, 0);
        unit->EnterState(kStatePrepareToMove);
    }
    group->Dereference();
}
