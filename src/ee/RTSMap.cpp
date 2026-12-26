// RTSMap: the engine's part of the map (docs/MAP.md).
#include "RTSMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/TSScheduler.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEDoppelgangerManager.h"
#include "EEWorld.h"
#include "RTSUnit.h"

#include <math.h>

static UString DAT_00913098("RTSMap-MapWidth");
static UString DAT_00913080("RTSMap-MapHeight");
static UString DAT_00913070("RTSMap-VertexColorIndex");

const float RTSMap::DAT_0082c5f0 = 0.7f;
float RTSMap::DAT_009130e4;

RTSMap::RTSMap(float height) : mMaximumSlope(height), mUnknown1816dc(0.0f), mUnknown1816e0(0.0f), mIsCreated(false)
{
    mUnknown1816d0 = 0;
    mTiles = NULL;
    mUnknown1816e4 = 0;
    mUnknown1816e8 = 0;
    mPlayableHeight = 0;
    mPlayableWidth = 0;
    mSize = 0;
    mLeftEdge = 0;
    mRightEdge = 0;
    ES_VERIFY_AT("C:\\sssi development\\RTS Engine\\Map\\RTSMap.cpp", 0x91, TSScheduler::CreateCriticalSection(this->mCriticalSectionForColoredRectangles) == keseOK);
    DAT_009130e4 = GetMaximumSlope();
}

RTSMap::~RTSMap()
{
    FUN_00519015();
    TSScheduler::DestroyCriticalSection(mCriticalSectionForColoredRectangles);
}

S32 RTSMap::FUN_005177a0(S32 left, S32 right, S32 y, float slope, float part)
{
    float whole = slope;
    U32 steps = UMFloorUnsigned(slope / (slope * part));
    S32 distance = 0;
    U32 step = 1;
    bool isChanged;
    do {
        isChanged = false;
        distance++;
        if (step == steps)
            slope = whole;
        else
            slope = step++ * whole * part;
        S32 first = left - distance;
        S32 last = right + distance + 1;
        S32 row = y - distance;
        for (S32 x = first; x <= last; x++) {
            if (x == first) {
                if (FUN_00518090(x, row, x + 1, row + 1, slope) != 0) {
                    if (distance > mUnknown1816e4)
                        mUnknown1816e4 = distance;
                    isChanged = true;
                }
            } else if (x == last) {
                if (FUN_00518090(x, row, x - 1, row + 1, slope) != 0) {
                    if (distance > mUnknown1816e8)
                        mUnknown1816e8 = distance;
                    isChanged = true;
                }
            } else {
                if (FUN_00518090(x, row, x, row + 1, slope) != 0)
                    isChanged = true;
            }
        }
    } while (isChanged);
    return y - distance;
}

S32 RTSMap::FUN_005178cb(S32 left, S32 right, S32 y, float slope, float part)
{
    float whole = slope;
    U32 steps = UMFloorUnsigned(slope / (slope * part));
    S32 distance = 0;
    U32 step = 1;
    bool isChanged;
    do {
        isChanged = false;
        distance++;
        if (step == steps)
            slope = whole;
        else
            slope = step++ * whole * part;
        S32 first = left - distance;
        S32 last = right + distance + 1;
        S32 row = y + distance + 1;
        for (S32 x = first; x <= last; x++) {
            if (x == first) {
                if (FUN_00518090(x, row, x + 1, row - 1, slope) != 0) {
                    mUnknown1816e4 = distance;
                    isChanged = true;
                }
            } else if (x == last) {
                if (FUN_00518090(x, row, x - 1, row - 1, slope) != 0) {
                    mUnknown1816e8 = distance;
                    isChanged = true;
                }
            } else {
                if (FUN_00518090(x, row, x, row - 1, slope) != 0)
                    isChanged = true;
            }
        }
    } while (isChanged);
    return y + distance;
}

S32 RTSMap::FUN_005179f9(S32 x, S32 top, S32 bottom, float slope, float part)
{
    float whole = slope;
    U32 steps = UMFloorUnsigned(slope / (slope * part));
    U32 step = 1;
    S32 distance = 0;
    bool isChanged = true;
    while (isChanged || mUnknown1816e4 > distance) {
        isChanged = false;
        distance++;
        if (step == steps)
            slope = whole;
        else
            slope = step++ * whole * part;
        S32 first = bottom - distance;
        S32 last = top + distance + 1;
        S32 column = x - distance;
        for (S32 y = last; y >= first; y--) {
            if (y == last) {
                if (FUN_00518090(column, y, column + 1, y - 1, slope) != 0)
                    isChanged = true;
            } else if (y == first) {
                if (FUN_00518090(column, y, column + 1, y + 1, slope) != 0)
                    isChanged = true;
            } else {
                if (FUN_00518090(column, y, column + 1, y, slope) != 0)
                    isChanged = true;
            }
        }
    }
    return mUnknown1816e4 > distance ? x - mUnknown1816e4 : x - distance;
}

S32 RTSMap::FUN_00517b09(S32 x, S32 top, S32 bottom, float slope, float part)
{
    float whole = slope;
    U32 steps = UMFloorUnsigned(slope / (slope * part));
    S32 distance = 0;
    U32 step = 1;
    bool isChanged = true;
    while (isChanged || mUnknown1816e8 > distance) {
        isChanged = false;
        distance++;
        if (step == steps)
            slope = whole;
        else
            slope = step++ * whole * part;
        S32 first = bottom - distance;
        S32 last = top + distance + 1;
        S32 column = x + distance + 1;
        for (S32 y = last; y >= first; y--) {
            if (y == last) {
                if (FUN_00518090(column, y, column - 1, y - 1, slope) != 0)
                    isChanged = true;
            } else if (y == first) {
                if (FUN_00518090(column, y, column - 1, y + 1, slope) != 0)
                    isChanged = true;
            } else {
                if (FUN_00518090(column, y, column - 1, y, slope) != 0)
                    isChanged = true;
            }
        }
    }
    if (mUnknown1816e8 > distance)
        return x + mUnknown1816e8;
    return x + distance;
}

#define LOWER(a, b) ((a) < (b) ? (a) : (b))

#ifndef PORT
#pragma optimize("g", off)
#endif
S32 RTSMap::FUN_00517c10(U32 x, U32 y)
{
    float topLeft;
    float bottomLeft;
    RTSTile *tile = GetTile(x, y);
    S32 count = 0;
    if (tile != NULL) {
        float topRight;
        float bottomRight;
        float least;
        bottomLeft = mTerrainMesh.GetZ(x, y);
        bottomRight = mTerrainMesh.GetZ(x + 1, y);
        topLeft = mTerrainMesh.GetZ(x, y + 1);
        topRight = mTerrainMesh.GetZ(x + 1, y + 1);
        least = LOWER(bottomLeft, LOWER(bottomRight, LOWER(topLeft, topRight)));
        if (bottomLeft - least >= 0.4f)
            count++;
        if (bottomRight - least >= 0.4f)
            count++;
        if (topLeft - least >= 0.4f)
            count++;
        if (topRight - least >= 0.4f)
            count++;
    }
    return count;
}
#ifndef PORT
#pragma optimize("", on)
#endif

void RTSMap::FUN_00517e3a()
{
    for (S32 y = 0; y < mSize; y++) {
        for (S32 x = 0; x < mSize; x++) {
            RTSTile *tile = mTiles[mSize * y + x];
            if (tile != NULL) {
                for (U32 i = 1; i < mPlayerCount; i++) {
                    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
                    if (tile->FUN_0040f478(player->GetPlayerNumber()) == 1)
                        tile->FUN_0051979c(0, player);
                }
            }
        }
    }
    for (U32 i = 1; i < mPlayerCount; i++)
        DAT_00913b60.FUN_0040e926(EEWorld::DAT_00918300.GetPlayer(i));
}

void RTSMap::FUN_00517f12()
{
    mUnknown1816c0.clear();
}

void RTSMap::FUN_00517f1d(S32 x, S32 y)
{
    for (S32 tileY = y - 1; tileY <= y; tileY++) {
        for (S32 tileX = x - 1; tileX <= x; tileX++) {
            if (mTerrainMesh.GetIsValidTile(tileX, tileY)) {
                RTSTile *tile = GetTile(tileX, tileY);
                float height = LOWER(mTerrainMesh.GetZ(tileX, tileY), mTerrainMesh.GetZ(tileX + 1, tileY));
                height = LOWER(height, mTerrainMesh.GetZ(tileX, tileY + 1));
                height = LOWER(height, mTerrainMesh.GetZ(tileX + 1, tileY + 1));
                tile->mHeight = height;
                if (height < 0.0f)
                    mTerrainMesh.SetIsWater(tileX, tileY, true);
                else
                    mTerrainMesh.SetIsWater(tileX, tileY, false);
                for (RTSTUnitList *unit = tile->mFirstUnit; unit != NULL; unit = unit->mNext)
                    FUN_005117e6(unit->mUnit);
            }
        }
    }
}

S32 RTSMap::FUN_00518090(U32 x, U32 y, U32 fromX, U32 fromY, float slope)
{
    S32 result = 0;
    float before;
    if (mTerrainMesh.GetIsValidPoint(x, y) && mTerrainMesh.GetIsValidPoint(fromX, fromY)) {
        if (slope != 0.0f) {
            S32 dx = x - fromX;
            S32 dy = y - fromY;
            slope = (float)sqrt((float)(dy * dy) + (float)(dx * dx)) * slope;
            float z = mTerrainMesh.GetZ(x, y);
            float from = mTerrainMesh.GetZ(fromX, fromY);
            if (z < from) {
                float limit = from - slope;
                if (z < limit) {
                    before = mTerrainMesh.GetZ(x, y);
                    if (limit > -0.01f && limit < 0.01f)
                        limit = 0.0f;
                    mTerrainMesh.SetZ(x, y, limit);
                    result = -1;
                }
            } else {
                float limit = from + slope;
                if (z > limit) {
                    before = mTerrainMesh.GetZ(x, y);
                    if (limit > -0.01f && limit < 0.01f)
                        limit = 0.0f;
                    mTerrainMesh.SetZ(x, y, limit);
                    result = 1;
                }
            }
        } else {
            before = mTerrainMesh.GetZ(x, y);
            mTerrainMesh.SetZ(x, y, mTerrainMesh.GetZ(fromX, fromY));
            result = 1;
        }
        if (result != 0) {
            FUN_00517f1d(x, y);
            if ((before < 0.0f && mTerrainMesh.GetZ(x, y) >= 0.0f) || mTerrainMesh.GetZ(x, y) < 0.0f)
                FUN_0051183b(x, y);
        }
    }
    return result;
}

void RTSMap::FUN_005182e2(S32 width, S32 height, U32 playerCount, bool withTiles)
{
    S32 last = height;
    S32 first = height - 1;
    bool isWideningLeft = true;
    bool isWideningRight = true;
    if (mIsCreated)
        FUN_00519015();
    mPlayableWidth = width;
    mPlayableHeight = height;
    mSize = width + height;
    mLeftEdge = height - 1;
    mPlayerCount = playerCount;
    mRightEdge = mSize + width - 1;
    mIsCreated = true;
    mUnknown1816dc = 84.0f;
    mUnknown1816e0 = 42.0f;
    U32 count = mSize * mSize;
    FUN_00511577(count);
    mTiles = new RTSTile *[count];
    for (S32 y = 0; y < mSize; y++) {
        if (withTiles) {
            for (S32 x = 0; x < mSize; x++)
                mTiles[mSize * y + x] = x >= first && x < last + 1 ? FUN_00511531(0.0f) : NULL;
        }
        if (isWideningLeft) {
            if (first != 0)
                first--;
            else
                isWideningLeft = false;
        } else {
            first++;
        }
        if (isWideningRight) {
            last++;
            if (last == mSize) {
                last = mSize - 1;
                isWideningRight = false;
            }
        } else {
            last--;
        }
    }
    mTerrainMesh.CreateFlatMesh(width, height);
}

void RTSMap::FUN_00518435()
{
    mColoredRectangles.size();                      // twice without a use, for less inlining
    mColoredRectangles.size();
    for (S32 i = mColoredRectangles.size() - 1; i >= 0; i--) {
        S32 width = mColoredRectangles[i].mRight;
        width -= mColoredRectangles[i].mLeft;
        for (S32 y = mColoredRectangles[i].mBottom, row = 0; y < mColoredRectangles[i].mTop; y++, row++) {
            for (S32 x = mColoredRectangles[i].mLeft, column = 0; x < mColoredRectangles[i].mRight; x++, column++) {
                if (mTerrainMesh.GetIsValidPoint(x, y))
                    mTerrainMesh.SetColorFromColorTableIndex(x, y, mColoredRectangles[i].mColors[row * width + column]);
            }
        }
    }
    mColoredRectangles.clear();
}

RTSTile *RTSMap::FUN_005185ca(const GE3DPoint &point, S32 &x, S32 &y)
{
    mTerrainMesh.GetClosestTile(point, x, y);
    return GetTile(x, y);
}

bool RTSMap::FUN_00518610(U32 x, U32 y)
{
    if (GetTile(x, y) != NULL) {
        float lowest = mTerrainMesh.GetZ(x, y);
        float highest = lowest;
        float z = mTerrainMesh.GetZ(x + 1, y);
        if (z < lowest)
            lowest = z;
        if (z > highest)
            highest = z;
        z = mTerrainMesh.GetZ(x, y + 1);
        if (z < lowest)
            lowest = z;
        if (z > highest)
            highest = z;
        z = mTerrainMesh.GetZ(x + 1, y + 1);
        if (z < lowest)
            lowest = z;
        if (z > highest)
            highest = z;
        if (highest - lowest <= DAT_0082c5f0 * mMaximumSlope)
            return true;
    }
    return false;
}

bool RTSMap::FUN_0051871b(U32 x, U32 y, U32 distance)
{
    U32 across = UMFloorUnsigned((float)sqrt((double)(distance * distance) + (double)(distance * distance)) + 0.5f);
    bool result = false;
    if (GetTile(x - across, y) != NULL && GetTile(x + across, y) != NULL
        && GetTile(x, y - across) != NULL && GetTile(x, y + across) != NULL)
        result = true;
    return result;
}

RTSTile *RTSMap::FUN_00518817(const GE3DLine &line, U32 &x, U32 &y, bool waterToo)
{
    bool isOnWater = false;
    GE3DPoint point;
    RTSTile *tile = NULL;
    float waterAt = 1.0f;
    float groundAt;
    if (waterToo) {
        if (line.SolveForZ(0.0f, waterAt) && waterAt >= 0.0f && waterAt <= 1.0f) {
            isOnWater = true;
            line.GetPointAt(waterAt, point);
            U32 waterX = UMFloor(point.GetX());
            U32 waterY = UMFloor(point.GetY());
            tile = GetTile(waterX, waterY);
            if (tile != NULL) {
                x = waterX;
                y = waterY;
            } else {
                isOnWater = false;
            }
        } else {
            isOnWater = false;
        }
    }
    if (mTerrainMesh.Intersects(line, groundAt) && (!waterToo || !isOnWater || groundAt < waterAt)) {
        line.GetPointAt(groundAt, point);
        x = UMFloor(point.GetX());
        y = UMFloor(point.GetY());
        tile = GetTile(x, y);
    }
    return tile;
}

RTSTile *RTSMap::FUN_005189ac(const GE3DLine &line, GE3DPoint &point, bool waterToo)
{
    RTSTile *tile = NULL;
    GE3DPoint onWater;
    bool isOnWater = false;
    float waterAt = 1.0f;
    float groundAt;
    if (waterToo) {
        if (line.SolveForZ(0.0f, waterAt) && waterAt >= 0.0f && waterAt <= 1.0f) {
            isOnWater = true;
            line.GetPointAt(waterAt, onWater);
            tile = GetTile(UMFloor(onWater.GetX()), UMFloor(onWater.GetY()));
            if (tile != NULL)
                point = onWater;
            else
                isOnWater = false;
        } else {
            isOnWater = false;
        }
    }
    if (mTerrainMesh.Intersects(line, groundAt) && (!waterToo || !isOnWater || groundAt < waterAt)) {
        line.GetPointAt(groundAt, point);
        tile = GetTile(UMFloor(point.GetX()), UMFloor(point.GetY()));
    }
    return tile;
}

const GEColor &RTSMap::FUN_00518b3c(U32 x, U32 y, S32 corner)
{
    switch (corner) {
    case 0:
        y++;
        break;
    case 1:
        y++;
        x++;
        break;
    case 3:
        x++;
        break;
    }
    return mTerrainMesh.GetVertexColor(x, y);
}

S32 RTSMap::Load(U32 major, U32 minor, FSFile *file)
{
    bool isWideningLeft = true;
    bool isWideningRight = true;
    S32 result = file->Read(mPlayableWidth);
    if (result == keseOK) {
        result = file->Read(mPlayableHeight);
        if (result == keseOK) {
            result = file->Read(mPlayerCount);
            if (result == keseOK) {
                FUN_005182e2(mPlayableWidth, mPlayableHeight, mPlayerCount, false);
                S32 last = mPlayableHeight;
                S32 first = mPlayableHeight - 1;
                for (S32 y = 0; y < mSize; y++) {
                    for (S32 x = 0; x < mSize; x++)
                        mTiles[mSize * y + x] = x >= first && x < last + 1 ? FUN_00512878(major, minor, file, first + x, y) : NULL;
                    if (isWideningLeft) {
                        if (first != 0)
                            first--;
                        else
                            isWideningLeft = false;
                    } else {
                        first++;
                    }
                    if (isWideningRight) {
                        last++;
                        if (last == mSize) {
                            isWideningRight = false;
                            last = mSize - 1;
                        }
                    } else {
                        last--;
                    }
                }
                result = mTerrainMesh.Load(major, minor, *file);
            }
        }
    }
    return result;
}

void RTSMap::FUN_00518cb8(S32 &left, S32 &right, S32 &top, S32 &bottom, float z, float limit, float slope, float part, bool isSet)
{
    bool isDone = !isSet;
    mUnknown1816e4 = 0;
    mUnknown1816e8 = 0;
    for (S32 y = top + 1; y >= bottom; y--) {
        for (S32 x = left; x <= right + 1; x++) {
            if (mTerrainMesh.GetIsValidPoint(x, y)) {
                if (!isDone) {
                    float before = mTerrainMesh.GetZ(x, y);
                    mTerrainMesh.SetZ(x, y, z);
                    FUN_00517f1d(x, y);
                    if ((before < 0.0f && mTerrainMesh.GetZ(x, y) >= 0.0f) || mTerrainMesh.GetZ(x, y) < 0.0f)
                        FUN_0051183b(x, y);
                    isDone = true;
                }
                if (x == left && y == top + 1) {
                } else if (x == left) {
                    FUN_00518090(x, y, x, y + 1, limit);
                    FUN_00518090(x, y, x + 1, y + 1, limit);
                } else if (y == top + 1) {
                    FUN_00518090(x, y, x - 1, y, limit);
                } else {
                    FUN_00518090(x, y, x - 1, y + 1, limit);
                    FUN_00518090(x, y, x - 1, y, limit);
                    FUN_00518090(x, y, x, y + 1, limit);
                }
            }
        }
    }
    S32 newTop = FUN_005178cb(left, right, top, slope, part);
    S32 newBottom = FUN_005177a0(left, right, bottom, slope, part);
    S32 newLeft = FUN_005179f9(left, top, bottom, slope, part);
    S32 newRight = FUN_00517b09(right, top, bottom, slope, part);
    S32 row;
    S32 column;
    for (row = newBottom - 1; row <= newTop + 1; row++) {
        for (column = newLeft - 1; column <= newRight + 1; column++) {
            if (mTerrainMesh.GetIsValidPoint(column, row))
                mTerrainMesh.ComputeVertexNormal(column, row);
        }
    }
    for (row = newBottom - 1; row <= newTop + 1; row++) {
        for (column = newLeft - 1; column <= newRight + 1; column++) {
            if (mTerrainMesh.GetIsValidTile(column, row))
                mTerrainMesh.ComputeShorelines(column, row);
        }
    }
    left = newLeft;
    top = newTop;
    right = newRight;
    bottom = newBottom;
}

void RTSMap::FUN_00519015()
{
    delete[] mTiles;
}

void RTSMap::FUN_00519022(RTSPlayer *player)
{
    for (S32 x = 0; x < mSize; x++) {
        for (S32 y = 0; y < mSize; y++) {
            RTSTile *tile = GetTile(x, y);
            if (tile != NULL && tile->FUN_0040f478(player->GetPlayerNumber()) > 0)
                tile->FUN_0051979c(1, player);
        }
    }
}

void RTSMap::FUN_005190ae(RTSPlayer *player)
{
    for (S32 x = 0; x < mSize; x++) {
        for (S32 y = 0; y < mSize; y++) {
            RTSTile *tile = GetTile(x, y);
            if (tile != NULL && tile->FUN_0040f478(player->GetPlayerNumber()) == 0)
                tile->FUN_0051979c(1, player);
        }
    }
}

S32 RTSMap::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = file->Write(mPlayableWidth);
    if (result == keseOK) {
        result = file->Write(mPlayableHeight);
        if (result == keseOK) {
            result = file->Write(mPlayerCount);
            if (result == keseOK) {
                for (S32 y = 0; y < mSize && result == keseOK; y++) {
                    for (S32 x = 0; x < mSize && result == keseOK; x++) {
                        RTSTile *tile = mTiles[mSize * y + x];
                        if (tile != NULL)
                            result = tile->FUN_00519ff7(file, mPlayerCount);
                    }
                }
                if (result == keseOK)
                    result = mTerrainMesh.Save(*file);
            }
        }
    }
    return result;
}

void RTSMap::FUN_005191ec(const std::vector<U2DRectangle<S32> > &areas)
{
    U2DPoint<S32> from;
    U2DPoint<S32> to;
    U32 count = areas.size();
    U32 i;
    S32 step;
    FUN_00517f12();
    areas.size();                                   // without a use, for less inlining
    areas.size();
    for (U32 area = 0; area < count; area++) {
        S32 left = areas[area].GetLeft();
        S32 right = areas[area].GetRight();
        S32 top = areas[area].GetTop();
        S32 bottom = areas[area].GetBottom();
        from.SetY(top);
        to.SetY(top);
        for (step = left; step < right; step++) {
            from.SetX(step);
            to.SetX(step + 1);
            for (i = 0; i < count; i++) {
                if (area != i && areas[i].FUN_0040ddc6(from) && areas[i].FUN_0040ddc6(to) && areas[i].GetTop() != top)
                    break;
            }
            if (i == count)
                mUnknown1816c0.push_back(RTSAreaEdge<S32>(from, to));
        }
        from.SetY(bottom);
        to.SetY(bottom);
        for (step = left; step < right; step++) {
            from.SetX(step);
            to.SetX(step + 1);
            for (i = 0; i < count; i++) {
                if (area != i && areas[i].FUN_0040ddc6(from) && areas[i].FUN_0040ddc6(to) && areas[i].GetBottom() != bottom)
                    break;
            }
            if (i == count)
                mUnknown1816c0.push_back(RTSAreaEdge<S32>(from, to));
        }
        from.SetX(left);
        to.SetX(left);
        for (step = top; step < bottom; step++) {
            from.SetY(step);
            to.SetY(step + 1);
            for (i = 0; i < count; i++) {
                if (area != i && areas[i].FUN_0040ddc6(from) && areas[i].FUN_0040ddc6(to) && areas[i].GetLeft() != left)
                    break;
            }
            if (i == count)
                mUnknown1816c0.push_back(RTSAreaEdge<S32>(from, to));
        }
        from.SetX(right);
        to.SetX(right);
        for (step = top; step < bottom; step++) {
            from.SetY(step);
            to.SetY(step + 1);
            for (i = 0; i < count; i++) {
                if (area != i && areas[i].FUN_0040ddc6(from) && areas[i].FUN_0040ddc6(to) && areas[i].GetRight() != right)
                    break;
            }
            if (i == count)
                mUnknown1816c0.push_back(RTSAreaEdge<S32>(from, to));
        }
    }
}
