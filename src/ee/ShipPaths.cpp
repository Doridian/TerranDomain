#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// How ships' paths are smoothed (UnitFunctions.h).
#include "UnitFunctions.h"
#include "../lle/GE3DPoint.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "RTSRegionTable.h"
#include "../common/Fixes.h"

const S32 kFirstPoints = 4;                             // of a path, which stay (our name)
const S32 kMostLeftOut = 3;                             // one after another (our name)

typedef RTSRegionTable<EEComplexUnit *> UnitRegions;    // (our name)

static inline bool IsEmpty(RTSRegion<EEComplexUnit *> *region)
{
    return region->mUnits.size() == 0;
}

// Leaves out points where the water is empty and the ship can stand on each tile
// to there and on those left and right of it, but at most three in a row. A ship
// that attacks keeps all that it goes before it's in range.
void FUN_006291a0(EEUnit *unit, std::vector<GE3DPoint> *path, bool isSmoothed)
{
    std::vector<GE3DPoint> kept;
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> here(0, 0);
    U2DPoint<S32> from(0, 0);
    U2DPoint<S32> region(0, 0);
    U2DPoint<S32> tile(0, 0);
    S32 leftOut = 0;
    S32 count = path->size();
    bool isLeavingOut = false;

    if (!isSmoothed)
        return;
    kept.reserve(path->size());
    if (count > 0) {
        UnitRegions *regions = EEWorld::DAT_00918300.GetMap()->mUnitRegions;

        kept.push_back(path->begin()[0]);
        S32 lastY = UMFloor(path->begin()[0].GetY());
        S32 lastX = UMFloor(path->begin()[0].GetX());

#ifdef PORT
        if (IsFixed(kFixShipsWaysBeginAtTheShip))
            tile.SetXY(lastX, lastY);
#endif
        for (S32 i = 1; i < count - 1; i++) {
            EEComplexUnit *ship = (EEComplexUnit *)unit;
            bool isKept = true;

            if (i > kFirstPoints && leftOut <= kMostLeftOut
                && (ship->mCurrentGoal == NULL || ship->mCurrentGoal->mKind != kGoalAttackUnit
                    || !((KEPT)count - ship->mUpgrade->mRange > (KEPT)i))) {
                S32 y = UMFloor((path->begin() + i)->GetY());
                S32 x = UMFloor((path->begin() + i)->GetX());
                RTSRegion<EEComplexUnit *> *units;

                tile.SetXY(x, y);
                region = regions->GetRegion(x, y);
                units = regions->FUN_00414c3e(region);
                if ((units == NULL || IsEmpty(units))
                    && (units = regions->FUN_00414c3e(regions->GetRegion(x - 2, y - 2))) != NULL && IsEmpty(units)
                    && (units = regions->FUN_00414c3e(regions->GetRegion(x + 2, y - 2))) != NULL && IsEmpty(units)
                    && (units = regions->FUN_00414c3e(regions->GetRegion(x + 2, y + 2))) != NULL && IsEmpty(units)
                    && (units = regions->FUN_00414c3e(regions->GetRegion(x - 2, y + 2))) != NULL && IsEmpty(units)) {
                    isKept = false;
                    if (isLeavingOut || (x != lastX && y != lastY)) {
                        S32 direction;

                        tiles.clear();
                        if (isLeavingOut)
                            FUN_0063379d(lastX, lastY, x, y, tiles, false, true);
                        from.SetXY(lastX, lastY);
                        S32 between = tiles.size();
                        for (S32 j = 1; j < between && !isKept; j++) {
                            here = tiles[j];
                            isKept = !FUN_0062c7c8(here, ship);
                            if (!isKept) {
                                direction = FUN_0062f451(from.GetX(), from.GetY(), here.GetX(), here.GetY());
                                FUN_00632f42(from, here, FUN_00637ab9(direction, 1, true), 1);
                                isKept = !FUN_0062c7c8(here, ship);
                                if (!isKept) {
                                    FUN_00632f42(from, here, FUN_00637ab9(direction, 1, false), 1);
                                    isKept = !FUN_0062c7c8(here, ship);
                                }
                            }
                        }
                        if (!isKept) {
                            direction = FUN_0062f451(from.GetX(), from.GetY(), x, y);
                            FUN_00632f42(from, here, FUN_00637ab9(direction, 1, true), 1);
                            isKept = !FUN_0062c7c8(here, ship);
                            if (!isKept) {
                                FUN_00632f42(from, here, FUN_00637ab9(direction, 1, false), 1);
                                isKept = !FUN_0062c7c8(here, ship);
                            }
                        }
                    }
                }
            }
            if (isKept) {
                kept.push_back(*(path->begin() + i));
                leftOut = 0;
                isLeavingOut = false;
                // of the last that was looked at, 0, 0 after the first few
                lastX = tile.GetX();
                lastY = tile.GetY();
            } else {
                leftOut++;
                isLeavingOut = true;
            }
        }
        if (count > 1)
            kept.push_back(path->back());
    }
    *path = kept;
}
