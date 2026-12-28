#include "Tiles.h"

#include "Rounding.h"
#include "../lle/GETransformation.h"

bool FUN_100134b4(const BoolGrid &valid, const OwnerGrid &land, U32 x, U32 y, U32 distance)
{
    U32 size = valid.size();
    U32 fromX = x - distance;
    U32 toX = x + distance;
    U32 fromY = y - distance;
    U32 toY = y + distance;
    bool isNear = false;

    if (fromX >= size)
        fromX = 0;
    if (fromY >= size)
        fromY = 0;
    if (toX >= size)
        toX = size - 1;
    if (toY >= size)
        toY = size - 1;
    for (U32 i = fromX; i <= toX && !isNear; i++)
        for (U32 j = fromY; j <= toY && !isNear; j++)
            isNear = valid[i][j] && land[i][j] == 0;
    return isNear;
}

bool FUN_1001356e(const BoolGrid &valid, const BoolGrid &occupied, U32 x, U32 y, U32 distance)
{
    U32 size = valid.size();
    U32 fromX = x - distance;
    U32 toX = x + distance;
    U32 fromY = y - distance;
    U32 toY = y + distance;
    bool isFree = true;

    if (fromX >= size)
        fromX = 0;
    if (fromY >= size)
        fromY = 0;
    if (toX >= size)
        toX = size - 1;
    if (toY >= size)
        toY = size - 1;
    for (U32 i = fromX; i <= toX && isFree; i++)
        for (U32 j = fromY; j <= toY && isFree; j++)
            isFree = valid[i][j] && !occupied[i][j];
    return isFree;
}

bool FUN_10013628(const BoolGrid &valid, U32 x, U32 y, U32 distance)
{
    U32 size = valid.size();
    U32 fromX = x - distance;
    U32 toX = x + distance + 1;
    U32 fromY = y - distance;
    U32 toY = y + distance + 1;

    return !(fromX < size && toX < size && fromY < size && toY < size
             && valid[fromX][fromY] && valid[fromX][toY] && valid[toX][fromY] && valid[toX][toY]);
}

bool FUN_100136a3(const OwnerGrid &land, U32 x, U32 y)
{
    S32 toX = x + 1;
    S32 toY = y + 1;
    U32 size = land.size();
    bool isCoast = false;

    if (x < size && y < size && land[x][y] == 0)
        for (S32 i = x - 1; !isCoast && i < toX; i++)
            for (S32 j = y - 1; !isCoast && j < toY; j++)
                if ((U32)i < size && (U32)j < size)
                    isCoast = land[i][j] != 0;
    return isCoast;
}

bool FUN_1001372f(const OwnerGrid &land, U32 x, U32 y, S32 owner, bool isNeutral)
{
    bool isOwners;

    if (isNeutral)
        isOwners = land[x][y] == owner + kNeutralOwner;
    else
        isOwners = land[x][y] == owner + 1;
    return isOwners;
}

void FUN_1001376f(BoolGrid &grid, U32 x, U32 y, U32 size)
{
    U32 gridSize = grid.size();

    for (U32 i = 0; i < size; i++)
        for (U32 j = 0; j < size; j++)
            if (x + i < gridSize && y + j < gridSize)
                grid[x + i][y + j] = true;
}

void FUN_100137d2(BoolGrid &grid, const GE2DPoint &from, const GE2DPoint &to, float width)
{
    GE2DPoint left;
    GE2DPoint right;
    GEVector direction;
    GEVector side;
    std::vector<GE2DPoint> along;
    std::vector<GE2DPoint> across;
    GETransformation turn(false);
    float half = width * 0.5f;
    U32 size = grid.size();

    turn.SetOrientationYPR(1.5707964f, 0.0f, 0.0f);
    turn.SetPosition(0.0f, 0.0f, 0.0f);
    turn.SetElement(3, 0, 0.0f);
    turn.SetElement(3, 1, 0.0f);
    turn.SetElement(3, 2, 0.0f);
    turn.SetElement(3, 3, 1.0f);
    direction.SetX(to.GetX() - from.GetX());
    direction.SetY(to.GetY() - from.GetY());
    turn.Apply(direction, side);
    side.Normalize();
    side.SetX(side.GetX() * half);
    side.SetY(side.GetY() * half);
    from.InterpolateTo(to, 1.0f, along);
    for (U32 i = 0; i < along.size(); i++) {
        left.SetX(along[i].GetX() + side.GetX());
        left.SetY(along[i].GetY() + side.GetY());
        right.SetX(along[i].GetX() - side.GetX());
        right.SetY(along[i].GetY() - side.GetY());
        left.InterpolateTo(right, 1.0f, across);
        for (U32 j = 0; j < across.size(); j++) {
            U32 x = FloorUnsigned(across[j].GetX());
            U32 y = FloorUnsigned(across[j].GetY());
            if (x < size && y < size)
                grid[x][y] = true;
        }
    }
}
