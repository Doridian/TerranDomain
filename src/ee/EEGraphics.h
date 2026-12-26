// EEGraphics: the thread that draws the game (docs/GRAPHICS.md).
// "Empire Earth\Graphics Thread\EEGraphics.cpp".
#ifndef EE_EEGRAPHICS_H
#define EE_EEGRAPHICS_H

#include "../lle/GERectangle.h"
#include "RTSGraphics.h"

// What the thread is told beside RTSGraphics's. The names are ours.
enum {
    kGraphicsUnknown501 = 0x501,                    // does nothing
    kGraphicsSetLockMode = 0x502,
    kGraphicsMakeLists = 0x503,
    kGraphicsFreeLists = 0x504,
    kGraphicsScreenshot = 0x505,
    kGraphicsFadeIn = 0x506,                       // in milliseconds, these four
    kGraphicsFadeOut = 0x507,
    kGraphicsShowBars = 0x508,
    kGraphicsHideBars = 0x509,
    kGraphicsSync = 0x50a,
    kGraphicsRedrawInterface = 0x50b
};

// How long the world stays locked; the names are ours
enum {
    kLockWhileBuilding = 0,                         // for reading, these two
    kLockWhileDrawing = 1,
    kWriteLockWhileBuilding = 2,
    kWriteLockWhileDrawing = 3
};

// A picture that another thread wants (our name)
struct EEScreenshot {
    S32 mWidth;                                     // -1 for what is on the screen, otherwise the whole map's
    GESurface *mSurface;
    TSEvent *mDone;
    bool mIsOfPostGame;                             // names the file by the time, and it's a JPEG
};

ASSERT_SIZE(EEScreenshot, 0x10);

class EEGraphics : public RTSGraphics {
public:
    EEGraphics(GERasterizer *rasterizer, U32 screen, RTSMouse *mouse, UIManager *uiManager, S32 inThreadPriority);
    virtual ~EEGraphics();
    virtual S32 FUN_00510144();                                         // 004feec9
    virtual void FUN_0050ff22(U32 message, void *first, void *second);  // 004fedef
    virtual void FUN_0050fdf0();                                        // 004fed2d
    virtual void FUN_0051033c();                                        // 004fefc7
    virtual void FUN_00510363();                                        // 004fefcc
    virtual void FUN_0051039e();                                        // 004fefd1
    virtual void FUN_004ff00f(EEScreenshot *screenshot);                // makes it and saves it
    virtual void FUN_004ff1c1(EEScreenshot *screenshot);                // makes it. Not written yet

    // post a message to the thread each
    void FUN_004ffd4f();                                    // kGraphicsMakeLists
    void FUN_004ffd64();                                    // kGraphicsRedrawInterface
    void FUN_004ffd79(EEScreenshot *screenshot);            // kGraphicsScreenshot
    void FUN_004ffd92();                                    // kGraphicsFreeLists
    void FUN_004ffda7(U32 milliseconds);                    // kGraphicsFadeIn
    void FUN_004ffdc0(U32 milliseconds);                    // kGraphicsFadeOut
    void FUN_004ffdd9(U32 milliseconds);                    // kGraphicsShowBars
    void FUN_004ffdf2(U32 milliseconds);                    // kGraphicsHideBars
    S32 FUN_004ffe0b();                                     // waits until all messages before are done

    GERectangle mUnknown5c;                                 // 5c nothing uses it
    TSEvent *mMessageQueueDone;                             // 6c the original's name
    volatile U32 mLockMode;                                 // 70
};

ASSERT_SIZE(EEGraphics, 0x74);

#endif
