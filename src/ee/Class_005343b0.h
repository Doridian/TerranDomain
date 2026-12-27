// Class_005343b0: the window that is shown while the game starts, with a thread
// of its own. The class has no name in the executable.
#ifndef EE_CLASS_005343B0_H
#define EE_CLASS_005343B0_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

struct HINSTANCE__;
class TSEvent;
class TSThread;

class Class_005343b0 {
public:
    Class_005343b0(HINSTANCE__ *instance);
    ~Class_005343b0();

    void FUN_005343f8();                        // shows it, when the game takes the whole screen
    void FUN_00534433();                        // takes it away
    static U32 FUN_005344fb(void *argument);    // its thread

    HINSTANCE__ *mInstance;                     // 0
    TSThread *mThread;                          // 4
    TSEvent *mEndThreadEvent;                   // 8
    bool mIsEnding;                    // c
};

ASSERT_SIZE(Class_005343b0, 0x10);

#endif
