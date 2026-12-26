// EEMiniMap: the small map. It isn't decompiled yet: this is only what units need
// of it.
#ifndef EE_EEMINIMAP_H
#define EE_EEMINIMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"

class EEPlayer;
class EEDoppelganger;
class EEUnit;
class GE2DPoint;
class GERasterizer;
class GEScreen;
class RTSMap;

class EEMiniMap {
public:
    EEMiniMap(GEScreen *screen, GERasterizer *rasterizer, EEPlayer *player);
    virtual ~EEMiniMap();
    virtual void FUN_00515a8e();
    virtual void FUN_00515ac4();

    void FUN_00514536(RTSMap *map);                                         // a map to show
    void FUN_005150f2();                                                    // all of it is to be drawn anew
    void FUN_00515611();                                                    // where the camera is
    void FUN_00513eea(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport);  // a player remembers a unit there
    void FUN_00514305(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport);  // and doesn't any more
    void FUN_0051426e(S32 x, S32 y);                                        // a tile is seen
    void FUN_005141e9(S32 x, S32 y);                                        // by one unit less
    void FUN_00515d68(EEUnit *unit, S32 x, S32 y, S32 newX, S32 newY);      // a unit moves
    void FUN_00519bc1(const GE2DPoint &where);                              // a flare

    void ShowEvent(float x, float y)                                        // (our name)
    {
        mUnknown1216c = x;
        mUnknown12170 = y;
        mUnknown12185 = true;
    }

    unsigned char mUnknown4[0x120];
    EEPlayer *mPlayer;                                                      // 124 whose view it is
    unsigned char mUnknown128[0x1216c - 0x128];
    float mUnknown1216c;                                                    // 1216c the place of the last event
    float mUnknown12170;                                                    // 12170
    unsigned char mUnknown12174[0x11];
    bool mUnknown12185;                                                     // 12185 whether it shows it
    unsigned char mUnknown12186[2];
};

ASSERT_SIZE(EEMiniMap, 0x12188);

extern EEMiniMap *DAT_009428a8;

void FUN_0065ec44(EEMiniMap *map);                                          // the interface shows it

#endif
