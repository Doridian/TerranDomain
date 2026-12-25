// EEPPatrolGroup: the flags of a patrol, which a player has. "EEPPatrolGroup.cpp".
#ifndef EE_EEPPATROLGROUP_H
#define EE_EEPPATROLGROUP_H

#include <vector>

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

class EEComplexUnit;
class EEPlayer;
class GE2DPoint;
class GE3DPoint;

class EEPPatrolGroup : public UReferenceCounter {
public:
    EEPPatrolGroup();
    virtual ~EEPPatrolGroup();

    void FUN_00552616(const GE2DPoint &point, U32 player);  // a flag there; on the first one it closes the loop
    void FUN_005526b7(const GE3DPoint &point, U32 player);  // a flag after the last
    EEComplexUnit *FUN_005526e3(S32 x, S32 y);              // the flag nearest a tile
    EEComplexUnit *FUN_0055274c(EEComplexUnit *point);      // the flag after one, NULL at the end; the first after NULL
    EEComplexUnit *FUN_00552879(EEComplexUnit *point);      // the flag before one, NULL at the start
    void FUN_005528d3(const GE2DPoint &point, U32 player, EEComplexUnit *after);
    void FUN_00552947(const GE3DPoint &point, U32 player, EEComplexUnit *after);   // makes a flag
    void FUN_00552a61(EEComplexUnit *unit);                 // a flag leaves it
    void FUN_00552c5f(EEPlayer *player, bool);              // selects its units
    EEComplexUnit *FUN_0055d8ca();                          // the last flag
    U32 FUN_006159be() const { return mPoints.size(); }

    std::vector<EEComplexUnit *> mPoints;                   // 8
    U32 mID;                                                // 18
    bool mIsLoop;                                           // 1c after the last flag comes the first
    bool mUnknown1d;                                        // 1d
};

ASSERT_SIZE(EEPPatrolGroup, 0x20);

#endif
