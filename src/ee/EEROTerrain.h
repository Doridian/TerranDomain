// EEROTerrain: draws the ground, the sky and the clouds over it, and what lies flat
// on the ground: highlights, the grid, and the edges of areas (docs/GRAPHICS.md).
#ifndef EE_EEROTERRAIN_H
#define EE_EEROTERRAIN_H

#include "../lle/GETextureCoordinate.h"
#include "../lle/U2DPoint.h"
#include "EERenderObject.h"
#include "RTSMap.h"

#include <vector>

class GEModel;
class GETexture;

// Where the sky's colour changes, from the horizon up (our names)
enum {
    kSkyRingHorizon = 0,
    kSkyRingLow = 1,
    kSkyRingHigh = 2,
    kSkyRingTop = 3,
    kSkyRingCount = 4
};

class EEROTerrain : public EERenderObject {
public:
    EEROTerrain();
    virtual void FUN_00506fb9();
    virtual void FUN_005067d4();
    virtual void FUN_00508390();
    virtual void FUN_0050dc3a();
    virtual ~EEROTerrain();

    void FUN_005089c2(bool isBackwards);            // another size of the grid, by a key
    static void FUN_00507029();                     // makes the model for the clouds
    static void FUN_0050750a();                     // makes that for the sky, and what all of a game need
    static void FUN_005089ee();                     // and lets go of them
    static void FUN_00508a49();                     // moves the clouds
    static void FUN_00509219();                     // the sky's colours

    U32 mGridSize;                                  // 4 0 without a grid, up to 15: all look the same

    static std::vector<GEGridLine<S32> > DAT_00912900;   // the edges of areas in this frame
    static GEColor DAT_00912910[kSkyRingCount][kTimesOfDay];
    static GETextureCoordinate DAT_00912c40;        // not used
    static GEColor DAT_00912c48;                    // a highlight's: white
    static GEModel *DAT_00912c5c;                   // the sky
    static GEModel *DAT_00912c60;                   // the clouds
};

ASSERT_SIZE(EEROTerrain, 8);

extern GETexture *gAreaEffectTexture;
extern GETexture *gCircleAreaEffectTexture;

#endif
