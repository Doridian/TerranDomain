// EEMiniMap: the small map: the ground with its colours, over it what the player sees and
// the units (docs/MAP.md, "The small map"). The interface puts it on the screen (EEUIMiniMap).
#ifndef EE_EEMINIMAP_H
#define EE_EEMINIMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GEVector.h"
#include "../lle/GEColor.h"
#include "../lle/UList.h"
#include "RTSMiniMap.h"

class EEDoppelganger;
class EEMap;
class EEPlayer;
class EETile;
class EEUnit;
class GEScreen;
class GEViewport;

class EEMiniMap : public RTSMiniMap {
public:
    // A mark for a remembered unit. (The names of the two are the original's, by their
    // pools' RTTI, their members' ours.)
    struct MMPlayerUnit {
        bool operator==(const MMPlayerUnit &other) const { return mPlayer == other.mPlayer && mColor == other.mColor; }

        U16 mPlayer;                            // his number
        U16 mColor;                             // the pixel, 4-4-4-4
        U32 mIsDeposit;                         // 1 for what citizens gather but wood: it stays on top
    };
    // and for one that is there
    struct MMMapUnit {
        bool operator==(const MMMapUnit &other) const
        {
            return mPlayer == other.mPlayer && mColor == other.mColor && mX == other.mX && mY == other.mY;
        }

        U16 mPlayer;
        U16 mColor;
        U32 mIsDeposit;
        S32 mX;                                 // its tile
        S32 mY;
    };

    EEMiniMap(GEScreen *screen, EEMap *map, EEPlayer *player);
    virtual ~EEMiniMap();
    virtual void FUN_00515a8e();
    virtual void FUN_00515ac4(S32 left, S32 right, S32 top, S32 bottom);

    void FUN_00514536(EEMap *map);                                          // a map to show
    void FUN_00514160();                                                    // where the camera is, if there is a map
    void FUN_0051416f();                                                    // gives the units' picture to the texture
    void FUN_005150f2();                                                    // all units are to be drawn anew
    void FUN_00515404();                                                    // the players' colours have changed
    void FUN_00515611();                                                    // where the camera is
    void FUN_00513eea(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport);  // a player remembers a unit there
    void FUN_00514305(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport);  // and doesn't any more
    void FUN_0051426e(S32 x, S32 y);                                        // a tile is seen
    void FUN_005141e9(S32 x, S32 y);                                        // by one unit less
    void FUN_00515d68(EEUnit *unit, S32 x, S32 y, S32 newX, S32 newY);      // a unit moves

    void ShowEvent(float x, float y)                                        // (our name)
    {
        mUnknown1216c.SetX(x);
        mUnknown1216c.SetY(y);
        mUnknown12185 = true;
    }

private:
    void FUN_00514a8a(EETile *tile, S32 x, S32 y);                          // who sees a tile
    void FUN_00514b33(EETile *tile, S32 x, S32 y);                          // what's on it
    void FUN_00514c21(S32 x, S32 y, GEColor &color);                        // a pixel of the ground
    void FUN_00515ca1(S32 left, S32 right, S32 top, S32 bottom);            // a part of the ground's picture
    void FUN_005154d9(S32 x, S32 y);                                        // a pixel of the units' picture

    // for each pixel of the units' picture, [x][y]
    UList<MMPlayerUnit> mRemembered[kMiniMapWorldSize][kMiniMapWorldSize];  // 15c
    UList<MMMapUnit> mUnits[kMiniMapWorldSize][kMiniMapWorldSize];          // 815c
    U16 mSeen[kMiniMapWorldSize][kMiniMapWorldSize];                        // 1015c 0 unexplored, 1 explored, more: seen
    GE2DPoint mUnknown1215c;                                                // 1215c
    GE2DPoint mUnknown12164;                                                // 12164
public:
    GE2DPoint mUnknown1216c;                                                // 1216c the place of the last event
    EEMap *mMap;                                                            // 12174
    S32 mPointsWide;                                                        // 12178 a pixel of the ground on the map: tiles
    S32 mPointsHigh;                                                        // 1217c
    U32 mUnknown12180;                                                      // 12180
    bool mUnknown12184;                                                     // 12184 the ground's picture has changed
    bool mUnknown12185;                                                     // 12185 whether it shows the event

private:
    static GEColor DAT_00913010;                                            // the light everywhere
    static GEVector DAT_00913020;                                           // where the light is
};

ASSERT_SIZE(EEMiniMap, 0x12188);

extern EEMiniMap *DAT_009428a8;

// the point at a height that is seen at a point of the screen
void FUN_00515921(const GEViewport &viewport, const GE2DPoint &screen, float z, GE2DPoint &ground);

void FUN_0065ec44(EEMiniMap *map);                                          // the interface shows it

#endif
