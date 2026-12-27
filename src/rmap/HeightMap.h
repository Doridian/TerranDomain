// The heights of the random map: a fractal that keeps to the land and the
// water there is, and the filter that smooths it.
#ifndef RMAP_HEIGHTMAP_H
#define RMAP_HEIGHTMAP_H

#include "../common/RandomMap.h"
#include "../lle/U2DFractal.h"

class HMUFractal : public U2DFractal {
public:
    HMUFractal(RandomMap &map) : U2DFractal(map.size), mMap(&map) {}
    virtual ~HMUFractal() {}

protected:
    virtual float GenerateFractalValue(URandom &random, float roughness, float scale, float average, U32 x, U32 y);

private:
    RandomMap *mMap;
};

S32 FUN_1000a301(RandomMap &map);       // CreateHeightMap
S32 FUN_1000a38a(RandomMap &map);       // FilterHeightMap

#endif
