#include "HeightMap.h"

#include "Tiles.h"
#include "../lle/ErrorSystem.h"
#include "../lle/TMTimer.h"

#define Least(a, b) ((a) < (b) ? (a) : (b))
#define Greatest(a, b) ((a) > (b) ? (a) : (b))

// Every random draw of the fractal is from its own generator, but the one for
// deeper water, which is from the map's.
KEPT HMUFractal::GenerateFractalValue(URandom &random, float roughness, float scale, float average, U32 x, U32 y)
{
    float coast = mMap->landElevationThreshold - mMap->elevationUnit * 0.5f;
    float water = mMap->landElevationThreshold - mMap->elevationUnit;
    KEPT height;
    bool isLand = mMap->land[x][y] != 0;
    bool isFlat = mMap->flat[x][y];
    bool isCoast = FUN_100136a3(mMap->land, x, y);

#ifdef PORT
    if (mMap->isSpaceMap && !isLand)
        height = coast;                 // space has no depth
    else
#endif
    if (isFlat)
        height = mMap->flatElevation;
    else if (isCoast)
        height = coast;
    else if (isLand) {
        if (average < mMap->landElevationThreshold)
            average = mMap->landElevationThreshold - average + mMap->landElevationThreshold;
        height = average - (roughness - random.Generate() * (roughness + roughness)) * mMap->elevationScale * scale;
        height = Least(Greatest(height, mMap->landElevationThreshold), 1.0f);
    } else {
        if (mMap->coastalToDeeperWaterPercentage > 0.0f
            && mMap->random.Generate() <= mMap->coastalToDeeperWaterPercentage)
            water -= mMap->elevationUnit;
        if (average > water)
            average = water;
        height = (roughness - random.Generate() * (roughness + roughness)) * mMap->elevationScale * scale + average;
        height = Least(Greatest(height, 0.0f), water);
    }
    mMap->heights[x][y] = height;
    return height;
}

S32 FUN_1000a301(RandomMap &map)
{
    HMUFractal fractal(map);

    TMGetTime();
    fractal.ComputeFractal(map.initialElevation, map.heightMapChaos, map.seed);
    TMGetTime();
    return 0;
}

// A tile against three neighbours, those with a lower x and a higher y (step
// -1) or the opposite (1): no more than a unit above any, and between land and
// water, water level: then the neighbours above it get that, too.
static void FilterTile(FloatGrid &heights, S32 x, S32 y, S32 step, S32 size, float unit, float water)
{
    KEPT height = heights[x][y];
    S32 above = 0;
    S32 below = 0;
    bool isAbove[3] = { false, false, false };
    bool hasX = step < 0 ? x > 0 : x < size - 1;
    bool hasY = step < 0 ? y < size - 1 : y > 0;

    for (S32 i = 0; i < 3; i++) {
        if ((i < 2 && !hasX) || (i > 0 && !hasY))
            continue;
        float other = heights[i < 2 ? x + step : x][i > 0 ? y - step : y];
        if (other > water) {
            isAbove[i] = true;
            above++;
        } else if (other < water)
            below++;
        if (height - other > unit)
            height = other + unit;
    }
    if (above > 0 && below > 0) {
        height = water;
        for (S32 j = 0; j < 3; j++)
            if (isAbove[j])
                heights[j < 2 ? x + step : x][j > 0 ? y - step : y] = water;
    } else if ((above > 0 && height < water) || (below > 0 && height > water))
        height = water;
    heights[x][y] = height;
}

// The diagonals from one corner to the middle one and from there to the other,
// a tile and the one across the middle diagonal in turns.
S32 FUN_1000a38a(RandomMap &map)
{
    FloatGrid &heights = map.heights;
    S32 size = map.size;
    KEPT range = (KEPT)map.maxIntElevation - (KEPT)map.minIntElevation;
    float unit = 1.0f / range;
    float water = -((KEPT)map.minIntElevation / range);
    U32 started = TMGetTime();
    S32 from;
    S32 i;
    S32 j;

    ESDebugOut("CMUFilterHeightMap start of function\n");
    for (from = size - 1; from >= 0; from--)
        for (i = 0, j = from; j < size; i++, j++) {
            FilterTile(heights, i, j, -1, size, unit, water);
            FilterTile(heights, j, i, 1, size, unit, water);
        }
    for (from = 0; from < size; from++)
        for (i = from, j = 0; i < size; i++, j++) {
            FilterTile(heights, i, j, -1, size, unit, water);
            FilterTile(heights, j, i, 1, size, unit, water);
        }
    ESDebugOut("CMUFilterHeightMap: time:     %6.2f s\n", (KEPT)(TMGetTime() - started) * 0.001f);
    return 0;
}
