// The eight directions from a tile to those around it, 0 to 7. In a circle they
// are 0, 4, 5, 6, 7, 3, 2, 1: from x - 1, y + 1 to y + 1 and on. docs/PATHFINDING.md.
#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "UnitFunctions.h"

#include "../lle/UMath.h"

S32 FUN_0062f451(S32 x, S32 y, S32 otherX, S32 otherY)
{
    const float kHalf = 0.3926991f;         // half of one direction's angle
    float down = otherY - y;
    float left = x - otherX;
    float angle = UMArcTan2(left, down);
    S32 result = 4;
    if (angle > kHalf) {
        result = (S32)((angle - kHalf) * 1.2732395f);
    } else if (angle < -kHalf) {
        result = (S32)(5.0f - (angle + kHalf) * 1.2732395f);
        if (result >= 8)
            result = 3;
    }
    return result;
}

void FUN_00632e7c(S32 x, S32 y, S32 *otherX, S32 *otherY, S32 direction, S32 distance)
{
    switch (direction) {
    case 0:
        *otherX = x - distance;
        *otherY = y + distance;
        break;
    case 1:
        *otherX = x - distance;
        *otherY = y;
        break;
    case 2:
        *otherX = x - distance;
        *otherY = y - distance;
        break;
    case 3:
        *otherX = x;
        *otherY = y - distance;
        break;
    case 4:
        *otherX = x;
        *otherY = y + distance;
        break;
    case 5:
        *otherX = x + distance;
        *otherY = y + distance;
        break;
    case 6:
        *otherX = x + distance;
        *otherY = y;
        break;
    case 7:
        *otherX = x + distance;
        *otherY = y - distance;
        break;
    default:
        *otherX = x;
        *otherY = y;
        break;
    }
}

void FUN_00632f42(const U2DPoint<S32> &tile, U2DPoint<S32> &other, S32 direction, S32 distance)
{
    S32 x;
    S32 y;
    FUN_00632e7c(tile.GetX(), tile.GetY(), &x, &y, direction, distance);
    other.SetXY(x, y);
}

S32 FUN_00637ab9(S32 direction, S32 count, bool isForward)
{
    if (direction >= 0 && direction <= 7) {
        for (S32 i = count - 1; i >= 0; i--) {
            switch (direction) {
            case 0:
                direction = isForward ? 4 : 1;
                break;
            case 1:
                direction = isForward ? 0 : 2;
                break;
            case 2:
                direction = isForward ? 1 : 3;
                break;
            case 3:
                direction = isForward ? 2 : 7;
                break;
            case 4:
                direction = isForward ? 5 : 0;
                break;
            case 5:
                direction = isForward ? 6 : 4;
                break;
            case 6:
                direction = isForward ? 7 : 5;
                break;
            case 7:
                direction = isForward ? 3 : 6;
                break;
            }
        }
    }
    return direction;
}
