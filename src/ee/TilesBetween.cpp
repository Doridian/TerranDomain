#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// The tiles between two (UnitFunctions.h), by the known way of drawing a line from
// both ends at once and two tiles at a time, by one of four patterns (Wyvill's
// symmetric double step). New here are the tiles that fill the corners, and that
// the tiles are put into one list, in order.
#include "UnitFunctions.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"

#include <vector>

// x is along the longer side (our name)
#define PLOT(tiles, x, y) (tiles).push_back(isSwapped ? U2DPoint<S32>((y), (x)) : U2DPoint<S32>((x), (y)))

// withEnds: the two themselves, too. Without isThin a step from corner to corner
// has another tile beside it, but not always (docs/BUGS.md).
void FUN_0063379d(S32 x, S32 y, S32 toX, S32 toY, std::vector<U2DPoint<S32> > &tiles, bool withEnds, bool isThin)
{
    std::vector<U2DPoint<S32> > first;                  // from the start on
    std::vector<U2DPoint<S32> > last;                   // from the end back
    S32 fullX = UMAbs(x - toX);
    S32 fullY = UMAbs(y - toY);
    bool isForward = false;

    first.reserve(fullX + fullY);
    last.reserve(fullX + fullY);

    S32 signX = toX - x >= 0 ? 1 : -1;
    S32 dx = (toX - x) * signX;
    S32 signY = toY - y >= 0 ? 1 : -1;
    S32 dy = (toY - y) * signY;
    S32 step = signX == signY ? 1 : -1;
    bool isSwapped = dx < dy;

    if (isSwapped) {
        S32 swapped = x;
        x = y;
        y = swapped;
        swapped = toX;
        toX = toY;
        toY = swapped;
        swapped = dx;
        dx = dy;
        dy = swapped;
    }

    S32 lastX;
    S32 lastY;
    if (x > toX) {
        lastX = x;
        lastY = y;
        x = toX;
        y = toY;
    } else {
        lastX = toX;
        lastY = toY;
        isForward = true;
    }

    S32 steps = (dx - 1) / 4;
    S32 left = (dx - 1) % 4;                            // what the double steps don't reach
    S32 i;

    if (withEnds) {
        PLOT(first, x, y);
        PLOT(last, lastX, lastY);
    }
    if (!isThin && left == 0 && steps == 0 && dx == 1 && dy == 1)
        PLOT(first, x + 1, y);

    S32 limit = dy * 2;
    S32 change = (limit - dx) * 2;
    if (left >= 0) {
        if (change < 0) {
            // less than half as high as wide
            S32 flatChange = dy * 4;
            S32 error = flatChange - dx;

            for (i = 0; i < steps; i++) {
                ++x;
                --lastX;
                if (error < 0) {
                    // 1
                    PLOT(first, x, y);
                    PLOT(first, ++x, y);
                    PLOT(last, lastX, lastY);
                    PLOT(last, --lastX, lastY);
                    if (i == steps - 1 && left == 0 && !isThin)
                        PLOT(first, x + 1, y);
                    error += flatChange;
                } else {
                    if (error < limit) {
                        // 2
                        PLOT(first, x, y);
                        if (!isThin)
                            PLOT(first, x, y + step);
                        y += step;
                        PLOT(first, ++x, y);
                        PLOT(last, lastX, lastY);
                        if (!isThin)
                            PLOT(last, lastX, lastY - step);
                        lastY -= step;
                        PLOT(last, --lastX, lastY);
                    } else {
                        // 3
                        if (!isThin)
                            PLOT(first, x, y);
                        y += step;
                        PLOT(first, x, y);
                        PLOT(first, ++x, y);
                        if (!isThin)
                            PLOT(last, lastX, lastY);
                        lastY -= step;
                        PLOT(last, lastX, lastY);
                        PLOT(last, --lastX, lastY);
                    }
                    if (i == steps - 1 && left == 0 && !isThin)
                        PLOT(first, x + 1, y);
                    error += change;
                }
            }
            if (left != 0) {
                ++x;
                if (error < 0) {
                    PLOT(first, x, y);
                    if (left > 1)
                        PLOT(first, x + 1, y);
                    if (left > 2)
                        PLOT(last, lastX - 1, lastY);
                } else if (error < limit) {
                    PLOT(first, x, y);
                    if (left > 1) {
                        if (!isThin)
                            PLOT(first, x, y + step);
                        PLOT(first, x + 1, y + step);
                    }
                    if (left > 2)
                        PLOT(last, lastX - 1, lastY);
                } else {
                    if (!isThin)
                        PLOT(first, x, y);
                    y += step;
                    PLOT(first, x, y);
                    if (left > 1)
                        PLOT(first, x + 1, y);
                    if (left > 2)
                        PLOT(last, lastX - 1, lastY - step);
                }
            }
        } else {
            S32 steepLimit = (dy - dx) * 2;
            S32 steepChange = (dy - dx) * 4;
            S32 error = steepChange + dx;

            for (i = 0; i < steps; i++) {
                ++x;
                --lastX;
                if (error > 0) {
                    // 4
                    if (!isThin)
                        PLOT(first, x, y);
                    y += step;
                    PLOT(first, x, y);
                    if (!isThin)
                        PLOT(first, x, y + step);
                    y += step;
                    PLOT(first, ++x, y);
                    if (!isThin)
                        PLOT(last, lastX, lastY);
                    lastY -= step;
                    PLOT(last, lastX, lastY);
                    if (!isThin)
                        PLOT(last, lastX, lastY - step);
                    lastY -= step;
                    PLOT(last, --lastX, lastY);
                    error += steepChange;
                } else {
                    if (error < steepLimit) {
                        // 2
                        PLOT(first, x, y);
                        if (!isThin)
                            PLOT(first, x + 1, y);
                        y += step;
                        PLOT(first, ++x, y);
                        PLOT(last, lastX, lastY);
                        if (!isThin)
                            PLOT(last, lastX - 1, lastY - step);    // the next itself
                        lastY -= step;
                        PLOT(last, --lastX, lastY);
                    } else {
                        // 3
                        if (!isThin)
                            PLOT(first, x, y);
                        y += step;
                        PLOT(first, x, y);
                        PLOT(first, ++x, y);
                        if (!isThin)
                            PLOT(last, lastX, lastY);
                        lastY -= step;
                        PLOT(last, lastX, lastY);
                        PLOT(last, --lastX, lastY);
                    }
                    error += change;
                }
                if (i == steps - 1 && left == 0 && !isThin)
                    PLOT(first, x + 1, y);
            }
            if (left != 0) {
                ++x;
                if (error > 0) {
                    if (!isThin)
                        PLOT(first, x, y);
                    y += step;
                    PLOT(first, x, y);
                    if (!isThin)
                        PLOT(first, x + 1, y);
                    if (left > 1) {
                        y += step;
                        PLOT(first, x + 1, y);
                        if (!isThin)
                            PLOT(first, x + 1, y + step);
                    }
                    if (left > 2)
                        PLOT(last, lastX - 1, lastY - step);
                } else if (error < steepLimit) {
                    PLOT(first, x, y);
                    if (left > 1) {
                        if (!isThin)
                            PLOT(first, x, y + step);
                        PLOT(first, x + 1, y + step);
                    }
                    if (left > 2)
                        PLOT(last, lastX - 1, lastY);
                } else {
                    if (!isThin)
                        PLOT(first, x, y);
                    y += step;
                    PLOT(first, x, y);
                    if (left > 1) {
                        PLOT(first, x + 1, y);
                        if (!isThin)
                            PLOT(first, x + 1, y + step);
                    }
                    if (left > 2) {
                        if (error > steepLimit) {
                            if (!isThin)
                                PLOT(last, lastX - 1, lastY);
                            PLOT(last, lastX - 1, lastY - step);
                        } else {
                            PLOT(last, lastX - 1, lastY);
                        }
                    }
                }
            }
        }
    }

    tiles.clear();
    tiles.reserve(first.size() + last.size());
    if (isForward) {
        tiles = first;
        for (i = last.size() - 1; i >= 0; i--)
            tiles.push_back(last[i]);
    } else {
        tiles = last;
        for (i = first.size() - 1; i >= 0; i--)
            tiles.push_back(first[i]);
    }
}
