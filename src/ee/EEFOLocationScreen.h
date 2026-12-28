// EEFOLocationScreen...: which tiles will do when one is chosen at random. The
// names are the RTTI's.
#ifndef EE_EEFOLOCATIONSCREEN_H
#define EE_EEFOLOCATIONSCREEN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UFloat.h"
#include "../lle/URandom.h"

class EEFOLocationScreenBase {
public:
    virtual ~EEFOLocationScreenBase() {}
    virtual bool FUN_00629111(const U2DPoint<S32> &tile) { return true; }
    virtual bool FUN_0046125c(const GE2DPoint &place) { return true; }
};

class EEFOLocationScreenEnsureContinentAndPathOverlay : public EEFOLocationScreenBase {
public:
    EEFOLocationScreenEnsureContinentAndPathOverlay(U16 continent, bool isOnLand)
        : mContinent(continent), mArea(0), mUnknown8(true), mUnknown9(isOnLand) {}
    virtual bool FUN_00629111(const U2DPoint<S32> &tile);
    virtual bool FUN_0046125c(const GE2DPoint &place)               // the same for the tile a place is in
    {
        return FUN_00629111(U2DPoint<S32>(UMFloor(place.GetX()), UMFloor(place.GetY())));
    }

    U16 mContinent;                     // 4    0 for any
    U16 mArea;                          // 6    the same
    bool mUnknown8;                     // 8
    bool mUnknown9;                     // 9
};

// one of them in a rectangle, that a screen lets through, of so many tries; whether there is one
bool FUN_00633277(const U2DRectangle<S32> &area, U2DPoint<S32> &tile, URandom &random, UNCHANGED EEFOLocationScreenBase &screen,
                  S32 tries);

#endif
