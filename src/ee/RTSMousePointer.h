// RTSMousePointer: the thread that draws the mouse's pointer on the screen
// while the graphics thread doesn't. "RTS Engine\Graphics\RTSMousePointer.cpp";
// the names of the events and the thread are the original's.
#ifndef EE_RTSMOUSEPOINTER_H
#define EE_RTSMOUSEPOINTER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class GESurface;
class GEWindow;
class RTSMouse;
class TSEvent;
class TSThread;

// What the thread is told, by TSThread::Post. The names are ours.
enum {
    kMousePointerQuit = 0x401,
    kMousePointerHide = 0x402,
    kMousePointerShow = 0x404,
    kMousePointerSetSurface = 0x405
};

class RTSMousePointer {
public:
    RTSMousePointer(RTSMouse *mouse, GEWindow *window, S32 inThreadPriority);
    virtual ~RTSMousePointer();

    static U32 Main(void *inThisPointer);
    void FUN_005112a4(U32 message, void *first, void *second);
    void FUN_0053a0f1();                            // ends its thread

    GESurface *mSurface;                            // 4 the screen's
    TSThread *mThread;                              // 8
    TSEvent *mThreadCreated;                        // c
    TSEvent *mThreadDone;                           // 10
    RTSMouse *mMouse;                               // 14
    GEWindow *mWindow;                              // 18
    volatile bool mIsShown;                         // 1c
    bool mIsQuitting;                               // 1d
};

ASSERT_SIZE(RTSMousePointer, 0x20);

#endif
