// EEMap: the map. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEMAP_H
#define EE_EEMAP_H

#include "../common/Types.h"
#include "../lle/U2DRectangle.h"
#include "RTSMap.h"
#include "RTSRegionTable.h"

#include <stdio.h>
#include <vector>

class EEComplexUnit;
class EEPlayer;
class GE3DPoint;

class EEMap : public RTSMap {
public:
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEMap();
    virtual void FUN_0051183b();
    virtual void FUN_00511531();
    virtual void FUN_00511577();
    virtual void FUN_005117e6();
    virtual void FUN_00512878();
    virtual void FUN_00512928(FILE *file);              // all of it, for the out of sync dump

    U32 FUN_00511de6();                                 // a part of it for the checksum, another each time
    void FUN_0051200b(U32 x, U32 y, GE3DPoint &location); // the middle of a tile
    RTSTile *FUN_004039ac(const U2DPoint<S32> &tile) { return FUN_004039ac(tile.GetX(), tile.GetY()); }   // our name for the inline one
    RTSTile *FUN_004039ac(U32 x, U32 y);                // the same as GetTile, but never inline
    S32 FUN_00517c10(U32 x, U32 y);                     // how many of a tile's corners are much higher than its lowest
    RTSTile *FUN_0040dd00(const U2DPoint<S32> &at);

    RTSTile *FUN_005185ca(const GE3DPoint &point, S32 &x, S32 &y);  // the tile closest to a point
    RTSTile *GetClosestTile(const GE3DPoint &point, S32 &x, S32 &y) { return FUN_005185ca(point, x, y); }

    // the point on the ground below or above another
    void FUN_004c0201(const GE3DPoint &point, GE3DPoint &ground);
    float FUN_0051216a(const GETransformation &location);           // how the ground slopes there, ahead
    float FUN_00512257(const GETransformation &location);           // and to the side

    // a player sees what is in the radius, once or as long as a unit is there
    void FUN_005129ce(EEPlayer *player, float x, float y, float radius, bool isOnce);
    float GetMiddle(S32 tile) const { return tile + 0.5f; }          // (our name)
    void FUN_00511b5b(EEPlayer *player, float x, float y, float radius, bool isOnce);  // the counterpart
    void FUN_00511694(U32 playerCount);                 // for so many
    void FUN_00519022(EEPlayer *player);                // what it saw before is shown
    void FUN_00517f12();                                // shows no areas any more
    void FUN_005191ec(const std::vector<U2DRectangle<S32> > &areas);    // shows the edge of all of them

    void FUN_005190ae(EEPlayer *player);                // the player has seen all of it once
    bool GetIsIslands() const { return (mUnknown181730 & 1) == 1; }     // these two (our names)
    bool GetIsWithoutSea() const { return (mUnknown181730 & 2) == 2; }

    U32 mPlayerCount;                       // 181700
    unsigned char mUnknown181704[0x20];
    RTSRegionTable<EEComplexUnit *> *mUnitRegions;      // 181724
    unsigned char mUnknown181728[8];
    U32 mUnknown181730;                                 // 181730 flags of the kind of map
};

#endif
