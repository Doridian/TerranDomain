#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
// Walls (UnitFunctions.h): which parts stand in a row with one, and the tiles
// of one that is planned from place to place.
#include "UnitFunctions.h"
#include "../lle/GEModel.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEDoppelgangerManager.h"
#include "EEGhostUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EETile.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"

#include <vector>
#ifdef PORT
#include "../aoc/EEE3DEnergyWall.h"
#endif

// What stands of a class and a player's on a tile; what isn't whole only counts
// if it's in the ground's place
EEUnit *FUN_006364f6(const U2DPoint<S32> &tile, RTSPlayer *player, U32 unitClass)
{
    EEUnit *unit = NULL;
    bool isFound = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (map != NULL) {
        RTSTile *there = map->GetTile(tile.GetX(), tile.GetY());

        if (there != NULL) {
            for (RTSTUnitList *at = there->mFirstUnit; at != NULL && !isFound; at = at->mNext) {
                unit = (EEUnit *)at->mUnit;
                if (unit != NULL && (unit->mHitPoints > 0 || unit->mClass->mUnknown619) && unit->mPlayer == player
                    && unit->mClass->mIndex == unitClass)
                    isFound = true;
                else
                    isFound = false;
            }
        }
    }
    return isFound ? unit : NULL;
}

// From one tile over the next goes on as long as there's one of the class
void FUN_00635753(const U2DPoint<S32> &from, const U2DPoint<S32> &over, RTSPlayer *player, U32 unitClass,
                  std::vector<U2DPoint<S32> > &walls)
{
    S32 dx = over.GetX() - from.GetX();
    S32 dy = over.GetY() - from.GetY();
    U2DPoint<S32> tile(over.GetX() + dx, over.GetY() + dy);

    while (FUN_006364f6(tile, player, unitClass) != NULL) {
        walls.insert(walls.begin(), tile);
        tile.SetX(tile.GetX() + dx);
        tile.SetY(tile.GetY() + dy);
    }
}

S32 FUN_00636582(std::vector<U2DPoint<S32> > &tiles, RTSPlayer *player, U32 unitClass, std::vector<EEUnit *> &units)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 count = 0;

    if (map != NULL) {
        for (U32 i = 0; i < tiles.size(); i++) {
            RTSTile *tile = map->GetTile(tiles[i].GetX(), tiles[i].GetY());

            if (tile != NULL) {
                for (RTSTUnitList *at = tile->mFirstUnit; at != NULL; at = at->mNext) {
                    EEUnit *unit = (EEUnit *)at->mUnit;

                    if (unit != NULL && unit->mClass->mIndex == unitClass && unit->mPlayer == player) {
                        units.push_back(unit);
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

// Of a tile alone the row is told by what stands beside it: by one or by two,
// the way from each to the other. More are no row.
S32 FUN_00631d51(std::vector<U2DPoint<S32> > &tiles, RTSPlayer *player, EEUnitClass *unitClass, std::vector<U2DPoint<S32> > &walls)
{
    std::vector<U2DPoint<S32> > sides;
    std::vector<U2DPoint<S32> > corners;
    std::vector<U2DPoint<S32> > after;
    std::vector<EEUnit *> units;
    U2DPoint<S32> from(0, 0);
    U2DPoint<S32> over(0, 0);
    S32 first;

    if (tiles.size() >= 2) {
        from = tiles[1];
        over = tiles[0];
        FUN_00635753(from, over, player, unitClass->mIndex, walls);
        first = walls.size();
        walls.insert(walls.end(), tiles.begin(), tiles.end());
        from = tiles[tiles.size() - 2];
        over = tiles[tiles.size() - 1];
        FUN_00635753(from, over, player, unitClass->mIndex, after);
        walls.insert(walls.end(), after.rbegin(), after.rend());
    } else {
        FUN_00630c3b(tiles[0].GetX(), tiles[0].GetY(), 1, sides);
        FUN_00631425(false, tiles[0].GetX(), tiles[0].GetY(), 1, corners);
        sides.insert(sides.begin(), corners.begin(), corners.end());
        FUN_00636582(sides, player, unitClass->mIndex, units);
        if (units.size() == 2) {
            from = tiles[0];
            over.SetX(units[0]->mTileX);
            over.SetY(units[0]->mTileY);
            FUN_00635753(from, over, player, unitClass->mIndex, walls);
            walls.push_back(over);
            walls.push_back(from);
            S32 y = units[1]->mTileY;
            walls.push_back(U2DPoint<S32>(units[1]->mTileX, y));
            from = tiles[0];
            over.SetX(units[1]->mTileX);
            over.SetY(units[1]->mTileY);
            FUN_00635753(from, over, player, unitClass->mIndex, after);
            walls.insert(walls.end(), after.rbegin(), after.rend());
        } else if (units.size() == 1) {
            from = tiles.begin()[0];
            over.SetX(units[0]->mTileX);
            over.SetY(units.begin()[0]->mTileY);
            FUN_00635753(from, over, player, unitClass->mIndex, walls);
            walls.push_back(over);
            walls.push_back(from);
        } else {
            walls.insert(walls.end(), tiles.begin(), tiles.end());
        }
        first = 0;
    }
    return first;
}

void FUN_006357bf(const GE2DPoint &from, const GE2DPoint &to, std::vector<U2DPoint<S32> > &tiles)
{
    U2DPoint<S32> first(from);
    U2DPoint<S32> last(to);

    FUN_0063580c(first, last, tiles);
}

void FUN_0063580c(const U2DPoint<S32> &from, const U2DPoint<S32> &to, std::vector<U2DPoint<S32> > &tiles)
{
    tiles.clear();
    if (from.GetX() == to.GetX() && from.GetY() == to.GetY()) {
        tiles.push_back(from);
    } else {
        FUN_0063379d(from.GetX(), from.GetY(), to.GetX(), to.GetY(), tiles, true, true);
        FUN_0062f9e9(tiles);
        FUN_00637a43(tiles);
    }
}

// Takes out what only fills a corner on the way down to the right
void FUN_0062f9e9(std::vector<U2DPoint<S32> > &tiles)
{
    S32 nextX = 0;
    S32 nextY = 0;
    U32 count = tiles.size();
    S32 x = tiles[count - 1].GetX();
    S32 y = tiles[count - 1].GetY();

    if (count > 1) {
        nextX = tiles[count - 2].GetX();
        nextY = tiles[count - 2].GetY();
    }
    for (S32 i = count - 3; i >= 0; i--) {
        if (i < (S32)count) {
            S32 thatX = tiles[i].GetX();
            S32 thatY = tiles[i].GetY();

            if (x - thatX == 1 && y - thatY == 1) {
                tiles.erase(tiles.begin() + i + 1);
                count = tiles.size();
            } else {
                x = nextX;
                y = nextY;
            }
            nextX = thatX;
            nextY = thatY;
        }
    }
}

// Parts with three or more beside them get their post
void FUN_0062e73b(std::vector<EEComplexUnit *> &walls, std::vector<U2DPoint<S32> > &tiles, EEPlayer *player, EEMap *map)
{
    for (U32 i = 0; i < walls.size(); i++) {
        EEComplexUnit *wall = walls[i];
        U32 wallX = wall->mTileX;
        U32 wallY = wall->mTileY;
        U32 count = 0;

        for (U32 x = wallX - 1; x <= wallX + 1; x++) {
            for (U32 y = wallY - 1; y <= wallY + 1; y++) {
                if (x == wallX && y == wallY)
                    continue;
                RTSTile *tile = map->FUN_004039ac(x, y);

                if (tile != NULL) {
                    RTSTUnitList *at = tile->mFirstUnit;

                    if (at != NULL) {
                        EEUnit *unit = (EEUnit *)at->mUnit;     // the original only looks at the first

                        for (; at != NULL; at = at->mNext) {
#ifdef PORT
                            unit = (EEUnit *)at->mUnit;
#endif
                            if (unit != NULL && unit->mPlayer == player && unit->mHitPoints > 0 && unit->mClass->mIsInSet9)
                                count++;
                        }
                    }
                }
            }
        }
        for (S32 j = tiles.size() - 1; j >= 0; j--) {
            // unsigned, so only those to the right and above are near
            KEPT dx = (KEPT)(tiles[j].GetX() - wallX);
            float dy = (KEPT)(tiles[j].GetY() - wallY);

#ifdef PORT
            dx = (KEPT)(S32)(tiles[j].GetX() - wallX);
            dy = (KEPT)(S32)(tiles[j].GetY() - wallY);
#endif
            if (UMAbs(dx) <= 1.0f && UMAbs(dy) <= 1.0f)
                count++;
        }
        if (count >= 3) {
            GETransformation location;

            wall->FUN_005efd6d(11, -1, false);
            location = wall->mModel.GetLocation();
            location.SetOrientationYPR(0.0f, 0.0f, 0.0f);
            wall->FUN_005f043b(location, true);
        }
    }
}

void FUN_00637a43(std::vector<U2DPoint<S32> > &tiles)
{
    S32 lastX = 1000;
    S32 lastY = 1000;

    for (U32 i = 0; i < tiles.size(); i++) {
        S32 x = tiles[i].GetX();
        S32 y = tiles[i].GetY();

        if (lastX == x && lastY == y) {
            tiles.erase(tiles.begin() + i);
            i--;
        } else {
            lastX = x;
            lastY = y;
        }
    }
}

// The directions of a row (our names)
enum {
    kRowDiagonalDown = 1,       // x and y go different ways
    kRowAlongY,
    kRowDiagonalUp,
    kRowAlongX
};

const float kLevel = 0.4f;                              // heights nearer than this are the same (our name)

// Whether two tiles' corners are as high as each other's
static inline bool IsLevel(const GETerrainMesh &mesh, S32 x, S32 y, S32 x2, S32 y2)
{
    KEPT difference = mesh.GetZ(x, y) - mesh.GetZ(x2, y2);

    if (difference < 0.0f)
        difference = -difference;
    return difference < kLevel;
}

// A tile's piece depends on the direction to the next one, which must be that to
// the last one, too, and on the ground: where it's steep (two corners much higher
// than the lowest), the pieces are those that go up or down. The first tile gets
// none by that, and neither do corners and the last: 0, a post.
void FUN_00636cdc(std::vector<U2DPoint<S32> > &tiles, std::vector<S32> &pieces, EEMap *map)
{
    float lastHeight = 0.0f;
    S32 lastSteepness = 0;
    U32 count = tiles.size();
    S32 direction = 0;
    S32 lastY = 0;
    S32 lastX = 0;
    U32 i;

    pieces.resize(count, 0);
    for (i = 0; i < count; i++)
        pieces[i] = 0;
    for (i = 1; i < count; i++) {
        S32 x = tiles[i].GetX();
        S32 y = tiles[i].GetY();
        S32 acrossX = tiles[i - 1].GetX() - x;
        bool isXDown = acrossX >= 0;
        if (!isXDown)
            acrossX = -acrossX;
        S32 acrossY = tiles[i - 1].GetY() - y;
        bool isYDown = acrossY >= 0;
        if (!isYDown)
            acrossY = -acrossY;
        RTSTile *tile = map->FUN_004039ac(x, y);
        S32 steepness = map->FUN_00517c10(x, y);
        float height = tile->mHeight;
        const GETerrainMesh &mesh = map->GetTerrainMesh();

        if (acrossX == 0 && acrossY == 1) {
            if (direction != kRowAlongY) {
                direction = kRowAlongY;
            } else if (lastHeight - height >= kLevel) {
                if (lastSteepness == 2)
                    pieces[i - 1] = isYDown ? 5 : 7;
                else
                    pieces[i - 1] = 0;
            } else if (height - lastHeight >= kLevel) {
                if (lastSteepness == 2)
                    pieces[i - 1] = isYDown ? 7 : 5;
                else
                    pieces[i - 1] = 0;
            } else if (lastSteepness == 2) {
                if ((IsLevel(mesh, lastX, lastY, x, y) && IsLevel(mesh, lastX + 1, lastY, x + 1, y)
                     && IsLevel(mesh, lastX, lastY + 1, x, y + 1) && IsLevel(mesh, lastX + 1, lastY + 1, x + 1, y + 1))
                    || (steepness == 1
                        && (mesh.GetZ(lastX, lastY) > mesh.GetZ(lastX + 1, lastY)
                            || mesh.GetZ(lastX + 1, lastY) > mesh.GetZ(lastX, lastY))))
                    pieces[i - 1] = 2;
                else if (mesh.GetZ(lastX + 1, lastY + 1) < mesh.GetZ(lastX, lastY))
                    pieces[i - 1] = 7;
                else
                    pieces[i - 1] = 5;
            } else if (lastSteepness == 1) {
                pieces[i - 1] = 0;
            } else {
                pieces[i - 1] = 2;
            }
        } else if (acrossY == 0) {
            if (acrossX == 1) {
                if (direction != kRowAlongX) {
                    direction = kRowAlongX;
                } else if (lastHeight - height >= kLevel) {
                    if (lastSteepness == 2)
                        pieces[i - 1] = isXDown ? 8 : 6;
                    else
                        pieces[i - 1] = 0;
                } else if (height - lastHeight >= kLevel) {
                    if (lastSteepness == 2)
                        pieces[i - 1] = isXDown ? 6 : 8;
                    else
                        pieces[i - 1] = 0;
                } else if (lastSteepness == 2) {
                    if ((IsLevel(mesh, lastX, lastY, x, y) && IsLevel(mesh, lastX + 1, lastY, x + 1, y)
                         && IsLevel(mesh, lastX, lastY + 1, x, y + 1)
                         && IsLevel(mesh, lastX + 1, lastY + 1, x + 1, y + 1))
                        || (steepness == 1
                            && (mesh.GetZ(lastX, lastY) > mesh.GetZ(lastX, lastY + 1)
                                || mesh.GetZ(lastX, lastY + 1) > mesh.GetZ(lastX, lastY))))
                        pieces[i - 1] = 1;
                    else if (mesh.GetZ(lastX + 1, lastY + 1) < mesh.GetZ(lastX, lastY))
                        pieces[i - 1] = 6;
                    else
                        pieces[i - 1] = 8;
                } else if (lastSteepness == 1) {
                    pieces[i - 1] = 0;
                } else {
                    pieces[i - 1] = 1;
                }
            }
        } else if (acrossX == 1 && acrossY == 1) {
            if (isYDown == isXDown) {
                if (direction != kRowDiagonalUp) {
                    direction = kRowDiagonalUp;
                } else {
                    KEPT difference = lastHeight - height;
                    if (difference < 0.0f)
                        difference = -difference;
                    if (lastSteepness == 2)
                        pieces[i - 1] = mesh.GetZ(lastX + 1, lastY + 1) < mesh.GetZ(lastX, lastY) ? 12 : 10;
                    else
                        pieces[i - 1] = difference < kLevel ? 4 : 0;
                }
            } else if (direction != kRowDiagonalDown) {
                direction = kRowDiagonalDown;
            } else {
                KEPT difference = lastHeight - height;
                if (difference < 0.0f)
                    difference = -difference;
                if (lastSteepness == 2)
                    pieces[i - 1] = mesh.GetZ(lastX + 1, lastY + 1) < mesh.GetZ(lastX, lastY) ? 9 : 11;
                else
                    pieces[i - 1] = difference < kLevel ? 3 : 0;
            }
        }
        lastHeight = height;
        lastSteepness = steepness;
        lastY = y;
        lastX = x;
    }
}

// The steepness, 0 to 12 as FUN_00517c10 has it, is for nothing
S32 FUN_0063842b(GETransformation &location, S32 piece, S32)
{
    S32 animation;

    switch (piece) {
    case 1:
        animation = 9;
        location.SetOrientationYPR(kUMHalfPi, 0.0f, 0.0f);
        break;
    case 2:
        animation = 9;
        break;
    case 3:
        animation = 10;
        location.SetOrientationYPR(0.7853982f, 0.0f, 0.0f);
        break;
    case 4:
        animation = 10;
        location.SetOrientationYPR(2.3561945f, 0.0f, 0.0f);
        break;
    case 5:
        animation = 6;
        break;
    case 6:
        animation = 6;
        location.SetOrientationYPR(kUMHalfPi, 0.0f, 0.0f);
        break;
    case 7:
        animation = 6;
        location.SetOrientationYPR(3.1415927f, 0.0f, 0.0f);
        break;
    case 8:
        animation = 6;
        location.SetOrientationYPR(4.712389f, 0.0f, 0.0f);
        break;
    case 9:
        animation = 3;
        location.SetOrientationYPR(3.926991f, 0.0f, 0.0f);
        break;
    case 10:
        animation = 3;
        location.SetOrientationYPR(5.4977875f, 0.0f, 0.0f);
        break;
    case 11:
        animation = 3;
        location.SetOrientationYPR(0.7853982f, 0.0f, 0.0f);
        break;
    case 12:
        animation = 3;
        location.SetOrientationYPR(2.3561945f, 0.0f, 0.0f);
        break;
    case 0:
    default:
        animation = 11;
    }
    return animation;
}

void FUN_006383e9(EEGhostUnit *ghost, S32 piece, S32 steepness)
{
    GETransformation location(ghost->mLocation);

    ghost->FUN_005f4db7(FUN_0063842b(location, piece, steepness));
    ghost->mLocation = location;
}

void FUN_00638628(EEComplexUnit *wall, S32 piece, S32 steepness)
{
    GETransformation location(wall->mModel.GetLocation());

    S32 animation = FUN_0063842b(location, piece, steepness);
    wall->FUN_005efd6d(animation, -1, false);
    wall->FUN_005f043b(location, true);
}

void FUN_00629d75(std::vector<U2DPoint<S32> > &tiles, S32 technology, U32 number)
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    std::vector<S32> pieces;

    FUN_00637a43(tiles);
    FUN_0062f9e9(tiles);
    FUN_00636cdc(tiles, pieces, EEWorld::DAT_00918300.GetMap());
    FUN_005f4a1c(tiles, pieces, technology, player, 0.0f);
}

// The parts that there are already become the pieces that the row needs, and get
// posts with the new ones. What the player can't pay for is left out.
void FUN_00629ddb(GE2DPoint start, GE2DPoint end, EEUnitClass *unitClass, EEPlayer *player, bool isPaid, bool isAnywhere,
                  std::vector<EEUnit *> &parts)
{
    std::vector<U2DPoint<S32> > row;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<S32> pieces;
    std::vector<EEComplexUnit *> old;
    std::vector<U2DPoint<S32> > built;
    std::vector<EEUnit *> unused;

    FUN_006357bf(start, end, tiles);
    FUN_00631d51(tiles, player, unitClass, row);
    FUN_00636cdc(row, pieces, EEWorld::DAT_00918300.GetMap());
    for (U32 i = 0; i < row.size(); i++) {
        S32 x = row[i].GetX();
        S32 y = row[i].GetY();

        if ((!isPaid || player->FUN_0055574d(unitClass->mTech, 32, 1, 1, 3, 0))
            && FUN_00638d2a(player, unitClass->mIndex, x, y, isAnywhere, false)) {
            EEUnit *part = unitClass->FUN_0061ed60(x, y, player->mPlayerNumber, isPaid, NULL);
            EEComplexUnit *wall = part->mComplexUnit;

            EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
            built.push_back(U2DPoint<S32>(x, y));
            S32 steepness = EEWorld::DAT_00918300.GetMap()->FUN_00517c10(x, y);
            FUN_00638628(wall, pieces[i], steepness);
            if (isPaid) {
                part->FUN_00616f30(1);
                if (part->mTile->FUN_0040f478(player->mPlayerNumber) > 0
                    && part->mTile->FUN_0040f478(player->mPlayerNumber) <= 1)
                    DAT_00913b60.FUN_0040e70f(part);
                player->FUN_0055be2c(player->mTechTree->FUN_004019a1(unitClass->mTech), 32, 1.0f);
                if (wall->mClass->mIsInSet9 && !wall->mClass->mUnknown61e)
                    wall->GetPlayer()->FUN_005553f2(wall);
            } else {
                part->FUN_00616f30(part->mUpgrade->mHitPoints);
                wall->FUN_005eff65(true, false, true);
#ifdef PORT
                ShowWallEnergy(wall);
#endif
            }
            wall->SetUnknown338(true);
            parts.push_back(part);
        } else if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y) != NULL) {
            S32 steepness = EEWorld::DAT_00918300.GetMap()->FUN_00517c10(x, y);
            EEUnit *part = FUN_006364f6(row[i], player, unitClass->mIndex);

            if (part != NULL) {
                EEComplexUnit *wall = part->mComplexUnit;

                FUN_00638628(wall, pieces[i], steepness);
                if (part->mHitPoints > 0 && part->GetPlayer() == player && part->mClass->mIsInSet9
                    && part->mClass->mClassType != kClassGate && wall != NULL && wall->mAnimation != 11)
                    old.push_back(wall);
            }
        }
    }
    FUN_0062e73b(old, built, player, EEWorld::DAT_00918300.GetMap());
}
