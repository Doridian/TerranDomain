// EESMArea: a place of a scenario that conditions and effects name: a rectangle of tiles or a
// point. (From RTTI. The names of fields are tools/scn.py's, from what the code does with them.)
#ifndef EE_EESMAREA_H
#define EE_EESMAREA_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "../lle/U2DPoint.h"
#include "../lle/UWideString.h"

#include <vector>

class EEUnit;
class FSFile;

const S32 kNoTile = -10000;                      // off the map

class EESMArea {
public:
    EESMArea();
    ~EESMArea();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);

    bool FUN_005a9e1d(EEUnit *unit);                                // whether a unit is in it, or off the map
    bool FUN_005a9ea0(const U2DPoint<S32> &tile);                   // whether a tile is
    void FUN_005a9ffe(const EESMArea *other);                       // copies all but what is found out
    void FUN_005aa061(U2DPoint<S32> &middle);
    bool FUN_005aa1aa() const;                                      // off the map
    bool FUN_005aa1bf() const;                                      // anywhere
    void FUN_005aa1e1(std::vector<U2DPoint<S32> > &tiles);          // all its tiles, at most 3 seconds old
    void FUN_0056e0f1(const GERectangle &rectangle)                 // sets mRectangle
    {
        mIsRectangle = true;
        mRectangle = rectangle;
        mUnknown44.clear();
        mUnknown54.X() = kNoTile;
    }
    void FUN_0056e126(const U2DPoint<S32> &tile)                    // sets mPoint
    {
        mIsPoint = true;
        mPoint = tile;
        mUnknown44.clear();
        mUnknown54.X() = kNoTile;
    }

    UWideString mName;                          // 4
    UWideString mUnknown18;                     // 18
    U2DPoint<S32> mPoint;                       // 2c
    GERectangle mRectangle;                     // 34
    std::vector<U2DPoint<S32> > mUnknown44;     // 44 its tiles, as they were found last
    U2DPoint<S32> mUnknown54;                   // 54 its middle, -10000 until it is asked for
    U32 mUnknown5c;                             // 5c 0 the rectangle, 1 the continent of mPoint, 2 the towns there
    U32 mUnknown60;                             // 60 when mUnknown44 was asked for last
    U32 mID;                                    // 64
    bool mIsRectangle;                          // 68
    bool mIsPoint;                              // 69
};

ASSERT_SIZE(EESMArea, 0x6c);

#endif
