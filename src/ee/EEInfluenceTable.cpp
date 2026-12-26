#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEInfluenceTable.h"

#include "EEPlayer.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"

// costs the compiler's inline budget, as something in the original does: no code
#define TEN_SIZES(items) (items).size(), (items).size(), (items).size(), (items).size(), (items).size(), \
    (items).size(), (items).size(), (items).size(), (items).size(), (items).size()

EEInfluenceTable::EEInfluenceTable(RTSMap *map, U32 playerCount) : RTSRegionTable<std::pair<U32, S32> >(map, 9)
{
    mUnknown18 = playerCount;
    FUN_004a02dc();
}

EEInfluenceTable::~EEInfluenceTable()
{
}

void EEInfluenceTable::FUN_004a02dc()
{
    for (S32 x = mWidth - 1; x >= 0; x--) {
        for (S32 y = mHeight - 1; y >= 0; y--) {
            RTSRegion<std::pair<U32, S32> > *region;
            for (U32 i = 0; i < mUnknown18; i++) {
                std::pair<U32, S32> power(i, 0);
                region = GetUnits(x, y);
                if (region != NULL)
                    region->mUnits.push_back(power);
            }
            std::pair<U32, S32> power(mUnknown18, 0);
            region = GetUnits(x, y);
            if (region != NULL)
                region->mUnits.push_back(power);
        }
    }
}

S32 EEInfluenceTable::FUN_004a0389(U32 player, const U2DRectangle<S32> &regions)
{
    S32 sum = 0;
    mRegions->mUnits.size(), mRegions->mUnits.size(), mRegions->mUnits.size(), mRegions->mUnits.size(), mRegions->mUnits.size(), mRegions->mUnits.size(), mRegions->mUnits.size(), mRegions->mUnits.size();
    for (S32 x = regions.GetTopLeft().GetX(); x <= regions.GetBottomRight().GetX(); x++)
        for (S32 y = regions.GetTop(); y <= regions.GetBottom(); y++)
            sum += FUN_0048082c(player, x, y);
    return sum;
}

S32 EEInfluenceTable::FUN_004a03fa(U32 player, const U2DRectangle<S32> &regions)
{
    S32 sum = 0;
    S32 right = regions.GetBottomRight().GetX();
    S32 bottom = regions.GetBottomRight().GetY();
    for (S32 x = regions.GetTopLeft().GetX() > 0 ? regions.GetTopLeft().GetX() : 0; x <= right; x++)
        for (S32 y = regions.GetTopLeft().GetY() > 0 ? regions.GetTopLeft().GetY() : 0; y <= bottom; y++)
            sum += FUN_004a0869(player, x, y);
    return sum;
}

void EEInfluenceTable::FUN_004a04fd(EEUnit *unit, S32 x, S32 y)
{
    S32 power = unit->mClass->mField_370;
    U32 regionX = x / mTilesPerRegion;
    U32 regionY = y / mTilesPerRegion;
    RTSRegion<std::pair<U32, S32> > *region = GetUnits(regionX, regionY);
    if (region != NULL) {
        region->mUnits[unit->GetPlayer()->GetPlayerNumber()].second += power;
        region->mUnits[mUnknown18].second += power;
    }
}

void EEInfluenceTable::FUN_004a056b(EEUnit *unit, S32 x, S32 y)
{
    U32 regionX = x / mTilesPerRegion;
    U32 regionY = y / mTilesPerRegion;
    RTSRegion<std::pair<U32, S32> > *region = GetUnits(regionX, regionY);
    if (region != NULL) {
        std::pair<U32, S32> *power = &region->mUnits[unit->GetPlayer()->GetPlayerNumber()];
        power->second -= unit->mClass->mField_370;
        if (power->second < 0)
            power->second = 0;
        power = &region->mUnits[mUnknown18];
        power->second -= unit->mClass->mField_370;
        if (power->second < 0)
            power->second = 0;
    }
}

S32 EEInfluenceTable::FUN_004a05e4(U32 player, const U2DPoint<S32> &region, bool withNature)
{
    EEPlayer *own = EEWorld::DAT_00918300.GetPlayer(player);
    RTSRegion<std::pair<U32, S32> > *found = FUN_00414c3e(region);
    S32 sum = 0;
    if (own != NULL && found != NULL) {
        for (U32 i = withNature ? 0 : 1; i < mUnknown18; i++) {
            EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);
            if (other != own && own->mIsEnemy[other->GetPlayerNumber()] != 0)
                sum += found->mUnits[i].second;
        }
    }
    return sum;
}

S32 EEInfluenceTable::FUN_004a0651(U32 player, const U2DRectangle<S32> &regions, bool withNature)
{
    EEPlayer *own = EEWorld::DAT_00918300.GetPlayer(player);
    S32 right = regions.GetBottomRight().GetX();
    S32 bottom = regions.GetBottomRight().GetY();
    S32 sum = 0;
    if (own != NULL) {
        for (S32 x = regions.GetTopLeft().GetX() > 0 ? regions.GetTopLeft().GetX() : 0; x <= right; x++)
            for (S32 y = regions.GetTopLeft().GetY() > 0 ? regions.GetTopLeft().GetY() : 0; y <= bottom; y++)
                for (U32 i = withNature ? 0 : 1; i < mUnknown18; i++) {
                    EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);
                    if (other != own && own->mIsEnemy[other->GetPlayerNumber()] != 0)
                        sum += FUN_0048082c(i, x, y);
                }
    }
    return sum;
}

S32 EEInfluenceTable::FUN_004446ef(U32 player, const U2DPoint<S32> &tile)
{
    return FUN_00414bcb(player, GetRegion(tile.GetX(), tile.GetY()));
}
