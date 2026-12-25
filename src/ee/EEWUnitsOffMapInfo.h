// EEWUnitsOffMapInfo: a unit that has left the map, from where and when. Its
// name is from RTTI, its members' are ours.
#ifndef EE_EEWUNITSOFFMAPINFO_H
#define EE_EEWUNITSOFFMAPINFO_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEUnit;
class FSFile;

class EEWUnitsOffMapInfo {
public:
    EEWUnitsOffMapInfo();
    virtual ~EEWUnitsOffMapInfo();

    S32 FUN_00553b72(U32 major, U32 minor, FSFile &file);       // loads it: an id in place of the unit
    void FUN_00553bc3();                                        // lets go of the unit
    S32 FUN_00553bd8(U32 major, U32 minor);                     // after loading everything: the id to a unit
    S32 FUN_00553bfe(U32 major, U32 minor, FSFile &file);       // saves it
    void FUN_00553c60(EEUnit *unit);                            // mUnit
    void SetTile(S32 x, S32 y) { mTile.SetXY(x, y); }           // (our name)

    U2DPoint<S32> mTile;                        // 4
    EEUnit *mUnit;                              // c
    U32 mTime;                                  // 10 the game's, when it left
    // 14 where it is: 1 in a transport, 5 in a unit class 66, 6 in one of
    // 672, 7 in a garrison
    S32 mUnknown14;
};

ASSERT_SIZE(EEWUnitsOffMapInfo, 0x18);

#endif
