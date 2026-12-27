// Where on a tile a unit can stand (UnitFunctions.h).
#include "UnitFunctions.h"
#include "../lle/UMath.h"

// So many of the diameter are beside each other on a tile; in the middle the
// rest of the tile's points count, too (our name)
static inline S32 CountOf(float diameter, bool isMiddle)
{
    S32 along = UMFloor(1.0f / diameter);

    return isMiddle ? along * UMFloor(1.0f / diameter) : along;
}

// The points of a tile for units of a diameter up to 1, as the first of them, the
// way to the next, and how many. The tile is one around a square of size tiles;
// x and y are where it is from the square's lower corner. A unit is at that side
// of the tile that is nearest to the square; at a corner only one is, unless
// isMiddle. The original has a case for each of the tiles up to size 4.
void FUN_0062a886(float diameter, S32 size, S32 x, S32 y, bool isMiddle, float &firstX, float &firstY, float &stepX,
                  float &stepY, S32 &count)
{
    float half = diameter * 0.5f;

    switch (x) {
    case 0:
        switch (y) {
        case -3:
        case -2:
        case -1:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        case 0:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = CountOf(diameter, true);
            return;
        case 1:
        case 2:
        case 3:
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = -diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        }
        break;
    case 1:
        switch (y) {
        case -3:
        case -2:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        case -1:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = size != x ? CountOf(diameter, isMiddle) : 1;
            return;
        case 0:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case 1:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = half;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case 2:
        case 3:
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = -diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        }
        break;
    case 2:
        switch (y) {
        case -3:
        case -2:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        case -1:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = size != x ? CountOf(diameter, isMiddle) : 1;
            return;
        case 0:
        case 1:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case 2:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = half;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case 3:
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = -diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        }
        break;
    case 3:
        switch (y) {
        case -3:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        case -2:
            firstX = half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = -diameter;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case -1:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = size != x ? CountOf(diameter, isMiddle) : 1;
            return;
        case 0:
        case 1:
        case 2:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case 3:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = half;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = -diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        }
        break;
    case 4:
        switch (y) {
        case -3:
            firstX = half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = -diameter;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case -2:
        case 0:
        case 1:
        case 2:
        case 3:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case -1:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = size != x ? CountOf(diameter, isMiddle) : 1;
            return;
        case 4:
            firstX = half;
            firstY = half;
            stepX = 0.0f;
            stepY = half;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        }
        break;
    case -3:
        switch (y) {
        case -3:
            firstX = 1.0f - half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = 0.0f;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case -2:
        case -1:
        case 0:
        case 1:
        case 2:
        case 3:
            firstX = 1.0f - half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = -diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        }
        break;
    case -2:
        switch (y) {
        case -3:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        case -2:
            firstX = 1.0f - half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = 0.0f;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case -1:
        case 0:
        case 1:
        case 2:
            firstX = 1.0f - half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = -diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case 3:
            firstX = 1.0f - half;
            firstY = half;
            stepX = 0.0f;
            stepY = diameter;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = -diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        }
        break;
    case -1:
        switch (y) {
        case -4:
        case -3:
        case -2:
            firstX = half;
            firstY = 1.0f - half;
            stepX = diameter;
            stepY = 0.0f;
            count = CountOf(diameter, isMiddle);
            return;
        case -1:
            firstX = 1.0f - half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = 0.0f;
            count = isMiddle ? CountOf(diameter, true) : 1;
            return;
        case 0:
            firstX = 1.0f - half;
            firstY = 1.0f - half;
            stepX = 0.0f;
            stepY = -diameter;
            count = CountOf(diameter, isMiddle);
            return;
        case 1:
        case 2:
        case 3:
        case 4:
            firstX = 1.0f - half;
            firstY = half;
            stepX = 0.0f;
            stepY = -diameter;
            count = size != y ? CountOf(diameter, isMiddle) : 1;
            return;
        }
        break;
    }

    // further away
    firstX = half;
    firstY = half;
    stepX = 0.0f;
    stepY = diameter;
    S32 along = (S32)(1.0f / diameter);
    count = along * along;
}
