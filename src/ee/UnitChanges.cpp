#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// What is done to units (UnitFunctions.h): they become others, get hit points,
// new orders and technologies, and bring what they carry.
#include "UnitFunctions.h"
#include "../lle/GETransformation.h"
#include "../lle/UFloat.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGameVariant.h"
#include "EEGraphicEffect.h"
#include "EEGroup.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEPlayerStatistics.h"
#include "EESavedGroup.h"
#include "EETechTree.h"
#include "EETile.h"
#include "EEUCAmbient.h"
#include "EEUCBasicPriest.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGGather.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEUUUnitFunctor.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif
#ifdef PORT
#include "../aoc/EEE3DEnergyWall.h"
#endif

// Not 0: of a number asked twice (our name)
#define AT_LEAST_ONE(number) ((number) > 1 ? (number) : 1)
#define LESSER(first, second) ((first) < (second) ? (first) : (second))

extern const float DAT_00833ab4 = 20.0f;    // how far a citizen may be from what it gathered, squared, for the garrison to help

// Each unit of a class gets that many times its hit points, but at least one
class EEHitPointUpgrader : public EEUUUnitFunctor {
public:
    EEHitPointUpgrader(S32 unitClass, float factor) { mUnitClass = unitClass; mFactor = factor; }
    virtual void FUN_0055c02a(EEComplexUnit *unit);

private:
    S32 mUnitClass;                         // 4
    float mFactor;                          // 8
};

// A new target in place of the one of an attack
void FUN_0062cd12(EEComplexUnit *unit, EEUGAttackUnit *goal, EEComplexUnit *target)
{
    if (target != goal->mTargetUnit->mComplexUnit)
        goal->FUN_0060b931(goal->mTargetUnit->mComplexUnit, target, NULL);
    unit->mCollisionResolutionCount = 0.0f;
    unit->FUN_005eff37(NULL);
    if (unit->mCollisionState != 0)
        unit->mCollisionState = 0;
    unit->FUN_005e9770();
    unit->FUN_005efcf0(kStateCheckRange);
    unit->mClass->FUN_0061ad41(unit);
}

// Whether the one attacks the other, which is no building where ships are made
bool FUN_0062d611(EEUnit *target, EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    bool result = false;

    if (!target->mClass->mUnknown61e && complexUnit != NULL && complexUnit->mCurrentGoal != NULL) {
        EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(complexUnit->mCurrentGoal);
        if (goal != NULL)
            result = goal->mTargetUnit == target;
    }
    return result;
}

bool FUN_0062d65d(EEComplexUnit *priest, EEComplexUnit *target)
{
    EEUnitClass *unitClass = priest->mClass;
    bool result = false;

    if (target != NULL && unitClass->GetIsPriest()) {
        bool unused;
#ifdef PORT
        result = unitClass->CanConvert(priest, target, &unused);
#else
        result = ((EEUCBasicPriest *)unitClass)->FUN_00600381(priest, target, &unused);
#endif
    }
    return result;
}

void FUN_0062f0e8(EEPlayer *player, EEUnitClass *from, S32 technology)
{
    std::vector<EEUnit *> units;
    S32 old = from->mTech;
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(old);

    if (node != NULL) {
        for (U32 i = 0; i < node->FUN_00487268(); i++) {
            S32 index = node->FUN_0042e31f(i);
            if (FUN_006363cd(index, player->GetPlayerNumber(), units) > 0) {
                for (std::vector<EEUnit *>::iterator at = units.begin(); at != units.end(); ++at) {
                    EEComplexUnit *unit = (*at)->mComplexUnit;
                    if (unit->mHitPoints > 0)
                        unit->FUN_005f16fd(old, technology);
                }
            }
        }
    }
}

EEUnit *FUN_0062f192(EEComplexUnit *unit, U32 player, EEUnitClass *unitClass)
{
    EEComplexUnit *other = FUN_0062f2e5(unit, player, unitClass)->mComplexUnit;
    const float &share = (KEPT)unit->mHitPoints / unit->mUpgrade->mHitPoints;

    other->FUN_00616f30(AT_LEAST_ONE(URound(other->mUpgrade->mHitPoints * share)));
    EEComplexUnit *old = unit->mComplexUnit;
    gPhysicsThread->FUN_0054770c(old, other);
    if (old->mUnknown1cc == NULL)
        unit->mClass->FUN_00601fc5(unit, other);
    if (old->mPlayer == other->mPlayer) {
        for (S32 i = 0; i < kSavedGroupCount; i++) {
            EESavedGroup *group = other->GetPlayer()->mSavedGroups[i];
            if (group == NULL)
                continue;
            for (U32 j = 0; j < group->FUN_0055d82a(); j++) {
                if (group->FUN_0055d81b(j) == old) {
                    group->FUN_005f62fd(other);
                    break;
                }
            }
        }
    }
    unit->FUN_00616c31(false, true, false);
    other->FUN_005ede89(0);
    EEGraphicEffect *effect = unit->mClass->mField_250;
    if (effect != NULL) {
        EEGraphicEffect *otherEffect = other->mClass->mField_250;
        if (otherEffect != NULL && old != NULL && old->mUnknown340 && effect->GetField_b0() > share)
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(other, otherEffect, 0, 0, 0, 0);
    }
#ifdef PORT
    if (!other->FUN_005f3487())
        ShowWallEnergy(other);
    if (other->mClass->mClassType == kClassGate && other->mUnknown1cc == NULL && other->mUnknown1d0 != NULL)
        ShowGateEnergy(other);
#endif
    return other;
}

// Another unit of the class, or of its own without one, where it is and like it
EEUnit *FUN_0062f2e5(EEUnit *unit, U32 player, EEUnitClass *unitClass)
{
    if (unitClass == NULL)
        unitClass = unit->mClass;
    S32 y = unit->mTileY;
    S32 x = unit->mTileX;
    EEUnit *other = unitClass->FUN_0061ed60(x, y, player, unit->FUN_005f3487(), NULL);
    other->FUN_006163f3(unit);
    if (other->mLink != NULL && other->mClass->Slot54() && other->mComplexUnit->mUnknown340) {
        other->mComplexUnit->FUN_005eff65(false, false, true);
        other->mComplexUnit->FUN_005eff65(true, false, true);
    }
    return other;
}

// What only stands on some tiles for its looks goes away
bool FUN_0062f363(S32 x, S32 y, S32 size)
{
    for (S32 atX = x; atX < x + size; atX++) {
        for (S32 atY = y; atY < y + size; atY++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(atX, atY);
            if (tile != NULL) {
                for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;
                    if (unit != NULL) {
                        EEUnitClass *unitClass = unit->mClass;
                        if (dynamic_cast<EEUCAmbient *>(unitClass) != NULL && unitClass->mIndex != kPathPoint
                            && unitClass->mField_248) {
                            if (unit->mResourceAmount != 0)
                                unit->mResourceAmount = 0;
                            unit->FUN_00616c31(false, false, false);
                            unit->mPlayer->FUN_0055fd76(unit, false);
                        }
                    }
                }
            }
        }
    }
    return false;
}

// How many of some are in a garrison, at most so many (our name)
#define GARRISON(count, most) (LESSER(count, most) < 0 ? 0 : LESSER(count, most))

// The player gets what a citizen carries, and more by the garrison where it is
// brought to if what it gathered is near
void FUN_0062f4d3(EEComplexUnit *unit, EEComplexUnit *storage)
{
    S32 resource = unit->mResource;
    S32 carried = unit->mResourceAmount;
    S32 amount = URound(EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->GetField_bc() * carried);

    if ((resource == 5 || resource == 6 || resource == 4) && unit->mUnknown1f4 != NULL
        && storage->FUN_00489d06(unit->mUnknown1f4) <= DAT_00833ab4) {
        EEUnitClass *settlement = EEUnitClass::DAT_009418a0[kSettlement];
        EEUnitClass *town = EEUnitClass::DAT_009418a0[kTownCenter];
        S32 count = storage->mUnknown284;
        U32 first = GARRISON(count, settlement->mField_338);
        U32 second = LESSER((U32)(count - first), (U32)(town->mField_338 - first));
        U32 third = count - second - first;
        KEPT more = third * EEUnitClass::DAT_009418a0[kCapitol]->GetField_360() + town->GetField_360() * second
            + settlement->GetField_360() * first;
        if (more > 0.0f) {
            U32 effect;
            amount = URound((more + 1.0f) * amount);
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, EEGraphicEffect::FUN_00404c83(0xbc), &effect, 1, 0, 0);
        }
    } else if (resource == 2 && unit->mUnknown1f4 != NULL && unit->mUnknown1f4->mClass->mIndex == kFarm
               && (storage->mClass->mIndex == 0x2ba || storage->mClass->mIndex == kGranary)
               && storage->FUN_00489d06(unit->mUnknown1f4) <= DAT_00833ab4) {
        EEUnitClass *granary = EEUnitClass::DAT_009418a0[kGranary];
        EEUnitClass *other = EEUnitClass::DAT_009418a0[0x2ba];
        S32 count = storage->mUnknown284;
        U32 first = GARRISON(count, granary->mField_338);
        U32 second = LESSER((U32)(count - first), (U32)(other->mField_338 - first));
        KEPT more = other->GetField_360() * second + granary->GetField_360() * first;
        if (more > 0.0f) {
            U32 effect;
            amount = URound((more + 1.0f) * amount);
            EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, EEGraphicEffect::FUN_00404c83(0xbc), &effect, 1, 0, 0);
        }
    }
    storage->GetPlayer()->FUN_0042f783(unit->mResource, amount);
    switch (unit->mResource) {
    case 2:
        storage->GetPlayer()->AddToStatistic(7, amount);
        break;
    case 3:
        storage->GetPlayer()->AddToStatistic(8, amount);
        break;
    case 4:
        storage->GetPlayer()->AddToStatistic(10, amount);
        break;
    case 5:
        storage->GetPlayer()->AddToStatistic(9, amount);
        break;
    case 6:
        storage->GetPlayer()->AddToStatistic(11, amount);
        break;
    }
    if (unit->mResourceAmount != 0)
        unit->mResourceAmount = 0;
}

void FUN_00629ce5(EEComplexUnit *farm, EEComplexUnit *unit)
{
    if (farm->mUnknown340 && farm->mHitPoints == farm->mUpgrade->mHitPoints) {
        unit->FUN_005f05bd(new EEUGGather(farm, NULL, false), false, 0);
        unit->FUN_005efcf0(kStateMoveToResource);
    } else {
        unit->FUN_005f05bd(new EEUGBuildRepair(farm->GetPlayer(), farm, false), false, 0);
        unit->FUN_005efcf0(kStateMoveToRepairSite);
    }
    unit->mClass->FUN_0061ad41(unit);
}

void FUN_00638b72(EEComplexUnit *to, EEComplexUnit *from, bool isOthers)
{
    EEPlayer *player = to->GetPlayer();
    GETransformation nowhere;

    KEPT outside = DAT_0082c730;
    nowhere.SetPosition(outside, outside, 0.0f);
    if (from != NULL && from->FUN_0042e347() > 0) {
        U32 count;
        while ((count = from->FUN_0042e347()) != 0) {
            EEComplexUnit *unit = from->FUN_005eed30(count - 1, nowhere);
            if (isOthers)
                unit = FUN_00638670(unit, player->GetPlayerNumber(), true);
            to->FUN_005e8715(unit, false);
        }
    }
}

void FUN_00638bee(EEComplexUnit *to, EEComplexUnit *from)
{
    to->FUN_005e88c6(from->mUnknown284 - to->mClass->mField_33c, from->mUnknown288);
    from->FUN_005eb0c4();
}

// The units of a class of a player get that much of the hit points of the class more
void FUN_00638c1b(EEUnitClassUpgrade *upgrade, S32 unitClass, float share, EEPlayer *player)
{
    EEHitPointUpgrader upgrader(unitClass,
                                (upgrade->mUnitClass->GetHitPoints() * share + upgrade->mHitPoints) / upgrade->mHitPoints);

    if (upgrade->mUnitClass->mHitPoints > 0) {
        share *= upgrade->mUnitClass->mHitPoints;
        S32 hitPoints = AT_LEAST_ONE(URound(upgrade->mHitPoints + share));
        upgrade->mHitPoints = AT_LEAST_ONE(hitPoints);
        if (!EEWorld::DAT_00918300.mUnknownb98)
            FUN_00630944(player, &upgrader, true);
    }
}

void EEHitPointUpgrader::FUN_0055c02a(EEComplexUnit *unit)
{
    if (unit->mClass->mIndex == mUnitClass && unit->mHitPoints > 0 && !unit->FUN_005f3487() && unit->mHitPoints > 0)
        unit->FUN_00616f30(AT_LEAST_ONE(URound(unit->mHitPoints * mFactor)));
}

bool FUN_00630e07(EEComplexUnit *unit, EEUnit *target)
{
    S32 hitPoints = target->mHitPoints;
    S32 most = target->mUpgrade->mHitPoints;
    S32 index = target->mClass->mIndex;
    U32 set = unit->mUpgrade->mField_350;

    if (set > 0 && ((EEComplexUnit *)target)->FUN_005edc82() && (KEPT)hitPoints / most <= unit->mClass->GetField_3a0()
        && target != unit && !((EEPlayer *)target->mPlayer)->IsEnemy(unit->GetPlayer())
        && DAT_00917570.FUN_004a7618(index, set))
        return true;
    return false;
}

// The new unit is one like it; the old one goes. isCounted is for the statistics.
EEComplexUnit *FUN_00638670(EEUnit *unit, U32 number, bool isCounted)
{
    EEPlayer *player = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[number];
    float hitPoints = (KEPT)unit->mHitPoints;
    EEUnitClass *oldClass = unit->mClass;
    float most = (KEPT)unit->mUpgrade->mHitPoints;
    float health = hitPoints / most;
    EEComplexUnit *old = NULL;

    unit->GetPlayer()->FUN_00559e80(unit->mComplexUnit);
    for (S32 i = 0; i < kSavedGroupCount; i++) {
        if (unit->GetPlayer()->mSavedGroups[i]->FUN_005f6507(unit->GetComplexUnit()))
            unit->GetPlayer()->mSavedGroups[i]->FUN_005f6e9e(unit->mComplexUnit);
    }
    player->FUN_00558cb6(unit->mClass->mIndex, 0x7f);
#ifdef PORT
    EEUnit *made = FUN_0062f2e5(unit, number, ConvertedClass(unit, player));
#else
    EEUnit *made = FUN_0062f2e5(unit, number, NULL);
#endif
    player->FUN_0055c0a2(unit->mClass->mIndex);

    EEComplexUnit *other = made->mComplexUnit;
    if (other != NULL) {
        if (other->mClass->Slot54() && other->mUnknown340) {
            if (!other->mClass->mIsInSet9 || other->mClass->mUnknown61e)
                other->FUN_005efcf0(kStateIdle);
            if (other->FUN_0049290c() > 0)
                other->ClearBuildingQueue();
            if (oldClass->mIsInSet9 && oldClass->mClassType != kClassGate)
                other->FUN_005efd6d(unit->mComplexUnit->mAnimation, -1, false);
            else if (oldClass->mClassType == kClassGate)
                other->FUN_005efcf0(unit->mComplexUnit->GetState());
        } else if (IsPlaneClass(oldClass->mClassType)) {
            other->FUN_005efcf0(kStateCircle);
        } else {
            other->FUN_005efcf0(kStateIdle);
        }
        old = unit->mComplexUnit;
        gPhysicsThread->FUN_0054770c(old, other);
        if (old->mUnknown1cc == NULL)
            unit->mClass->FUN_00601fc5(unit, other);
        other->FUN_005e9664(0);
        other->ClearBuildingQueue();
        other->FUN_005e95d2();
        other->FUN_005f077c(100000);
        other->SetUnknown27c(0);
        if (!other->mClass->mIsInSet9)
            oldClass->FUN_0061ad41(other);
    }
    unit->FUN_00616c31(false, false, true);

    if (isCounted) {
        player->mStatistics.FUN_0055dbcf(5, 1);
        U32 kind = EEPlayerStatistics::FUN_0055dd66(unit);
        if (kind != 0) {
            unit->GetPlayer()->mStatistics.FUN_0055db8e(kind, 1);
            player->mStatistics.FUN_0055dbcf(kind, 1);
        }
        if (unit->mClass->mIndex != kUnitPathPoint) {
            S32 type = unit->mClass->mClassType;
            if (type == kClassBuilding || type == kClassBuilding19 || type == kClassGate || type == kClassMiningBuilding
                || type == kClassFortress)
                unit->GetPlayer()->mStatistics.FUN_0055dbcf(1, 1);
            else
                unit->GetPlayer()->mStatistics.FUN_0055dbcf(4, 1);
        }
    }

    // what shows that it's damaged goes on
    EEGraphicEffect *effect = unit->mClass->mField_250;
    EEGraphicEffect *otherEffect;
    if (effect != NULL && (otherEffect = other->mClass->mField_250) != NULL && old != NULL && old->mUnknown340
        && effect->mField_b0 > health)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(other, otherEffect, 0, 0, 0, 0);
    return other;
}
