#include "EEUCProjectile.h"

#include "../common/Edition.h"
#ifdef PORT
#include "../aoc/Calamities.h"
#endif
#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#endif
#ifdef PORT
#include "../aoc/EEE2DBattlefieldAmbient.h"
#endif

const S32 kLeastFlight = 1000;               // ms before it hits the ground it's shot from

// whether it's over a building (our name)
inline bool IsOver(EEComplexUnit *unit, EEUnit *target)
{
    EEUnitClass *targetClass = target->mClass;

    if (targetClass->Slot54() || targetClass->mIsInSet9) {
        U32 x = target->mTileX;
        U32 y = target->mTileY;
        U32 size = targetClass->mField_194;
        if (unit->mTileX >= x && unit->mTileX < x + size && unit->mTileY >= y && unit->mTileY < size + y)
            return true;
    }
    return false;
}

// Whether it hits the ground
bool EEUCProjectile::FUN_006078f9(EEComplexUnit *unit)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    bool result = false;
    EEUnitGoal *goal = unit->mCurrentGoal;

    if (mClassType == kClassBomb || unit->mProjectileStart.GetZ() < 3.0f || unit->mFlightTime > kLeastFlight) {
        unit->FUN_00616b0c(location);
        if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(location.GetX()), UMFloor(location.GetY())) != NULL)
            EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
        else {
            ground = location;
            ground.SetZ(unit->mTile->mHeight);
        }
        if (location.GetZ() <= ground.GetZ()) {
            // it needs no new goal when that's its target
            if (goal != NULL && goal->mKind == kGoalAttackUnit) {
                EEUnit *target = ((EEUGAttackUnit *)goal)->mTargetUnit;
                EEUnitClass *targetClass = target->mClass;
                if (targetClass->Slot54() || targetClass->mIsInSet9) {
                    U32 x = target->mTileX;
                    U32 unitX = unit->mTileX;
                    U32 unitY = unit->mTileY;
                    U32 y = target->mTileY;
                    if (unitX >= x && unitX < x + targetClass->mField_194 && unitY >= y
                        && unitY < targetClass->mField_194 + y) {
 result = true; goto done; }
                }
            }
            unit->FUN_005f05bd(new EEUGAttackGround(ground, false), false, 0);
            result = true;
        }
    }
done:
#ifdef PORT
    if (result && ground.GetZ() >= 0.0f)
        LeaveMarks(unit, ground);
#endif
    return result;
}

// Whether it falls into water that it can't enter
bool EEUCProjectile::FUN_00607a5c(EEComplexUnit *unit)
{
    bool result = false;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint place(0.0f, 0.0f, 0.0f);

    if (unit->mFlightTime > kLeastFlight || mClassType == kClassBomb) {
        U32 terrain = unit->mTile->mTerrainType;
        unit->FUN_00616b0c(location);
        if (location.GetZ() <= 0.0f && !mCanEnter[terrain]) {
            place.SetX(location.GetX());
        place.SetY(location.GetY());
        place.SetZ(0.0f);
            unit->FUN_005f05bd(new EEUGAttackGround(place, false), false, 0);
            result = true;
        }
    }
    return result;
}

void EEUCProjectile::FUN_0061ad41(EEComplexUnit *unit)
{
    float volume;
    float pan;
    float pitch;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    EEUGAttackUnit *goal = (EEUGAttackUnit *)unit->mCurrentGoal;

#ifdef PORT
    // The Art of Conquest's scripts do with HitTarget what the base game's do with Dying
    U32 state = unit->GetState();
    if (IsConquest()) {
        if (state == kStateDying) {
            EEUnitClass::FUN_0061ad41(unit);
            return;
        }
        if (state == kStateHitTarget) {
            EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(unit->mCurrentGoal);
            if (mIndex == kFlamingArrow && attack != NULL && attack->mTargetUnit != NULL)
                Ignite(unit, attack->mTargetUnit);
            state = kStateDying;
        }
    }
    switch (state) {
#else
    switch (unit->GetState()) {
#endif
    case kStateSelectNewTarget:
        if (goal->mTargetUnit->mHitPoints < 1) {
            location.SetX(goal->mTargetUnit->mTileX);
            location.SetY(goal->mTargetUnit->mTileY);
            U32 x = goal->mTargetUnit->mTileX;
            U32 y = goal->mTargetUnit->mTileY;
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
            if (tile != NULL)
                location.SetZ(tile->mHeight);
            unit->FUN_005f05bd(new EEUGAttackGround(location, false), false, 0);
        } else
            goal->FUN_0060b544(goal->mTargetUnit->mComplexUnit->mUnknown1d8);
        break;
    case kStateUnitRotting:
        unit->FUN_005efd6d(5, -1, false);
        unit->SetRottingAwayTime(mField_1a8);
        break;
    case kStateDying: {
        unit->mModel.GetLocation().GetPosition(location);
        if (location.GetZ() < 0.0f && unit->mTile->mHeight < 0.0f && goal->mKind != kGoalAttackUnit
            && mField_260 != NULL) {
            location.SetZ(0.0f);
            EEWorld::DAT_00918300.mEffects->FUN_004fb842(location, mField_260, 0);
        } else if (mField_24c != NULL) {
            if (location.GetZ() < unit->GetTile()->GetHeight())
                EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
            else
                ground = location;
            unit->mModel.SetLocationXYZ(ground);
            EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_24c, 0, 0, 0, 0);
        }
        EESoundObject *sound = unit->mUpgrade->mField_164;
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
        }
        unit->SetPhysicsAction(2);
        unit->FUN_005efd6d(4, -1, false);
        unit->FUN_005e9770();
#ifdef PORT
        if (mIndex == kParachuteBomb && IsConquest()) {
            unit->FUN_005eeae8(UMFloor(unit->GetX()), UMFloor(unit->GetY()), false);
            if (unit->FUN_0042e347() != 0)
                unit->FUN_005eb000();           // no room
        } else
#endif
        FUN_0061e11c(unit);
        unit->FUN_00616f30(0);
        if (unit->mCurrentGoal->mKind == kGoalAttackUnit) {
            unit->FUN_005efcf0(kStateDead);
            FUN_0061ad41(unit);
        }
#ifdef PORT
        else if (IsConquest()) {
            unit->FUN_005efcf0(kStateDying);
            FUN_0061ad41(unit);
        }
#endif
        break;
    }
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCProjectile::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
    unit->mUnknown118 = unit->mModel.GetLocation().GetPosition();
    unit->FUN_0054a55b(unit->GetUpgrade()->GetSpeed());
    unit->FUN_005efd6d(13, -1, false);
    unit->FUN_005efcf0(kStateAdvance);
    FUN_0061ad41(unit);
}

// It's shot at a place: as it has to be to get there
bool EEUCProjectile::FUN_00606109(EEComplexUnit *unit, const GE3DPoint &target)
{
    S32 x;
    S32 y;
    float pitch;
    GETransformation location(unit->mModel.GetLocation());
    GE3DPoint start(location.GetPosition());
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction(0.0f, 0.0f, 0.0f);
    EEUnitClassUpgrade *upgrade = At(unit->GetPlayer()->mUpgrades, unit->mUnknown1c0->GetIndex());
    bool result = FUN_0062cbb3(unit->mUnknown1e0, upgrade, start, target, pitch);

    location.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    unit->SetFlightTime(0);
    unit->SetUnknown188(GEOrientation(yaw, pitch, 0.0f));
    unit->FUN_006009e7(start);
    float speed = upgrade->mUnknownc0;
    unit->FUN_0054a55b(UMCos(pitch) * speed);
    location.SetOrientationYPR(yaw, pitch, 0.0f);
    FUN_0063854f(location, unit, x, y);
    return result;
}

S32 EEUCProjectile::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;

    switch ((U32)trigger) {
    case kTriggerUnitTargetNoLongerValid:
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit) {
            EEUGAttackUnit *goal = (EEUGAttackUnit *)unit->mCurrentGoal;
            if (goal->mTargetUnit->mHitPoints < 1)
                isTrue = true;
            else {
                EEComplexUnit *complexUnit = goal->mTargetUnit->mComplexUnit;
                isTrue = complexUnit != NULL && complexUnit->mUnknown1d8 != NULL;
            }
        }
        break;
#ifdef PORT
    case kTriggerFlightTimeAlarm:
        if (IsConquest())
            isTrue = unit->mFlightTime >= unit->mUpgrade->GetFlightTime();
        else
            result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
#endif
    case kTriggerNewTargetSelected:
        isTrue = true;
        break;
    case kTriggerProjectileHitGround:
        isTrue = FUN_006078f9(unit);
        break;
    case kTriggerProjectileHitWater:
        isTrue = FUN_00607a5c(unit);
        break;
    case kTriggerProjectileHitUnit: {
        EEUnit *target = FUN_0061f6a4(unit);
        if (target != NULL) {
            if (EEUUGetIsUnitClassTargetable(target->mClass))
                unit->FUN_005f05bd(new EEUGAttackUnit(unit, target, false), false, 0);
            isTrue = true;
        }
        break;
    }
    case kTriggerDyingAnimationFinished:
    case kTriggerResourcesRottedAway:
    case kTriggerUnitRottedAway:
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit)
            isTrue = true;
        else {
            if (EEUnitClass::FUN_0061b677(unit, trigger))
                isTrue = true;
        }
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

void EEUCProjectile::FUN_00606844(EEComplexUnit *unit)
{
    if (unit->mHitPoints > 0) {
        if (mField_258 != NULL && unit->mVelocity != 0.0f && (U32)mField_258->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
            FUN_00624ced(unit);
        if (mField_25c != NULL && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
            FUN_00624d47(unit);
    }
}

void EEUCProjectile::FUN_00604e69(EEComplexUnit *unit)
{
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00606844(unit);
    FUN_00625904(unit);
    if (unit->GetState() == kStateUnitRotting) {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
    }
    S32 passed = gPhysicsThread->mTickMilliseconds;
    if (passed == 0)
        passed = 1;
    unit->SetFlightTime(passed + unit->mFlightTime);
#ifdef PORT
    FadeInSpace(unit);
#endif
}

void EEUCProjectile::FUN_006211ec(EEUnit *unit)
{
}

void EEUCProjectile::FUN_00622544(EEUnit *unit)
{
}
