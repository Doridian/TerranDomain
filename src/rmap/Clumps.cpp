#include "Clumps.h"

#include "Rounding.h"
#include "../lle/GETransformation.h"

EEClumps::EEClumps(RandomMap &map, BoolGrid &taken, float chaos, U32 count, U32, U32 tilesPerClump,
                   std::vector<S32> &radii)
    : mTaken(&taken), mValid(&map.valid), mRadii(&radii), mRandom(&map.random),
      mRandomIntegers(&map.randomIntegers), mMap(&map), mChaos(chaos)
{
    mWidth = map.width;
    mHeight = map.height;
    mSize = map.size;
    mCurrent = 0;
    mTilesPerClump = tilesPerClump;
    mCount = count;
    mMaxIterations = map.maxIterationsClumpGrowth * tilesPerClump;
    mIsStarted = false;
}

EEClumps::~EEClumps()
{
}

bool EEClumps::FUN_100073a5()
{
    bool isAdded = false;
    bool canGrow = true;
    S32 tried = 0;
    S32 x = 0;
    S32 y = 0;

    if (mBorder.size() > 0) {
        S32 from = mRandomIntegers->Generate(0, mBorder.size() - 1);
        S32 side = mRandomIntegers->Generate(0, 3);
        do {
            switch (side) {
            case 0:
                if (IsAvailable(mBorder[from].x, mBorder[from].y + 1)) {
                    isAdded = true;
                    x = mBorder[from].x;
                    y = mBorder[from].y + 1;
                }
                tried++;
                break;
            case 1:
                if (IsAvailable(mBorder[from].x + 1, mBorder[from].y)) {
                    isAdded = true;
                    x = mBorder[from].x + 1;
                    y = mBorder[from].y;
                }
                tried++;
                break;
            case 2:
                if (IsAvailable(mBorder[from].x, mBorder[from].y - 1)) {
                    isAdded = true;
                    x = mBorder[from].x;
                    y = mBorder[from].y - 1;
                }
                tried++;
                break;
            case 3:
                if (IsAvailable(mBorder[from].x - 1, mBorder[from].y)) {
                    isAdded = true;
                    x = mBorder[from].x - 1;
                    y = mBorder[from].y;
                }
                tried++;
                break;
            }
            if (isAdded)
                AddTile(x, y, true);
            else {
                side = (side + 1) & 3;
                if (tried == 4) {
                    mBorder.erase(mBorder.begin() + from);
                    canGrow = false;
                }
            }
        } while (canGrow && !isAdded);
    } else {
        mAdded[mCurrent];           // the original has it, and uses it for nothing
        canGrow = false;
    }
    return canGrow;
}

void EEClumps::ClearBorder()
{
    mBorder.clear();
}

bool EEClumps::StartClump(const GE2DPoint &center)
{
    if (IsAvailable(Floor(center.GetX()), Floor(center.GetY()))) {
        ClearBorder();
        mCenters[mCurrent] = center;
        FUN_100076ce(center, true);
        return true;
    }
    return false;
}

void EEClumps::FUN_100076ce(const GE2DPoint &position, bool take)
{
    AddTile(Floor(position.GetX()), Floor(position.GetY()), take);
}

void EEClumps::FUN_1000771b(S32 x, S32 y)
{
    std::vector<TilePosition>::iterator at = mBorder.begin();

    while (at != mBorder.end()) {
        if (at->x == x && at->y == y) {
            mBorder.erase(at);
            at = mBorder.end();
        } else
            ++at;
    }
}

void EEClumps::FUN_1000775d()
{
    for (U32 i = 0; i < mCount; i++)
        mWanted[i] = mTilesPerClump;
}

U32 EEClumps::FUN_10007783()
{
    U32 tiles = 0;

    for (U32 i = 0; i < mCount; i++)
        tiles += mAdded[i];
    return tiles;
}

void EEClumps::FUN_1000779b()
{
    for (mCurrent = 0; mCurrent < mCount; mCurrent++) {
        if (!StartClump(mCenters[mCurrent]))
            return;
        bool isGrowing = true;
        for (U32 i = 0; i < mMaxIterations && isGrowing; i++) {
            FUN_100073a5();
            isGrowing = (U32)mAdded[mCurrent] < (U32)mWanted[mCurrent];
            if (mBorder.empty() && isGrowing) {
                AddClump();
                isGrowing = false;
            }
        }
        if (mCurrent + 1 < mCount) {
            bool isSearching = true;
            for (U32 j = 0; j < mMap->maxLoopCount && isSearching; j++) {
                isSearching = !FindNextCenter();
                if (isSearching)
                    FUN_10007e4a();
            }
            if (isSearching)
                return;
        }
    }
}

bool EEClumps::FUN_1000788f()
{
    bool isGrowing = true;

    if (mCurrent == mCount)
        isGrowing = false;
    else if (mAdded[mCurrent] == 0) {
        if (!StartClump(mCenters[mCurrent]))
            mCurrent = mCount;
    } else if (mAdded[mCurrent] == mWanted[mCurrent]) {
        if (mCurrent + 1 < mCount) {
            bool isSearching = true;
            for (U32 i = 0; i < mMap->maxLoopCount && isSearching; i++) {
                isSearching = !FindNextCenter();
                if (isSearching)
                    FUN_10007e4a();
            }
            if (isSearching)
                mCurrent = mCount;
            else {
                mCurrent++;
                mAdded[mCurrent] = 0;
            }
        } else
            mCurrent = mCount;
    } else if (mBorder.empty())
        AddClump();
    else {
        bool isSearching = true;
        for (S32 i = 0; i < mMap->maxIterationsClumpGrowth && isSearching; i++)
            isSearching = !FUN_100073a5();
        if (isSearching)
            mCurrent = mCount;
    }
    return isGrowing;
}

void EEClumps::Start(const GE2DPoint &position)
{
    FUN_100079d6();
    FUN_1000775d();
    mCenters[0] = position;
    FUN_10007e4a();
    mIsStarted = true;
}

void EEClumps::FUN_100079d6()
{
    mCenters.resize(mCount);
    mAdded.resize(mCount, 0);
    mWanted.resize(mCount, 0);
    for (U32 i = 0; i < mCount; i++) {
        mCenters[i].Clear();
        mAdded[i] = 0;
        mWanted[i] = 0;
    }
}

bool EEClumps::FUN_10007a3a(S32 x, S32 y)
{
    if (IsFree(x, y + 1) || IsFree(x, y - 1) || IsFree(x + 1, y) || IsFree(x - 1, y))
        return true;
    return false;
}

bool EEClumps::FUN_10007a8d(U32 x, U32 y)
{
    return IsFree(x, y);
}

bool EEClumps::IsAvailable(S32 x, S32 y)
{
    return IsFree(x, y);
}

bool EEClumps::IsTaken(U32 x, U32 y)
{
    return FUN_10007b0d(x, y) && (*mTaken)[x][y];
}

bool EEClumps::IsFree(U32 x, U32 y)
{
    return FUN_10007b0d(x, y) && !(*mTaken)[x][y];
}

bool EEClumps::FUN_10007b0d(U32 x, U32 y)
{
    return x < mSize && y < mSize && (*mValid)[x][y];
}

bool EEClumps::FUN_10007b42(S32 x, S32 y)
{
    return IsAvailable(x, y) && FUN_10007a3a(x, y);
}

// From the edge of the current clump, straight on in a direction that is off
// the last one by a random part of the chaos.
bool EEClumps::FindNextCenter()
{
    GETransformation turn;
    GEVector direction;
    GEVector step;
    bool isFound = false;
    float radius = (float)(U32)(*mRadii)[mCurrent];

    mDirection.Scale(radius, mDirection);
    (*mRadii)[mCurrent];            // as in FUN_100073a5
    for (U32 i = 0; i < mMap->maxLoopCount; i++) {
        isFound = false;
        direction = mDirection;
        // as many brackets as a macro for a random angle would leave: with fewer, one lea comes earlier
        turn.SetOrientationYPR((((mRandom->Generate() * 6.2831855f - 3.1415927f))) * mChaos, 0.0f, 0.0f);
        turn.Apply(direction, step);
        S32 x = URound(mCenters[mCurrent].GetX() + step.GetX());
        S32 y = URound(mCenters[mCurrent].GetY() + step.GetY());
        direction = step;
        step.Normalize();
        step.SetX(step.GetX() * 1.99999f);
        step.SetY(step.GetY() * 1.99999f);
        step.SetZ(step.GetZ() * 1.99999f);
        S32 stepX = URound(step.GetX());
        S32 stepY = URound(step.GetY());
        if (Abs(step.GetX()) > Abs(step.GetY()))
            stepY = 0;
        else
            stepX = 0;
        for (U32 j = 0; j < mMap->maxLoopCount; j++) {
            if ((x < 0 && stepX < 0) || (y < 0 && stepY < 0) || (x > mHeight && stepX > 0)
                || (y > mWidth && stepY > 0))
                break;
            if (FUN_10007b42(x, y)) {
                isFound = true;
                mCenters[mCurrent + 1].SetX(x);
                mCenters[mCurrent + 1].SetY(y);
                mDirection = direction;
                mDirection.Normalize();
                break;
            }
            x += stepX;
            y += stepY;
        }
        if (isFound)
            break;
    }
    return isFound;
}

// Leaves only the direction: the clump that goes on from there is
// FindNextCenter's.
bool EEClumps::FUN_10007e4a()
{
    GE2DPoint center;
    GETransformation turn;
    GEVector offset;
    bool isFound = false;

    mDirection.SetX(0.0f);
    mDirection.SetY(0.0f);
    mDirection.SetZ(0.0f);
    for (U32 i = 0; !isFound && i < mMap->maxLoopCount; i++) {
        offset.SetX(1.0f);
        offset.SetY(0.0f);
        offset.SetZ(0.0f);
        offset.Scale((float)(U32)(*mRadii)[mCurrent] + 1.0f, offset);
        turn.SetOrientationYPR(mRandom->Generate() * 6.2831855f - 3.1415927f, 0.0f, 0.0f);
        turn.Apply(offset, mDirection);
        center.SetX(Floor(mCenters[mCurrent].GetX() + mDirection.GetX()));
        center.SetY(Floor(mCenters[mCurrent].GetY() + mDirection.GetY()));
        isFound = IsAvailable(Floor(center.GetX()), Floor(center.GetY()))
            && FUN_10007a3a(Floor(center.GetX()), Floor(center.GetY()));
    }
    if (isFound)
        mDirection.Normalize();
    return isFound;
}

void EEClumps::AddTile(S32 x, S32 y, bool take)
{
    GE2DPoint tile(x, y);

    if (take)
        (*mTaken)[x][y] = true;
    mTiles.push_back(tile);
    mAdded[mCurrent]++;
    if (FUN_10007a3a(x, y)) {
        TilePosition position;
        position.x = x;
        position.y = y;
        mBorder.push_back(position);
    }
    FUN_10008104(x, y);
}

void EEClumps::FUN_10008104(S32 x, S32 y)
{
    if (IsTaken(x, y + 1) && !FUN_10007a3a(x, y + 1))
        FUN_1000771b(x, y + 1);
    if (IsTaken(x, y - 1) && !FUN_10007a3a(x, y - 1))
        FUN_1000771b(x, y - 1);
    if (IsTaken(x + 1, y) && !FUN_10007a3a(x + 1, y))
        FUN_1000771b(x + 1, y);
    if (IsTaken(x - 1, y) && !FUN_10007a3a(x - 1, y))
        FUN_1000771b(x - 1, y);
}

void EEClumps::AddClump()
{
    GE2DPoint center;
    S32 left = mWanted[mCurrent] - mAdded[mCurrent];

    mCount++;
    mCenters.push_back(center);
    mAdded.push_back(0);
    mWanted.push_back(left);
    mRadii->push_back((*mRadii)[mCurrent]);
    mWanted[mCurrent] = mAdded[mCurrent];
}
