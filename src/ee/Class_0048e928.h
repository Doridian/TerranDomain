// Class_0048e928: the units of a computer player by their class, and those it
// is to make. docs/COMPUTERPLAYER.md calls it the unit manager; its own name
// isn't known: it has no virtual functions, and no message says it. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_CLASS_0048E928_H
#define EE_CLASS_0048E928_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <deque>
#include <map>

class EECPUMGatherUnitsScreenBase;
class EEComplexUnit;
class EEComputerPlayer;
class EEUnit;

class Class_0048e928 {
public:
    void FUN_0048ee0d();
    void FUN_0048ee84(EEUnit *unit);
    void FUN_0048f18f(EECPUMGatherUnitsScreenBase &gather);         // asks it for each
    std::deque<EEComplexUnit *> *FUN_0048f8af(U32 unitClass)        // those of a class, NULL without
    {
        std::map<U32, std::deque<EEComplexUnit *> *>::iterator at = mUnits.find(unitClass);
        return at != mUnits.end() ? (*at).second : NULL;
    }
    void FUN_0048fab5();                            // forgets them all

    std::map<U32, std::deque<EEComplexUnit *> *> mUnits;            // 0
    unsigned char mUnknownc[0x128];
    EEComputerPlayer *mPlayer;          // 134
    unsigned char mUnknown138[8];
    bool mIsActive;                     // 140  it has chosen the task
    unsigned char mUnknown141[3];
};

ASSERT_SIZE(Class_0048e928, 0x144);

#endif
