#define DINKUM_MADE_IN_PLACE        // as in the files of instances: FUN_10002c87 is closer with it
#include "Shallows.h"

#include "Rounding.h"
#include "../lle/GETransformation.h"

S32 FUN_10002c87(RandomMap &map)
{
    ShallowsLines lines;
    PointList left;
    PointList connected;
    float greatest = 0.0f;
    U32 count = map.areas.size();
    U32 first = 0;
    U32 i;

    if (!map.generateShallows)
        return 0;
    if ((S32)map.maxShallowConnectionsPerPlayer > 0) {
        // a tile of each area
        for (i = 0; i < count; i++)
            if (map.areas.begin()[i].tiles.size() > 0) {
                S32 tile = map.randomIntegers.Generate(0, map.areas.begin()[i].tiles.size() - 1);
                left.push_back(map.areas[i].tiles[tile]);
            }
#ifdef PORT
        if (left.empty())                   // no land: the original crashes
            return 0;
#endif
        // starts with one of the two that are the farthest from each other
        U32 leftCount = left.size();
        for (i = 0; i < leftCount - 1; i++) {
            for (U32 j = i + 1; j < leftCount; j++) {
                KEPT distance = left[i].DistanceToSquared(left[j]);
                if (distance > greatest) {
                    greatest = distance;
                    first = i;
                }
            }
        }
        connected.push_back(left.begin()[first]);
        left.erase(left.begin() + first);
        while (!left.empty())
            FUN_10002eca(left, connected, lines, map.maxShallowConnectionsPerPlayer);
        FUN_10003130(map, lines);
    }
    return 0;
}

void FUN_10002eca(PointList &left, PointList &connected, ShallowsLines &lines, U32 count)
{
    std::vector<ShallowsCandidate> candidates;
    ShallowsCandidate candidate;
    ShallowsLine line;
    float least = 0.0f;
    U32 size = connected.size();
    U32 nearest = 0;
    U32 i;

    for (i = 0; i < size; i++) {
        KEPT distance = left[0].DistanceToSquared(connected[i]);
        if (distance < least || i == 0) {
            least = distance;
            nearest = i;
        }
    }
    line.from = left[0];
    line.to = connected[nearest];
    lines.push_back(line);
    if (count > 1) {
        candidate.from = line.from;
        for (i = 1; i < left.size(); i++) {
            candidate.to = left[i];
            candidate.distance = candidate.from.DistanceToSquared(candidate.to);
            candidates.push_back(candidate);
        }
        for (i = 0; i < size; i++)
            if (i != nearest) {
                candidate.to = connected[i];
                candidate.distance = candidate.from.DistanceToSquared(candidate.to);
                candidates.push_back(candidate);
            }
        for (; count > 1; count--) {
            std::vector<ShallowsCandidate>::iterator best = candidates.begin();
            for (std::vector<ShallowsCandidate>::iterator at = best; at != candidates.end(); ++at)
                if (at->distance < best->distance)
                    best = at;
            if (best != candidates.end()) {
                lines.push_back(*best);
                candidates.erase(best);
            }
        }
    }
    connected.push_back(left[0]);
    left.erase(left.begin());
}

void FUN_10003130(RandomMap &map, ShallowsLines &lines)
{
    GE2DPoint start;
    GE2DPoint end;
    GEVector along;
    GEVector across;
    GETransformation turn;
    PointList middle;
    PointList points;
    float half = map.shallowsWidth * 0.5f;
    U32 size = map.heights.size();

    for (U32 i = 0; i < lines.size(); i++) {
        turn.SetOrientationYPR(1.5707964f, 0.0f, 0.0f);
        along.SetX(lines[i].to.GetX() - lines[i].from.GetX());
        along.SetY(lines[i].to.GetY() - lines[i].from.GetY());
        turn.Apply(along, across);
        across.Normalize();
        across.SetX(across.GetX() * half);
        across.SetY(across.GetY() * half);
        lines[i].from.InterpolateTo(lines[i].to, 1.0f, middle);
        for (U32 j = 0; j < middle.size(); j++) {
            start.SetX(middle[j].GetX() + across.GetX());
            start.SetY(middle[j].GetY() + across.GetY());
            end.SetX(middle[j].GetX() - across.GetX());
            end.SetY(middle[j].GetY() - across.GetY());
            start.InterpolateTo(end, 1.0f, points);
            for (U32 k = 0; k < points.size(); k++) {
                U32 fromX = RoundUnsigned(points[k].GetX() - 1.0f);
                U32 fromY = RoundUnsigned(points[k].GetY() - 1.0f);
                for (U32 x = fromX; x < fromX + 3; x++)
                    for (U32 y = fromY; y < fromY + 3; y++)
                        if (x < size && y < size && map.heights[x][y] < map.shallowsElevation)
                            map.heights[x][y] = map.shallowsElevation;
            }
        }
    }
}
