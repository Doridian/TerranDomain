// EEPPatrolGroup: the flags of a patrol, which a player has. "EEPPatrolGroup.cpp".
#ifndef EE_EEPPATROLGROUP_H
#define EE_EEPPATROLGROUP_H

#include <vector>

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UReferenceCounter.h"

class EEComplexUnit;
class EEPlayer;
class FSFile;
class GE2DPoint;
class GE3DPoint;

class EEPPatrolGroup : public UReferenceCounter {
public:
    EEPPatrolGroup();
    virtual ~EEPPatrolGroup();

    void FUN_00552616(const GE2DPoint &point, U32 player);  // a flag there; on the first one it closes the loop
    void FUN_005526b7(const GE3DPoint &point, U32 player);  // a flag after the last
    EEComplexUnit *FUN_005526e3(S32 x, S32 y);              // the flag nearest a tile
    U32 FUN_005527ca(EEComplexUnit *point);                 // which one a flag is, or else the one nearest it
    EEComplexUnit *FUN_0055274c(EEComplexUnit *point);      // the flag after one, NULL at the end; the first after NULL
    EEComplexUnit *FUN_00552879(EEComplexUnit *point);      // the flag before one, NULL at the start
    void FUN_005528d3(const GE2DPoint &point, U32 player, EEComplexUnit *after);
    void FUN_00552947(const GE3DPoint &point, U32 player, EEComplexUnit *after);   // makes a flag
    S32 FUN_005529cd(U32 major, U32 minor, FSFile &file);   // loads it
    void FUN_00552a61(EEComplexUnit *unit);                 // a flag leaves it
    S32 FUN_00552ae1(U32 major, U32 minor);                 // after loading everything: finds the flags
    static void FUN_00552bcb();                             // starts the ids anew
    S32 FUN_00552bd3(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_00552c5f(EEPlayer *player, bool isAdding);     // selects its flags
    // makes it a loop with a flag on each of the tiles, in their order
    void FUN_00552c98(std::vector<U2DPoint<S32> > tiles, U32 player);

    EEComplexUnit *FUN_0055d8ca() { return mPoints.size() > 0 ? mPoints.back() : NULL; }    // the last flag
    U32 FUN_006159be() const { return mPoints.size(); }

    static U32 DAT_00919c00;                                // the next one's id

    std::vector<EEComplexUnit *> mPoints;                   // 8
    U32 mID;                                                // 18
    bool mIsLoop;                                           // 1c after the last flag comes the first
    bool mUnknown1d;                                        // 1d
};

ASSERT_SIZE(EEPPatrolGroup, 0x20);

#endif
