#include "Positions.h"

#include <float.h>

#include "Rounding.h"
#include "Tiles.h"
#include "../lle/GETransformation.h"
#ifdef PORT
#include "../../port/Planets.h"
#endif

// in the original an iterator is made of a pointer, which not every library has
#ifdef PORT
#define IteratorOf(list, pointer) ((list).begin() + ((pointer) - (list).data()))
#else
#define IteratorOf(list, pointer) PointList::iterator(pointer)
#endif

static const float kPushStep = 1.0f;

S32 FUN_10002173(RandomMap &map, float)
{
    PointList fixed;
    PointList points;
    RandomMapLandArea area;
    U32 i;

    for (i = 0; i < map.areas.size(); i++)
        fixed.push_back(map.areas[i].position);
    if (map.numOuterNeutrals != 0) {
        points.resize(map.numOuterNeutrals);
        FUN_1000b0fc(map.random, map.playerRing, points);
        if (points.size() > 1) {
            KEPT distance = FUN_1000aeb3(points, fixed, map.playerRing, kPushStep, map.convergentSampleSize,
                                          map.convergentThreshold, map.maxLoopCount);
            FUN_1000ad9b(points, fixed, map.playerRing, kPushStep, distance, map.maxLoopCount);
        }
        for (i = 0; i < points.size(); i++) {
            area.radius = 0.0f;
            area.isNeutral = true;
            area.isOuter = true;
            area.isPlaced = false;
            area.tileCount = 0;
            area.number = i;
            area.team = kOuterNeutralTeam;
            area.position = points[i];
            map.areas.push_back(area);
            fixed.push_back(points[i]);
        }
    }
    if (map.numInnerNeutrals != 0) {
        points.resize(map.numInnerNeutrals);
        FUN_1000b0fc(map.random, map.neutralRing, points);
        if (points.size() > 1) {
            KEPT distance = FUN_1000ae2c(points, map.neutralRing, kPushStep, map.convergentSampleSize,
                                          map.convergentThreshold, map.maxLoopCount);
            FUN_1000ad52(points, map.neutralRing, kPushStep, distance, map.maxLoopCount);
        }
        for (i = 0; i < points.size(); i++) {
            area.radius = 0.0f;
            area.number = i + map.numOuterNeutrals;
            area.isNeutral = true;
            area.isOuter = false;
            area.isPlaced = false;
            area.tileCount = 0;
            area.team = kInnerNeutralTeam;
            area.position = points[i];
            map.areas.push_back(area);
        }
    }
#ifdef PORT
    if (map.numMoons != 0) {
        points.resize(map.numMoons);
        FUN_1000b0fc(map.random, map.moonRing, points);
        if (points.size() > 1) {
            KEPT distance = FUN_1000ae2c(points, map.moonRing, kPushStep, map.convergentSampleSize,
                                          map.convergentThreshold, map.maxLoopCount);
            FUN_1000ad52(points, map.moonRing, kPushStep, distance, map.maxLoopCount);
        }
        for (i = 0; i < points.size(); i++) {
            area.radius = 0.0f;
            area.number = i + map.numOuterNeutrals + map.numInnerNeutrals;
            area.isNeutral = true;
            area.isOuter = true;
            area.isMoon = true;
            area.isPlaced = false;
            area.tileCount = 0;
            area.team = kMoonTeam;
            area.position = points[i];
            map.areas.push_back(area);
        }
    }
#endif
    FUN_10003ae0(map);
#ifdef PORT
    if (map.isSpaceMap && map.numPlanets != 0)
        PlanetsLay(map);
#endif
    return 0;
}

S32 FUN_10002438(RandomMap &map)
{
    PointList points;
    std::vector<RandomMapTeam> &teams = map.teams;
    RandomMapLandArea area;
    U32 players = 0;
    U32 i;

    for (i = 0; i < teams.size(); i++)
        players += teams[i].players.size();
    map.landPlayers = players;
    for (i = 0; i < players; i++) {
        area.isNeutral = false;
        area.isPlaced = false;
        area.radius = 0.0f;
        area.tileCount = 0;
        area.team = 0;
        area.isOuter = true;
        area.number = i + 1;
        map.areas.push_back(area);
    }
    points.resize(players);
    FUN_1000b0fc(map.random, map.playerRing, points);
    KEPT distance = FUN_1000ae2c(points, map.playerRing, kPushStep, map.convergentSampleSize, map.convergentThreshold,
                                  map.maxLoopCount);
    FUN_1000ad52(points, map.playerRing, kPushStep, distance, map.maxLoopCount);
    FUN_1000263c(map, teams, points);
    FUN_100034e8(teams, map.playerRing, map.maxAngleBetweenTeamMembers);
    for (i = 0; i < teams.size(); i++)
        for (U32 j = 0; j < teams[i].players.size(); j++)
            map.areas[teams[i].players[j] - 1].position = teams[i].positions[j];
    FUN_10003ae0(map);
    return 0;
}

// From a point on, the nearest one that's left is the next: so the points come
// in groups of the teams' sizes. The start is tried at each of them; the best
// has the least way within the groups less the ways between them.
void FUN_1000263c(RandomMap &map, std::vector<RandomMapTeam> &teams, PointList &points)
{
    GE2DPoint at;
    std::vector<PointList> groups;
    std::vector<bool> isFree;
    PointList left;
    GE2DPoint *nearest = 0;
    float best = FLT_MAX;
    U32 bestStart = 0;
    U32 i;
    U32 j;

    groups.resize(teams.size());
    for (i = 0; i < teams.size(); i++)
        groups[i].resize(0);
    isFree.resize(teams.size(), false);
    for (i = 0; i < teams.size(); i++)
        isFree[i] = true;

    for (U32 start = 0; start < points.size(); start++) {
        at.SetX(points[start].GetX() + 0.01f);
        at.SetY(points[start].GetY());
        left.resize(0);
        for (i = 0; i < points.size(); i++)
            left.push_back(points[i]);
        float way = 0.0f;
        for (i = 0; i < groups.size(); i++) {
            for (j = 0; j < teams[i].GetSize(); j++) {
                way += FUN_1000adea(left, at, nearest);
                at = *nearest;
                left.erase(IteratorOf(left, nearest));
            }
            if (!left.empty())
                way -= FUN_1000adea(left, at, nearest);
        }
        if (way < best) {
            best = way;
            bestStart = start;
        }
    }

    at.SetX(points[bestStart].GetX() + 0.01f);
    at.SetY(points[bestStart].GetY());
    left.resize(0);
    for (i = 0; i < points.size(); i++)
        left.push_back(points[i]);
    for (i = 0; i < groups.size(); i++)
        for (j = 0; j < teams[i].GetSize(); j++) {
            FUN_1000adea(left, at, nearest);
            at = *nearest;
            groups[i].push_back(at);
            left.erase(IteratorOf(left, nearest));
        }

    // a group goes to the first team of its size that has none
    for (i = 0; i < groups.size(); i++) {
        U32 team;
        for (team = 0; team < teams.size(); team++)
            if (isFree[team] && teams[team].GetSize() == groups[i].size())
                break;
        isFree[team] = false;
        for (j = 0; j < teams[team].GetSize(); j++)
            teams[team].positions[j] = groups[i][j];
    }
    for (i = 0; i < teams.size(); i++)
        for (j = 0; j < teams[i].GetSize(); j++)
            map.areas[teams[i].players[j] - 1].team = i;
}

void FUN_100034e8(std::vector<RandomMapTeam> &teams, const RandomMapRing &ring, float maxAngle)
{
    GE2DPoint point;
    GETransformation turn;
    GEVector offset;
    GEVector turned;
    std::vector<RingPosition> members;
    float middle = 0.0f;
    U32 count = teams.size();

    for (U32 team = 0; team < count; team++) {
        U32 size = teams[team].GetSize();
        if (size <= 1)
            continue;
        members.clear();
        members.resize(size);
        U32 i;
        U32 j;
        // the angles are from the mean of all so far
        for (i = 0; i < size; i++) {
            members[i].member = i;
            point = teams[team].positions[i];
            offset.SetX(point.GetX() - ring.center.GetX());
            offset.SetY(point.GetY() - ring.center.GetY());
            members[i].distance = offset.GetMagnitude();
            members[i].angle = UMArcTan2(-offset.GetX(), offset.GetY());
            if (i == 0) {
                middle = members[0].angle;
                members[0].angle = 0.0f;
            } else {
                KEPT exact = FUN_10003aad(members[i].angle - middle) / (i + 1);
                float moved = exact;
                middle = FUN_10003aad(exact + middle);
                members[i].angle = FUN_10003aad(members[i].angle - middle);
                for (j = 0; j < i; j++)
                    members[j].angle = FUN_10003aad(members[j].angle - moved);
            }
        }
        for (i = 0; i < size - 1; i++)
            for (j = i + 1; j < size; j++)
                if (members[j].angle < members[i].angle) {
                    RingPosition other = members[i];
                    members[i] = members[j];
                    members[j] = other;
                }
        // from the middle one to both sides
        U32 low = size / 2;
        U32 high = low;
        U32 lowNext = low;
        U32 highNext = low;
        for (;;) {
            lowNext--;
            highNext++;
            if (lowNext >= size && highNext >= size)
                break;
            if (lowNext < size && members[low].angle - members[lowNext].angle > maxAngle)
                members[lowNext].angle = members[low].angle - maxAngle;
            if (highNext < size && members[highNext].angle - members[high].angle > maxAngle)
                members[highNext].angle = maxAngle + members[high].angle;
            low--;
            high++;
        }
        for (i = 0; i < size; i++) {
            turn.SetOrientationYPR(middle + members[i].angle, 0.0f, 0.0f);
            offset.SetX(0.0f);
            offset.SetY(members[i].distance);
            offset.SetZ(0.0f);
            turn.Apply(offset, turned);
            point.SetX(ring.center.GetX() + turned.GetX());
            point.SetY(ring.center.GetY() + turned.GetY());
            teams[team].positions[members[i].member] = point;
        }
    }
}

KEPT FUN_10003aad(PASSED angle)
{
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    return angle;
}

void FUN_10003ae0(RandomMap &map)
{
    GEVector direction;
    GE2DPoint center((KEPT)map.height * 0.5f, (KEPT)map.width * 0.5f);
    S32 border = map.minimumStartPositionToMapEdge + map.waterBorder;
#ifdef PORT
    if (map.IsOnePlanet())
        border = map.minimumStartPositionToMapEdge;
#endif
    // the greater side of what the players start with
    S32 start;
    if (Abs(map.start.GetRight() - map.start.GetLeft()) > Abs(map.start.GetBottom() - map.start.GetTop()))
        start = URound(Abs(map.start.GetRight() - map.start.GetLeft()));
    else
        start = URound(Abs(map.start.GetBottom() - map.start.GetTop()));

    for (U32 i = 0; i < map.areas.size(); i++) {
        if (map.areas[i].isPlaced)
            continue;
        GE2DPoint position = map.areas[i].position;
        direction.SetX(position.GetX() - center.GetX());
        direction.SetY(position.GetY() - center.GetY());
        direction.Normalize();
        float push = map.areas[i].isOuter ? (KEPT)map.outerPushFromMapCenter : (KEPT)map.innerPushFromMapCenter;
        S32 toEdge = map.areas[i].isNeutral ? border : start + border;
#ifdef PORT
        if (map.areas[i].isMoon) {
            push = 1.0f;
            toEdge = 0;
        }
#endif
        bool isSearching = true;
        for (U32 j = 0; j < map.maxLoopCount && isSearching; j++) {
            U32 x = RoundUnsigned(direction.GetX() * push + position.GetX());
            U32 y = RoundUnsigned(direction.GetY() * push + position.GetY());
            if (x < map.size && y < map.size && map.valid[x][y] && !FUN_10013628(map.valid, x, y, toEdge)) {
                isSearching = false;
                map.areas[i].position = GE2DPoint((KEPT)x, (KEPT)y);
            } else {
                isSearching = true;
                push -= 1.0f;
            }
        }
        map.areas[i].isPlaced = true;
    }
}
