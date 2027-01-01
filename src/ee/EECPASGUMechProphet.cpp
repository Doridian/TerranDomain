#define U2DPOINT_INLINE
// EECPASGUMechProphet: the prophet of the last epochs in a computer player's
// group, and what it thinks of the calamities that only those have. The others
// are in EECPASGUProphetCalamityAnalyzer.cpp.
#include "EECPASGUProphetCalamityAnalyzer.h"
#include "DbFamily.h"
#include "EECalamityClass.h"
#include "EECCTeleport.h"
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETown.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EmpireEarth.h"
#include "UnitAIWords.h"
#include "UnitFamilies.h"
#include "UnitFunctions.h"

#include <map>

#include "CalamityAnalyzers.inl"
#include "../common/Spend.h"
#include "../common/Fixes.h"

#pragma optimize("", off)
SPLASH_SORTER(EECPASGUMechProphet)
#pragma optimize("", on)

inline bool IsMadeAgainst(EEUnitClass *unitClass, U32 index) { return unitClass->FUN_00409835(index); }

// (our name) the same as CAN_CAST, where the target stands
#define CAN_CAST_ON(target) \
    (mClass->FUN_004a8952(mProphet->GetUnit(), \
                          GE3DPoint((target)->GetTileX() + 0.5f, (target)->GetTileY() + 0.5f, 0.0f), \
                          (target)->GetTileX(), (target)->GetTileY(), true, target) == 0)

// (our name) whether a class can be hurt by a kind of ammunition
#define CAN_BE_HURT(unitClass, family, ammoType) \
    ((unitClass)->FUN_00605664() && DAT_008d200c[family][ammoType] != 0.0f)

// (our name) more the farther away it is, beyond twice its range; but distance is
// the square of the distance in tiles, reach isn't (docs/BUGS.md)
#define ADD_FOR_DISTANCE(value, distance, reach) \
    if (distance >= reach && reach != 0.0f) { \
        KEPT share = 1.0f - reach / distance; \
\
        share = share < 1.0f ? share : 1.0f; \
        share = share > 0.1f ? share : 0.1f; \
        value = (float)(value + share * 0.35f); \
    }

typedef std::multimap<float, EEComplexUnit *, std::greater<float> > BestUnits;      // (our name)

// EECPASGUProphetCalamityAnalyzerTimeWarp

KEPT EECPASGUProphetCalamityAnalyzerTimeWarp::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    EEComplexUnit *target = NULL;
    KEPT value;                                 // compared before it's rounded

    mFoundNone = false;
    value = (float)gPhysicsThread->FUN_005531a8(0.45f, 1.0f);
    KEPT worth = Slot20(target);
    if (target != NULL)
        value = value * 0.35f + worth;
    else
        value = 0.0f;
    if (value < 0.5f) {
        FIND_NONE();
    }
    mValue = value;
    return (float)value;
}

KEPT EECPASGUProphetCalamityAnalyzerTimeWarp::Slot24(EEComplexUnit *target)
{
    KEPT value = 0.0f;

    if (target != NULL) {
        if (CAN_CAST_ON(target)) {
            EEUnitClass *unitClass = target->mClass;
            EECPAttackSubGroupUnit *aim;

            value = (float)(AT_MOST(target->mUnknown332, 25) * 0.04f);
            if (unitClass->mField_224 == kFamily3)
                value = (float)(value + 0.18f);
            if (unitClass->mClassType == kClassNavalBuilding)
                value = (float)(value + 0.1f);
            if (unitClass->mUnknown61f)
                value = (float)(value + 0.2f);
            if (mProphet->mGroup->mStats.mUnknown34 == unitClass->mField_224)
                value = (float)(value + 0.3f);
            aim = mProphet->mGroup->FUN_0045cf87(target);
            if (aim != NULL) {
                if (aim == mProphet)
                    value += 0.13f;
                else if (aim->mUnknown80)
                    value += 0.2f;
            }
            value += AT_MOST_ONE(target->mUpgrade->mAttack * (float)(1.0f / 300.0f)) * 0.3f;
        }
    }
    return value;
}

// EECPASGUProphetCalamityAnalyzerTeleport: one of its own to an enemy

KEPT EECPASGUProphetCalamityAnalyzerTeleport::Slot20(EEComplexUnit *&target)
{
    BEST_TARGET(target, false, Slot2c);
}

KEPT EECPASGUProphetCalamityAnalyzerTeleport::Slot24(EEComplexUnit *&own)
{
    BestUnits best;
    float result = 0.0f;

    SPEND(8, mProphet->mGroup->mTargets.size());
    own = NULL;
    if (mTarget != NULL) {
        for (S32 i = mProphet->mGroup->FUN_00409870() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mProphet->mGroup->FUN_00409883(i);

            if (FUN_0040772a(mProphet->mGroup->FUN_004098ac(i))) {
                KEPT value = Slot30(unit);

                if (value != 0.0f)
                    best.insert(BestUnits::value_type(value, unit));
            }
        }
        TAKE_OWN(own, result)
    }
    return result;
}

bool EECPASGUProphetCalamityAnalyzerTeleport::Slot28(EEComplexUnit *unit)
{
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    GETransformation location;
    bool isSo = true;

    if (!FUN_0062c7c8(mTile, unit))
        isSo = FUN_0062e201(from, unit, NULL, mTile.GetX(), mTile.GetY(), mTarget->mClass->GetField_194(),
                            ((EECCTeleport *)mClass)->GetDistance(), true, true, false, false, location, NULL);
    return isSo;
}

// The enemy has to be out of its range, but one that it can hurt, and it at least
// half as brave as they get. No heroes.
bool EECPASGUProphetCalamityAnalyzerTeleport::FUN_0040772a(EECPAttackSubGroupUnit *unit)
{
    bool isSo = false;
    EEComplexUnit *own = unit->GetUnit();

    if (own->mHitPoints > 0 && !own->mUnknown33b && own->mTileX != kOffTheMap) {
        EEUnitClass *unitClass = own->mClass;
        EEUnitClass *enemyClass = mTarget->mClass;
        S32 ammoType = unitClass->mAmmoType;
        S32 family = enemyClass->mFamily;

        if (CAN_BE_HURT(enemyClass, family, ammoType)) {
            KEPT distance = unit->GetUnit()->FUN_00406d5e(GetTarget());
            KEPT range = unit->GetUnit()->mUpgrade->mRange;

            if (distance >= range * range && unit->mUnknown60 >= 0.5f && !unitClass->mUnknown61f
                && unitClass->mField_224 != kFamilyHero && unitClass->mAttack != 0)
                isSo = Slot28(own);
        }
    }
    return isSo;
}

KEPT EECPASGUProphetCalamityAnalyzerTeleport::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    EEComplexUnit *unit = NULL;
    KEPT value;                                 // compared before it's rounded

    mFoundNone = false;
    value = (float)gPhysicsThread->FUN_005531a8(0.65f, 1.0f);
    KEPT worth = Slot20(unit);
    if (unit != NULL) {
        value = value * 0.35f;
        value = (float)(value + worth * 0.35f);
        unit = NULL;
        worth = Slot24(unit);
        if (unit != NULL)
            value = worth * 0.35f + value;
        else
            value = 0.0f;
    } else
        value = 0.0f;
    if (value < 0.8f) {
        ClearTarget();
        ClearOwn();
        value = 0.0f;
        mFoundNone = true;
    } else {
        FUN_004098ed(mOwn);
        ClearOwn();
    }
    mValue = value;
    return (float)value;
}

KEPT EECPASGUProphetCalamityAnalyzerTeleport::Slot2c(EEComplexUnit *target)
{
    float value = 0.0f;

    if (target != NULL) {
        if (CAN_CAST_ON(target)) {
            EEUnitClass *unitClass = target->mClass;

            value = AT_MOST(target->mUnknown332, 25) * 0.05f;
            if (unitClass->mField_224 == kFamily3)
                value += 0.2f;
            if (unitClass->mUnknown61f)
                value += 0.25f;
            if (unitClass->GetIsPriest())
                value += 0.15f;
            if (target->mUpgrade->mAreaEffect > 1.0f)
                value += 0.18f;

            KEPT distance = mProphet->mUnit->FUN_00406d5e(target);
            KEPT reach = mProphet->mUnit->mUpgrade->mRange * 2.0f;
#ifdef PORT
            if (IsFixed(kFixProphetsAndHeroesFleeInTime))
                reach = reach * reach;          // as the distance is
#endif

            ADD_FOR_DISTANCE(value, distance, reach)

            KEPT range = target->mUpgrade->mRange;

            if (distance <= range * range)
                value += 0.15f;
        }
    }
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerTeleport::Slot30(EEComplexUnit *unit)
{
    KEPT value = 0.0f;

    if (unit != NULL && mTarget != NULL && unit != mProphet->mUnit) {
        EEUnitClass *unitClass = unit->mClass;

        if (unitClass->mField_224 != kFamily3)
            value += 0.2f;
        if (unitClass->mField_3b0)
            value = (float)(value + 0.15f);

        KEPT distance = unit->FUN_00406d5e(mTarget);
        KEPT reach = unit->mUpgrade->mRange * 2.0f;
#ifdef PORT
        if (IsFixed(kFixProphetsAndHeroesFleeInTime))
            reach = reach * reach;
#endif

        ADD_FOR_DISTANCE(value, distance, reach)
        if (IsMadeAgainst(mTarget->mClass, unitClass->GetIndex()))
            value += 0.3f;
        value += AT_MOST_ONE(unit->mUpgrade->mAttack * (float)(1.0f / 300.0f)) * 0.35f;
    }
    return value;
}

// EECPASGUProphetCalamityAnalyzerInferno

EEComplexUnit *EECPASGUProphetCalamityAnalyzerInferno::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(9, targets.size());
    TAKE_SPLASH_TARGET(targets, found, EECPASGUMechProphet, (void)0);
    if (found == NULL) {
        targets.clear();
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenRangedOrSpecialUnits(mProphet, this, true));
        SORT_AND_TAKE(targets, found, EECPASGUMechProphet, (void)0);
    }
    return found;
}

// EECPASGUPCTargetIsUnitSetScreen*

bool EECPASGUPCTargetIsUnitSetScreenOnlySplashUnits::FUN_00409c5b(EECPASTargetUnit *target) const
{
    bool isSo = false;

    if (target->mUnknownc > 0)
        isSo = mAnalyzer->GetSet()->FUN_0052bfa4(target->mUnit->mClass->GetIndex());
    return isSo;
}

bool EECPASGUPCTargetIsUnitSetScreenRangedOrSpecialUnits::FUN_00409c5b(EECPASTargetUnit *target) const
{
    bool isSo = false;

    if ((target->mUnit->mClass->mField_224 == kFamily3 || target->mUnit->mUpgrade->mRange > 1.0f)
        && (!mIsInSet || mAnalyzer->GetSet()->FUN_0052bfa4(target->mUnit->mClass->GetIndex())))
        isSo = true;
    return isSo;
}

// EECPASGUProphetCalamityAnalyzerNanoVirus

EEComplexUnit *EECPASGUProphetCalamityAnalyzerNanoVirus::FUN_00409dac()
{
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(9, targets.size());
    TAKE_SPLASH_TARGET(targets, found, EECPASGUMechProphet, (void)0);
    if (found == NULL) {
        targets.clear();
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenRangedOrSpecialUnits(mProphet, this, true));
        SORT_AND_TAKE(targets, found, EECPASGUMechProphet, (void)0);
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerNanoVirus::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;

    mFoundNone = false;
    KEPT random = gPhysicsThread->FUN_005531a8(0.35f, 1.0f);

    value = value * random * 0.35f;
    value = FUN_00407f7b(value);
    value = FUN_00407faa(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    if (value < 0.35f) {
        FIND_NONE();
    }
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerNanoVirus::FUN_00407f7b(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.05f;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerNanoVirus::FUN_00407faa(float value)
{
    KEPT result = value;
    S32 most = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    SPEND(10, targets.size());
    MOST_NEIGHBOURS(targets, most)
    if (most > 0)
        result = (most * 0.15f + 1.0f) * value;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerInferno::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;

    mFoundNone = false;
    KEPT random = gPhysicsThread->FUN_005531a8(0.35f, 0.9f);

    value = value * random * 0.35f;
    value = FUN_00407f7b(value);
    value = FUN_00408105(value);
    value = FUN_00407faa(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    if (value < 0.45f) {
        FIND_NONE();
    }
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerInferno::FUN_00407f7b(float value)
{
    KEPT result = value;

    if (mProphet->mUnit->GetPlayer()->FUN_00556a8c(mProphet->mUnit) != NULL)
        result = value * 0.05f;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerInferno::FUN_00407faa(float value)
{
    KEPT result = value;
    S32 most = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    SPEND(10, targets.size());
    MOST_NEIGHBOURS(targets, most)
    if (most > 0)
        result = (most * 0.15f + 1.0f) * value;
    return result;
}

KEPT EECPASGUProphetCalamityAnalyzerInferno::FUN_00408105(float value)
{
    KEPT result = value;
    S32 citizens = 0;
    std::vector<EECPASTargetUnit *> &targets = mProphet->mGroup->mTargets;

    COUNT_CITIZENS(targets, citizens);
    if (citizens > 0)
        result = (citizens * 0.025f + 1.0f) * value;
    return result;
}

// EECPASGUProphetCalamityAnalyzerAntiMatterStorm

KEPT EECPASGUProphetCalamityAnalyzerAntiMatterStorm::FUN_00408176(float value)
{
    std::vector<EECPASTargetUnit *> targets;
    KEPT result = value;

    if (mProphet->mGroup->mTargetStats.mInAir > 0) {
        FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, true));
        for (S32 i = targets.size() - 1; i >= 0; i--)
            result += targets[i]->mUnit->mUnknown332;
    }
    return result;
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerAntiMatterStorm::FUN_00409dac()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EECPASTargetUnit *> targets;
    EEComplexUnit *found = NULL;

    SPEND(5, targets.size());
    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, true));
    if (targets.size() > 0) {
        TAKE_MIDDLE_TARGET(tiles, targets, found);
    }
    return found;
}

KEPT EECPASGUProphetCalamityAnalyzerAntiMatterStorm::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    float value = 1.0f;

    mFoundNone = false;
    KEPT random = gPhysicsThread->FUN_005531a8(0.25f, 0.7f);

    value = value * random * 0.35f;
    value = FUN_00408550(value);
    value = FUN_00408176(value);
    if (FUN_00409dac() == NULL)
        value = 0.0f;
    if (value < 0.5f) {
        FIND_NONE();
    }
    mValue = value;
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerAntiMatterStorm::FUN_00408550(float value)
{
    KEPT result = value;
    EECPAttackSubGroup *group = mProphet->mGroup;

    if (group->mTargetStats.mInAir > 0) {
        result = group->mTargetStats.mInAir * 0.05f + value;
        if (group->mTargetStats.mUnknown1c > 0)
            result += group->mTargetStats.mUnknown1c * 0.1f;
        if (group->mTargetStats.mUnknown20 > 0)
            result += group->mTargetStats.mUnknown20 * 0.3f;
    }
    return result;
}

// EECPASGUProphetCalamityAnalyzerShieldBattery: for one of its own that an
// enemy attacks

KEPT EECPASGUProphetCalamityAnalyzerShieldBattery::Slot20(EEComplexUnit *&target)
{
    BEST_TARGET(target, false, Slot28);
}

KEPT EECPASGUProphetCalamityAnalyzerShieldBattery::Slot24(EEComplexUnit *&own)
{
    BestUnits best;
    float result = 0.0f;

    SPEND(5, mProphet->mGroup->mTargets.begin());
    own = NULL;
    if (mTarget != NULL) {
        for (S32 i = mProphet->mGroup->FUN_00409870() - 1; i >= 0; i--) {
            EECPAttackSubGroupUnit *unit = mProphet->mGroup->FUN_004098ac(i);

            if (FUN_004087bb(unit)) {
                KEPT value = Slot2c(unit);

                if (value != 0.0f)
                    best.insert(BestUnits::value_type(value, unit->GetUnit()));
            }
        }
        TAKE_OWN(own, result)
    }
    return result;
}

void EECPASGUProphetCalamityAnalyzerShieldBattery::FUN_00408794(EEComplexUnit *unit)
{
    if (unit != mOwn) {
        if (mOwn != NULL)
            mOwn->FUN_004fcad3();
        mOwn = unit;
        if (mOwn != NULL)
            mOwn->Reference();
    }
}

void EECPASGUProphetCalamityAnalyzerTeleport::FUN_00408794(EEComplexUnit *unit)
{
    if (unit != mOwn) {
        if (mOwn != NULL)
            mOwn->FUN_004fcad3();
        mOwn = unit;
        if (mOwn != NULL)
            mOwn->Reference();
    }
}

bool EECPASGUProphetCalamityAnalyzerShieldBattery::FUN_004087bb(EECPAttackSubGroupUnit *unit)
{
    EEComplexUnit *own = unit->GetUnit();
    bool isSo = false;

    if (own->mHitPoints > 0 && !own->mUnknown33b && own->mTileX != kOffTheMap)
        isSo = GetSet()->FUN_0052bfa4(own->mClass->GetIndex());
    return isSo;
}

KEPT EECPASGUProphetCalamityAnalyzerShieldBattery::Slot14()
{
    std::vector<EECPASTargetUnit *> targets(mProphet->mGroup->mTargets);
    EEComplexUnit *unit = NULL;
    KEPT value;                                 // compared before it's rounded

    mFoundNone = false;
    value = (float)gPhysicsThread->FUN_005531a8(0.25f, 0.7f);
    KEPT worth = Slot20(unit);
    if (unit != NULL) {
        value = value * 0.35f;
        value = (float)(value + worth * 0.35f);
        unit = NULL;
        worth = Slot24(unit);
        if (unit != NULL)
            value = worth * 0.45f + value;
        else
            value = 0.0f;
    } else
        value = 0.0f;
    if (value < 0.05f) {
        ClearTarget();
        ClearOwn();
        value = 0.0f;
        mFoundNone = true;
    } else {
        FUN_004098ed(mOwn);
        ClearOwn();
    }
    mValue = value;
    return (float)value;
}

KEPT EECPASGUProphetCalamityAnalyzerShieldBattery::Slot28(EEComplexUnit *target)
{
    KEPT value = 0.0f;

    if (target != NULL) {
        if (CAN_CAST_ON(target)) {
            value = (float)(AT_MOST(target->mUnknown332, 15) * 0.05f);
            if (target->mCurrentGoal != NULL) {
                EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(target->GetUnknown1ec());

                if (goal != NULL && goal->GetTargetUnit() != NULL) {
                    EEComplexUnit *aim = goal->GetTargetUnit()->mComplexUnit;

                    if (aim != NULL && aim->GetPlayer() == mProphet->mUnit->GetPlayer()) {
                        EECPAttackSubGroupUnit *unit = mProphet->GetGroup()->FUN_0045c44b(aim);

                        if (unit != NULL) {
                            value += 0.05f;
                            if (unit->mUnknown80)
                                value += 0.3f;
                        }
                    }
                }
            }
        }
    }
    return value;
}

KEPT EECPASGUProphetCalamityAnalyzerShieldBattery::Slot2c(EECPAttackSubGroupUnit *unit)
{
    float value = 0.0f;

    if (unit != NULL && mTarget != NULL && (unit != mProphet || mProphet->FUN_00463b77())) {
        EEUnitClass *unitClass = unit->mUnit->mClass;

        if (unitClass->mField_224 == kFamily3)
            value += 0.1f;
        if (unitClass->mFamily == 27)
            value += 0.15f;
        if (mTarget != NULL) {
            EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(mTarget->GetUnknown1ec());

            if (goal != NULL && goal->GetTargetUnit() == unit->mUnit)
                value += 0.5f;
        }
    }
    return value;
}

// EECPASGUMechProphet

EECPASGUMechProphet::EECPASGUMechProphet(EEComplexUnit *unit, EECPAttackSubGroup *group)
    : EECPASGUProphet(unit, group)
{
    mKind = kSubGroupUnitMechProphet;
}

EECPASGUMechProphet::EECPASGUMechProphet(EECPAttackSubGroup *group)
    : EECPASGUProphet(group)
{
    mKind = kSubGroupUnitMechProphet;
}

EECPASGUMechProphet::~EECPASGUMechProphet()
{
}

EECPASGUProphetCalamityAnalyzerBase *EECPASGUMechProphet::Slot84(S32 technology, U32 calamity)
{
    switch (calamity) {
    case 13:
        return new EECPASGUProphetCalamityAnalyzerShieldBattery(this, technology);
    case 15:
        return new EECPASGUProphetCalamityAnalyzerTimeWarp(this, technology);
    case 16:
        return new EECPASGUProphetCalamityAnalyzerTeleport(this, technology);
    case 17:
        return new EECPASGUProphetCalamityAnalyzerInferno(this, technology);
    case 18:
        return new EECPASGUProphetCalamityAnalyzerAntiMatterStorm(this, technology);
    case 19:
        return new EECPASGUProphetCalamityAnalyzerNanoVirus(this, technology);
    default:
        return EECPASGUProphet::Slot84(technology, calamity);
    }
}

// when they are worth looking at

#define ENOUGH_TARGETS() \
    U32 targets = mProphet->mGroup->mTargets.size(); \
\
    if (targets >= 3 || targets >= mProphet->mGroup->FUN_00409870()) \
        return true; \
    return false

bool EECPASGUProphetCalamityAnalyzerTimeWarp::Slot18()
{
    ENOUGH_TARGETS();
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerTimeWarp::FUN_00409dac()
{
    EEComplexUnit *target = NULL;

    Slot20(target);
    return target;
}

KEPT EECPASGUProphetCalamityAnalyzerTimeWarp::Slot20(EEComplexUnit *&target)
{
    BEST_TARGET(target, true, Slot24);
}

bool EECPASGUProphetCalamityAnalyzerTeleport::Slot18()
{
    ENOUGH_TARGETS();
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerTeleport::FUN_00409dac()
{
    EEComplexUnit *target = NULL;

    Slot20(target);
    return target;
}

void EECPASGUProphetCalamityAnalyzerTeleport::FUN_00409d7d()
{
    ClearOwn();
    EECPASGUProphetCalamityAnalyzerBase::FUN_00409d7d();
}

bool EECPASGUProphetCalamityAnalyzerNanoVirus::Slot18()
{
    bool isSo = mProphet->mGroup->mTargetStats.mUnknown10 > 0;

    return isSo;
}

bool EECPASGUProphetCalamityAnalyzerInferno::Slot18()
{
    bool isSo = mProphet->mGroup->mTargetStats.mUnknownc > 0;

    return isSo;
}

bool EECPASGUProphetCalamityAnalyzerAntiMatterStorm::Slot18()
{
    bool isSo = mProphet->mGroup->mTargetStats.mInAir > 0;

    return isSo;
}

EEComplexUnit *EECPASGUProphetCalamityAnalyzerShieldBattery::FUN_00409dac()
{
    EEComplexUnit *target = NULL;

    Slot20(target);
    return target;
}

void EECPASGUProphetCalamityAnalyzerShieldBattery::FUN_00409d7d()
{
    ClearOwn();
    EECPASGUProphetCalamityAnalyzerBase::FUN_00409d7d();
}

bool EECPASGUMechProphet::FUN_0046286f()
{
    bool isSo = EECPASGUProphet::FUN_0046286f();

    if (!isSo && mUnit->mClass->FUN_00622017(kStateInitialAttackState) != NULL)
        isSo = EECPAttackSubGroupUnit::FUN_0046286f();
    return isSo;
}

void EECPASGUMechProphet::FUN_00463688(S32 state, U32 time)
{
    mState = state;
    EECPASGUProphet::FUN_00463688(state, time);
}

bool EECPASGUMechProphet::FUN_0046428a(S32 condition, U32 time)
{
    return EECPASGUProphet::FUN_0046428a(condition, time);
}

void EECPASGUMechProphet::FUN_004637de(U32 time)
{
    bool isDone;

    if (mUnit->mTileX == kOffTheMap && mState != 700)
        mState = 700;
    switch (mState) {
    case 300:
        isDone = !FUN_0046428a(3, time);
        if (isDone)
            FUN_00463688(0, time);
        if (isDone)
            break;
        if (FUN_0046428a(904, time))
            FUN_00463688(905, time);
        else {
            bool isOver = !FUN_0046428a(1, time);

            if (!isOver)
                isOver = FUN_0046428a(6, time);
            if (isOver)
                FUN_00463688(800, time);
            if (!isOver && (FUN_0046428a(5, time) || FUN_0046428a(6, time)))
                FUN_00463688(300, time);
        }
        break;
    default:
        EECPASGUProphet::FUN_004637de(time);
        break;
    }
}
