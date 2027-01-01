// RTSMiniMap: the engine's part of the small map: its two pictures, and where a tile is in them.
// "RTS Engine\Map\RTSMiniMap.cpp" (docs/MAP.md, "The small map").
#ifndef EE_RTSMINIMAP_H
#define EE_RTSMINIMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GETransformation.h"

#include <list>

class EEPlayer;
class GEScreen;
class GESurface;
class GETexture;
class TSCriticalSection;

// how large the pictures are, in pixels both ways (our names)
const S32 kMiniMapTerrainSize = 128;
#ifdef PORT
const S32 kMiniMapWorldSize = 128;              // room for the units' picture

// How much of it a map uses, by its shorter side: 64 up to the original's greatest, and beyond as fine as on that
inline float GetMiniMapWorldSize(float shorter)
{
    float size = shorter > 220.0f ? (float)(S32)(shorter * (64.0f / 220.0f)) : 64.0f;

    size = shorter < size ? shorter : size;
    return size < kMiniMapWorldSize ? size : (float)kMiniMapWorldSize;
}
#else
const S32 kMiniMapWorldSize = 64;
#endif

// A pixel of the world's picture where there is a fight (our name)
struct RTSMiniMapBattle {
    unsigned char mX;
    unsigned char mY;
};

class RTSMiniMap {
public:
    RTSMiniMap(EEPlayer *player, GEScreen *screen);
    virtual ~RTSMiniMap();
    virtual void FUN_00515a8e() = 0;                                        // draws all of the ground
    virtual void FUN_00515ac4(S32 left, S32 right, S32 top, S32 bottom) = 0;    // or a part, in tiles

    void FUN_00519bc1(const GE2DPoint &where);                              // a fight there: it flashes

    // the corners of what the camera sees, in pixels of the ground's picture
    GE2DPoint mBottomLeft;                      // 4
    GE2DPoint mBottomRight;                     // c
    GE2DPoint mTopLeft;                         // 14
    GE2DPoint mTopRight;                        // 1c
    GETransformation mTileToTerrain;            // 24 from tiles to pixels of the ground's picture
    GETransformation mTerrainToTile;            // 64 and back
    GETransformation mTileToWorld;              // a4 the same for the units' picture
    GETransformation mWorldToTile;              // e4
    EEPlayer *mPlayer;                          // 124 whose view it is
    // these two and mBattleFlags are the original's names, from its checks, as are the sections'
    GETexture *mTerrainTexture;                 // 128 the ground, 128 pixels both ways, 5-6-5
    GETexture *mWorldTexture;                   // 12c units and fog over it, 64 pixels, 4-4-4-4
    GESurface *mWorldSurface;                   // 130 where the second one is drawn, before it's copied
    unsigned char *mBattleFlags;                // 134 for each of its pixels: how long it still flashes
    TSCriticalSection *mTerrainCriticalSection; // 138
    TSCriticalSection *mUnitCriticalSection;    // 13c
    U16 *mWorldPixels;                          // 140 mWorldSurface's, which stays locked
    U32 mWorldPixelsPerRow;                     // 144
    std::list<RTSMiniMapBattle> mBattles;       // 148 the pixels that flash
    S32 mBattleWidth;                           // 154 of mBattleFlags
    S32 mBattleHeight;                          // 158
};

ASSERT_SIZE(RTSMiniMap, 0x15c);

#endif
