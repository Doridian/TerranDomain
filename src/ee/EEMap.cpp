// EEMap: the game's map (docs/MAP.md).
#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GETextureSet.h"
#include "../lle/GEViewport.h"
#include "../lle/TMTimer.h"
#include "Class_0052aa81.h"
#include "EECliffTerrainTable.h"
#include "EEComplexUnit.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EETerrainColorTable.h"
#include "EETerrainTable.h"
#include "EETerrainTypeTable.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "../common/Spend.h"

#include <string.h>

const float EEMap::DAT_0082c550 = 0.40824828f;

EEMap::EEMap() : RTSMap(DAT_0082c550), FSPersistent(4)
{
    mDefaultTerrain = EETerrainTable::DAT_008d1fd0;
    FUN_005123b3();
}

EEMap::EEMap(S32 width, S32 height, U32 playerCount, S32 terrain) : RTSMap(DAT_0082c550), FSPersistent(4)
{
    FUN_005123b3();
    mDefaultTerrain = terrain;
    FUN_005119db(width, height, playerCount);
    mCliffTerrain = EECliffTerrainTable::DAT_008d1fe8;
}

EEMap::~EEMap()
{
    delete mUnitRegions;
    delete mEffectRegions;
    delete[] mTileArray;
    if (mSeenBy != NULL)
        delete[] mSeenBy;
    GETerrainMesh &mesh = mTerrainMesh;
    EETerrainTable::FUN_004d5d21(mTerrainMesh.GetGlobalWaterSetID())->FUN_004d5acb(mesh);
    U32 size = mSize + 1;
    for (U32 x = 0; x < size; x++) {
        for (U32 y = 0; y < size; y++) {
            if (mesh.GetIsValidTile(x, y) && EETerrainTable::FUN_004d5d21(GetTerrainMesh().GetTextureSetID(x, y)) != NULL)
                EETerrainTable::FUN_004d5d21(GetTerrainMesh().GetTextureSetID(x, y))->FUN_004d5acb(mesh);
        }
    }
}

RTSTile *EEMap::FUN_00511531(float height)
{
    U32 count = mPlayerCount;
    EETile *tile = &mTileArray[mNextTile];
    tile->mHeight = height;
    tile->mSeenBy = &mSeenBy[mNextTile * (count / 2 + count % 2)];
    mNextTile++;
    return tile;
}

void EEMap::FUN_00511577(U32 count)
{
    U32 words = mPlayerCount / 2 + mPlayerCount % 2;
    if (mTileArray != NULL) {
        delete[] mTileArray;
        delete[] mSeenBy;
        mTileArray = NULL;
        mSeenBy = NULL;
    }
    mTileArray = new EETile[count];
    mSeenBy = new U32[words * count];
    memset(mSeenBy, 0, words * count * sizeof(U32));
    mNextTile = 0;
    mTileCount = count;
}

void EEMap::FUN_00511694(U32 playerCount)
{
    U32 oldWords = mPlayerCount / 2 + mPlayerCount % 2;
    U32 words = playerCount / 2 + playerCount % 2;
    U32 size = oldWords;
    if (size >= words)
        size = words;
    size *= sizeof(U32);
    U32 *seenBy = new U32[FUN_00513ae5() * words];
    memset(seenBy, 0, FUN_00513ae5() * words * sizeof(U32));
    if (mSeenBy != NULL) {
        U32 index = 0;
        for (S32 y = 0; y < mSize; y++) {
            for (S32 x = 0; x < mSize; x++) {
                RTSTile *tile = GetTile(x, y);
                if (tile != NULL) {
                    memcpy(seenBy + index * words, mSeenBy + index * oldWords, size);
                    tile->mSeenBy = seenBy + index * words;
                    index++;
                }
            }
        }
        delete[] mSeenBy;
    }
    mSeenBy = seenBy;
    mPlayerCount = playerCount;
}

void EEMap::FUN_005117e6(RTSUnit *unit)
{
    EEComplexUnit *complexUnit = (EEComplexUnit *)unit;
    GE3DPoint location;
    if (complexUnit->mLink != NULL && complexUnit->mClass->mIndex != 0x167) {
        complexUnit->mModel.GetLocation().GetPosition(location);
        complexUnit->FUN_005ee7d7(location);
    }
}

void EEMap::FUN_0051183b(S32 x, S32 y)
{
    GETerrainMesh &mesh = mTerrainMesh;
    for (S32 tileY = y - 1; tileY <= y; tileY++) {
        for (S32 tileX = x - 1; tileX <= x; tileX++) {
            RTSTile *tile = FUN_004039ac(tileX, tileY);
            if (tile != NULL) {
                U2DPoint<S32> at(tileX, tileY);
                EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(mesh.GetTextureSetID(tileX, tileY));
                tile->FUN_0051a04e(terrain->mField_78, at, this);
            }
        }
    }
    S32 nearX;
    S32 nearY;
    if (!mesh.GetIsValidTile(x, y)) {
        if (y > mPlayableWidth && x > mPlayableWidth) {
            nearX = x - 1;
            nearY = y - 1;
        } else if (x > mPlayableHeight && y <= mPlayableWidth) {
            nearX = x - 1;
            nearY = y;
        } else if (y > mPlayableHeight && x <= mPlayableWidth) {
            nearX = x;
            nearY = y - 1;
        } else {
            nearX = x;
            nearY = y;
        }
    } else {
        nearX = x;
        nearY = y;
    }
    if (mesh.GetZ(x, y) < 0.0f) {
        mesh.SetWaterColorSet(x, y);
    } else {
        U32 terrain;
        if (mesh.GetIsValidTile(nearX - 1, nearY - 1))
            terrain = mesh.GetTextureSetID(nearX - 1, nearY - 1);
        else
            terrain = mesh.GetTextureSetID(nearX, nearY);
        S32 type = EETerrainTable::FUN_004d5d21(terrain)->mField_88;
        U32 colors = EETerrainTypeTable::FUN_00513be7(type)->GetColorSet();
        mesh.SetColorSet(x, y, colors);
    }
}

void EEMap::FUN_005119db(S32 width, S32 height, U32 playerCount)
{
    GETerrainMesh &mesh = mTerrainMesh;
    FUN_005182e2(width, height, playerCount, true);
    delete mUnitRegions;
    delete mEffectRegions;
    mUnitRegions = new RTSRegionTable<EEComplexUnit *>(this, 3);
    mEffectRegions = new EEEffectsTable(this, 10);
    mesh = mTerrainMesh;                            // itself
    U32 size = mSize + 1;
    U32 textures = EETerrainTable::FUN_004d5d21(mDefaultTerrain)->mUnknown40;
    U32 colors = EETerrainTypeTable::FUN_00513be7(EETerrainTable::FUN_004d5d21(mDefaultTerrain)->mField_88)->mUnknown04;
    for (U32 x = 0; x < size; x++) {
        for (U32 y = 0; y < size; y++) {
            if (mTerrainMesh.GetIsValidPoint(x, y))
                mTerrainMesh.SetColorSet(x, y, colors);
            if (mTerrainMesh.GetIsValidTile(x, y))
                FUN_00513941(x, y, textures, false);
        }
    }
}

FSPersistent *EEMap::CreateDefault() const
{
    return new EEMap;
}

void EEMap::FUN_00511b5b(EEPlayer *player, float x, float y, float radius, bool isOnce)
{
    std::vector<U2DPoint<S32> > points;
    SPEND(1, points.size());
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    if (EEComplexUnit::DAT_008b0fa8 == true) {
        bool isShown;
        if (isOnce)
            isShown = EEWorld::DAT_00918300.GetOwnPlayer() == player
                || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player)
                    && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && player->mUnknownb3f);
        else
            isShown = EEWorld::DAT_00918300.GetOwnPlayer() == player;
        FUN_00635288(GE3DPoint(x, y, 0.0f), radius, points);
        for (U32 i = 0; i < points.size(); i++) {
            if (mTerrainMesh.GetIsValidTile(points[i].GetX(), points[i].GetY())
                && mTerrainMesh.GetIsWaterTile(points[i].GetX(), points[i].GetY())) {
                if (isOnce == true)
                    player->FUN_00555f79(points[i]);
                else
                    player->FUN_00555fbc(points[i]);
                if (isShown) {
                    DAT_009428a8->FUN_005141e9(points[i].GetX(), points[i].GetY());
                    mesh.DereferenceTile(points[i].GetX(), points[i].GetY());
                }
            }
        }
    }
}

U32 EEMap::FUN_00511de6()
{
    U32 result = 0;
    U32 left = mChecksumPosition % GetSize();
    U32 bottom = mChecksumPosition / GetSize();
    U32 right = left + 64;
    U32 top = bottom + 64;
    for (U32 y = bottom; y < top; y++) {
        for (U32 x = left; x < right; x++) {
            RTSTile *tile = GetTile(x, y);
            if (tile != NULL) {
                result += tile->FUN_00519e7b(GetPlayerCount());
                result -= (S32)(mTerrainMesh.GetZ(x, y) * -1000.0f);
                result -= (S32)(mTerrainMesh.GetZ(x + 1, y) * -1000.0f);
                result += (S32)(mTerrainMesh.GetZ(x, y + 1) * 1000.0f);
                result -= (S32)(mTerrainMesh.GetZ(x + 1, y + 1) * -1000.0f);
            }
        }
    }
    if (right < mSize) {
        mChecksumPosition += 64;
    } else {
        mChecksumPosition = top * right;
        if (mChecksumPosition > mSize * mSize)
            mChecksumPosition = 0;
    }
    return result;
}

RTSTile *EEMap::FUN_00511f4d(const GE2DPoint &screen, S32 &x, S32 &y)
{
    float at;
    GE3DLine line;
    GE3DPoint point;
    FUN_00512075(screen, line);
    if (DAT_00918ea8.mValues.mUnknown5b5) {
        if (!line.SolveForZ(0.0f, at, point))
            point = line.GetStart();
        mTerrainMesh.GetClosestTile(point, x, y);
    return GetTile(x, y);
    } else {
        mTerrainMesh.GetClosestTile(line, x, y);
    return GetTile(x, y);
    }
}

bool EEMap::FUN_0051200b(U32 x, U32 y, GE3DPoint &location)
{
    if (GetTile(x, y) != NULL) {
        location.SetX(GetMiddle(x));
        location.SetY(GetMiddle(y));
        location.SetZ(mTerrainMesh.GetMeshZ(location.GetX(), location.GetY()));
        return true;
    }
    return false;
}

void EEMap::FUN_00512075(const GE2DPoint &screen, GE3DLine &line)
{
    GE3DPoint start;
    GE3DPoint end;
    KEPT scale = 1.0f / DAT_00919470.GetHalfWidth();
    GE3DPoint front;
    GE3DPoint rear;
    front.SetX((screen.GetX() - DAT_00919470.GetXCenter()) * scale);
    front.SetY(-((screen.GetY() - DAT_00919470.GetYCenter()) * scale));
    front.SetZ(0.0f);
    rear.SetX(front.GetX());
    rear.SetY(front.GetY());
    rear.SetZ(1.0f);
    if (!DAT_00918ea8.mValues.mUnknown5b5) {
        DAT_00919470.DenormalizePerspectivePoint(front, DAT_00919470.GetFrontClippingDistance(), start);
        DAT_00919470.DenormalizePerspectivePoint(rear, DAT_00919470.GetRearClippingDistance(), end);
    } else {
        DAT_00919470.DenormalizeOrthographicPoint(front, start);
        DAT_00919470.DenormalizeOrthographicPoint(rear, end);
    }
    line.Define(start, end);
}

void EEMap::FUN_004c0201(const GE3DPoint &point, GE3DPoint &ground)
{
    ground.SetX(point.GetX());
    ground.SetY(point.GetY());
    if (mTerrainMesh.GetIsValidTile(UMFloorUnsigned(point.GetX()), UMFloorUnsigned(point.GetY())))
        ground.SetZ(mTerrainMesh.GetMeshZ(point.GetX(), point.GetY()));
    else
        ground.SetZ(point.GetZ());
}

RTSTile *EEMap::FUN_004039ac(U32 x, U32 y)
{
    return GetTile(x, y);
}

KEPT EEMap::FUN_0051216a(const GETransformation &location)
{
    GE3DPoint ahead(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint behind(ahead);
    GE3DPoint groundAhead;
    GE3DPoint groundBehind;
    GEVector offset(0.0f, 0.65f, 0.0f);
    GEVector turned;
    location.Apply(offset, turned);
    ahead += turned;
    FUN_004c0201(ahead, groundAhead);
    offset.SetY(-0.65f);
    location.Apply(offset, turned);
    behind += turned;
    FUN_004c0201(behind, groundBehind);
    return UMArcCos((groundAhead.GetZ() - groundBehind.GetZ()) * (float)(-1.0f / 1.3f)) - 1.5707964f;
}

KEPT EEMap::FUN_00512257(const GETransformation &location)
{
    GE3DPoint right(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint left(right);
    GE3DPoint groundRight;
    GE3DPoint groundLeft;
    GEVector offset(0.65f, 0.0f, 0.0f);
    GEVector turned;
    location.Apply(offset, turned);
    right += turned;
    FUN_004c0201(right, groundRight);
    offset.SetX(-0.65f);
    location.Apply(offset, turned);
    left += turned;
    FUN_004c0201(left, groundLeft);
    return UMArcCos((groundRight.GetZ() - groundLeft.GetZ()) * (float)(-1.0f / 1.3f)) - 1.5707964f;
}

RTSTile *EEMap::FUN_00512344(const GE2DPoint &screen, U32 &x, U32 &y, bool waterToo)
{
    GE3DLine line;
    FUN_00512075(screen, line);
    return FUN_00518817(line, x, y, waterToo);
}

RTSTile *EEMap::FUN_0051237d(const GE2DPoint &screen, GE3DPoint &point, bool waterToo)
{
    GE3DLine line;
    FUN_00512075(screen, line);
    return FUN_005189ac(line, point, waterToo);
}

void EEMap::FUN_005123b3()
{
    mDefaultTerrain = 0;
    mRandom.SetSeed(TMGetTime());
    mUnitRegions = NULL;
    mEffectRegions = NULL;
    mTileArray = NULL;
    mSeenBy = NULL;
    mNextTile = 0;
    mTileCount = 0;
    mChecksumPosition = 0;
    FUN_0051371f();
    mUnknown181730 = 0;
    EETerrainTable::FUN_004d5d21(mTerrainMesh.GetGlobalWaterSetID())->FUN_004d579a(mTerrainMesh);
}

S32 EEMap::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    if (major == 0 && minor <= 0xcb) {
        EETerrainTable *defaultTerrain;
        result = RTSMap::Load(major, minor, file);
        if (result == keseOK) {
            result = file->Read(mDefaultTerrain);
            if (result == keseOK && EETerrainTable::FUN_004d5d21(mDefaultTerrain) == NULL)
                mDefaultTerrain = EETerrainTable::DAT_008d1fd0;
            defaultTerrain = EETerrainTable::FUN_004d5d21(mDefaultTerrain);
        } else if (EETerrainTable::DAT_008d1fd0 != -1) {
            defaultTerrain = EETerrainTable::FUN_004d5d21(EETerrainTable::DAT_008d1fd0);
        } else {
            defaultTerrain = NULL;
        }
        for (S32 x = 0; x < mSize; x++) {
            for (S32 y = 0; y < mSize; y++) {
                if (mTerrainMesh.GetIsValidTile(x, y)) {
                    EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(mTerrainMesh.GetTextureSetID(x, y));
                    if (terrain != NULL) {
                        U32 type = terrain->mField_78;
                        if (type != kTerrainCliff) {
                            FUN_004039ac(x, y)->FUN_0051a04e(type, U2DPoint<S32>(x, y), this);
                            terrain->FUN_004d579a(mTerrainMesh);
                        } else {
                            FUN_00513941(x, y, defaultTerrain->mUnknown40, false);
                            U32 defaultType = defaultTerrain->mField_78;
                            FUN_004039ac(x, y)->FUN_0051a04e(defaultType, U2DPoint<S32>(x, y), this);
                        }
                    } else {
                        FUN_00513941(x, y, defaultTerrain->mUnknown40, false);
                        U32 defaultType = defaultTerrain->mField_78;
                        GetTile(x, y)->FUN_0051a04e(defaultType, U2DPoint<S32>(x, y), this);
                    }
                }
            }
        }
        result = file->Read(mUnknown181730);
        mCliffTerrain = EECliffTerrainTable::DAT_008d1fe8;
    } else {
        EETerrainTable *defaultTerrain;
        result = RTSMap::Load(major, minor, file);
        if (result == keseOK) {
            result = file->Read(mDefaultTerrain);
            if (result == keseOK && EETerrainTable::FUN_004d5d21(mDefaultTerrain) == NULL)
                mDefaultTerrain = EETerrainTable::DAT_008d1fd0;
            defaultTerrain = EETerrainTable::FUN_004d5d21(mDefaultTerrain);
        } else if (EETerrainTable::DAT_008d1fd0 != -1) {
            defaultTerrain = EETerrainTable::FUN_004d5d21(EETerrainTable::DAT_008d1fd0);
        } else {
            defaultTerrain = NULL;
        }
        for (S32 x = 0; x < mSize; x++) {
            for (S32 y = 0; y < mSize; y++) {
                if (mTerrainMesh.GetIsValidTile(x, y)) {
                    EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(mTerrainMesh.GetTextureSetID(x, y));
                    if (terrain != NULL) {
                        U32 type = terrain->mField_78;
                        if (type != kTerrainCliff) {
                            GetTile(x, y)->FUN_0051a04e(type, U2DPoint<S32>(x, y), this);
                            terrain->FUN_004d579a(mTerrainMesh);
                        } else {
                            FUN_00513941(x, y, defaultTerrain->mUnknown40, false);
                            U32 defaultType = defaultTerrain->mField_78;
                            GetTile(x, y)->FUN_0051a04e(defaultType, U2DPoint<S32>(x, y), this);
                        }
                    } else {
                        FUN_00513941(x, y, defaultTerrain->mUnknown40, false);
                        U32 defaultType = defaultTerrain->mField_78;
                        GetTile(x, y)->FUN_0051a04e(defaultType, U2DPoint<S32>(x, y), this);
                    }
                }
            }
        }
        file->Read(mUnknown181730);
        result = file->Read(mCliffTerrain);
        if (EECliffTerrainTable::Get(mCliffTerrain) == NULL)
            mCliffTerrain = EECliffTerrainTable::DAT_008d1fe8;
    }
    delete mUnitRegions;
    delete mEffectRegions;
    mUnitRegions = new RTSRegionTable<EEComplexUnit *>(this, 3);
    mEffectRegions = new EEEffectsTable(this, 10);
    FUN_00512fb0(0, mSize, 0, mSize);
    return result;
}

RTSTile *EEMap::FUN_00512878(U32 major, U32 minor, FSFile *file, U32 x, U32 y)
{
    U32 terrain = 0;
    U32 unused = 0;
    EETile *tile = &mTileArray[mNextTile];
    tile->mSeenBy = mSeenBy + (mPlayerCount / 2 + mPlayerCount % 2) * mNextTile;
    mNextTile++;
    if (major == 0 && minor <= 0x2e) {
        file->Read(terrain);
        file->Read(unused);
        EETerrainTable *table = EETerrainTable::FUN_004d5d21(terrain);
        if (table != NULL)
            FUN_00513941(x, y, table->mUnknown40, true);
        else
            FUN_00513941(x, y, mDefaultTerrain, true);
    }
    tile->FUN_00519eb8(major, minor, file, mPlayerCount);
    return tile;
}

void EEMap::FUN_00512928(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP: ************************************************* MAP *********************************\n\n");
    for (S32 y = 0; y < mSize; y++) {
        for (S32 x = 0; x < mSize; x++) {
            RTSTile *tile = GetTile(x, y);
            if (tile != NULL) {
                fprintf(file, "Tile X(%d), Y(%d)\n", x, y);
                tile->FUN_00519ef5(file, mPlayerCount);
                fprintf(file, "\n");
            }
        }
    }
}

void EEMap::FUN_005129ce(EEPlayer *player, float x, float y, float radius, bool isOnce)
{
    std::vector<U2DPoint<S32> > points;
    SPEND(1, points.size());
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    if (EEComplexUnit::DAT_008b0fa8 == true) {
        bool isShown;
        if (isOnce)
            isShown = EEWorld::DAT_00918300.GetOwnPlayer() == player
                || (EEWorld::DAT_00918300.GetOwnPlayer()->FUN_00513b62(player)
                    && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknownb3f && player->mUnknownb3f);
        else
            isShown = EEWorld::DAT_00918300.GetOwnPlayer() == player;
        FUN_00635288(GE3DPoint(x, y, 0.0f), radius, points);
        for (U32 i = 0; i < points.size(); i++) {
            if (mTerrainMesh.GetIsValidTile(points[i].GetX(), points[i].GetY())
                && mTerrainMesh.GetIsWaterTile(points[i].GetX(), points[i].GetY())) {
                if (isOnce == true)
                    player->FUN_0055921b(points[i]);
                else
                    player->FUN_00559299(points[i]);
                if (isShown) {
                    DAT_009428a8->FUN_0051426e(points[i].GetX(), points[i].GetY());
                    mesh.ReferenceTile(points[i].GetX(), points[i].GetY());
                }
            }
        }
    }
}

void EEMap::FUN_00512c6a(S32 left, S32 right, S32 top, S32 bottom, U32 terrain, U32 colors)
{
    EETerrainTable *table = EETerrainTable::FUN_004d5d21(terrain);
    for (S32 y = top; y >= bottom; y--) {
        for (S32 x = left; x <= right; x++) {
            RTSTile *tile = GetTile(x, y);
            if (tile != NULL) {
                FUN_00513941(x, y, table->mUnknown40, true);
                tile->FUN_0051a04e(table->mField_78, U2DPoint<S32>(x, y), this);
            }
        }
    }
    FUN_00512dfb(left, right, top, bottom, colors);
}

void EEMap::FUN_00512d13(S32 x, S32 y, U32 terrain)
{
    EETerrainTable *table = EETerrainTable::FUN_004d5d21(terrain);
    RTSTile *tile = GetTile(x, y);
    if (tile != NULL) {
        tile->FUN_0051a04e(table->mField_78, U2DPoint<S32>(x, y), this);
        for (S32 i = x - 1; i < x + 1; i++) {
            for (S32 j = y - 1; j < y + 1; j++) {
                if (GetTile(i, j) != NULL)
                    FUN_00513941(i, j, table->mUnknown40, true);
            }
        }
        FUN_00512dfb(x - 1, x, y, y - 1, table->mField_88);
    }
}

void EEMap::FUN_00512dfb(S32 left, S32 right, S32 top, S32 bottom, U32 colors)
{
    EETerrainTypeTable *table = EETerrainTypeTable::FUN_00513be7(colors);
    for (S32 y = top; y >= bottom; y--) {
        for (S32 x = left; x <= right; x++) {
            if (FUN_004039ac(x, y) != NULL) {
                for (U32 corner = 0; corner < 4; corner++) {
                    // not those on the left and the bottom
                    if ((y == bottom && ((x == left && corner == 1) || (x != left && corner != 2 && corner != 3)))
                        || (y != bottom && (x != left || (corner != 0 && corner != 2)))) {
                        switch (corner) {
                        case 0:
                            if (mTerrainMesh.GetZ(x, y + 1) >= -mMaximumSlope)
                                mTerrainMesh.SetColorSet(x, y + 1, table->mUnknown04);
                            break;
                        case 1:
                            if (mTerrainMesh.GetZ(x + 1, y + 1) >= -mMaximumSlope)
                                mTerrainMesh.SetColorSet(x + 1, y + 1, table->mUnknown04);
                            break;
                        case 2:
                            if (mTerrainMesh.GetZ(x, y) >= -mMaximumSlope)
                                mTerrainMesh.SetColorSet(x, y, table->mUnknown04);
                            break;
                        case 3:
                            if (mTerrainMesh.GetZ(x + 1, y) >= -mMaximumSlope)
                                mTerrainMesh.SetColorSet(x + 1, y, table->mUnknown04);
                            break;
                        }
                    }
                }
            }
        }
    }
}

void EEMap::FUN_00512fb0(U32 left, U32 right, U32 bottom, U32 top)
{
    URandom random(0);
    GEVector toFront(0.0f, -1.0f, 1.0f);
    GEVector toRight(1.0f, 0.0f, 1.0f);
    S32 terrains[32][32];
    float limit = mMaximumSlope * 1.5f - 0.0001f;
    toFront.Normalize();
    toRight.Normalize();
    random.SetSeed(0);
    EECliffTerrainTable *cliff = EECliffTerrainTable::GetRow(mCliffTerrain);
    for (S32 i = 0; i < 32; i++) {
        for (S32 j = 0; j < 32; j++)
            terrains[i][j] = ((URandomIntegers &)random).Generate(0, cliff->GetLast() - cliff->GetFirst()) + cliff->GetFirst();
    }
    U32 x;
    U32 y;
    for (x = left; x < right; x++) {
        for (y = bottom; y < top; y++) {
            RTSTile *tile = FUN_004039ac(x, y);
#ifdef PORT
            // Space never becomes a cliff. The Art of Conquest only doesn't count what is outside of the map for it
            // (aoc:0051d5e8), and has one where the ground beside it is steep.
            if (tile != NULL && tile->mTerrainType == kTerrainSpace)
                continue;
#endif
            if (tile != NULL) {
                KEPT highest = mTerrainMesh.GetZ(x, y);
                float lowest = highest;
                float z = mTerrainMesh.GetZ(x, y + 1);
                if (z < lowest)
                    lowest = z;
                if (z > highest)
                    highest = z;
                z = mTerrainMesh.GetZ(x + 1, y);
                if (z < lowest)
                    lowest = z;
                if (z > highest)
                    highest = z;
                z = mTerrainMesh.GetZ(x + 1, y + 1);
                if (z < lowest)
                    lowest = z;
                if (z > highest)
                    highest = z;
                if (highest >= mMaximumSlope && highest - lowest >= limit) {
                    tile->FUN_0051a04e(kTerrainCliff, U2DPoint<S32>(x, y), this);
                    for (S32 nearX = x - 1; nearX < (S32)(x + 1); nearX++) {
                        for (S32 nearY = y - 1; nearY < (S32)(y + 1); nearY++) {
                            if (FUN_004039ac(nearX, nearY) != NULL) {
                                GEVector normal(*mTerrainMesh.GetVertexNormal(nearX, nearY));
                                normal += *mTerrainMesh.GetVertexNormal(nearX + 1, nearY);
                                normal += *mTerrainMesh.GetVertexNormal(nearX, nearY + 1);
                                normal += *mTerrainMesh.GetVertexNormal(nearX + 1, nearY + 1);
                                normal.Scale(0.25f, normal);
                                S32 terrain;
                                KEPT front = toFront.DotProduct(normal);
                                KEPT side = toRight.DotProduct(normal);
                                if (1.0f - front < 0.075f)
                                    terrain = cliff->GetFirst();
                                else if (1.0f - side < 0.075f)
                                    terrain = cliff->GetLast();
                                else
                                    terrain = terrains[nearX % 32][nearY % 32];
                                FUN_00513941(nearX, nearY, EETerrainTable::FUN_004d5d21(terrain)->mUnknown40, true);
                            }
                        }
                    }
                    FUN_00512dfb(x - 1, x, y, y - 1, EETerrainTable::FUN_004d5d21(cliff->GetFirst())->mField_88);
                }
            }
        }
    }
    for (x = left; x < right; x++) {
        for (y = bottom; y < top; y++) {
            RTSTile *tile = FUN_004039ac(x, y);
#ifdef PORT
            if (tile != NULL && tile->mTerrainType == kTerrainSpace)
                continue;
#endif
            if (tile != NULL && tile->mTerrainType != kTerrainCliff) {
                // how many of the four around its corner look like cliffs, or are outside
                U32 count = 0;
                if (FUN_004039ac(x, y) == NULL) {
                    count++;
                } else {
                    U32 textures = mTerrainMesh.GetTextureSetID(x, y);
                    for (S32 i = cliff->GetFirst(); i <= cliff->GetLast(); i++) {
                        if (EETerrainTable::FUN_004d5d21(i)->mUnknown40 == textures) {
                            count++;
                            break;
                        }
                    }
                }
                if (GetTile(x - 1, y) == NULL) {
                    count++;
                } else {
                    U32 textures = mTerrainMesh.GetTextureSetID(x - 1, y);
                    for (S32 i = cliff->GetFirst(); i <= cliff->GetLast(); i++) {
                        if (EETerrainTable::FUN_004d5d21(i)->mUnknown40 == textures) {
                            count++;
                            break;
                        }
                    }
                }
                if (GetTile(x, y - 1) == NULL) {
                    count++;
                } else {
                    U32 textures = mTerrainMesh.GetTextureSetID(x, y - 1);
                    for (S32 i = cliff->GetFirst(); i <= cliff->GetLast(); i++) {
                        if (EETerrainTable::FUN_004d5d21(i)->mUnknown40 == textures) {
                            count++;
                            break;
                        }
                    }
                }
                if (GetTile(x - 1, y - 1) == NULL) {
                    count++;
                } else {
                    U32 textures = mTerrainMesh.GetTextureSetID(x - 1, y - 1);
                    for (S32 i = cliff->GetFirst(); i <= cliff->GetLast(); i++) {
                        if (EETerrainTable::FUN_004d5d21(i)->mUnknown40 == textures) {
                            count++;
                            break;
                        }
                    }
                }
                if (count >= 3)
                    tile->FUN_0051a04e(kTerrainCliff, U2DPoint<S32>(x, y), this);
            }
        }
    }
}

void EEMap::FUN_0051357b(U32 left, U32 right, U32 bottom, U32 top)
{
    GEVector toRight(1.0f, 0.0f, 0.5f);
    GEVector toFront(0.0f, -1.0f, 0.5f);
    float limit = mMaximumSlope * 1.5f;
    toFront.Normalize();                            // both without a use
    toRight.Normalize();
    for (U32 x = left; x < right; x++) {
        for (U32 y = bottom; y < top; y++) {
            RTSTile *tile = FUN_004039ac(x, y);
            if (tile != NULL) {
                KEPT highest = mTerrainMesh.GetZ(x, y);
                float lowest = highest;
                float z = mTerrainMesh.GetZ(x, y + 1);
                if (z < lowest)
                    lowest = z;
                if (z > highest)
                    highest = z;
                z = mTerrainMesh.GetZ(x + 1, y);
                if (z < lowest)
                    lowest = z;
                if (z > highest)
                    highest = z;
                z = mTerrainMesh.GetZ(x + 1, y + 1);
                if (z < lowest)
                    lowest = z;
                if (z > highest)
                    highest = z;
                if (highest - lowest < limit && tile->mTerrainType == kTerrainCliff) {
                    FUN_00512d13(x, y, mDefaultTerrain);
                    U2DPoint<S32> at(x, y);
                    EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(mDefaultTerrain);
                    tile->FUN_0051a04e(terrain->mField_78, at, this);
                }
            }
        }
    }
}

void EEMap::FUN_0051371f()
{
    std::vector<GEColor> colors;
    std::vector<U32> colorSet;
    GETerrainMesh &mesh = mTerrainMesh;
    U32 water = 0;
    U32 id;
    SPEND(8, kNoItems.size());
    for (U32 i = 0; i < EETerrainTable::GetCount(); i++) {
        EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(i);
        GETextureSet *textures = NULL;
        if (terrain != NULL) {
            textures = new GETextureSet(terrain->GetTexturesWide(), terrain->GetTexturesHigh(), terrain->GetTilesPerTexture());
            mesh.RegisterTextureSet(textures, id);
            if (terrain->mField_84 == true)
                water = id;
            terrain->FUN_004d5a54(textures);
            terrain->mUnknown40 = id;
        } else {
            mesh.RegisterTextureSet(textures, id);
        }
    }
    for (U32 j = 0; j < EETerrainTypeTable::FUN_00513c0a(); j++) {
        EETerrainTypeTable *type = EETerrainTypeTable::FUN_00513be7(j);
        if (type != NULL) {
            colorSet.clear();
            for (S32 color = type->mField_6c; color <= type->mField_70; color++)
                colorSet.push_back(color);
            mesh.RegisterColorSet(colorSet, id);
            type->mUnknown04 = id;
        }
    }
    for (U32 k = 0; k < EETerrainColorTable::FUN_00513bac(); k++) {
        EETerrainColorTable *color = EETerrainColorTable::FUN_00513bc4(k);
        if (color != NULL)
            colors.push_back(color->GetColor());
    }
    EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(water);
    EETerrainTypeTable *type = EETerrainTypeTable::FUN_00513be7(terrain->mField_88);
    mesh.SetGlobalWaterState(water, type->mUnknown04, terrain->mField_a8,
                             -(GetMaximumSlope() * terrain->mField_ac));
    mesh.SetColorTable(colors);
}

S32 EEMap::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = RTSMap::Save(major, minor, file);
    if (result == keseOK) {
        result = file->Write(mDefaultTerrain);
        if (result == keseOK) {
            result = file->Write(mUnknown181730);
            if (result == keseOK)
                result = file->Write(mCliffTerrain);
        }
    }
    return result;
}

void EEMap::FUN_00513923(S32 cliffTerrain)
{
    mCliffTerrain = cliffTerrain;
    FUN_00512fb0(0, mSize, 0, mSize);
}

void EEMap::FUN_00513941(U32 x, U32 y, U32 terrain, bool hasOld)
{
    if (hasOld == true)
        EETerrainTable::FUN_004d5d21(mTerrainMesh.GetTextureSetID(x, y))->FUN_004d5acb(mTerrainMesh);
    EETerrainTable::FUN_004d5d21(terrain)->FUN_004d579a(mTerrainMesh);
    mTerrainMesh.SetTextureSet(x, y, EETerrainTable::FUN_004d5d21(terrain)->mUnknown40);
}

RTSTile *EEMap::FUN_0040dd00(const U2DPoint<S32> &at)
{
    return GetTile(at.GetX(), at.GetY());
}
