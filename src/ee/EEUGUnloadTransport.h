// EEUGUnloadTransport: an order to let out what a transport carries.
// "Units\EEUGUnloadTransport.cpp".
#ifndef EE_EEUGUNLOADTRANSPORT_H
#define EE_EEUGUNLOADTRANSPORT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEUnit;

class EEUGUnloadTransport : public EEUnitGoal {
public:
    EEUGUnloadTransport(bool unknown1c) : EEUnitGoal(kGoalUnloadTransport, unknown1c), mUnloadRangeSquared(0.0f)
    {
        mTransport = NULL;
        mTransportDestination.SetXY(0, 0);
        mFirstCargoTile.SetXY(0, 0);
        mUnloadTile.SetXY(0, 0);
    }
    EEUGUnloadTransport(EEComplexUnit *transport, S32 x, S32 y, bool unknown1c);
    virtual ~EEUGUnloadTransport();
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_006285bf() { return 9; }
    virtual S32 FUN_004c2099() { return kStatePrepareToMove; }
    virtual void FUN_0060b380(EEComplexUnit *unit) {}
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit);

    const U2DPoint<S32> &GetUnloadTile() const { return mUnloadTile; }
    void SetUnloadRange(float range) { mUnloadRangeSquared = range * range; }
    bool FUN_00615c87();                        // whether it's near enough
    bool FUN_00615cbc();                        // whether it can unload there
    void FUN_00615cf5();                        // finds where to
    void SetUnloadTile(const U2DPoint<S32> &tile)                   // (our name)
    {
        S32 y = tile.GetY();
        S32 x = tile.GetX();

        mUnloadTile.SetXY(x, y);
        FUN_00615cf5();
    }
    void FUN_00615f99(EEComplexUnit *transport);
    void FUN_006160b2();                        // unloads

    static const UString sDataStringID;

    EEComplexUnit *mTransport;                  // 20  "Transport ID"; its id while loading
    U2DPoint<S32> mTransportDestination;        // 24  "Transport Destination"
    U2DPoint<S32> mFirstCargoTile;              // 2c  "First Cargo Tile"
    U2DPoint<S32> mUnloadTile;                  // 34  "Unload Tile"
    float mUnloadRangeSquared;                  // 3c  "Unload Range Squared"
};

ASSERT_SIZE(EEUGUnloadTransport, 0x40);

#endif
