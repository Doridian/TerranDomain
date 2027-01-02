#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Some of the functions of UnitFunctions.h.
#include "UnitFunctions.h"
#include "../lle/GERectangle.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/GEViewport.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMath.h"
#include "../lle/UMathTables.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUnitClass.h"
#include "RTSTile.h"
#include "MinMax.h"
#include "EmpireEarth.h"
#include "EEWorld.h"
#include "EEMap.h"
#include "EEUnitClassUpgrade.h"
#include "UnitClassRows.h"
#include "UnitsInArea.h"

// the rows of dbobjects for what stands there until a building's own model is loaded (our names)
const U32 kSiteMiddle = 306;
const U32 kSiteLarge = 307;
const U32 kSiteSmall = 310;
const U32 kSiteLargest = 360;
const U32 kSiteAirport = 717;
#ifdef PORT
const U32 kSiteRoboticFarm = 827;
#endif

const float kLeastReach = 0.1f;

// how a sound's place becomes its volume and side (our names)
const float kMiddle = 0.25f;                        // half of the screen's width is 1: so far a sound stays in the middle
const float kFadeOutside = 0.25f;                   // how far outside of the picture one can be heard
const float kHeardBehind = 4.0f;                    // and how far behind the camera
static const float kPanSlope = 1.0f / (1.0f - kMiddle);
static const float kOutsideSlope = 1.0f / kFadeOutside;
static const float kBehindSlope = 1.0f / kHeardBehind;

// Whether a unit is within a distance of a place (our name)
struct IsNearPlace {
    IsNearPlace(const GE3DPoint &center, float radius)
    {
        mCenter = GE2DPoint(center.GetX(), center.GetY());
        mRadiusSquared = radius * radius;
    }
    bool operator()(EEComplexUnit *unit) const
    {
        GE2DPoint location(unit->GetX(), unit->GetY());
        return location.DistanceToSquared(mCenter) <= mRadiusSquared;
    }

    GE2DPoint mCenter;
    float mRadiusSquared;                                       // 8
};

bool FUN_0062a829(EEUnit *, EEComplexUnit *unit)
{
    EEUnitClass *unitClass = unit->mClass;

    if (unit->mHitPoints <= 0)
        return false;
    switch ((U32)unitClass->mClassType) {
    case kClassResource:
        if (unitClass->mSpeed == 0.0f)
            return false;
        break;
    case kClassAmbient:
    case kClassBuilding:
    case kClassAirplane:
    case kClassProjectile:
    case kClassSubmergedNaval:
    case kClassBomb:
    case kClassMissile:
    case kClassBuilding19:
    case kClassTorpedo:
    case kClassMiningBuilding:
    case kClassGate:
    case kClassFortress:
        return false;
    }
    return true;
}

KEPT FUN_006309d0(EEComplexUnit *unit, EEComplexUnit *other)
{
    GE3DPoint place = unit->GetLocation().GetPosition();
    GE3DPoint othersPlace = other->GetLocation().GetPosition();
    GE2DPoint location = place.Get2DPoint();
    return location.DistanceToSquared(othersPlace.Get2DPoint());
}

void FUN_00630de5(bool isPastWalls, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles, bool isAdding)
{
    FUN_00630c57(isPastWalls, x, y, size, size, tiles, isAdding);
}

// Its radius to the front and back, and down to a tenth of that at its sides
KEPT FUN_00632d7b(EEComplexUnit *unit, EEComplexUnit *other)
{
    GEVector north(0.0f, 1.0f, 0.0f);
    GEVector front(0.0f, 0.0f, 0.0f);
    float otherX = other->mModel.GetLocation().GetElement(0, 3);
    float x = unit->mModel.GetLocation().GetElement(0, 3);
    float otherY = other->mModel.GetLocation().GetElement(1, 3);
    float y = unit->mModel.GetLocation().GetElement(1, 3);

    unit->GetLocation().Apply(north, front);
    float yaw = UMArcTan2(-front.GetX(), front.GetY());
    KEPT way = UMArcTan2(otherX - x, -(otherY - y));
    KEPT angle = UMAbs(yaw - way);
    if (angle > PI)
        angle = 2.0f * PI - angle;
    if (angle > PI / 2.0f) {
        KEPT other = PI;
        other -= angle;
        angle = other;
    }
    KEPT share = 1.0f - angle * (2.0f / PI);
    if (share <= kLeastReach)
        share = kLeastReach;
    KEPT reach = unit->mClass->mInnerCollisionSphere;
    reach *= share;
    return reach;
}

U32 FUN_006332f2(EEPlayer *player)
{
    EEUnit *unit = NULL;
    U32 id = (U32)-1;

    if (player->mPredictedSelection->FUN_0055d82a() != 0)
        unit = player->mPredictedSelection->FUN_0055d81b(0);
    if (player->mUnknown9dc != NULL)
        unit = player->mUnknown9dc;
    if (unit != NULL)
        id = unit->GetUnitID();
    return id;
}

S32 FUN_00635f39(const GE3DPoint &center, float radius, std::vector<EEComplexUnit *> &units)
{
    IsNearPlace isNear(center, radius);
    U2DRectangle<S32> area;

    units.clear();
    area.SetTopLeft(U2DPoint<S32>(UMFloor(center.GetX() - radius), UMFloor(center.GetY() - radius)));
    area.SetBottomRight(U2DPoint<S32>(UMCeil(center.GetX() + radius), UMCeil(center.GetY() + radius)));
    return FUN_00488b73(area, units, isNear, true);
}

S32 FUN_0063617e(const GERectangle &area, std::vector<EEComplexUnit *> &units)
{
    std::vector<U2DPoint<S32> > tiles;
    S32 right = UMFloor(area.GetRight());
    S32 bottom = UMFloor(area.GetBottom());
    S32 left = UMFloor(area.GetLeft());
    S32 top = UMFloor(area.GetTop());

    tiles.reserve((right - left) * (bottom - top));
    for (S32 x = left; x <= right; x++)
        for (S32 y = top; y <= bottom; y++)
            tiles.push_back(U2DPoint<S32>(x, y));
    return FUN_00635861(tiles, units);
}

KEPT FUN_0062d563(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    KEPT y = (KEPT)to.GetY() - (KEPT)from.GetY();
    KEPT x = -((KEPT)to.GetX() - (KEPT)from.GetX());

    return UMArcTan2(x, y);
}

void FUN_0062c8a6(std::vector<EEComplexUnit *> &units, GERectangle &bounds, S32 which)
{
    GE2DPoint tile(0.0f, 0.0f);

    if (units.size() > 0) {
        EEComplexUnit *first = units[0];

        tile.SetX((KEPT)first->mTileX);
        tile.SetY((KEPT)first->mTileY);
        bounds.SetLeft(tile.GetX());
        bounds.SetRight(tile.GetX());
        bounds.SetBottom(tile.GetY());
        bounds.SetTop(tile.GetY());
        for (U32 i = 1; i < units.size(); i++) {
            EEComplexUnit *unit = units[i];

            bool isOne = true;

            switch (which) {
            case 1:
                isOne = !unit->mClass->mCanEnter[1];
                break;
            case 2:
                isOne = unit->mClass->mCanEnter[1];
                break;
            }
            if (isOne) {
                tile.SetX((KEPT)unit->mTileX);
                tile.SetY((KEPT)unit->mTileY);
                bounds.Extend(tile);
            }
        }
    }
}

void FUN_0062ecd1(float volume, const GE3DPoint &location, float *loudness, float *pan, float *pitch, float)
{
    GE3DPoint camera(0.0f, 0.0f, 0.0f);
    GE3DPoint onScreen(0.0f, 0.0f, 0.0f);
    float limit = DAT_00919470.GetYClippingPlane();
    float loud = 1.0f;
    KEPT loudAbove = 1.0f;
    float side = 0.0f;
    float depth;
    S32 tileY = UMFloor(location.GetY());
    S32 tileX = UMFloor(location.GetX());
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(tileX, tileY);

    if (tile != NULL && tile->FUN_0044e46e(EEWorld::DAT_00918300.GetOwnPlayer())) {
        FUN_0053c193(location, onScreen, depth);

        KEPT x = depth < 0.0f ? -onScreen.GetX() : onScreen.GetX();

        if (x < -kMiddle)
            side = -((-x - kMiddle) * kPanSlope);
        else if (x > kMiddle)
            side = (x - kMiddle) * kPanSlope;
        camera.SetX(EEWorld::DAT_00918300.mUnknown1c.GetX());
        camera.SetY(EEWorld::DAT_00918300.mUnknown1c.GetY());
        camera.SetZ(EEWorld::DAT_00918300.mUnknown1c.GetZ());
        if (camera.DistanceToSquared(location) > 25.0f) {
            KEPT screenX = onScreen.GetX();
            KEPT y = onScreen.GetY();
            if (screenX < -1.0f)
                loud = 1.0f - (-screenX - 1.0f) * kOutsideSlope;
            else if (screenX > 1.0f)
                loud = 1.0f - (screenX - 1.0f) * kOutsideSlope;
            if (y < -limit)
                loudAbove = 1.0f - (-y - limit) * kOutsideSlope;
            else if (y > DAT_00919470.GetYClippingPlane())
                loudAbove = 1.0f - (y - limit) * kOutsideSlope;
            if (loudAbove < loud)
                loud = loudAbove;
        }
        if (depth < 0.0f) {
            KEPT behind = -depth;

            loudAbove = behind > kHeardBehind ? 0.0f : 1.0f - behind * kBehindSlope;
        } else if (depth >= 27.0f) {
            loudAbove = (35.0f - depth) * 0.125f;
        }
        if (loudAbove < loud)
            loud = loudAbove;
        *pitch = 1.0f;
        *pan = EE_MAX(EE_MIN(side, 1.0f), -1.0f);
        loud = EE_MAX(EE_MIN(loud, 1.0f), 0.0f);
        *loudness = loud * volume;
    } else {
        *pitch = 1.0f;
        *pan = 0.0f;
        *loudness = 0.0f;
    }
}

// By how much ground it takes; an airport has its own
EEGraphicObject *FUN_0062c5c3(EEPlayer *player, EEUnitClass *unitClass)
{
#ifdef PORT
    if (unitClass->mIndex == kRoboticFarm)
        return EEUnitClass::DAT_009418a0[kSiteRoboticFarm]->mGraphic;
#endif
    if (unitClass->mIndex != kAirport) {
        switch (unitClass->mField_194) {
        case 3:
        case 4:
            return player->mUpgrades[kSiteLarge]->mGraphic;
        default:
            return player->mUpgrades[kSiteLargest]->mGraphic;
        case 2:
            return player->mUpgrades[kSiteMiddle]->mGraphic;
        case 1:
            return player->mUpgrades[kSiteSmall]->mGraphic;
        }
    }
    return player->mUpgrades[kSiteAirport]->mGraphic;
}
