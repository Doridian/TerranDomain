// EECPILocation: a place that the computer player thinks of: a tile, and
// the area it's in. The name is its RTTI's.
#ifndef EE_EECPILOCATION_H
#define EE_EECPILOCATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UString.h"
#include "EEAIContinentManager.h"
#include "EEMap.h"
#include "EEWorld.h"

class EEUnit;
class FSFile;

// EECPILocation::mKind, beside EEAIArea's (our names)
enum {
    kLocationNone = 0,                  // or not looked for yet
    kLocationUnit = 6,                  // stays as it is
    kLocationRectangle = 8
};

class EECPILocation {
public:
    EECPILocation();
    EECPILocation(const U2DPoint<S32> &tile);
    EECPILocation(const EECPILocation &other);
    virtual ~EECPILocation() {}
    EECPILocation &operator=(const EECPILocation &other);

    void Clear()                                        // ee:0044e535 (our name)
    {
        mArea = 0;
        mKind = kLocationNone;
        mPlayer = 0;
        mTile.SetXY(0, 0);
    }
    bool FUN_0044e547() const;                          // whether it's on the map
    bool IsOnMap() const { return EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTile) != NULL; }    // the same where the original has it inline
    bool FUN_0047c537();                                // whether it's on the map; its area's tile if not
    bool FUN_0047c59b(const EECPILocation &other) const;        // whether they are next to each other
    bool FUN_0047c5c6(const EECPILocation &other) const;        // whether one gets from one to the other
    S32 FUN_0047c5f9(U32 major, U32 minor, FSFile &file);       // loads it
    void FUN_0047c63c();                                // any tile of its area
    S32 FUN_0047c676(U32 major, U32 minor);             // after loading everything
    S32 FUN_0047c680(U32 major, U32 minor, FSFile &file);       // saves it
    void FUN_0047c6cc();                                // finds the area
    void FUN_0047c859(EEUnit *unit);                    // where a unit is
    void FUN_0047c879();                                // any tile of its area, 0, 0 without one

    EEAIPathSubSector *FUN_0044f641() const { return DAT_00917bc8.GetSubSectorAt(mTile); }

    static UString DAT_008cf648;                        // its data's name

    U2DPoint<S32> mTile;                // 4
    U32 mArea;                          // c    the area's id
    S32 mKind;                          // 10   kAreaContinent and so on, or one of the above
    U32 mPlayer;                        // 14   whose, by his number
};

ASSERT_SIZE(EECPILocation, 0x18);

#endif
