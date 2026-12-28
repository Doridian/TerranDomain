#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAEMoraleFromBuildings.h"

#include "EEComplexUnit.h"
#include "EEGameVariant.h"
#include "EEWorld.h"
#include "UnitsInArea.h"
#include "../common/NoItems.h"

// inline calls whose results nobody uses: each brings the limit nearer from which on the compiler calls
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

const U32 kHouse = 37;                  // its class in dbobjects

EEAEMoraleFromBuildings::EEAEMoraleFromBuildings(EEAreaEffectTemplate *areaEffect)
    : EEAEMorale(areaEffect), mCount(0)
{
    S32 most = areaEffect->mField_88;
    most += EEWorld::DAT_00918300.FUN_005be772()->GetField_c8();
    mMost = most;
    mIsToCount = true;
}

S32 EEAEMoraleFromBuildings::FUN_006640b3()
{
    return EE_MIN(mCount, mMost);
}

void EEAEMoraleFromBuildings::Slot3c()
{
    mIsToCount = true;
}

void EEAEMoraleFromBuildings::Slot44(S32 height)
{
    std::vector<EEComplexUnit *> houses;
    GE2DPoint location;
    location = mLocation;
    U2DPoint<S32> tile;
    tile.SetXY((S32)location.GetX(), (S32)location.GetY());
    S32 shape = mTemplate->mShape;
    U2DRectangle<S32> area;
    S32 reach = URound(FUN_0066497b());

    if (mIsToCount) {
        S32 count;
        float partX = location.GetX() - tile.GetX();
        float partY = location.GetY() - tile.GetY();

        // the middle of an even number of tiles is between two
        if (partX > 0.25f && partX < 0.75f && partY > 0.25f && partY < 0.75f) {
            area.SetTopLeft(U2DPoint<S32>(tile.GetX() - reach, tile.GetY() - reach));
            area.SetBottomRight(U2DPoint<S32>(tile.GetX() + reach, tile.GetY() + reach));
        } else {
            area.SetTopLeft(U2DPoint<S32>(tile.GetX() - reach, tile.GetY() - reach));
            area.SetBottomRight(U2DPoint<S32>(tile.GetX() + reach - 1, tile.GetY() + reach - 1));
        }
        if (shape == 1) {
            count = FUN_00488b73(area, houses, HousesInSquare(area, EEWorld::DAT_00918300.GetPlayer(mPlayer)), true);
        } else {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPlayer);
            float radius = FUN_0066497b();
            radius *= radius;
            count = FUN_00488b73(area, houses, HousesInCircle(tile, player, radius), true);
        }
        mCount = EE_MAX(0, EE_MIN(mMost, count));
        mIsToCount = false;
    }
}

bool HousesInSquare::FUN_0066453f(EEComplexUnit *unit) const
{
    return unit->mPlayer == (RTSPlayer *)mPlayer && unit->mClass->mIndex == kHouse && unit->mHitPoints > 0
        && unit->mUnknown340 && FUN_0066457a(unit);
}

bool HousesInSquare::FUN_0066457a(EEComplexUnit *unit) const
{
    S32 x = unit->mTileX;
    S32 y = unit->mTileY;
    S32 size = unit->mClass->mField_194;
    S32 lastX = x + size - 1;
    S32 lastY = y + size - 1;

    SPEND4(kNoItems);
    if (mArea.GetLeft() <= lastX && mArea.GetRight() >= x && mArea.GetTop() <= lastY && mArea.GetBottom() >= y)
        return true;
    return false;
}

bool HousesInCircle::FUN_00664753(EEComplexUnit *unit) const
{
    return unit->mPlayer == (RTSPlayer *)mPlayer && unit->mClass->mIndex == kHouse && unit->mHitPoints > 0
        && unit->mUnknown340 && FUN_0066478e(unit);
}

bool HousesInCircle::FUN_0066478e(EEComplexUnit *unit) const
{
    U2DPoint<S32> tile = unit->GetTilePoint();

    if (mCenter.FUN_0041210d(tile) <= mRadiusSquared)
        return true;
    return false;
}
