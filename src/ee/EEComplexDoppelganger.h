// EEComplexDoppelganger: what a player remembers of an EEComplexUnit, a
// building mostly, or of a simple unit that's bigger than a tile: how it
// looked and how damaged it was.
#ifndef EE_EECOMPLEXDOPPELGANGER_H
#define EE_EECOMPLEXDOPPELGANGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GETransformation.h"
#include "EEDoppelganger.h"

class EEComplexDoppelganger : public EEDoppelganger {
public:
    EEComplexDoppelganger();
    virtual S32 Load(U32 majorVersion, U32 minorVersion, FSFile *file);
    virtual S32 RepairPointers(U32 majorVersion, U32 minorVersion);
    virtual S32 Save(U32 majorVersion, U32 minorVersion, FSFile *file);
    virtual void FUN_005f3b60(EEUnit *unit, EEPlayer *player, RTSTile *tile);
    virtual void FUN_005f3b99(EEDoppelganger *other, EEPlayer *player, RTSTile *tile);
    virtual U32 FUN_00406a76();
    virtual EEComplexDoppelganger *FUN_00406a7a();
    virtual bool FUN_00406a7d();
    virtual U32 FUN_00406a8e();
    virtual EEGraphicObject *FUN_00406a92();
    virtual bool FUN_00406a96();
    virtual bool Slot30() { return true; }
    virtual void FUN_00406a9a(GETransformation &location);
    virtual float FUN_00406aab();
    virtual S32 FUN_00406aaf();
    virtual S32 FUN_005a9c00();
    virtual S32 FUN_00406ab8();
    virtual ~EEComplexDoppelganger();
    virtual void FUN_005f3b21();

    enum { kWasFinished = 0x80000000 };  // it was built, not a building site (our name)

    void FUN_0040659d();                // clears it

    S32 GetTileX() const { return mTileX; }
    S32 GetTileY() const { return mTileY; }

    GETransformation mLocation;         // 10
    EEGraphicObject *mGraphic;          // 50  its number while loading
    U32 mAnimation;                     // 54
    float mScale;                       // 58
    U32 mHitPoints;                     // 5c  or what's left of a resource; the highest bit: kWasFinished
    S32 mTileX;                         // 60  -10000 for none
    S32 mTileY;                         // 64
    U32 mFrame;                         // 68
    bool mUnknown6c;                    // 6c  the unit's FUN_005f3487
};

ASSERT_SIZE(EEComplexDoppelganger, 0x70);

#endif
