#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Whether a wall is in the way of a shot (UnitFunctions.h): from tile to tile
// between the two, FUN_00637c09 looks at what stands on each.
#include "UnitFunctions.h"
#include "../lle/GEModel.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "ModelPoints.h"

#include <vector>

// Any wall counts, however high
bool FUN_00637d65(S32 fromX, S32 fromY, S32 toX, S32 toY, EEUnit **between, S32 *x, S32 *y)
{
    std::vector<U2DPoint<S32> > tiles;
    RTSTile *from = EEWorld::DAT_00918300.GetMap()->GetTile(fromX, fromY);
    RTSTile *to = EEWorld::DAT_00918300.GetMap()->GetTile(toX, toY);
    S32 lastX = 0;
    S32 lastY = 0;
    bool result = false;

    if (from != NULL && to != NULL) {
        FUN_0063379d(fromX, fromY, toX, toY, tiles, false, true);
        lastX = fromX;
        lastY = fromY;
        float height = from->mHeight;

        for (U32 i = 0; i < tiles.size() && !result; i++) {
            S32 nextX = tiles[i].GetX();
            S32 nextY = tiles.begin()[i].GetY();
            S32 dx = nextX - lastX;
            S32 dy = nextY - lastY;

            // between two tiles that only meet at a corner both others have to have one
            if (UMAbs(dx) == 1 && UMAbs(dy) == 1 && FUN_00637c09(nextX, lastY, height, between, true)
                && FUN_00637c09(lastX, nextY, height, between, true)) {
                result = true;
                lastX = nextX;
            } else {
                result = FUN_00637c09(nextX, nextY, height, between, true);
                lastX = nextX;
                lastY = nextY;
            }
        }
        if (!result) {
            S32 dx = toX - lastX;
            S32 dy = toY - lastY;

            if (UMAbs(dx) == 1 && UMAbs(dy) == 1 && FUN_00637c09(toX, lastY, height, between, true)
                && FUN_00637c09(lastX, toY, height, between, true)) {
                lastX = toX;
                result = true;
            }
        }
    }
    *x = lastX;
    *y = lastY;
    return result;
}

// Only walls that are higher than the line from the weapon to the target's top;
// for aircraft any wall
bool FUN_00637f5a(EEComplexUnit *unit, EEUnit *target, EEUnit **between, S32 *x, S32 *y)
{
    std::vector<U2DPoint<S32> > tiles;
    GE3DPoint muzzle;
    bool result = false;
    S32 fromX = unit->mTileX;
    S32 fromY = unit->mTileY;
    S32 toX = target->mTileX;
    S32 toY = target->mTileY;
    float step = 0.0f;
    S32 lastX = 0;
    S32 lastY = 0;
    bool isAircraft = unit->mClass->mField_3b0;

    if (!unit->mClass->mIsInSet86 && UMAbs(fromX - toX) + UMAbs(fromY - toY) > 1 && target->mHitPoints > 0) {
        float start = unit->mComplexUnit->mModel.GetLocation().GetZ();

        if (!isAircraft) {
            GETransformation transformation = unit->mComplexUnit->mModel.GetLocation();
            float scale = unit->mComplexUnit->mModel.GetScale();
            EEGraphicObject *graphic = unit->FUN_006178fb();
            EEComplexUnit *complexUnit = unit->mComplexUnit;
            ModelPoints_00570597 *points = graphic->mWeaponMounts[complexUnit->mAnimation];
            U32 frame = complexUnit->mModel.GetFrame();
            U32 weapon = complexUnit->mUnknown2e8;

            points->FUN_004daa16(transformation, scale);
            if (graphic->FUN_0040dd91() > 0) {
                GETransformation turn(false);
                U32 turret;

                turn.MakeIdentity();
                if (graphic->FUN_004d2979(points->GetPoint(weapon)->GetModel(), turret) == keseOK)
                    turn.SetOrientationYPR(complexUnit->GetTurretAngle(turret), 0.0f, 0.0f);
                points->GetPoint(weapon)->FUN_004d4f4b(frame, transformation, turn, muzzle);
            } else if (points != NULL && points->mPoints.size() > weapon) {
                points->GetConstPoint(weapon)->FUN_004d4ec4(frame, transformation, muzzle);
            } else {
                muzzle = graphic->mModels[unit->mComplexUnit->mAnimation]->GetBoundingBox(frame).GetTopRightBack();
                muzzle.SetZ(muzzle.GetZ() * 0.5f);
                unit->mComplexUnit->mModel.GetLocation().Apply(muzzle, muzzle);
            }
            if (points != NULL)
                start = muzzle.GetZ();
        }
        FUN_0063379d(fromX, fromY, toX, toY, tiles, false, true);
        if (!isAircraft && target->mComplexUnit != NULL) {
            U32 frame = target->mComplexUnit->mModel.GetFrame();
            U32 animation = target->mComplexUnit->mAnimation;
            const GE3DPoint &top = target->FUN_006178fb()->mModels[animation]->GetBoundingBox(frame).GetTopRightBack();
            float tall = top.GetZ();
            float height = target->mUpgrade->GetField_e8() * tall;
            EEComplexUnit *other = target->mComplexUnit;
            if (!other->mUnknown340)
                height *= (float)other->mHitPoints / (float)other->mUpgrade->mHitPoints;
            height += other->mModel.GetLocation().GetZ();
            step = tiles.size() > 0 ? (height - start) / (tiles.size() + 1) : 0.0f;
        }
        lastX = fromX;
        lastY = fromY;
        float height = start;

        for (U32 i = 0; i < tiles.size() && !result; i++) {
            S32 nextX = tiles[i].GetX();
            S32 nextY = tiles[i].GetY();

            if (!isAircraft)
                height = (i + 1) * step + start;
            S32 dx = nextX - lastX;
            S32 dy = nextY - lastY;
            if (UMAbs(dx) == 1 && UMAbs(dy) == 1
                && FUN_00637c09(nextX, lastY, height - step * 0.5f, between, isAircraft)
                && FUN_00637c09(lastX, nextY, height - step * 0.5f, between, isAircraft)) {
                result = true;
                lastX = nextX;
            } else {
                result = FUN_00637c09(nextX, nextY, height, between, isAircraft);
                lastX = nextX;
                lastY = nextY;
            }
        }
        if (!result) {
            S32 dx = toX - lastX;
            S32 dy = toY - lastY;

            if (UMAbs(dx) == 1 && UMAbs(dy) == 1
                && FUN_00637c09(toX, lastY, height, between, isAircraft) && FUN_00637c09(lastX, toY, height, between, isAircraft)) {
                result = true;
                lastX = toX;
            }
        }
    }
    *x = lastX;
    *y = lastY;
    return result;
}
