#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Buildings on the map (UnitFunctions.h): where one can be, what it's put
// into there, and how one is started.
#include "UnitFunctions.h"
#include "../lle/U2DRectangle.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEDoppelgangerManager.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EESEUnit.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "../lle/NESynchronousCommunications.h"
#include "RTSRegionTable.h"
#include "UnitClassRows.h"

#include <vector>
#ifdef PORT
#include "RTSTile.h"
#include "../common/Edition.h"
#endif

const U32 kAnywhere = 359;          // a row of dbobjects that can be anywhere on the map (our name)

// Into the regions of all its tiles, and its parts' footprints into the map
void FUN_006368f4(EEUnit *building)
{
    U2DRectangle<S32> tiles;
    U2DRectangle<S32> regions;
    RTSRegionTable<EEComplexUnit *> *table = EEWorld::DAT_00918300.GetMap()->mUnitRegions;
    S32 size = building->mClass->mField_194;

    if (building->mLink == NULL)
        return;
    S32 left = building->mTileX;
    S32 top = building->mTileY;
    tiles.SetLeft(left);
    tiles.SetRight(left + size - 1);
    tiles.SetTop(top);
    tiles.SetBottom(top + size - 1);
    regions = table->FUN_00411b87(tiles);
    U2DPoint<S32> last = regions.GetBottomRight();
    U2DPoint<S32> first = regions.GetTopLeft();

    if (first.GetX() == last.GetX() && first.GetY() == last.GetY()) {
        EEComplexUnit *unit = building->mComplexUnit;
        RTSRegion<EEComplexUnit *> *region = table->FUN_00414c3e(regions.GetTopLeft());

        if (region != NULL)
            region->FUN_004ea4f2(unit);
    } else {
        for (S32 x = regions.GetTopLeft().GetX(); x <= regions.GetBottomRight().GetX(); x++)
            for (S32 y = regions.GetTopLeft().GetY(); y <= regions.GetBottomRight().GetY(); y++)
                table->Add(building->mComplexUnit, x, y);
    }
#ifdef PORT
    if (!EEWorld::DAT_00918300.mUnknownb98 && !(building->mClass->HoldsPlanes() && IsShipClass(building->mClass->mClassType))) {
#else
    if (!EEWorld::DAT_00918300.mUnknownb98 && building->mClass->mIndex != kAircraftCarrier1
        && building->mClass->mIndex != kAircraftCarrier2) {
#endif
        while (building != NULL) {
            FUN_0062f363(building->mTileX, building->mTileY, building->mClass->mField_194);
            building = building->mLink != NULL ? building->mComplexUnit->mUnknown1d0 : NULL;
        }
    }
}

// Onto the tiles; its own first
void FUN_00636b26(EEUnit *building)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 size = building->mClass->mField_194;
    S32 left = building->mTileX;
    S32 top = building->mTileY;
    S32 right = left + size;
    S32 bottom = top + size;
    RTSTile *tile = map->GetTile(left, top);

    if (tile != NULL)
        tile->mFirstUnit = tile->FUN_00516bc1(building, tile->mFirstUnit);
    for (S32 x = left; x < right; x++) {
        for (S32 y = top; y < bottom; y++) {
            if (x == left && y == top)
                continue;
            tile = map->GetTile(x, y);
            if (tile != NULL)
                tile->mFirstUnit = tile->FUN_00516bc1(building, tile->mFirstUnit);
        }
    }
}

// Out of the regions
void FUN_006377b0(EEUnit *building)
{
    U2DRectangle<S32> tiles;
    U2DRectangle<S32> regions;
    RTSRegionTable<EEComplexUnit *> *table = EEWorld::DAT_00918300.GetMap()->mUnitRegions;
    S32 size = building->mClass->mField_194;

    if (building->mLink == NULL)
        return;
    S32 left = building->mTileX;
    S32 top = building->mTileY;
    tiles.SetLeft(left);
    tiles.SetRight(left + size - 1);
    tiles.SetTop(top);
    tiles.SetBottom(top + size - 1);
    regions = table->FUN_00411b87(tiles);
    U2DPoint<S32> last = regions.GetBottomRight();
    U2DPoint<S32> first = regions.GetTopLeft();

    if (first.GetX() == last.GetX() && first.GetY() == last.GetY()) {
        EEComplexUnit *unit = building->mComplexUnit;
        RTSRegion<EEComplexUnit *> *region = table->FUN_00414c3e(regions.GetTopLeft());

        if (region != NULL)
            region->FUN_00625c84(unit);
    } else {
        for (S32 x = regions.GetTopLeft().GetX(); x <= regions.GetBottomRight().GetX(); x++)
            for (S32 y = regions.GetTopLeft().GetY(); y <= regions.GetBottomRight().GetY(); y++)
                table->Remove(building->mComplexUnit, x, y);
    }
}

EEUnit *FUN_0062ef8a(EEPlayer *player, U32 unitClass, S32 x, S32 y)
{
    EEUnitClass *what = EEUnitClass::DAT_009418a0[unitClass];
    EEUnit *building = what->FUN_0061ed60(x, y, player->GetPlayerNumber(), true, NULL);

    building->FUN_00616f30(1);
    if (building->mTile->FUN_0040f478(player->GetPlayerNumber()) > 0 && building->mTile->FUN_0040f478(player->GetPlayerNumber()) <= 1)
        DAT_00913b60.FUN_0040e70f(building);
    if (unitClass == kAirport) {
        EEComplexUnit *part = dynamic_cast<EEComplexUnit *>(building);

        while ((part = part->mUnknown1d0) != NULL)
            part->FUN_00616f30(1);
    }
    S32 theId = what->mTech;
    S32 id = theId;
    EETechTreeNode *theTechnology = player->GetTechTree()->FUN_004019a1(id);
    EETechTreeNode *aTechnology = theTechnology;
    EETechTreeNode *technology = aTechnology;
    if (!IS_FARM(building->mClass->mIndex)) {
        player->FUN_0055be2c(technology, 32, 1.0f);
        if (building->mLink != NULL)
            building->mComplexUnit->SetUnknown338(true);
    }
    player->FUN_0055f8bb(false, true);
    EEWorld::DAT_00918300.FUN_0053b8ac();
    if (building->mClass->mIndex == 0x2ba || building->mClass->mIndex == kGranary)
        DAT_0091984c->ProcessLocalUserInput(new EEMReplantFarms(building->mUnitID), 0xff);
    return building;
}

// What FUN_00638d2a and FUN_00638d4f ask: on the land of a unit, or where the
// player's selected units are, unless it's for the computer's plans
bool FUN_00638d96(EEPlayer *player, EEUnit *unit, U32 unitClass, S32 x, S32 y, bool isAnywhere, bool isForGood, bool &isOccupied);
bool FUN_00638fb3(EEPlayer *player, U32 unitClass, const GE3DPoint &location, S32 x, S32 y);
bool FUN_006391b8(EEUnitClass *unitClass, const GE3DPoint &location, S32 x, S32 y);

bool FUN_00638d2a(EEPlayer *player, U32 unitClass, S32 x, S32 y, bool isAnywhere, bool isForGood)
{
    bool isOccupied;

    return FUN_00638d96(player, NULL, unitClass, x, y, isAnywhere, isForGood, isOccupied);
}

bool FUN_00638d4f(EEPlayer *player, U32 unitClass, const GE3DPoint &location, S32 x, S32 y, bool isAnywhere, bool isForGood)
{
    bool isOccupied;

    if (DAT_0091986c == true)
        return FUN_00638fb3(player, unitClass, location, x, y);
    return FUN_00638d96(player, NULL, unitClass, x, y, isAnywhere, isForGood, isOccupied);
}

bool FUN_00638d96(EEPlayer *player, EEUnit *unit, U32 unitClass, S32 x, S32 y, bool isAnywhere, bool isForGood, bool &isOccupied)
{
    std::vector<EEUnit *> units;
    EEUnitClass *what = EEUnitClass::DAT_009418a0[unitClass];
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile = map->FUN_004039ac(x, y);
    bool result = tile != NULL;

    if (tile != NULL) {
        U16 land = DAT_00917bc8.FUN_00412f4c(x, y);

#ifdef PORT
        if (!what->mCanEnter[1] && !what->mCanEnter[kTerrainSpace]) {
            if (unit != NULL) {
                result = DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_00412f4c(unit->GetTileX(), unit->GetTileY()), land,
                                                unit->GetPlayer());
            } else if (!isAnywhere && player != NULL && player->mSelection->FUN_0055d82a() != 0) {
                U16 number = player->mSelection->FUN_005f93f3();
                EEAIContinent *continent = DAT_00917bc8.FUN_0042c48a(number);

                if (continent != NULL && continent->mKind != kContinentWater && continent->mKind != kContinentSpace)
                    result = DAT_00917bc8.AreJoined(number, land, player);
            }
        }
#else
        if (!what->mCanEnter[1]) {
            if (unit != NULL) {
                result = DAT_00917bc8.FUN_00412f4c(unit->GetTileX(), unit->GetTileY()) == land;
            } else if (!isAnywhere && player != NULL && player->mSelection->FUN_0055d82a() != 0) {
                U16 number = player->mSelection->FUN_005f93f3();
                EEAIContinent *continent = DAT_00917bc8.FUN_0042c48a(number);

                if (continent != NULL && continent->mKind != 2)
                    result = number == land;
            }
        }
#endif
        if (result && !isAnywhere && player != NULL && player->mUnknown466)
            result = tile->FUN_00404a8a(player);
        if (result) {
            if (map->GetTile(x + 1, y) != NULL && map->GetTile(x - 1, y) != NULL && map->GetTile(x, y - 1) != NULL
                && map->GetTile(x, y + 1) != NULL) {
                result = what->mCanEnter[tile->mTerrainType];
                if (result)
                    result = what->mBuildOnElevation || map->FUN_00518610(x, y);
                if (result) {
                    result = !FUN_00629759(player, unitClass, tile, isForGood, units);
                    if (result)
                        isOccupied = FUN_006297c1(player, unitClass, tile, isForGood, units);
                }
            } else {
                result = false;
            }
        }
    }
    return result;
}

// The same in the scenario editor, where a unit can also be put into another
bool FUN_00638fb3(EEPlayer *player, U32 unitClass, const GE3DPoint &location, S32 x, S32 y)
{
    std::vector<EEUnit *> units;
    EEUnitClass *what = EEUnitClass::DAT_009418a0[unitClass];
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool result = unitClass == kAnywhere;
    RTSTile *tile = map->FUN_004039ac(x, y);

    if (tile != NULL && !result) {
        U32 id = gUIManager->GetScenarioEditor()->FUN_00405a81()->mUnitUnderMouse;

        if (id != (U32)-1) {
            EEUnit *under = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(id);

            if (under != NULL && under->mComplexUnit != NULL && under->mComplexUnit->mPlayer == player
                && under->mClass->mField_1b0 > 0 && under->mComplexUnit->mUnknown2a4 >= what->mField_1ac
                && what->FUN_0061e3e7(under->mComplexUnit->mClass))
                result = true;
        }
        if (!result) {
            result = what->mCanEnter[tile->mTerrainType];
            if (result)
                result = what->mBuildOnElevation || map->FUN_00518610(x, y);
            if (result)
                result = !FUN_00629759(player, unitClass, tile, false, units);
            if (what->mField_194 <= 1 && result == true && !what->Slot54()
                && (what->mIndex == kPathPoint || what->mIsComplex == 1))
                result = FUN_006391b8(what, location, x, y);
        }
    }
    return result && map->GetTile(x + 1, y) != NULL && map->GetTile(x - 1, y) != NULL && map->GetTile(x, y + 1) != NULL
        && map->GetTile(x, y - 1) != NULL;
}

// No unit in the regions around may be closer than half the sum of the sizes
bool FUN_006391b8(EEUnitClass *unitClass, const GE3DPoint &location, S32 x, S32 y)
{
    bool result = true;
    GE3DPoint middle;
    RTSRegionTable<EEComplexUnit *> *table = EEWorld::DAT_00918300.GetMap()->mUnitRegions;
    S32 regionX = x / table->mTilesPerRegion;
    S32 regionY = y / table->mTilesPerRegion;

    for (S32 atY = regionY - 1; result == true && atY <= regionY + 1; atY++) {
        for (S32 atX = regionX - 1; result == true && atX <= regionX + 1; atX++) {
            RTSRegion<EEComplexUnit *> *region = table->GetUnits(atX, atY);

            if (region != NULL) {
                for (U32 i = 0; result == true && i < region->mUnits.size(); i++) {
                    EEUnit *unit = region->FUN_00492969(i);

                    if (unit != NULL) {
                        unit->FUN_00616b0c(middle);
                        float size = unitClass->mInnerCollisionSphere;
                        float that = unit->mClass->mInnerCollisionSphere;

                        if (location.DistanceTo(middle) <= (size + that) * 0.5f
                            && !DAT_00917570.FUN_004a7618(unit->mClass->GetIndex(), unitClass->GetField_348()))
                            result = false;
                        else
                            result = true;
                    }
                }
            }
        }
    }
    return result;
}

// Whether nothing that has a place of its own is in the way
bool FUN_0063932e(EEPlayer *player, U32 unitClass, RTSTile *tile)
{
    S32 count = 0;

#ifdef PORT
    if (IsConquest() && tile->mTerrainType == kTerrainSpace)
        return false;
#endif
    for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
        EEUnit *unit = (EEUnit *)at->mUnit;

        if (unit != NULL && !unit->mClass->mUnknown619 && FUN_0062e5d2(unit, player, unitClass, true) == 2)
            count++;
    }
    return count == 0;
}
