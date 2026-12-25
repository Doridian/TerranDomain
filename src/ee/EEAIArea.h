// EEAIArea: some tiles that belong together: a continent, a part of one, a town,
// a herd's. It isn't decompiled yet: this is only what players need of it.
#ifndef EE_EEAIAREA_H
#define EE_EEAIAREA_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DConvexHull.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DSparseArray.h"

class EEAIArea {
public:
    EEAIArea();
    virtual ~EEAIArea();
    virtual void FUN_00411220();
    virtual void FUN_00411242();
    virtual void FUN_00411396();
    virtual void FUN_004113bc();
    virtual U2DPoint<S32> FUN_00411423(const U2DPoint<S32> &tile);  // its tile that's nearest
    virtual U2DPoint<S32> FUN_004113e2(const U2DPoint<S32> &tile);  // the same of its hull
    virtual void FUN_0041143b();
    virtual void FUN_004115b4();
    virtual void FUN_0041166f();
    virtual void FUN_004116bc();

    U2DSparseArrayPointContainer mTiles;                        // 4
    U2DConvexHull<S32> mHull;                                   // 20
    U32 mUnknown50[4];                                          // 50
    U32 mID;                                                    // 60
    U32 mUnknown64;                                             // 64
};

ASSERT_SIZE(EEAIArea, 0x68);

#endif
