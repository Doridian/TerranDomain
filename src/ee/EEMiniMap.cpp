// EEMiniMap: the small map (docs/MAP.md, "The small map").
#include "EEMiniMap.h"

#include "../common/Spend.h"
#include "../lle/GEPixelFormat.h"
#include "../lle/GESurface.h"
#include "../lle/GETexture.h"
#include "../lle/GEVector.h"
#include "../lle/GEViewport.h"
#include "../lle/TSScheduler.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEColorTable.h"
#include "EEComplexUnit.h"
#include "EEDoppelganger.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EETerrainTable.h"
#include "EETile.h"
#include "EEUIMiniMap.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"

const S32 kNoMark = 68;                 // EEUnitClass::mField_334 of what the small map doesn't show

#ifdef PORT
// The original writes in front of the picture and its lists for what is in front of the map's first row or column
static bool IsInWorld(S32 x, S32 y) { return x >= 0 && y >= 0 && x < kMiniMapWorldSize && y < kMiniMapWorldSize; }
#endif

static const float sLowestCamera = 5.0f;
static const float sLongestFront = 32.0f;

EEMiniMap *DAT_009428a8;
GEVector DAT_00913020(0.0f, 0.0f, 0.0f);
static GEColor DAT_00913010(0.10274510f, 0.13254902f, 0.18823530f);    // the light everywhere

EEMiniMap::EEMiniMap(GEScreen *screen, EEMap *map, EEPlayer *player) : RTSMiniMap(player, screen)
{
    UList<MMMapUnit>::sPool.SetSize(500, 40, 1);
    UList<MMPlayerUnit>::sPool.SetSize(500, 40, 1);
    mUnknown12184 = false;
    mUnknown12185 = false;
    if (map != NULL) {
        FUN_00514536(map);
    } else {
        mMap = NULL;
        mPointsWide = 0;
        mPointsHigh = 0;
        mUnknown12180 = 0;
    }
    DAT_00913020.SetX(0.0f);
    DAT_00913020.SetY(1.5f);
    DAT_00913020.SetZ(1.0f);
    DAT_00913020.Normalize();
    for (S32 x = 0; x < kMiniMapWorldSize; x++) {
        for (S32 y = 0; y < kMiniMapWorldSize; y++)
            mSeen[x][y] = 0;
    }
}

EEMiniMap::~EEMiniMap()
{
}

void EEMiniMap::FUN_00513eea(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport)
{
    GE3DPoint tile;
    GE3DPoint pixel;
    MMPlayerUnit unit;
    U32 color;
    EEUnitClass *unitClass = doppelganger->GetUnit()->mClass;
    S32 resource = unitClass->mField_198;
    if (unitClass->mField_334 != kNoMark) {
        tile.SetX(unitClass->mField_194 * 0.5f + x);
        tile.SetY(unitClass->mField_194 * 0.5f + y);
        mTileToWorld.Apply(tile, pixel);
        S32 pixelX = URound(pixel.GetX());
        S32 pixelY = URound(pixel.GetY());
#ifdef PORT
        if (!IsInWorld(pixelX, pixelY))
            return;
#endif
        if (doppelganger->FUN_005f3b59()->mPlayerNumber == 0) {
            S32 row = unitClass->mField_334;
            color = GEPackColor(kPixelFormatA4R4G4B4, EEColorTable::FUN_005169f5(row), 1.0f);
        } else
            color = GEPackColor(kPixelFormatA4R4G4B4, doppelganger->FUN_005f3b59()->mDarkColor, 1.0f);
        unit.mPlayer = (U16)doppelganger->FUN_005f3b59()->mPlayerNumber;
        unit.mColor = (U16)color;
        if (unitClass->mClassType == 1 && (unitClass->mIndex == kForage || resource == 6 || resource == 5 || resource == 4))
            unit.mIsDeposit = 1;
        else
            unit.mIsDeposit = 0;
        UList<MMPlayerUnit> &units = mRemembered[pixelX][pixelY];
        if (units.GetFirst() != NULL && units.GetFirst()->mData.mIsDeposit != 0)
            units.InsertAfter(units.GetFirst(), unit);
        else
            units.InsertFirst(unit);
        FUN_005154d9(pixelX, pixelY);
    }
    if (isAirport == true) {
        S32 size = doppelganger->GetUnit()->mClass->mField_194;
        switch (doppelganger->GetUnit()->mComplexUnit->mUnknown26c) {
        case 0:
            FUN_00513eea(doppelganger, x, y + size, false);
            FUN_00513eea(doppelganger, x, y + size * 2, false);
            FUN_00513eea(doppelganger, x, y + size * 3, false);
            break;
        case 1:
            FUN_00513eea(doppelganger, x, y - size, false);
            FUN_00513eea(doppelganger, x, y - size * 2, false);
            FUN_00513eea(doppelganger, x, y - size * 3, false);
            break;
        case 2:
            FUN_00513eea(doppelganger, x + size, y, false);
            FUN_00513eea(doppelganger, x + size * 2, y, false);
            FUN_00513eea(doppelganger, x + size * 3, y, false);
            break;
        default:
            FUN_00513eea(doppelganger, x - size, y, false);
            FUN_00513eea(doppelganger, x - size * 2, y, false);
            FUN_00513eea(doppelganger, x - size * 3, y, false);
            break;
        }
    }
}

void EEMiniMap::FUN_00514160()
{
    if (mMap != NULL)
        FUN_00515611();
}

void EEMiniMap::FUN_0051416f()
{
#ifdef PORT
    GERectangle all(0.0f, 0.0f, (float)kMiniMapWorldSize, (float)kMiniMapWorldSize);
#else
    GERectangle all(0.0f, 0.0f, 64.0f, 64.0f);
#endif
    mWorldSurface->Unlock();
    mWorldSurface->CopyTo(mWorldTexture->GetSurface(), all, all, false);
    mWorldSurface->Lock();
    mWorldPixels = (U16 *)mWorldSurface->GetMemoryAddress();
    mWorldPixelsPerRow = mWorldSurface->GetBytesPerRow() / 2;
}

void EEMiniMap::FUN_005141e9(S32 x, S32 y)
{
    GE3DPoint tile(x + 0.5f, y + 0.5f, 0.0f);
    GE3DPoint pixel;
    mTileToWorld.Apply(tile, pixel);
    S32 pixelX = URound(pixel.GetX());
    S32 pixelY = URound(pixel.GetY());
#ifdef PORT
    if (!IsInWorld(pixelX, pixelY))
        return;
#endif
    mSeen[pixelX][pixelY]--;
    FUN_005154d9(pixelX, pixelY);
}

void EEMiniMap::FUN_0051426e(S32 x, S32 y)
{
    GE3DPoint tile(x + 0.5f, y + 0.5f, 0.0f);
    GE3DPoint pixel;
    mTileToWorld.Apply(tile, pixel);
    S32 pixelX = URound(pixel.GetX());
    S32 pixelY = URound(pixel.GetY());
#ifdef PORT
    if (!IsInWorld(pixelX, pixelY))
        return;
#endif
    if (mSeen[pixelX][pixelY] != 0)
        mSeen[pixelX][pixelY]++;
    else
        mSeen[pixelX][pixelY] = 2;
    FUN_005154d9(pixelX, pixelY);
}

void EEMiniMap::FUN_00514305(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport)
{
    GE3DPoint tile;
    GE3DPoint pixel;
    MMPlayerUnit unit;
    U32 color;
    EEUnitClass *unitClass = doppelganger->GetUnit()->mClass;
    if (unitClass->mField_334 != kNoMark) {
        tile.SetX(unitClass->mField_194 * 0.5f + x);
        tile.SetY(unitClass->mField_194 * 0.5f + y);
        mTileToWorld.Apply(tile, pixel);
        S32 pixelX = URound(pixel.GetX());
        S32 pixelY = URound(pixel.GetY());
#ifdef PORT
        if (!IsInWorld(pixelX, pixelY))
            return;
#endif
        if (doppelganger->FUN_005f3b59()->mPlayerNumber == 0) {
            S32 row = unitClass->mField_334;
            color = GEPackColor(kPixelFormatA4R4G4B4, EEColorTable::FUN_005169f5(row), 1.0f);
        } else
            color = GEPackColor(kPixelFormatA4R4G4B4, doppelganger->FUN_005f3b59()->mDarkColor, 1.0f);
        unit.mPlayer = (U16)doppelganger->FUN_005f3b59()->mPlayerNumber;
        unit.mColor = (U16)color;
        UListNode<MMPlayerUnit> *found = mRemembered[pixelX][pixelY].Find(unit);
        if (found != NULL)
            mRemembered[pixelX][pixelY].Remove(found);
        FUN_005154d9(pixelX, pixelY);
    }
    if (isAirport == true) {
        S32 size = doppelganger->GetUnit()->mClass->mField_194;
        switch (doppelganger->GetUnit()->mComplexUnit->mUnknown26c) {
        case 0:
            FUN_00514305(doppelganger, x, y + size, false);
            FUN_00514305(doppelganger, x, y + size * 2, false);
            FUN_00514305(doppelganger, x, y + size * 3, false);
            break;
        case 1:
            FUN_00514305(doppelganger, x, y - size, false);
            FUN_00514305(doppelganger, x, y - size * 2, false);
            FUN_00514305(doppelganger, x, y - size * 3, false);
            break;
        case 2:
            FUN_00514305(doppelganger, x + size, y, false);
            FUN_00514305(doppelganger, x + size * 2, y, false);
            FUN_00514305(doppelganger, x + size * 3, y, false);
            break;
        default:
            FUN_00514305(doppelganger, x - size, y, false);
            FUN_00514305(doppelganger, x - size * 2, y, false);
            FUN_00514305(doppelganger, x - size * 3, y, false);
            break;
        }
    }
}

static inline KEPT GetMargin(float size, float used)
{
    float margin = size - used - 1.0f;
    return margin >= 4.0f ? margin * 0.5f : 0.0f;
}

void EEMiniMap::FUN_00514536(EEMap *map)
{
    GETransformation identity;
    GE2DPoint point;
    mMap = map;
    GE2DPoint first;
    GE2DPoint second;
    GE2DPoint corner;
    GE2DPoint margin;
    float longer;
    KEPT shorter;
    float size;
    KEPT rest;
    S32 height = map->mPlayableHeight;
    S32 width = map->mPlayableWidth;
    if (height > width) {
        longer = (KEPT)height;
        shorter = (KEPT)width;
    } else {
        longer = (KEPT)width;
        shorter = (KEPT)height;
    }
#ifdef PORT
    size = GetMiniMapWorldSize(shorter);
#else
    size = shorter < 64.0f ? shorter : 64.0f;
#endif

    GETransformation &toTerrain = mTileToTerrain;
    toTerrain = identity;
    toTerrain.Rotate(-0.78539819f, 0.0f, 0.0f);
    KEPT diagonal = longer * 1.4142135f;
    float toScale = 127.0f / diagonal;
    float scaleY = -toScale;
    toTerrain.Scale(1.0f, scaleY, 1.0f);
    point = GE2DPoint(0, map->mPlayableHeight);
    toTerrain.Apply(point, corner);
    toTerrain.Translate(-corner.GetX(), -corner.GetY(), 0.0f);
    toTerrain.Scale(toScale, 1.0f, 1.0f);
    point = GE2DPoint(map->mSize + 0.5f, map->mPlayableWidth + 0.5f);
    toTerrain.Apply(point, margin);
    rest = 128.0f - margin.GetX() - 1.0f;
    if (rest >= 4.0f)
        margin.SetX(rest * 0.5f);
    else
        margin.SetX(0.0f);
    rest = 128.0f - margin.GetY() - 1.0f;
    if (rest >= 4.0f)
        margin.SetY(rest * 0.5f);
    else
        margin.SetY(0.0f);
    toTerrain.Translate(margin.GetX(), margin.GetY(), 0.0f);
    GETransformation &fromTerrain = mTerrainToTile;
    fromTerrain = identity;
    fromTerrain.Translate(-margin.GetX(), -margin.GetY(), 0.0f);
    fromTerrain.Scale(1.0f / toScale, 1.0f, 1.0f);
    fromTerrain.Translate(corner.GetX(), corner.GetY(), 0.0f);
    fromTerrain.Scale(1.0f, 1.0f / scaleY, 1.0f);
    fromTerrain.Rotate(0.78539819f, 0.0f, 0.0f);

    point.SetX(0.0f);
    point.SetY(0.0f);
    fromTerrain.Apply(point, first);
    point.SetX(1.0f);
    point.SetY(1.0f);
    fromTerrain.Apply(point, second);
    mPointsWide = UMCeilUnsigned(UMAbs(second.GetX() - first.GetX()));
    point.SetX(0.0f);
    point.SetY(1.0f);
    fromTerrain.Apply(point, first);
    point.SetX(1.0f);
    point.SetY(0.0f);
    fromTerrain.Apply(point, second);
    mPointsHigh = UMCeilUnsigned(UMAbs(second.GetY() - first.GetY()));

    GETransformation &toWorld = mTileToWorld;
    toWorld = identity;
    toWorld.Rotate(-0.78539819f, 0.0f, 0.0f);
    float worldScale = (size - 1.0f) / (float)diagonal;
    float worldScaleY = -worldScale;
    toWorld.Scale(1.0f, worldScaleY, 1.0f);
    point = GE2DPoint(0, map->mPlayableHeight);
    toWorld.Apply(point, corner);
    toWorld.Translate(-corner.GetX(), -corner.GetY(), 0.0f);
    toWorld.Scale(worldScale, 1.0f, 1.0f);
    point = GE2DPoint(map->mSize + 0.5f, map->mPlayableWidth + 0.5f);
    toWorld.Apply(point, margin);
    rest = size - margin.GetX() - 1.0f;
    if (rest >= 4.0f)
        margin.SetX(rest * 0.5f);
    else
        margin.SetX(0.0f);
    rest = size - margin.GetY() - 1.0f;
    if (rest >= 4.0f)
        margin.SetY(rest * 0.5f);
    else
        margin.SetY(0.0f);
    toWorld.Translate(margin.GetX(), margin.GetY(), 0.0f);
    GETransformation &fromWorld = mWorldToTile;
    fromWorld = identity;
    fromWorld.Translate(-margin.GetX(), -margin.GetY(), 0.0f);
    fromWorld.Scale(1.0f / worldScale, 1.0f, 1.0f);
    fromWorld.Translate(corner.GetX(), corner.GetY(), 0.0f);
    fromWorld.Scale(1.0f, 1.0f / worldScaleY, 1.0f);
    fromWorld.Rotate(0.78539819f, 0.0f, 0.0f);

    EEUIMiniMap::FUN_0065ec44(this);
    mWorldSurface->Lock();
    mWorldPixels = (U16 *)mWorldSurface->GetMemoryAddress();
    mWorldPixelsPerRow = mWorldSurface->GetBytesPerRow() / 2;
}

void EEMiniMap::FUN_00514a8a(EETile *tile, S32 x, S32 y)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    if (tile->FUN_0044e46e(player) || DAT_0091986c) {
        if (player->mUnknown465 || DAT_0091986c)
            FUN_0051426e(x, y);
        S32 count = tile->FUN_0040f478(player->mPlayerNumber) - 1;
        for (S32 i = 0; i < count; i++)
            FUN_0051426e(x, y);
    } else if (tile->FUN_00404a8a(player)) {
        FUN_0051426e(x, y);
        FUN_005141e9(x, y);
    }
}

void EEMiniMap::FUN_00514b33(EETile *tile, S32 x, S32 y)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    for (U32 i = 0; i < tile->FUN_00404c70(); i++) {
        EEDoppelganger *doppelganger = tile->GetDoppelgangerAt(i);
        if (player == doppelganger->GetPlayer() && (!doppelganger->Slot30() || doppelganger->FUN_00406a72() == tile))
            FUN_00513eea(doppelganger, x, y, doppelganger->GetUnit()->mClass->mIndex == kAirport);
    }
    for (RTSTUnitList *place = tile->mFirstUnit; place != NULL; place = place->mNext) {
        EEUnit *unit = (EEUnit *)place->mUnit;
        if (unit->mHitPoints != 0 && unit->mTileX == x && unit->mTileY == y && !FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer()))
            FUN_00515d68(unit, kOffTheMap, kOffTheMap, unit->mTileX, unit->mTileY);
    }
    SPEND(8, tile->mDoppelgangers.size());
}

void EEMiniMap::FUN_00514c21(S32 x, S32 y, GEColor &color)
{
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    GE2DPoint pixel;
    GE2DPoint point;
    float count = 0.0f;
    volatile float light;               // the original keeps it in memory, ours would in the FPU: another rounding
    KEPT part;
    GEColor texture;
    GEColor own;
    color.SetRed(0.0f);
    color.SetGreen(0.0f);
    color.SetBlue(0.0f);
    GERectangle area(x - 0.5f, y - 0.5f, x + 0.5f, y + 0.5f);
    pixel.SetX(area.GetLeft());
    pixel.SetY(area.GetTop());
    mTerrainToTile.Apply(pixel, point);
    S32 firstI = UMCeil(point.GetX());
    pixel.SetX(area.GetLeft());
    pixel.SetY(area.GetBottom());
    mTerrainToTile.Apply(pixel, point);
    S32 firstJ = UMCeil(point.GetY());
    S32 lastI = mPointsWide + firstI;
    S32 lastJ = mPointsHigh + firstJ;
    for (S32 j = firstJ; j < lastJ; j++) {
        for (S32 i = firstI; i < lastI; i++) {
            if (mesh.GetIsValidPoint(i, j)) {
                point.SetX((KEPT)i);
                point.SetY((KEPT)j);
                mTileToTerrain.Apply(point, pixel);
                if (area.Contains(pixel)) {
                    own = mesh.GetVertexColor(i, j);
                    // of the tile, or of its neighbour at the map's far edges
                    U32 textureSet;
                    if (!mesh.GetIsValidTile(i, j)) {
                        if (!mesh.GetIsValidTile(i - 1, j)) {
                            if (mesh.GetIsValidTile(i, j - 1))
                                textureSet = mesh.GetTextureSetID(i, j - 1);
                            else
                                textureSet = mesh.GetTextureSetID(i - 1, j - 1);
                        } else {
                            textureSet = mesh.GetTextureSetID(i - 1, j);
                        }
                    } else {
                        textureSet = mesh.GetTextureSetID(i, j);
                    }
                    texture = EETerrainTable::FUN_004d5d21(textureSet)->mColor;
                    GEVector *normal = mesh.GetVertexNormal(i, j);
                    light = normal->DotProduct(DAT_00913020);
                    if (light > 0.0f) {
                        part = own.GetRed() * texture.GetRed();
                        color.SetRed(color.GetRed() + part * light);
                        part = own.GetGreen() * texture.GetGreen();
                        color.SetGreen(color.GetGreen() + part * light);
                        part = own.GetBlue() * texture.GetBlue();
                        color.SetBlue(color.GetBlue() + part * light);
                    }
                    count += 1.0f;
                }
            }
        }
    }
    if (count == 0.0f) {
        pixel.SetX((KEPT)x);
        pixel.SetY((KEPT)y);
        mTerrainToTile.Apply(pixel, point);
        S32 i = URound(point.GetX());
        S32 j = URound(point.GetY());
        if (!mesh.GetIsValidPoint(i, j))
            return;
        own = mesh.GetVertexColor(i, j);
        // of the tile, or of its neighbour at the map's far edges
        U32 textureSet;
        if (!mesh.GetIsValidTile(i, j)) {
            if (!mesh.GetIsValidTile(i - 1, j)) {
                if (mesh.GetIsValidTile(i, j - 1))
                    textureSet = mesh.GetTextureSetID(i, j - 1);
                else
                    textureSet = mesh.GetTextureSetID(i - 1, j - 1);
            } else {
                textureSet = mesh.GetTextureSetID(i - 1, j);
            }
        } else {
            textureSet = mesh.GetTextureSetID(i, j);
        }
        texture = EETerrainTable::FUN_004d5d21(textureSet)->mColor;
        GEVector *normal = mesh.GetVertexNormal(i, j);
        light = normal->DotProduct(DAT_00913020);
        if (light <= 0.0f)
            return;
        part = own.GetRed() * texture.GetRed();
        color.SetRed(part * light + DAT_00913010.GetRed());
        part = own.GetGreen() * texture.GetGreen();
        color.SetGreen(part * light + DAT_00913010.GetGreen());
        part = own.GetBlue() * texture.GetBlue();
        color.SetBlue(part * light + DAT_00913010.GetBlue());
    } else {
        part = 1.0f / count;
        color.SetRed(color.GetRed() * part + DAT_00913010.GetRed());
        color.SetGreen(color.GetGreen() * part + DAT_00913010.GetGreen());
        color.SetBlue(color.GetBlue() * part + DAT_00913010.GetBlue());
    }
    color.Normalize();
}

void EEMiniMap::FUN_005150f2()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    if (map != NULL) {
        S32 width = map->mPlayableWidth;
        S32 height = map->mPlayableHeight;
        S32 i;
        S32 j;
        mWorldSurface->Unlock();
        mWorldSurface->Clear(GEColor(0.0f, 0.0f, 0.0f), 1.0f);
        mWorldSurface->Lock();
        mWorldPixels = (U16 *)mWorldSurface->GetMemoryAddress();
        mWorldPixelsPerRow = mWorldSurface->GetBytesPerRow() / 2;
        for (i = 0; i < kMiniMapWorldSize; i++) {
            for (j = 0; j < kMiniMapWorldSize; j++) {
                mRemembered[i][j].Clear();
                mUnits[i][j].Clear();
                mSeen[i][j] = 0;
            }
        }
        // the rhombus, two tiles a step
        for (i = 0; i < width; i++) {
            for (j = 0; j < height; j++) {
                S32 x = i + j;
                S32 y = i + height - j;
                FUN_00514a8a((EETile *)map->GetTile(x, y), x, y);
                FUN_00514a8a((EETile *)map->GetTile(x + 1, y), x + 1, y);
            }
        }
        for (i = 0; i < height; i++) {
            S32 y = height - 1 - i;
            FUN_00514a8a((EETile *)map->GetTile(i, y), i, y);
        }
        for (i = 0; i < width; i++)
            FUN_00514a8a((EETile *)map->GetTile(height + i, i), height + i, i);
        for (i = 0; i < width; i++) {
            for (j = 0; j < height; j++) {
                S32 x = i + j;
                S32 y = i + height - j;
                FUN_00514b33((EETile *)map->GetTile(x, y), x, y);
                FUN_00514b33((EETile *)map->GetTile(x + 1, y), x + 1, y);
            }
        }
        for (i = 0; i < height; i++) {
            S32 y = height - 1 - i;
            FUN_00514b33((EETile *)map->GetTile(i, y), i, y);
        }
        for (i = 0; i < width; i++)
            FUN_00514b33((EETile *)map->GetTile(height + i, i), height + i, i);
    }
}

void EEMiniMap::FUN_00515404()
{
    U16 dark[17];
    U16 bright[17];
    U32 player;
    S32 x;
    S32 y;
    for (player = 0; player < EEWorld::DAT_00918300.mPlayerCount; player++) {
        bright[player] = (U16)GEPackColor(kPixelFormatA4R4G4B4, EEWorld::DAT_00918300.mPlayers[player]->mColor, 1.0f);
        dark[player] = (U16)GEPackColor(kPixelFormatA4R4G4B4, EEWorld::DAT_00918300.mPlayers[player]->mDarkColor, 1.0f);
    }
    for (x = 0; x < kMiniMapWorldSize; x++) {
        for (y = 0; y < kMiniMapWorldSize; y++) {
            for (UListNode<MMPlayerUnit> *node = mRemembered[x][y].GetFirst(); node != NULL; node = node->mNext) {
                if (node->mData.mPlayer != 0)
                    node->mData.mColor = dark[node->mData.mPlayer];
            }
        }
    }
    for (x = 0; x < kMiniMapWorldSize; x++) {
        for (y = 0; y < kMiniMapWorldSize; y++) {
            for (UListNode<MMMapUnit> *node = mUnits[x][y].GetFirst(); node != NULL; node = node->mNext) {
                if (node->mData.mPlayer != 0)
                    node->mData.mColor = bright[node->mData.mPlayer];
            }
        }
    }
}

void EEMiniMap::FUN_005154d9(S32 x, S32 y)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    UListNode<MMMapUnit> *node = mUnits[x][y].GetFirst();
    while (node != NULL) {
        RTSTile *tile = map->GetTile(node->mData.mX, node->mData.mY);
        if (tile == NULL || tile->FUN_0044e46e(player) || DAT_0091986c)
            break;
        node = node->mNext;
    }
    if (node == NULL) {
        if (mRemembered[x][y].GetFirst() == NULL) {
            U16 seen = mSeen[x][y];
            if (seen == 0)
                mWorldPixels[y * mWorldPixelsPerRow + x] = 0xf000;
            else if (seen == 1)
                mWorldPixels[y * mWorldPixelsPerRow + x] = 0x7000;
            else
                mWorldPixels[y * mWorldPixelsPerRow + x] = 0x0777;
        } else {
            mWorldPixels[y * mWorldPixelsPerRow + x] = mRemembered[x][y].GetFirst()->mData.mColor;
        }
    } else {
        mWorldPixels[y * mWorldPixelsPerRow + x] = node->mData.mColor;
    }
}

void EEMiniMap::FUN_00515611()
{
    GEViewport viewport(DAT_00919470);
    GETransformation camera(viewport.GetCamera());
    GE2DPoint screen;
    GE2DPoint ground;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction(0.0f, 0.0f, 0.0f);
    float length;
    KEPT distance;

    camera.Apply(ahead, direction);
    camera.SetOrientationYPR(UMArcTan2(-direction.GetX(), direction.GetY()), -0.52359879f, 0.0f);
    if (camera.GetZ() < sLowestCamera)
        camera.SetZ(sLowestCamera);
    viewport.SetCamera(camera);

    screen = viewport.GetViewRectangle().GetTopLeft();
    FUN_00515921(viewport, screen, 0.0f, ground);
    mTileToTerrain.Apply(ground, mTopLeft);
    screen = viewport.GetViewRectangle().GetBottomLeft();
    FUN_00515921(viewport, screen, 0.0f, ground);
    mTileToTerrain.Apply(ground, mBottomLeft);
    screen = viewport.GetViewRectangle().GetTopRight();
    FUN_00515921(viewport, screen, 0.0f, ground);
    mTileToTerrain.Apply(ground, mTopRight);
    screen = viewport.GetViewRectangle().GetBottomRight();
    FUN_00515921(viewport, screen, 0.0f, ground);
    mTileToTerrain.Apply(ground, mBottomRight);

    length = mBottomRight.DistanceTo(mBottomLeft);
    if (length < sLongestFront)
        length = sLongestFront;
    distance = mBottomLeft.DistanceTo(mTopLeft);
    if (distance > length) {
        distance = length / distance;
        mTopLeft.SetX(mBottomLeft.GetX() + (mTopLeft.GetX() - mBottomLeft.GetX()) * distance);
        mTopLeft.SetY(mBottomLeft.GetY() + (mTopLeft.GetY() - mBottomLeft.GetY()) * distance);
    }
    distance = mBottomRight.DistanceTo(mTopRight);
    if (distance > length) {
        distance = length / distance;
        mTopRight.SetX(mBottomRight.GetX() + (mTopRight.GetX() - mBottomRight.GetX()) * distance);
        mTopRight.SetY(mBottomRight.GetY() + (mTopRight.GetY() - mBottomRight.GetY()) * distance);
    }
}

void FUN_00515921(const GEViewport &viewport, const GE2DPoint &screen, float z, GE2DPoint &ground)
{
    GE3DPoint front;
    GE3DPoint rear;
    GE3DPoint start;
    GE3DPoint end;
    GE3DPoint point;
    GE3DLine line;
    float at;
    KEPT scale = 1.0f / viewport.GetHalfWidth();
    front.SetX((screen.GetX() - viewport.GetXCenter()) * scale);
    front.SetY(-((screen.GetY() - viewport.GetYCenter()) * scale));
    front.SetZ(0.0f);
    rear.SetX(front.GetX());
    rear.SetY(front.GetY());
    rear.SetZ(1.0f);
    if (!DAT_00918ea8.mValues.mUnknown5b5) {
        viewport.DenormalizePerspectivePoint(front, viewport.GetFrontClippingDistance(), start);
        viewport.DenormalizePerspectivePoint(rear, viewport.GetRearClippingDistance(), end);
    } else {
        viewport.DenormalizeOrthographicPoint(front, start);
        viewport.DenormalizeOrthographicPoint(rear, end);
    }
    line.Define(start, end);
    if (line.SolveForZ(z, at, point) && at >= 0.0f) {
        ground.SetX(point.GetX());
        ground.SetY(point.GetY());
    } else {
        ground.SetX(end.GetX());
        ground.SetY(end.GetY());
    }
}

void EEMiniMap::FUN_00515a8e()
{
    mTerrainCriticalSection->Enter();
    FUN_00515ca1(0, kMiniMapTerrainSize, 0, kMiniMapTerrainSize);
    mUnknown12184 = true;
    mTerrainCriticalSection->Leave();
}

void EEMiniMap::FUN_00515ac4(S32 left, S32 right, S32 top, S32 bottom)
{
    GE2DPoint tile;
    GE2DPoint pixel;
    S32 firstX;
    S32 lastX;
    S32 firstY;
    S32 lastY;
    mTerrainCriticalSection->Enter();
    tile.SetX(left);
    tile.SetY(bottom);
    mTileToTerrain.Apply(tile, pixel);
    if (pixel.GetX() < 0.0f)
        firstX = 0;
    else if (pixel.GetX() > 128.0f)
        firstX = kMiniMapTerrainSize;
    else
        firstX = UMFloor(pixel.GetX());
    tile.SetX(left);
    tile.SetY(top);
    mTileToTerrain.Apply(tile, pixel);
    if (pixel.GetY() < 0.0f)
        firstY = 0;
    else if (pixel.GetY() > 128.0f)
        firstY = kMiniMapTerrainSize;
    else
        firstY = UMFloor(pixel.GetY());
    tile.SetX(right);
    tile.SetY(top);
    mTileToTerrain.Apply(tile, pixel);
    if (pixel.GetX() > 128.0f)
        lastX = kMiniMapTerrainSize;
    else if (pixel.GetX() < 0.0f)
        lastX = 0;
    else
        lastX = UMFloor(pixel.GetX());
    tile.SetX(right);
    tile.SetY(bottom);
    mTileToTerrain.Apply(tile, pixel);
    if (pixel.GetY() > 128.0f)
        lastY = kMiniMapTerrainSize;
    else if (pixel.GetY() < 0.0f)
        lastY = 0;
    else
        lastY = UMFloor(pixel.GetY());
    FUN_00515ca1(firstX, lastX, firstY, lastY);
    mUnknown12184 = true;
    mTerrainCriticalSection->Leave();
}

void EEMiniMap::FUN_00515ca1(S32 left, S32 right, S32 top, S32 bottom)
{
    GEColor color;
    mTerrainTexture->GetSurface()->Lock();
    U16 *pixels = (U16 *)mTerrainTexture->GetSurface()->GetMemoryAddress();
    U32 perRow = mTerrainTexture->GetSurface()->GetBytesPerRow() / 2;
    for (S32 y = top; y < bottom; y++) {
        for (S32 x = left; x < right; x++) {
            FUN_00514c21(x, y, color);
            pixels[y * perRow + x] = (U16)GEPackColor(kPixelFormatR5G6B5, color, 1.0f);
        }
    }
    mTerrainTexture->GetSurface()->Unlock();
}

void EEMiniMap::FUN_00515d68(EEUnit *unit, S32 x, S32 y, S32 newX, S32 newY)
{
    GE3DPoint tile;
    GE3DPoint newTile;
    GE3DPoint pixel;
    MMMapUnit mark;
    U32 color;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    EEUnitClass *unitClass = unit->mClass;
    U32 resource = unit->mResource;
    S32 pixelX = kOffTheMap;
    S32 pixelY = kOffTheMap;
    S32 newPixelX = kOffTheMap;
    S32 newPixelY = kOffTheMap;
    if (unitClass->mField_334 == kNoMark || x == newX && y == newY)
        return;
    if (unit->mComplexUnit != NULL && unit->mComplexUnit->FUN_005f3487() && unit->mPlayer != player)
        return;
    if (unit->mPlayer->mPlayerNumber == 0) {
        S32 row = unitClass->mField_334;
        color = GEPackColor(kPixelFormatA4R4G4B4, EEColorTable::FUN_00516a1e(row), 1.0f);
    } else
        color = GEPackColor(kPixelFormatA4R4G4B4, unit->mPlayer->mColor, 1.0f);
    mark.mPlayer = (U16)unit->mPlayer->mPlayerNumber;
    mark.mColor = (U16)color;
    if (unitClass->mClassType == 1 && (unitClass->mIndex == kForage || resource == 6 || resource == 5 || resource == 4))
        mark.mIsDeposit = 1;
    else
        mark.mIsDeposit = 0;
    if (x != kOffTheMap) {
        tile.SetX(unitClass->mField_194 * 0.5f + x);
        tile.SetY(unitClass->mField_194 * 0.5f + y);
        mTileToWorld.Apply(tile, pixel);
        pixelX = URound(pixel.GetX());
        pixelY = URound(pixel.GetY());
    }
    if (newX != kOffTheMap) {
        newTile.SetX(unitClass->mField_194 * 0.5f + newX);
        newTile.SetY(unitClass->mField_194 * 0.5f + newY);
        mTileToWorld.Apply(newTile, pixel);
        newPixelX = URound(pixel.GetX());
        newPixelY = URound(pixel.GetY());
    }
#ifdef PORT
    if (x != kOffTheMap && !IsInWorld(pixelX, pixelY)) {
        x = kOffTheMap;
        pixelX = pixelY = kOffTheMap;
    }
    if (newX != kOffTheMap && !IsInWorld(newPixelX, newPixelY)) {
        newX = kOffTheMap;
        newPixelX = newPixelY = kOffTheMap;
    }
    if (x == kOffTheMap && newX == kOffTheMap)
        return;
#endif
    if (newPixelX == pixelX && newPixelY == pixelY) {
        mark.mX = x;
        mark.mY = y;
        UListNode<MMMapUnit> *found = mUnits[pixelX][pixelY].Find(mark);
        if (found != NULL) {
            found->mData.mX = newX;
            found->mData.mY = newY;
        }
    } else {
        if (x != kOffTheMap) {
            mark.mX = x;
            mark.mY = y;
            UListNode<MMMapUnit> *found = mUnits[pixelX][pixelY].Find(mark);
            if (found != NULL)
                mUnits[pixelX][pixelY].Remove(found);
            FUN_005154d9(pixelX, pixelY);
        }
        if (newX != kOffTheMap) {
            mark.mX = newX;
            mark.mY = newY;
            UList<MMMapUnit> &units = mUnits[newPixelX][newPixelY];
            if (units.GetFirst() != NULL && units.GetFirst()->mData.mIsDeposit != 0)
                units.InsertAfter(units.GetFirst(), mark);
            else
                units.InsertFirst(mark);
            FUN_005154d9(newPixelX, newPixelY);
        }
    }
}
