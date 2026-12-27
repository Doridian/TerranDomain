// EECPResourceCenter: a resource area of a computer player: some ore, stone and
// trees close to each other, and where what's gathered there is brought. The name is
// from the string that its file has, unused, as the other classes' files have theirs
// ("EECPResourceManager-Data"): it has no virtual functions.
// docs/COMPUTERPLAYER.md, "Economy".
#ifndef EE_EECPRESOURCECENTER_H
#define EE_EECPRESOURCECENTER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEComplexUnit.h"

#include <vector>

class EEComputerPlayer;
class FSFile;

class EECPResourceCenter {
public:
    EECPResourceCenter(EEComputerPlayer *player, EEUnit *resource);     // with one resource, or none for NULL
    ~EECPResourceCenter();

    void FUN_004873f0(EEUnit *resource);            // one more
    bool FUN_00487407(EEUnit *resource);            // whether it has it
    void FUN_0048746d(EEUnit *building);            // its mDropOff, if it's near and it has none yet
    bool FUN_004874f6(U32 unitClass, U2DPoint<S32> &tile);  // finds a place for a building
    S32 FUN_00488279(U32 unitClass);                // the least radius of its area effects
    float FUN_004882ec();                           // the houses around the drop-off, by how many count for its morale
    void FUN_0048844c(U2DPoint<S32> &tile);         // its middle, or a free tile next to it
    EEUnit *FUN_004886f2(U32 resource);             // one of a kind with something left, or NULL
    bool FUN_0048872f(S32 x, S32 y, U32 unitClass, S32 effect);
    S32 FUN_004887b3(U32 major, U32 minor, FSFile &file);   // loads it: ids in place of units
    S32 FUN_0048884a(U32 major, U32 minor);         // after loading everything: ids to units
    bool FUN_00488949(EEUnit *resource);            // whether it's near enough to belong to it
    S32 FUN_00488993(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_00488a50(bool isOwn, bool);            // mIsOwn
    void FUN_00488a74(EEUnit *building);            // a building is gone
    void SetDropOff(EEComplexUnit *building)        // ee:00441411 (our name)
    {
        if (mDropOff != NULL)
            mDropOff->FUN_004fcad3();
        mDropOff = building;
        if (building != NULL)
            building->Reference();
    }

    EEComputerPlayer *mPlayer;          // 0
    std::vector<EEUnit *> mResources;   // 4    with a reference to each
    EEComplexUnit *mDropOff;            // 14   the capitol, town centre or settlement there
    bool mIsOwn;                        // 18   the player may gather there. The constructor doesn't set it

    static const UString DAT_008cf680;            // the names of what it saves
};

ASSERT_SIZE(EECPResourceCenter, 0x1c);

#endif
