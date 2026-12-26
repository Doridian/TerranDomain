// EECPBuildManager: what a computer player builds next and where. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EECPBUILDMANAGER_H
#define EE_EECPBUILDMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEComplexUnit;

class EECPBuildManager {
public:
    virtual ~EECPBuildManager();

    // whether a guard tower of its is nearer to a tile than a distance, squared
    bool FUN_00465508(S32 x, S32 y, float distance);
    // whether a building can stand at a tile: it's free, on the continent, not
    // where an enemy shoots ... isApart: with a tile free on each side
    bool FUN_004686e0(U16 continent, U32 unitClass, const U2DPoint<S32> &tile, S32 size, bool isApart, bool);
    void FUN_00468218(EEComplexUnit *building);     // it isn't built after all

    unsigned char mUnknown4[0x128];
    U2DPoint<S32> mStart;               // 12c  where the player started; kOffTheMap for nowhere yet
    unsigned char mUnknown134[0x18];
};

ASSERT_SIZE(EECPBuildManager, 0x14c);

#endif
