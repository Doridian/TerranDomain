#include "SpacePlaces.h"

#include "../ee/EEMap.h"
#include "../ee/EEUCBuilding.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSTile.h"
#include "../ee/UnitClassRows.h"
#include "../ee/UnitFunctions.h"
#include "../lle/GE3DPoint.h"

#include <algorithm>

static const S32 kSides = 4;
static const S32 kOrder[kSides] = { 0, 2, 1, 3 };           // the sides, going around
static const S32 kStepX[kSides] = { 0, 1, 0, -1 };
static const S32 kStepY[kSides] = { 1, 0, -1, 0 };
static const S32 kFarthestSpace = 6;                        // tiles that it looks ahead
static const S32 kFarthestWater = 5;
static const S32 kFewestBeside = 2;                         // tiles of a planet beside a dock
static const S32 kMostlyOf9 = 5;

static EEMap *Map()
{
    return EEWorld::DAT_00918300.GetMap();
}

static bool IsSpace(S32 x, S32 y)
{
    RTSTile *tile = Map()->GetTile(x, y);
    return tile != NULL && tile->mTerrainType == kTerrainSpace;
}

static bool IsGroundAt(S32 x, S32 y)
{
    RTSTile *tile = Map()->GetTile(x, y);
    return tile != NULL && IsGround(tile->mTerrainType);
}

bool IsBuiltAtSpace(U32 unitClass)
{
    return unitClass == kSpaceDock || unitClass == kSpaceTurret || unitClass == kSpaceStation;
}

bool IsGround(S32 terrain)          // aoc:006035ef
{
    return terrain != kTerrainDeepWater && terrain != kTerrainShallowWater && terrain != kTerrainCliff && terrain != kTerrainSpace;
}

// How many of the nine tiles around one are what's asked for: aoc:0063d4ba
static S32 CountAround(S32 x, S32 y, bool (*is)(S32, S32))
{
    S32 count = 0;
    for (S32 i = x - 1; i <= x + 1; i++)
        for (S32 j = y - 1; j <= y + 1; j++)
            count += is(i, j);
    return count;
}

bool CanSpaceDockStand(S32 x, S32 y, EEPlayer *player)          // aoc:0063d1f1
{
    GE3DPoint location((float)x, (float)y, 0.0f);
    S32 beside = 0;
    S32 covered = 0;

    for (S32 i = x - 2; i <= x + 1; i++)
        for (S32 j = y - 2; j <= y + 1; j++) {
            RTSTile *tile = Map()->GetTile(i, j);
            if (tile == NULL)
                return false;
            bool isBeside = i == x - 2 || j == y - 2 || i == x + 1 || j == y + 1;
            if (isBeside ? Map()->IsOnEdge(i, j) : !FUN_00638d4f(player, kSpaceDock, location, i, j, false, false))
                return false;
            (isBeside ? beside : covered) += IsGround(tile->mTerrainType);
        }
    if (beside < kFewestBeside)
        return false;
    if (covered == 2)
        return true;
    if (covered != 1 && covered != 3)
        return false;
    // at a corner, which has to be one of the planet and not of a few tiles
    for (S32 i = x - 1; i <= x; i++)
        for (S32 j = y - 1; j <= y; j++)
            if (IsSpace(i, j)) {
                if (CountAround(i, j, covered == 3 ? IsSpace : IsGroundAt) >= kMostlyOf9)
                    return true;
                if (covered == 3)
                    return false;
            }
    return false;
}

// How many tiles of a kind follow each other from a tile: aoc:0060ea01
static S32 CountAhead(S32 x, S32 y, S32 direction, S32 most, S32 terrain)
{
    S32 count = 0;
    while (count < most) {
        RTSTile *tile = Map()->GetTile(x + kStepX[direction] * (count + 1), y + kStepY[direction] * (count + 1));
        if (tile == NULL || tile->mTerrainType != terrain)
            break;
        count++;
    }
    return count;
}

S32 SideTowardsSpace(S32 x, S32 y)          // aoc:0060ea89
{
    S32 ahead[kSides];
    S32 best = -1;
    S32 result = 0;

    for (S32 i = 0; i < kSides; i++)
        ahead[i] = CountAhead(x, y, i, kFarthestSpace, kTerrainSpace);
    for (S32 i = 0; i < kSides; i++) {
        S32 count = ahead[i] + ahead[(i + 3) % kSides] / 2 + ahead[(i + 1) % kSides] / 2;
        if (count > best) {
            best = count;
            result = kOrder[i];
        }
    }
    return result;
}

S32 SideTowardsWater(S32 x, S32 y)          // aoc:0060eb1c
{
    S32 result = ((EEUCBuilding *)EEUnitClass::DAT_009418a0[kNavalYard])->FUN_00600e64(x, y);
    S32 first = (S32)(std::find(kOrder, kOrder + kSides, result) - kOrder);
    S32 best = 0;

    for (S32 i = 0; i < kSides; i++) {
        S32 direction = (first + i) % kSides;
        S32 count = CountAhead(x, y, direction, kFarthestWater, kTerrainDeepWater);
        if (count > best) {
            best = count;
            result = kOrder[direction];
        }
        if (count == kFarthestWater)
            break;
    }
    return result;
}

float YawOfSide(S32 side)                   // aoc:00846dc0
{
    static const float kYaws[kSides] = { 0.0f, 3.1415927f, -1.5707964f, 1.5707964f };
    return kYaws[side & 3];
}

float SpaceDockYaw(S32 x, S32 y)            // aoc:0063d008
{
    static const float kCorners[kSides] = { 2.3561945f, 0.7853982f, -2.3561945f, -0.7853982f };
    bool isSpace[kSides];
    S32 ground = 0;

    for (S32 i = 0; i < kSides; i++) {
        isSpace[i] = IsSpace(x - 1 + i / 2, y - 1 + i % 2);
        ground += !isSpace[i];
    }
    if (ground == 3)
        return kCorners[std::find(isSpace, isSpace + kSides, true) - isSpace];
    if (ground != 2)
        return YawOfSide(SideTowardsSpace(x, y));
    if (!isSpace[1] && !isSpace[3])
        return YawOfSide(1);
    if (!isSpace[0] && !isSpace[1])
        return YawOfSide(2);
    return YawOfSide(!isSpace[2] && !isSpace[3] ? 3 : 0);
}
