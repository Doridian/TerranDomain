// EESEAMouseClick: a click in the scenario editor's view of the world (from RTTI). EEAMouseClick's
// message isn't sent there: only the editor has the selection.
#ifndef EE_EESEAMOUSECLICK_H
#define EE_EESEAMOUSECLICK_H

#include "EEAMouseClick.h"

class EESEAMouseClick : public EEAMouseClick {
public:
    virtual ~EESEAMouseClick() {}

    virtual void FUN_0040164c();
    virtual void FUN_00403cf1(float x, float y, bool isOnMap, U32 flags, bool shouldFace, float yaw,
                              bool useGroupMovement);   // the right button: the unit there isn't selected any more
};

ASSERT_SIZE(EESEAMouseClick, 0x10);

#endif
