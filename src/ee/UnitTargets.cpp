#define GE2DPOINT_XY_IMPORTED
#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Units and what they go after (UnitFunctions.h): whether it is in range, seen
// and allowed, and where to aim at.
#include "UnitFunctions.h"
#include "../common/Fixes.h"
#include "../lle/GEVector.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UMathTables.h"
#include "../lle/URandom.h"
#include "../lle/UShutdown.h"
#include "EEAIPathGoalModifiers.h"
#include "EECalamity.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEFOFindNewTarget.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EEShuffle.h"
#include "EETechTree.h"
#include "EETile.h"
#include "EEUGAttackUnit.h"
#include "EEUGCastCalamity.h"
#include "EEUGGather.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "ModelPoints.h"
#include "Points.h"
#include "UnitClassRows.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif

#include <math.h>
#ifdef PORT
#include "EEAIContinentManager.h"
#include "../common/Edition.h"
#endif

#define GREATER(first, second) ((first) > (second) ? (first) : (second))
#define LESSER(first, second) ((first) < (second) ? (first) : (second))
#define SQUARE(value) ((value) * (value))
// Two circles that touch, with a margin and that many times as far; the
// distance is squared, and the factor asked once (our name)
#define IS_NEAR(distance, first, second, factor) \
    ((distance) * 4.0f < SQUARE((DAT_00833ae0 * 0.05f + (first) + (second)) * (factor)))

extern const float DAT_00833ae0 = 1.42f;    // a tile from corner to corner, about
extern const float DAT_00833ae4 = 1.5f;
extern const float DAT_00833ae8 = 1.42f;

// (our name)
inline U2DPoint<S32> ToTile(float x, float y) { return U2DPoint<S32>((S32)x, (S32)y); }

// Where to fire at a target that moves: where it will be when a unit as fast
// as this one could be there. The place where it is now if that is off the map
// or it is never reached
void FUN_0062c963(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location)
{
    GE3DPoint from(unit->mModel.GetLocation());
    GE3DPoint at(0.0f, 0.0f, 0.0f);
    EEComplexUnit *other = target->mComplexUnit;
    GE3DPoint next(0.0f, 0.0f, 0.0f);

    if (other != NULL && unit != NULL && other->GetWaypointCount() > 1) {
        float first;
        float second;
        float unused;
        other->mComplexUnit->FUN_00616b0c(at);
        float distance = from.DistanceTo(at);
        float speed = unit->FUN_0046123f();
        float otherSpeed = other->FUN_0046123f();
        other->FUN_005ec49b(next, unused);
        KEPT cosine;
        {
            GEVector way(next.GetX() - at.GetX(), next.GetY() - at.GetY(), next.GetZ() - at.GetZ());
            // (the original adds the heights where it means to multiply them: docs/BUGS.md)
            GEVector back(from.GetX() - at.GetX(), from.GetY() - at.GetY(), from.GetZ() - at.GetZ());
            KEPT backX = from.GetX() - at.GetX();
            KEPT square = backX * backX + back.GetY() * back.GetY();
#ifdef PORT
            if (IsFixed(kFixShotsAimAheadOnSlopes))
                square += back.GetZ() * back.GetZ();
            else
#endif
            square += back.GetZ() + back.GetZ();
            float length = UMFastMath::Sqrt(square);
            KEPT product = way.GetX() * back.GetX() + way.GetY() * back.GetY();
#ifdef PORT
            if (IsFixed(kFixShotsAimAheadOnSlopes))
                product += way.GetZ() * back.GetZ();
            else
#endif
            product += way.GetZ() + back.GetZ();
            cosine = (float)product / (length * UMFastMath::Sqrt(SQUARE(way.GetX()) + SQUARE(way.GetY()) + SQUARE(way.GetZ())));
        }
        KEPT square = speed != otherSpeed ? speed * speed - otherSpeed * otherSpeed : 0.0f;
        bool isFound = UMQuadraticEquation(square, 2.0f * (cosine * otherSpeed * distance), -(distance * distance), first,
                                           second);

        if (isFound == true) {
            if (first >= 0.0f) {
                GE3DPoint ahead(0.0f, first * otherSpeed, 0.0f);
                other->mModel.GetLocation().Apply(ahead, location);
            } else if (second >= 0.0f) {
                GE3DPoint ahead(0.0f, second * otherSpeed, 0.0f);
                other->mModel.GetLocation().Apply(ahead, location);
            } else {
                isFound = false;
            }
        }
        if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(ToTile(location.GetX(), location.GetY())) == NULL)
            isFound = false;
        if (isFound)
            return;
    }
    location.SetX(other->mModel.GetLocation().GetX());
    location.SetY(other->mModel.GetLocation().GetY());
    location.SetZ(other->mModel.GetLocation().GetZ());
}

inline KEPT GetFall(float speed, float gravity, KEPT square) { return -(gravity * square / (2.0f * (speed * speed))); }

// The angle at which a projectile that is so fast gets there: the higher one
// of the two for some
bool FUN_0062cbb3(EEComplexUnit *unit, EEUnitClassUpgrade *upgrade, const GE3DPoint &from, const GE3DPoint &to, float &angle)
{
    EEUnitClass *unitClass = unit->mClass;
    KEPT distance = UMFastMath::Sqrt(SQUARE(from.GetX() - to.GetX()) + SQUARE(from.GetY() - to.GetY()));
    KEPT fall = GetFall(upgrade->GetUnknownc0(), upgrade->mUnitClass->mField_dc->GetAcceleration(), (distance * distance));
    float theFall = fall;
    KEPT result;
    bool isInReach;
    KEPT under = (distance * distance) - 4.0f * (fall - (to.GetZ() - from.GetZ())) * fall;

    if (under >= 0.0f) {
        float root = sqrt(under);
        float low(UMArcTan((root - (float)distance) / (theFall * 2.0f)));
        KEPT high;
        high = UMArcTan((-(float)distance - root) / (2.0f * theFall));
        if (low > high) {
            float swap = low;
            low = high;
            high = swap;
        }
        if (unitClass->mShootsHigh || (upgrade->mField_219 && unit->mUnknown342 && unit->mAnimation == 8))
            result = high;
        else
            result = low;
        isInReach = true;
    } else {
        isInReach = false;
        result = 45.0f * (PI / 180.0f);
    }
    angle = result;
    return isInReach;
}

// Whether the unit gets near enough to the target to hit it: a way is
// searched for near the two, and its last tile is given
bool FUN_0062d696(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &tile)
{
    bool result = false;

#ifdef PORT
    if (IsConquest() && target->mTileX != kOffTheMap && DAT_00917bc8.IsOnOtherPlanet(unit, target))
        return false;
#endif
    if (target->mTileX != kOffTheMap) {
        std::vector<U2DPoint<S32> > way;
        U2DRectangle<S32> bounds;
        U2DPoint<S32> from(unit->mTileX, unit->mTileY);
        U2DPoint<S32> to(target->mTileX, target->mTileY);
        EEUnitClass *unitClass = unit->mClass;
        S32 x;
        S32 y;
        float range = SQUARE(RANGE_NOW(unit));

        if (target->mClass->mField_194 > 1) {
            x = to.GetX();
            y = to.GetY();
            unit->FUN_0061680d(target, &x, &y);
            to.SetX(x);
            to.SetY(y);
        }
        if (range < 2.0f)
            range = 2.0f;
        tile.SetX(0);
        tile.SetY(0);
        if (unitClass->mSpeed == 0.0f || (unitClass->mTerrain & 6) == 0 || unit->FUN_00406d5e(target) <= range) {
            result = true;
        } else if (unit->mUnknown1d8 == NULL && target->mUnknown1d8 == NULL) {
            EEAIBPGModifierEnemyIsAttackableByUnit *modifier = new EEAIBPGModifierEnemyIsAttackableByUnit(unit, target);
            bounds.SetTopLeft(from);
            bounds.SetBottomRight(from);
            bounds.Extend(to);
            const float &sight = unit->mUpgrade->mLineOfSight;
            S32 margin = sight > range ? URoundUpS32(sight) : URoundUpS32(range);
            margin *= 2;
            bounds.SetTop(GREATER(bounds.GetTop() - margin, 0));
            bounds.SetLeft(GREATER(bounds.GetLeft() - margin, 0));
            bounds.SetBottom(LESSER(bounds.GetBottom() + margin, EEWorld::DAT_00918300.GetMap()->GetSize() - 1));
            bounds.SetRight(LESSER(bounds.GetRight() + margin, EEWorld::DAT_00918300.GetMap()->GetSize() - 1));
            S32 steps = ((const Class_00409914 &)from).FUN_00409914((const Class_00409914 &)to);
            if (margin > steps)
                steps = margin;
            steps *= 2;
            DAT_00917d00.FUN_004a189c(unit, EEWorld::DAT_00918300.GetMap(), from, to, bounds, way, 0xb,
                                                     steps > 35 ? 35 : steps, modifier, NULL);
            if (way.size() > 0) {
                tile = way[0];
                result = (KEPT)((const Class_00409914 &)tile).FUN_00409914((const Class_00409914 &)to) <= range;
            }
            modifier->Dereference();
        }
    } else {
        result = false;
    }
    return result;
}

// Where a unit fires from: whether its graphic has such a point
bool FUN_00630a9e(EEComplexUnit *unit, GE3DPoint &location)
{
    GE3DPoint muzzle(0.0f, 0.0f, 0.0f);
    GETransformation at(unit->mModel.GetLocation());
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    bool result = false;
    U32 animation = unit->mAnimation;
    ModelPoints_00570597 *mounts = unit->FUN_006178fb()->mWeaponMounts[animation];

    if (mounts != NULL && mounts->GetCount() != 0) {
        U32 frame = unit->FUN_006178fb()->mField_90[0];
        mounts->GetPoint(unit->mUnknown2e8)->FUN_004d4d8e(frame, muzzle);
        result = true;
    } else {
        muzzle.SetX(0.0f);
        muzzle.SetY(0.0f);
        muzzle.SetZ(0.5f);
    }
    muzzle.SetX(upgrade->GetField_e8() * muzzle.GetX());
    muzzle.SetY(upgrade->GetField_e8() * muzzle.GetY());
    muzzle.SetZ(upgrade->GetField_e8() * muzzle.GetZ());
    at.Apply(muzzle, location);
    return result;
}

// Whether one that shoots straight has a target in range and nothing between
bool FUN_00631444(EEComplexUnit *unit, EEUnit *target)
{
    float range = SQUARE(RANGE_NOW(unit));
    S32 x = 0;
    S32 y = 0;
    float distance = FUN_00633541(unit, target);

#ifdef PORT
    if (IsCrusader(unit->mClass))               // it converts from there, and fights hand to hand
        range = SQUARE(unit->mClass->mField_39c);
#endif
    if (!target->mClass->Slot54()) {
        if (distance > range)
            return false;
    } else {
        KEPT size = target->mClass->mInnerCollisionSphere * 0.5f;
        KEPT less = -(size * size);
        if (less + distance > range)
            return false;
    }
#ifdef PORT
    if (IsConquest() && DAT_00917bc8.IsOnOtherPlanet(unit, target))
        return false;
#endif
    EEUnit *between;
    bool result = true;
    if (!unit->mClass->mShootsHigh && !unit->mUpgrade->mField_219)
        result = !FUN_00637f5a(unit, target, &between, &x, &y);
    return result;
}

bool FUN_00631501(float distance, float first, float second, float factor)
{
    return IS_NEAR(distance, first, second, factor);
}

bool FUN_00631537(EEComplexUnit *unit, EEComplexUnit *target)
{
    float size = target->mClass->mInnerCollisionSphere;
    float own = unit->mClass->mInnerCollisionSphere;

    if (target->mClass->mIsInSet9)
        size = 1.0f;
    if (size < 1.0f)
        size = 1.0f;
#ifdef PORT
    if (!target->mClass->mIsInSet9 && target->mClass->mIndex == kRoboticFarm)
        size = 2.0f;
#endif
    KEPT distance = unit->FUN_00406d5e(target);
    if (IS_NEAR(distance, own, size, DAT_00833ae4))
        return true;
    return false;
}

// Whether a citizen is near enough to a resource, from how far it is, squared
bool FUN_006315b7(float distance, EEComplexUnit *unit, EEUnit *resource)
{
    float own = unit->mClass->mInnerCollisionSphere;
    KEPT size = resource->mClass->mInnerCollisionSphere;

    if (size < own)
        size = own;
    if (resource->mClass->mUnknown619)
        size = 1.0f;
    if (unit->mClass->mClassType == kClassNavalCitizen)
        own = 1.0f;
    if (IS_NEAR(distance, size, own, DAT_00833ae8))
        return true;
    return false;
}

bool FUN_00631634(EEComplexUnit *unit, EEUnit *resource)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    GE2DPoint there;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE2DPoint here;
    GE2DPoint tile;
    KEPT distance;

    unit->FUN_00616b0c(location);
    if (resource->mLink != NULL) {
        if (resource->mHitPoints <= 0 && resource->mComplexUnit != NULL && resource->FUN_006178fb()->mModel != NULL) {
            point = resource->FUN_006178fb()->mLastAttackPoint;
            KEPT scale = resource->mComplexUnit->mModel.GetScale();
            point.SetX(point.GetX() * scale);
            point.SetY(point.GetY() * scale);
            resource->mComplexUnit->mModel.GetLocation().Apply(point, place);
        } else {
            resource->FUN_00616b0c(place);
        }
        place.AssignTo(there);
        location.AssignTo(here);
        distance = there.DistanceToSquared(here);
    } else {
        tile.SetToMiddle(resource->mTileX, resource->mTileY);
        distance = unit->FUN_005ffec0(tile);
    }
    return FUN_006315b7(distance, unit, resource);
}

bool FUN_00631777(const GE3DPoint &location, EEComplexUnit *unit, EEUnit *resource)
{
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    GE2DPoint there;
    GE2DPoint tile;
    GE2DPoint here(location.GetX(), location.GetY());
    KEPT distance;

    if (resource->mLink != NULL) {
        if (resource->mHitPoints <= 0 && resource->mComplexUnit != NULL && resource->FUN_006178fb()->mModel != NULL) {
            point = resource->FUN_006178fb()->mLastAttackPoint;
            KEPT scale = resource->mComplexUnit->mModel.GetScale();
            point.SetX(point.GetX() * scale);
            point.SetY(point.GetY() * scale);
            resource->mComplexUnit->mModel.GetLocation().Apply(point, place);
        } else {
            resource->FUN_00616b0c(place);
        }
        place.AssignTo(there);
        distance = there.DistanceToSquared(here);
    } else {
        tile.SetToMiddle(resource->mTileX, resource->mTileY);
        distance = here.DistanceToSquared(tile);
    }
    return FUN_006315b7(distance, unit, resource);
}

bool FUN_0063189c(EEComplexUnit *unit, EEUnit *target)
{
    GE3DPoint at(0.0f, 0.0f, 0.0f);
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    EEUnit *other;
    float angle;
    S32 x;
    S32 y;

#ifdef PORT
    if (IsConquest() && DAT_00917bc8.IsOnOtherPlanet(unit, target))
        return false;
#endif
    FUN_00630a9e(unit, from);
    FUN_00633413(unit, other, at, target);
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    bool result = FUN_0062cbb3(unit, upgrade, from, at, angle);
    if (result && !unit->mClass->mShootsHigh && !unit->mUpgrade->mField_219)
        result = !FUN_00637f5a(unit, target, &other, &x, &y);
    return result;
}

bool FUN_00631935(EEComplexUnit *unit, EEUnit *target, float distance)
{
    KEPT square = distance;
    float size = target->mClass->mInnerCollisionSphere;

    if (square < 0.0f)
        square = FUN_00633541(unit, target);
    if (target->mClass->mIsInSet9)
        size = 1.0f;
    KEPT own = unit->mClass->mInnerCollisionSphere;
    return FUN_00631501(square, own, size, DAT_00833ae0);
}

// Two of the classes only a building and the computer player's units go after
bool FUN_006319bc(EEUnit *unit, EEUnitClass *unitClass)
{
    bool result = EEUUGetIsUnitClassTargetable(unitClass);

    if (result && unit != NULL && (unitClass->mIndex == 0x5a || unitClass->mIndex == 0x1ff))
        result = unit->mClass->Slot54() || ((EEPlayer *)unit->mPlayer)->mComputerPlayer != NULL;
    return result;
}

bool EEUUGetIsUnitClassTargetable(EEUnitClass *unitClass)
{
    bool result = false;

    if (unitClass != NULL) {
        if (unitClass->mClassType == kClassProjectile || unitClass->mClassType == kClassBomb
            || unitClass->mClassType == kClassMissile || unitClass->mClassType == kClassTorpedo)
            return false;
        result = true;
        switch (unitClass->mIndex) {
        case 0xb6:
        case 0x104:
        case 0x148:
        case 0x16e:
        case 0x1dc:
        case 0x1dd:
        case 0x294:
            return false;
        }
    }
    return result;
}

bool FUN_00631a70(EEUnit *unit, EEPlayer *player)
{
    return unit->mLink != NULL && unit->mComplexUnit->IsHidden() && ((EEPlayer *)unit->mPlayer)->IsEnemy(player);
}

bool FUN_00631ab5(EEUnit *unit, EEPlayer *player)
{
    std::vector<U2DPoint<S32> > tiles;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result = false;

    if (map != NULL) {
        if (unit->mClass->mField_194 > 1) {
            FUN_00635629(unit, tiles);
            for (U32 i = 0, count = tiles.size(); i < count && !result; i++) {
                RTSTile *tile = map->FUN_0040dd00(tiles[i]);
                result = tile != NULL && tile->FUN_00404a8a(player);
            }
        } else {
            result = unit->mTile != NULL && unit->mTile->FUN_00404a8a(player);
        }
    }
    return result;
}

bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool isExact)
{
    std::vector<U2DPoint<S32> > tiles;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result = true;

    if (map != NULL && player->mUnknown466) {
        if (unit != NULL)
            result = unit->mComplexUnit == NULL || !unit->mComplexUnit->IsHidden()
                || !player->IsEnemy((EEPlayer *)unit->mPlayer);
        if (result) {
            result = false;
            if (unit->mClass->mField_194 <= 1 && unit->mClass->mClassType != kClassGate) {
                RTSTile *tile = map->FUN_0040dd00(U2DPoint<S32>(unit->mTileX, unit->mTileY));
                if (isExact == true)
                    result = tile != NULL && tile->FUN_0044e46e(player);
                else
                    result = tile != NULL && tile->FUN_0040f478(player->mPlayerNumber) > 1;
            } else {
                FUN_00635629(unit, tiles);
                if (isExact) {
                    for (U32 i = 0, count = tiles.size(); i < count && !result; i++) {
                        RTSTile *tile = map->FUN_004039ac(tiles[i]);
                        result = tile != NULL && tile->FUN_0044e46e(player);
                    }
                } else {
                    for (U32 i = 0, count = tiles.size(); i < count && !result; i++) {
                        RTSTile *tile = map->FUN_004039ac(tiles[i]);
                        result = tile != NULL && tile->FUN_0040f478(player->mPlayerNumber) > 1;
                    }
                }
            }
        }
    }
    return result;
}

void FUN_00633413(EEComplexUnit *unit, EEUnit *&target, GE3DPoint &location, EEUnit *other)
{
    EEUnitGoal *goal = unit->mUnknown1ec;
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    GE3DPoint at(0.0f, 0.0f, 0.0f);

#ifdef PORT                                     // nothing to aim at: where it is
    if (other == NULL
        && (goal == NULL || (goal->mKind == kGoalAttackUnit && ((EEUGAttackUnit *)goal)->mTargetUnit == NULL))) {
        unit->FUN_00616b0c(at);
        target = NULL;
        location = at;
        return;
    }
#endif
    if (other == NULL && (goal == NULL || goal->mKind != kGoalAttackUnit)) {
        goal->FUN_0060aaf0(at);
    } else {
        if (other == NULL)
            other = ((EEUGAttackUnit *)goal)->mTargetUnit;
        if (other->mComplexUnit != NULL && other->FUN_006178fb()->mModel != NULL) {
            point = other->FUN_006178fb()->mAttackPoint;
            KEPT scale = other->mComplexUnit->mModel.GetScale();
            point.SetX(point.GetX() * scale);
            point.SetY(point.GetY() * scale);
            point.SetZ(point.GetZ() * scale);
            if (!other->mComplexUnit->mUnknown340)
                point.SetZ(point.GetZ() * ((KEPT)other->mHitPoints / other->mUpgrade->mHitPoints));
            other->mComplexUnit->mModel.GetLocation().Apply(point, at);
        } else if (other->mTile != NULL) {
            at.SetToMiddle(other->GetTileX(), other->GetTileY());
            at.SetZ(other->mTile->mHeight);
        } else {
            other = NULL;
        }
    }
    target = other;
    location = at;
}

KEPT FUN_00633541(EEComplexUnit *unit, EEUnit *target, float x, float y)
{
    GE3DPoint to(0.0f, 0.0f, 0.0f);
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    EEUnit *other;

    unit->FUN_00616b0c(from);
    if (!unit->mClass->mField_3b0) {
        FUN_00633413(unit, other, to, target);
    } else {
        target->FUN_00616b0c(to);
    }
    if (x != DAT_0082c730)
        from.SetXY(x, y);
    from.SetZ(0.0f);
    to.SetZ(0.0f);
    return from.DistanceToSquared(to);
}

void FUN_006335d6(EEComplexUnit *unit, const GE3DPoint &target, GE3DPoint &location)
{
    const GETransformation &from = unit->mModel.GetLocation();
    GEVector way;
    {
        GEVector place(from.GetX(), from.GetY(), from.GetZ());
        way.SetX(place.GetX() - target.GetX());
        way.SetY(place.GetY() - target.GetY());
        way.SetZ(place.GetZ() - target.GetZ());
    }

    way.Normalize();
    KEPT range = unit->mUpgrade->mRange * 0.9f;
    GEVector part(way.GetX() * range, way.GetY() * range, way.GetZ() * range);
    location.SetX(target.GetX() + part.GetX());
    location.SetY(target.GetY() + part.GetY());
    location.SetZ(target.GetZ() + part.GetZ());
}

void FUN_0063366b(EEComplexUnit *unit, GE3DPoint &location)
{
    GEVector way(0.0f, 0.0f, 0.0f);
    EEUnitGoal *current = unit->mCurrentGoal;
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    GE3DPoint at(0.0f, 0.0f, 0.0f);
    EEUGCastCalamity *goal = dynamic_cast<EEUGCastCalamity *>(current);

    if (goal->mTargetUnit != NULL)
        goal->mTargetUnit->FUN_00616b0c(at);
    else
        EEWorld::DAT_00918300.GetMap()->FUN_0051200b(goal->mTileX, goal->mTileY, at);
    S32 technology = goal->mCalamityType;
    EETechTreeNode *node = ((EEPlayer *)unit->mPlayer)->mTechTree->FUN_004019a1(technology);
    if (node != NULL) {
        EECalamityClass *calamityClass = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
        unit->FUN_00616b0c(from);
        way.SetX(from.GetX() - at.GetX());
        way.SetY(from.GetY() - at.GetY());
        way.SetZ(from.GetZ() - at.GetZ());
        way.Normalize();
        KEPT range = (U32)calamityClass->mRange * 0.9f;
        from = GE3DPoint(way.GetX() * range, way.GetY() * range, way.GetZ() * range);
        location.SetX(at.GetX() + from.GetX());
        location.SetY(at.GetY() + from.GetY());
        location.SetZ(at.GetZ() + from.GetZ());
    }
}

EEComplexUnit *FUN_00630e9c(EEUnit *resource)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    EEComplexUnit *result = NULL;

    if (!UShutdownInProgress()) {
        FUN_00636734(resource, tiles);
        FUN_0063646b(tiles, units);
        FUN_0040cfc7(units, SHUFFLE_SEED());
        for (U32 i = 0; i < units.size() && result == NULL; i++) {
            EEComplexUnit *unit = units[i]->mComplexUnit;
            if (unit != NULL && unit->GetState() == kStateWaitForOpenPosition) {
                EEUnitGoal *goal = unit->mCurrentGoal;
                if (goal != NULL && goal->mKind == kGoalGather) {
                    EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);
                    if (gather != NULL && gather->mResourceTarget == resource)
                        result = unit;
                }
            }
        }
    }
    return result;
}

EEComplexUnit *FUN_0062fe01(EEUnit *unit)
{
    S32 least = -1;
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;
    EEComplexUnit *result = NULL;
    EEComplexUnit *other;
    S32 otherX;
    S32 otherY;
    EEUnitGoal *goal;
    EEUGAttackUnit *attack;
    EEUnit *previous = (EEUnit *)unit->mLink->mPrevious;
    EEUnit *next = (EEUnit *)unit->mLink->mNext;
    bool isFirst = AsHead(previous) != NULL || previous == NULL;
    bool isLast = next == NULL;

    while (!isFirst || !isLast) {
        if (!isFirst) {
            other = previous->mComplexUnit;
            if (other != NULL && other->mUnknown1c0 == NULL) {
                goal = other->mCurrentGoal;
                if (goal != NULL) {
                    attack = dynamic_cast<EEUGAttackUnit *>(goal);
                    EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);
                    if ((attack != NULL && attack->mTargetUnit->mComplexUnit == unit)
                        || (gather != NULL && gather->mResourceTarget == unit)) {
                        unit->FUN_0061680d(previous, &otherX, &otherY);
                        S32 distance = SQUARE(x - otherX) + SQUARE(y - otherY);
                        if (least == -1 || distance < least) {
                            result = other;
                            least = distance;
                        }
                    }
                }
            }
            previous = (EEUnit *)previous->mLink->mPrevious;
            isFirst = AsHead(previous) != NULL || previous == NULL;
        }
        if (!isLast) {
            other = next->mComplexUnit;
            if (other != NULL && other->mUnknown1c0 == NULL) {
                goal = other->mCurrentGoal;
                if (goal != NULL) {
                    attack = dynamic_cast<EEUGAttackUnit *>(goal);
                    EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);
                    if ((attack != NULL && attack->mTargetUnit->mComplexUnit == unit)
                        || (gather != NULL && gather->mResourceTarget == unit)) {
                        unit->FUN_0061680d(next, &otherX, &otherY);
                        S32 distance = SQUARE(x - otherX) + SQUARE(y - otherY);
                        if (least == -1 || distance < least) {
                            result = other;
                            least = distance;
                        }
                    }
                }
            }
            next = (EEUnit *)next->mLink->mNext;
            isLast = next == NULL;
        }
    }
    return result;
}

// All units are in a list from west to east: it goes both ways from this one
bool FUN_0062f730(EEComplexUnit *unit)
{
    bool result = false;
    EEComplexUnit *previousUnit = NULL;
    EEComplexUnit *nextUnit = NULL;
    S32 otherX;
    S32 otherY;

    if (unit->mUnknown2ac <= 0) {
        S32 x = unit->mTileX;
        S32 y = unit->mTileY;
        EEPlayer *player = unit->GetPlayer();
        float sight = unit->mUpgrade->mLineOfSight;
        float wide = SQUARE(sight + 4.0f);
        S32 unused = URound(sight);
        float square = SQUARE(sight);
        bool isFirst = false;
        bool isLast = false;
        EEUnit *previous = (EEUnit *)unit->mLink->mPrevious;
        if (previous != NULL)
            previousUnit = previous->mComplexUnit;
        EEUnit *next = (EEUnit *)unit->mLink->mNext;
        if (next != NULL)
            nextUnit = next->mComplexUnit;

        while (!isFirst || !isLast) {
            if (!isFirst) {
                if (AsHead(previous) != NULL || (KEPT)SQUARE(x - previous->mTileX) > wide) {
                    isFirst = true;
                } else {
                    EEPlayer *other = (EEPlayer *)previous->mPlayer;
                    if (other != player && player->mIsEnemy[other->mPlayerNumber] != 0 && other->mPlayerNumber != 0
                        && EEUUGetIsUnitClassTargetable(previous->mClass) && previous->mHitPoints > 1
                        && FUN_00631b64(previousUnit, unit->GetPlayer(), true)) {
                        unit->FUN_0061680d(previous, &otherX, &otherY);
                        if ((KEPT)(SQUARE(y - otherY) + SQUARE(x - otherX)) <= square) {
                            isFirst = true;
                            isLast = true;
                            result = true;
                            continue;
                        }
                    }
                    previous = (EEUnit *)previous->mLink->mPrevious;
                }
            }
            if (!isLast) {
                if (next == NULL || (KEPT)SQUARE(next->mTileX - x) > wide) {
                    isLast = true;
                } else {
                    EEPlayer *other = (EEPlayer *)next->mPlayer;
                    if (other != player && player->mIsEnemy[other->mPlayerNumber] != 0 && other->mPlayerNumber != 0
                        && EEUUGetIsUnitClassTargetable(next->mClass) && next->mHitPoints > 1
                        && FUN_00631b64(nextUnit, unit->GetPlayer(), true)) {
                        unit->FUN_0061680d(next, &otherX, &otherY);
                        if ((KEPT)(SQUARE(y - otherY) + SQUARE(x - otherX)) <= square) {
                            isFirst = true;
                            isLast = true;
                            result = true;
                            continue;
                        }
                    }
                    next = (EEUnit *)next->mLink->mNext;
                }
            }
        }
    }
    return result;
}

KEPT FUN_0062d460(const GE3DPoint &to, const GE3DPoint &from)
{
    GETransformation upright;
    GEVector north(0.0f, 1.0f, 0.0f);
    GEVector start(0.0f, 0.0f, 0.0f);
    GEVector way(to.GetX() - from.GetX(), to.GetY() - from.GetY(), 0.0f);

    way.Normalize();
    upright.Apply(north, start);
    start.SetZ(0.0f);
    start.Normalize();
    KEPT cosine = start.DotProduct(way);
    if (cosine > 1.0f)
        cosine = 1.0f;
    else if (cosine < -1.0f)
        cosine = -1.0f;
    return UMAbs(UMArcCos(cosine));
}

EEUnit *FUN_0062ebd2(EEComplexUnit *unit)
{
    return FUN_0062ebee(unit, unit->GetTileX(), unit->GetTileY(), 1.0f);
}

// Only units that can fight look, and only where the regions around have
// somebody of another player
EEUnit *FUN_0062ebee(EEComplexUnit *unit, S32 x, S32 y, float factor)
{
    U2DRectangle<S32> area;
    EEUnit *result = NULL;
    KEPT theRange = unit->mUpgrade->mRange;
    KEPT range = theRange * factor;
    float sight = unit->mUpgrade->mLineOfSight;
    EEInfluenceTable *influence = EEWorld::DAT_00918300.GetInfluence();
    U32 player = unit->mPlayer->mPlayerNumber;
    S32 distance = range > sight ? UMCeil(range) : UMCeil(sight);

    area.SetTop(y - distance);
    area.SetBottom(distance + y);
    area.SetLeft(x - distance);
    area.SetRight(distance + x);
#ifdef PORT
    if ((unit->mUpgrade->mAttack != 0.0f || unit->mClass->mClassType == kClassPriestTower)
        && influence->FUN_0063dad6(player, area) > 0)
        result = FUN_0062e99d(unit, area, x, y, factor);
#else
    if (unit->mUpgrade->mAttack != 0.0f && influence->FUN_0063dad6(player, area) > 0)
        result = FUN_0062e99d(unit, area, x, y, factor);
#endif
    return result;
}

void FUN_0063133a(EEComplexUnit *unit, std::vector<EEComplexUnit *> &units)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    std::vector<EEComplexUnit *> found;

    units.clear();
    location.SetX(unit->mModel.GetLocation().GetX());
    location.SetY(unit->mModel.GetLocation().GetY());
    location.SetZ(unit->mModel.GetLocation().GetZ());
    FUN_00635f39(location, unit->mUpgrade->mLineOfSight, found);
    U32 count = found.size();
    units.reserve(count);
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *other = found[i];
        if (other->mHitPoints > 0 && unit->GetPlayer()->IsEnemy(other->GetPlayer()))
            units.push_back(other);
    }
}
