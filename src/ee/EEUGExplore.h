// EEUGExplore: an order to look at what nobody has seen. "Units\EEUGExplore.cpp".
#ifndef EE_EEUGEXPLORE_H
#define EE_EEUGEXPLORE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DSparseArray.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEUnit;
class GE2DPoint;

class EEUGExplore : public EEUnitGoal {
public:
    EEUGExplore(bool unknown1c);
    virtual ~EEUGExplore();
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099();
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by) {}
    virtual bool FUN_004c209f(EEComplexUnit *unit) { return true; }
    virtual void FUN_0060f2f4(UWideString &text);
    virtual void FUN_0060f318(GE3DPoint &point);                    // the middle of the tile
    virtual bool FUN_0060f599();
    virtual bool FUN_0060f59d();

    bool FUN_0060eda9(EEComplexUnit *unit);                         // chooses the next tile
    void SetTileLocation(S32 x, S32 y) { mTileLocation.SetXY(x, y); }

    static const UString sDataStringID;

    U2DSparseArrayPointContainer mBadTiles;     // 20  "Bad Tile Array"
    U2DPoint<S32> mTileLocation;                // 3c  "Tile Location"
    U32 mSearchRadius;                          // 44  "Search Radius"
    bool mNoUnexploredAreas;                    // 48  "No UnExplored Areas flag"
    bool mNoNonVisibleAreas;                    // 49  "No NonVisible Areas flag"
};

ASSERT_SIZE(EEUGExplore, 0x4c);

#endif
