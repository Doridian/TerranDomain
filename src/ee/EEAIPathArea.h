// EEAIPathArea: an area of a continent that the path finding treats as one: all of
// it is of one kind. docs/PATHFINDING.md.
#ifndef EE_EEAIPATHAREA_H
#define EE_EEAIPATHAREA_H

#include "EEAIArea.h"

class EEAIPathArea : public EEAIArea {
public:
    EEAIPathArea();
    virtual ~EEAIPathArea() {}

    std::vector<U16> mUnknown68;                // 68
    U16 mContinent;                             // 78  its number
    U16 mID;                                    // 7a
    U32 mKind;                                  // 7c  of its tiles, as EEAIContinentManager::FUN_00422934 says
    S32 mPlayer;                                // 80  whose building it's under, or -1
    U16 mShipArea;                              // 84  the same for all that a ship gets to from it, or 0 (our name)
    U16 mLandArea;                              // 86  and for what walks (our name)
};

ASSERT_SIZE(EEAIPathArea, 0x88);

#endif
