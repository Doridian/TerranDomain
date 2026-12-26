// EEAction: something for the user interface's thread to do, which any thread
// can post to it: EEUserInterface::FUN_0066192f (docs/GAMECODE.md). Each class
// (EEA*, and EESEA* of the scenario editor) has a file of its own.
#ifndef EE_EEACTION_H
#define EE_EEACTION_H

#include "../common/StaticAssert.h"
#include "../lle/UReferenceCounter.h"

class EEAction : public UReferenceCounter {
public:
    EEAction(bool field_8 = false) : mField_8(field_8) {}
    virtual ~EEAction() {}

    virtual void FUN_0040164c() = 0;                // does it
    virtual void FUN_0056278e() = 0;                // empty in all of them

    bool mField_8;                                  // 8  a change in the scenario editor: no other can be redone after it
};

ASSERT_SIZE(EEAction, 0xc);

#endif
