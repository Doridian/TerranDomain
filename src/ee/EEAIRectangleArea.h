// EEAIRectangleArea: a rectangle of the map, whatever is in it. docs/PATHFINDING.md.
#ifndef EE_EEAIRECTANGLEAREA_H
#define EE_EEAIRECTANGLEAREA_H

#include "../lle/U2DRectangle.h"
#include "EEAIArea.h"

class EEAIRectangleArea : public EEAIArea {
public:
    EEAIRectangleArea();
    virtual ~EEAIRectangleArea() {}
    virtual U2DPoint<S32> FUN_004115b4();       // any of its tiles that is on the map
    virtual U2DPoint<S32> FUN_0042ef84(U32, U32);   // any of its tiles; what it's given isn't used

    void SetRectangle(const U2DRectangle<S32> &rectangle) { mRectangle = rectangle; }  // (our name)
    U16 FUN_0042ee4c();                         // finds mContinent, and counts its tiles

    U2DRectangle<S32> mRectangle;               // 68
    U32 mUnknown78;                             // 78
    S32 mLandCount;                             // 7c  how many of its tiles are on land
    S32 mWaterCount;                            // 80  and on water
    U16 mContinent;                             // 84  the number of one that it has tiles of
    U16 mNumber;                                // 86
#ifdef PORT
    S32 mSpaceCount;                            // and in space (our name)
#endif
};

ASSERT_SIZE(EEAIRectangleArea, 0x88);

#endif
