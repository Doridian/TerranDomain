#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Whom a unit goes after by itself (UnitFunctions.h): the enemy in an area that is
// worth the most points by the row of dbaiunittargeting for its kind.
#include "TargetSearch.h"
#include "UnitFunctions.h"
#include "../common/Spend.h"
#include "../lle/GE3DPoint.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "DbFamily.h"
#include "EEComplexUnit.h"
#include "EEFOFindNewTarget.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEShuffle.h"
#include "EETechTree.h"
#include "EEUCGate.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "RTSRegionTable.h"
#include "UnitClassRows.h"
#include "UnitsInArea.h"
#include "../common/Fixes.h"

#include <algorithm>
#include <map>
#include <vector>
#ifdef PORT
#include "EEAIContinentManager.h"
#include "../common/Edition.h"
#endif

#define GREATER(first, second) ((first) > (second) ? (first) : (second))
#define SQUARE(value) ((value) * (value))

Class_0062ea64::Class_0062ea64(EEComplexUnit *unit, S32 x, S32 y, float factor)
    : mTile(x, y)
{
    mUnit = unit;
    mBest = NULL;
    mPoints = -100000;
    mIsFound = false;
    mPlayer = (EEPlayer *)unit->mPlayer;
    mPlayerNumber = mPlayer->mPlayerNumber;
    mUpgrade = unit->mUpgrade;
    mAttack = URound(mUpgrade->mAttack);
    mLineOfSight = mUpgrade->GetLineOfSight();
    mSpeed = mUpgrade->GetSpeed();
    mRange = mUpgrade->mRange;
    mReach = mRange * factor;
    mClassType = unit->mClass->mClassType;
    mAmmoType = unit->mClass->mAmmoType;
    mUnknown6e = unit->mUnknown33b;
    mReachSquared = SQUARE(mReach);
    mSight = URound(mLineOfSight);
    if (mReach > mLineOfSight) {
        mFurthest = mReachSquared;
        mUnknown40 = SQUARE(mReach + 4.0f);
    } else {
        mFurthest = SQUARE(mLineOfSight);
        mUnknown40 = SQUARE(mLineOfSight + 4.0f);
    }
    mMinRangeSquared = SQUARE(unit->mClass->mMinRange);
    if (unit->mClass->mField_3b0)
        mRow = kTargetingAircraft;
    else if (mRange <= mLineOfSight)
        mRow = kTargetingShort;
    else
        mRow = kTargetingLong;
    mCanStay = mSpeed == 0.0f;
    mPlace.SetX(x + 0.5f);
    mPlace.SetY(y + 0.5f);
}

EEUnit *FUN_0062e99d(EEComplexUnit *unit, const U2DRectangle<S32> &area, S32 x, S32 y, float factor)
{
    Class_0062ea64 search(unit, x, y, factor);
    std::vector<EEComplexUnit *> units;

    if (!unit->mClass->mField_3b0) {
        FUN_0063969a(unit->GetTilePoint(), area, units, search);
    } else {
        FUN_00639d7d(unit->mModel.GetLocation().GetPosition().Get2DPoint(), unit->GetTilePoint(), area, units, search);
    }
    return search.mBest;
}

bool Class_0062ea64::FUN_00639993(EEComplexUnit *other) const
{
    return mPlayer->IsEnemy((EEPlayer *)other->mPlayer) && other->mHitPoints > 0 && !IS_UNTOUCHABLE(other);
}

bool Class_0062ea64::FUN_006399ca(EEComplexUnit *other)
{
    EEUnitClass *unitClass = other->mClass;
    EEPlayer *player = (EEPlayer *)other->mPlayer;
    bool isAlwaysTaken = false;
    EEUnit *between;
    S32 x = -10000;
    S32 y = -10000;

    if (unitClass->mField_194 > 1 && std::find(mLarge.begin(), mLarge.end(), other) != mLarge.end())
        return false;
    if (unitClass->mField_194 > 1)
        mLarge.push_back(other);

    KEPT distance = mUnit->mTileX == mTile.GetX() && mUnit->mTileY == mTile.GetY()
                         ? FUN_00633541(mUnit, other, DAT_0082c730, DAT_0082c730)
                         : FUN_00633541(mUnit, other, mPlace.GetX(), mPlace.GetY());
    if (distance > mFurthest)
        return false;
    if (player->mPlayerNumber == 0 && !FUN_0062d611(mUnit, other))
        return false;
    if (unitClass->mIsInSet9 && !unitClass->mUnknown61e)
        return false;
    if (!FUN_006319bc(mUnit, unitClass) || other->FUN_005f3487() || !FUN_00631b64(other, mUnit->GetPlayer(), true)
        || unitClass->FUN_00602d37(other))
        return false;
#ifdef PORT
    if (IsConquest() && DAT_00917bc8.IsOnOtherPlanet(mUnit, other))
        return false;
#endif
    if (unitClass->GetIsPriest() && !FUN_0062d65d(mUnit, other) && !mUnit->FUN_004c02a3(unitClass))
        return false;
    if (mUnit->mUnknowna0.size() != 0 && mUnit->FUN_005ec9bb(other, true))
        return false;

    float damage = DAT_00917de0.FUN_004d5f2c(mAmmoType, unitClass, mUnit->GetPlayer()->GetPlayerNumber(), player->GetPlayerNumber());
    if (mCanStay && mRow == kTargetingShort && (float)distance >= mReachSquared)
        return false;
    if ((float)distance < mMinRangeSquared || damage <= 0.0f)
        return false;
    if (!mUnit->mClass->mShootsHigh && !mUnit->mUpgrade->mField_219 && FUN_00637f5a(mUnit, other, &between, &x, &y))
        return false;

    float speed = other->mUpgrade->mSpeed;
    S32 points = 0;
    if ((S32)unitClass->mIndex == DAT_008cfa28[mRow]->mField_80) {
        isAlwaysTaken = true;
    } else {
        EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(other->GetCurrentGoal());
#ifdef PORT
        if (attack != NULL && attack->GetTargetUnit() == NULL)
            attack = NULL;
#endif
        if (attack != NULL && attack->GetTargetUnit()->mComplexUnit == mUnit)
            points = DAT_008cfa28[mRow]->mField_6c;
        if (distance <= mReachSquared)
            points += DAT_008cfa28[mRow]->mField_74;
        if (other->mUpgrade->GetAttack() < mAttack)
            points += DAT_008cfa28[mRow]->mField_7c;
        if (speed < mSpeed)
            points += DAT_008cfa28[mRow]->mField_78;
        if (speed == 0.0f)
            points += DAT_008cfa28[mRow]->mField_8c;
        S32 nearness = URound(DAT_008cfa28[mRow]->mField_88 / distance);
        S32 harm = URound(DAT_008cfa28[mRow]->mField_84 * damage);
        points += nearness + harm;
        if (points <= mPoints)
            return false;
    }
    {
        U2DPoint<S32> from(0, 0);
        if (FUN_0062d696(mUnit, other, from)) {
            mBest = other;
            mPoints = points;
            if (isAlwaysTaken == true || points >= DAT_008cfa28[mRow]->mField_9c)
                mIsFound = true;
        } else {
            mUnit->FUN_005e8651(other);
        }
    }
    return false;
}

// The regions around the unit's own, then the others, each time in another order
S32 FUN_0063969a(const U2DPoint<S32> &tile, const U2DRectangle<S32> &area, std::vector<EEComplexUnit *> &units,
                 Class_0062ea64 &search)
{
    std::vector<RTSRegion<EEComplexUnit *> *> others;
    std::vector<RTSRegion<EEComplexUnit *> *> close;
    U2DRectangle<S32> regions = EEWorld::DAT_00918300.GetMap()->mUnitRegions->FUN_00411b87(area);
    RTSRegionTable<EEComplexUnit *> *table = EEWorld::DAT_00918300.GetMap()->mUnitRegions;
    S32 lastX = regions.GetBottomRight().GetX();
    S32 lastY = regions.GetBottomRight().GetY();
    bool isSearching = true;
    const U2DPoint<S32> &own = table->FUN_0046138c(tile);

    close.reserve(9);
    for (S32 x = regions.GetTopLeft().GetX(); x <= lastX; x++)
        for (S32 y = regions.GetTopLeft().GetY(); y <= lastY; y++) {
            if (UMAbs(own.GetX() - x) <= 1 && UMAbs(own.GetY() - y) <= 1) {
                RTSRegion<EEComplexUnit *> *region = table->GetUnits(x, y);
                if (region != NULL)
                    close.push_back(region);
            } else {
                RTSRegion<EEComplexUnit *> *region = table->GetUnits(x, y);
                if (region != NULL)
                    others.push_back(region);
            }
        }
    for (S32 round = 0; isSearching && round < 2; round++) {
        std::vector<RTSRegion<EEComplexUnit *> *> &some = round == 0 ? close : others;

        FUN_0040cfc7(some, gPhysicsThread->mUnknownb0);
        for (S32 i = some.size() - 1; i >= 0; i--) {
            RTSRegion<EEComplexUnit *> *region = some[i];

            for (S32 j = region->mUnits.size() - 1; j >= 0; j--) {
                EEComplexUnit *unit = region->FUN_00492969(j);
                S32 tileX = unit->mTileX;
                S32 tileY = unit->mTileY;

                if (tileX >= area.GetLeft() && tileX <= area.GetRight() && tileY >= area.GetTop() && tileY <= area.GetBottom()
                    && search.FUN_00639993(unit) && search.FUN_006399ca(unit))
                    units.push_back(unit);
                if (search.mIsFound) {
                    isSearching = false;
                    i = -1;
                    break;
                }
            }
        }
    }
    return units.size();
}

// For aircraft: those in the regions around the unit's own by how far they are, then the others
S32 FUN_00639d7d(const GE2DPoint &place, const U2DPoint<S32> &tile, const U2DRectangle<S32> &area,
                 std::vector<EEComplexUnit *> &units, Class_0062ea64 &search)
{
    std::vector<RTSRegion<EEComplexUnit *> *> others;
    U2DRectangle<S32> regions = EEWorld::DAT_00918300.GetMap()->mUnitRegions->FUN_00411b87(area);
    RTSRegionTable<EEComplexUnit *> *table = EEWorld::DAT_00918300.GetMap()->mUnitRegions;
    std::multimap<float, EEComplexUnit *> close;
    std::multimap<float, EEComplexUnit *>::iterator at;
    S32 lastX = regions.GetBottomRight().GetX();
    S32 lastY = regions.GetBottomRight().GetY();
    const U2DPoint<S32> &own = table->FUN_0046138c(tile);
    S32 i;

    for (S32 x = regions.GetTopLeft().GetX(); x <= lastX; x++)
        for (S32 y = regions.GetTopLeft().GetY(); y <= lastY; y++) {
            if (UMAbs(own.GetX() - x) <= 1 && UMAbs(own.GetY() - y) <= 1) {
                RTSRegion<EEComplexUnit *> *region = table->GetUnits(x, y);
                if (region != NULL) {
                    for (S32 j = region->FUN_004a670a() - 1; j >= 0; j--) {
                        EEComplexUnit *unit = region->FUN_00492969(j);
                        S32 tileX = unit->mTileX;
                        S32 tileY = unit->mTileY;

                        if (tileX >= area.GetLeft() && tileX <= area.GetRight() && tileY >= area.GetTop()
                            && tileY <= area.GetBottom() && search.FUN_00639993(unit)) {
                            KEPT distance = place.DistanceToSquared(unit->mModel.GetLocation().GetPosition().Get2DPoint());
                            close.insert(std::pair<const float, EEComplexUnit *>(distance, unit));
                        }
                    }
                }
            } else {
                RTSRegion<EEComplexUnit *> *region = table->GetUnits(x, y);
                if (region != NULL)
                    others.push_back(region);
            }
        }
    for (at = close.begin(); at != close.end(); ++at) {
        EEComplexUnit *unit = (*at).second;
        if (search.FUN_00639993(unit))
            search.FUN_006399ca(unit);
        if (search.mIsFound)
            return units.size();
    }
    FUN_0040cfc7(others, gPhysicsThread->mUnknownb0);
    for (i = others.size() - 1; i >= 0; i--) {
        RTSRegion<EEComplexUnit *> *region = others[i];

        for (S32 j = region->mUnits.size() - 1; j >= 0; j--) {
            EEComplexUnit *unit = region->mUnits[j];
            S32 tileX = unit->mTileX;
            S32 tileY = unit->mTileY;

            if (tileX >= area.GetLeft() && tileX <= area.GetRight() && tileY >= area.GetTop() && tileY <= area.GetBottom()
                && search.FUN_00639993(unit) && search.FUN_006399ca(unit))
                units.push_back(unit);
            if (search.mIsFound) {
                i = -1;
                break;
            }
        }
    }
    return units.size();
}

// the original's log, which does nothing in the game
static void FUN_00496648(const char *format, UString name)
{
}

// (our name)
static inline bool IsSeenBy(EEUnit *unit, EEPlayer *player) { return FUN_00631b64(unit, player, true); }

bool FUN_00630013(UNCHANGED EEFOFindNewTargetScreenBase &screen, EEUnitGoal *goal, EEComplexUnit *unit, const U2DPoint<S32> &tile,
                  S32 distance, bool withWalls, bool evenIfMoved)
{
    EEUGAttackUnit *attack = (EEUGAttackUnit *)goal;
    std::vector<EEComplexUnit *> units;
    S32 x = tile.GetX();
    S32 y = tile.GetY();
    bool result = false;
    U2DRectangle<S32> area(x - distance, y - distance, x + distance, y + distance);

    FUN_00488b73(area, units, screen, true);
    U32 count = units.size();
    if (count > 0) {
        EEPlayer *player = (EEPlayer *)unit->mPlayer;
        S32 kind = -1;
#ifdef PORT
        EEComplexUnit *nearest = NULL;
        float least = 0.0f;
#endif

        for (U32 i = 0; i < count; i++) {
            EEPlayer *owner = (EEPlayer *)units[i]->mPlayer;

            if (!withWalls)
                kind = owner->mTechTree->GetKindOf(units[i]->mClass->mTech);
            SPEND(1, units[i]);
            if (owner == player || !player->IsEnemy(owner) || IS_UNTOUCHABLE(units[i]))
                continue;
            if (owner->mPlayerNumber == 0 && !FUN_0062d611(unit, units[i]))
                continue;
            if (kind == kTechWall || !FUN_006319bc(unit, units[i]->mClass) || units[i]->FUN_005f3487()
                || !IsSeenBy(units[i], unit->GetPlayer()) || units[i]->mClass->FUN_00602d37(units[i])
                || !unit->FUN_004c02a3(units[i]->mClass))
                continue;
            if (unit->mUnknowna0.size() != 0 && unit->FUN_005ec9bb(units[i], evenIfMoved))
                continue;
            {
                GE3DPoint from(attack->GetTargetUnit()->mComplexUnit->mModel.GetLocation().GetPosition());
                GE3DPoint before(attack->GetTargetUnit()->mComplexUnit->mModel.GetLocation().GetPosition());
                SPEND(1, units[i]);
                GE3DPoint to(units[i]->mModel.GetLocation().GetPosition());
                GE3DPoint after(units[i]->mModel.GetLocation().GetPosition());
                SPEND(1, units[i]);
                GE3DPoint own(unit->mModel.GetLocation().GetPosition());
                GE3DPoint here(unit->mModel.GetLocation().GetPosition());
            }
#ifdef PORT
            if (IsFixed(kFixNextTargetsAreTheNearest)) {
                float distance = unit->FUN_00406d5e(units[i]);

                if (nearest == NULL || distance < least) {
                    nearest = units[i];
                    least = distance;
                }
                continue;
            }
#endif
            FUN_0062cd12(unit, attack, units[i]);
            result = true;
            break;
        }
#ifdef PORT
        if (nearest != NULL) {
            FUN_0062cd12(unit, attack, nearest);
            result = true;
        }
#endif
    }
    return result;
}

// What a unit can't reach it gives up. For a gate or a wall it takes another
// part of it, and only then what's near.
void FUN_0062cd76(EEComplexUnit *unit, EEComplexUnit *target)
{
    unit->FUN_005e8651(target);
    if (!target->GetIsPart()) {
        U2DPoint<S32> tile(target->mTileX, target->mTileY);
        EEFOFindNewTargetNearOldTarget screen(target, 25.0f);

        if (!FUN_00630013(screen, unit->GetUnknown1ec(), unit, tile, 2, true, false))
            FUN_00496648(">>> SHAWN %d could not find a target.\n", target->FUN_005e7c22()->FUN_004973e0());
    } else {
        EEComplexUnit *part = target->GetFirstPart()->mUnknown1d0;

        for (; part->mUnknown1d0 != NULL; part = part->mUnknown1d0)
            if (!part->mClass->FUN_00602d37(part) && !unit->FUN_005ec9bb(part, false)) {
                FUN_0062cd12(unit, dynamic_cast<EEUGAttackUnit *>(unit->GetUnknown1ec()), part);
                return;
            }
        if (target->mClass->mClassType == kClassGate) {
            EEComplexUnit *first = dynamic_cast<EEUCGate *>(target->GetClass())->FUN_006030ea(part->GetFirstPart());
            EEComplexUnit *last = dynamic_cast<EEUCGate *>(target->GetClass())->FUN_0060310e(first->GetFirstPart());

            part = (float)unit->FUN_00406d5e(last) < unit->FUN_00406d5e(first) ? last : first;
        }
        U2DPoint<S32> tile(part->mTileX, part->mTileY);
        EEFOFindNewTargetNearOldTarget screen(part, 25.0f);

        if (!FUN_00630013(screen, unit->GetUnknown1ec(), unit, tile, 1, true, false))
            FUN_00496648(">>> SHAWN %d could not find a target.\n", part->FUN_005e7c22()->FUN_004973e0());
    }
}

template <>
S32 RTSRegion<EEComplexUnit *>::FUN_004a670a() const
{
    return mUnits.size();
}

template <>
EEComplexUnit *&RTSRegion<EEComplexUnit *>::FUN_00492969(S32 index)
{
    return mUnits[index];
}
