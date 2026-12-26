// RTSGraphics: the thread that draws (docs/GRAPHICS.md).
// "RTS Engine\Graphics\RTSGraphics.cpp"; the names of the events and the thread
// are the original's, the other fields' are ours.
#ifndef EE_RTSGRAPHICS_H
#define EE_RTSGRAPHICS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;
class GEMovie;
class GERasterizer;
class GESurface;
class RTSMouse;
class RTSRenderObject;
class TSEvent;
class TSThread;
class UIManager;
class UReferenceCounter;

// What the thread is told, by TSThread::Post. The names are ours.
enum {
    kGraphicsQuit = 0x401,
    kGraphicsPause = 0x402,
    kGraphicsResume = 0x403,
    kGraphicsAddRenderObject = 0x404,
    kGraphicsRemoveRenderObject = 0x405,            // the last one
    kGraphicsClearRenderObjects = 0x406,
    kGraphicsSetRasterizer = 0x407,
    kGraphicsSetUnknown54 = 0x408,
    kGraphicsSetUIManager = 0x409,
    kGraphicsSetUnknown5b = 0x40a,
    kGraphicsWaitForVSync = 0x40b,
    kGraphicsPlayMovie = 0x40c,
    kGraphicsEndMovie = 0x40d,
    kGraphicsShowOverdraw = 0x40e,
    kGraphicsShowNoTextures = 0x40f
};

class RTSGraphics {
public:
    RTSGraphics(GERasterizer *rasterizer, U32 screen, RTSMouse *mouse, UIManager *uiManager, bool isFullScreen,
                S32 inThreadPriority);
    virtual ~RTSGraphics();
    virtual S32 FUN_00510144();                                         // the surfaces were lost
    virtual void FUN_0050ff22(U32 message, void *first, void *second);  // one of the thread's
    virtual void FUN_0050fdf0();                                        // builds the frame
    virtual void FUN_0051015d(bool drawsMouse, bool showsScene);        // a frame
    virtual void FUN_0051033c();                                        // before the scene
    virtual void FUN_00510363();                                        // draws the scene
    virtual void FUN_0051039e();                                        // after it

    static U32 Main(void *inThisPointer);

    void FUN_0050ff0a();                                    // removes the last render object
    void FUN_0050ff12(RTSRenderObject *object);             // adds one

    // the other threads call these; the graphics thread does it later
    void FUN_005103c5();                                    // kGraphicsClearRenderObjects
    void FUN_005103da();                                    // kGraphicsQuit, and waits for the thread's end
    S32 FUN_005103fe();                                    // kGraphicsPause
    S32 FUN_0051042b(const FSFileSpec &movie, UReferenceCounter *control);     // kGraphicsPlayMovie
    void FUN_00510479(RTSRenderObject *object);             // kGraphicsAddRenderObject
    void FUN_00510492(bool value);                          // kGraphicsSetUnknown5b
    bool IsPaused() const { return mIsPaused; }             // (our names)
    bool IsMovieShown() const { return mIsMovieShown; }
    void FUN_005104ad(GERasterizer *rasterizer, U32 screen);    // kGraphicsSetRasterizer
    void FUN_005104c8(bool value);                          // kGraphicsSetUnknown54
    void FUN_005104e3();                                    // kGraphicsResume
    void FUN_00510510();                                    // kGraphicsEndMovie
    void FUN_00510525(GESurface *surface);                  // draws on another one, at once

    TSThread *mThread;                                      // 4
    GERasterizer *mRasterizer;                              // 8
    U32 mScreen;                                            // c
    bool mClears;                                           // 10 the screen before each frame, with kGraphicsShowOverdraw
    std::vector<RTSRenderObject *> mRenderObjects;          // 14
    TSEvent *mRenderNow;                                    // 24 set after each tick
    TSEvent *mThreadCreated;                                // 28
    TSEvent *mThreadDone;                                   // 2c
    RTSMouse *mMouse;                                       // 30
    GESurface *mSurface;                                    // 34 what it draws on
    GESurface *mScreenSurface;                              // 38 the last of those attached to it
    UIManager *mUIManager;                                  // 3c
    UReferenceCounter *mMovieControl;                       // 40 who is told when the movie ends
    GEMovie *mMovie;                                        // 44
    float mSoundVolume;                                     // 48 before the movie
    float mMusicVolume;                                     // 4c
    U32 mUnknown50;                                         // 50
    bool mUnknown54;                                        // 54
    volatile bool mIsMovieShown;                                     // 55
    volatile bool mIsPaused;                                // 56 at first, too
    volatile bool mIsPausing;                               // 57 it was told to
    volatile bool mIsResuming;                              // 58
    bool mIsQuitting;                                       // 59
    bool mIsWindowed;                                       // 5a
    bool mUnknown5b;                                        // 5b
};

ASSERT_SIZE(RTSGraphics, 0x5c);

#endif
