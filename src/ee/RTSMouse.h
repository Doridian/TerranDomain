// RTSMouse: where the mouse is, and its pointer, drawn by the graphics thread
// or by RTSMousePointer's. "RTS Engine\Graphics\RTSMouse.cpp", which names the
// two locks.
#ifndef EE_RTSMOUSE_H
#define EE_RTSMOUSE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/GESurface.h"
#include "../lle/TSLocks.h"

class GEScreen;

const U32 kMousePointerCount = 10;

class RTSMouse {
public:
    // what the pointer covers (our name)
    struct Background {
        GERectangle mRectangle;
        GESurface *mSurface;
    };

    RTSMouse();
    virtual ~RTSMouse();
    virtual S32 FUN_00510abc(GEScreen *screen);             // loads the pointers
    virtual S32 FUN_00510e04();                             // frees them
    virtual GESurface *FUN_005109e3(U32 pointer) const;

    // where the pointer is to be drawn from now on. FUN_004ffe39 has to follow
    void FUN_00510c6e();
    void FUN_004ffe39()
    {
        mSurface->Dereference();
        mSurface = NULL;
        mIsDrawing = false;
        mRenderLock->Leave();
    }
    void FUN_0051078a(GESurface *surface, const GE2DPoint &origin);     // keeps what it will cover
    void FUN_00510bc2(GESurface *surface, const GE2DPoint &origin);     // draws it
    S32 FUN_005108ee(GESurface *surface, const GE2DPoint &origin, bool isWindowed);    // puts back what it covered
    void FUN_00510e5d();                                    // reads the device
    void FUN_0053a0ce(const GERectangle &bounds);           // stays in others
    void SetBounds(const GERectangle &bounds) { mBounds = bounds; FUN_00510dad(); }     // the same, inline (our name)
    void FUN_00510dad();                                    // keeps it in its bounds
    void SetPosition(const GE2DPoint &position)             // (our name)
    {
        mPosition = position;
        FUN_00510dad();
    }

    void SetSensitivity(float sensitivity) { mUnknown88 = sensitivity; }        // (our name)

    GE2DPoint mPosition;                                    // 4
    GE2DPoint mDrawnPosition;                               // c
    GERectangle mBounds;                                    // 14
    Background mBackground1;                                // 24
    Background mBackground2;                                // 38
    GESurface *mPointers[kMousePointerCount];               // 4c
    GESurface *mSurface;                                    // 74 the one being drawn
    TSCriticalSection *mRenderLock;                         // 78
    TSCriticalSection *mInputLock;                          // 7c
    Background *mBackground;                                // 80 of this frame
    Background *mLastBackground;                            // 84
    float mUnknown88;                                       // 88 how fast it moves
    U32 mUnknown8c;                                         // 8c the desktop's height
    U32 mUnknown90;                                         // 90 its width
    S32 mWheel;                                             // 94 how far it was turned
    volatile U32 mPointer;                                  // 98
    volatile U32 mUnknown9c;                                // 9c the pointer that goes on top in shift mode
    volatile bool mIsInShiftMode;                           // a0 EEMEnterShiftMode sets it, EEMExitShiftMode clears it
    bool mIsDrawing;                                        // a1
    bool mUnknowna2;                                        // a2
    bool mUnknowna3;                                        // a3 nothing is covered yet
    bool mUnknowna4;                                        // a4 it stays where it is

protected:
    S32 FUN_005109f7(const char *name, GEScreen *screen, GESurface *&surface);
};

ASSERT_SIZE(RTSMouse, 0xa8);

#endif
