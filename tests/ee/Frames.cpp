// A frame from its beginning to its end: the ground that can be seen, the effects
// on it, the interface and the pointer. The renderer, the surfaces and the movie are
// objects that only note what they are told.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#define protected public
#include "../../src/lle/GEMovie.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GESurface.h"
#include "../../src/lle/TSLocks.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EEEffect.h"
#include "../../src/ee/EEGraphics.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/EEROUserInterface.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUserInterface.h"
#include "../../src/ee/RTSMousePointer.h"
#undef private
#undef protected

const S32 kSurfaces = 12;
const S32 kEffects = 40;
const S32 kRegions = 5;                             // each way

static Test *sRun;
static U32 sRasterizerVirtuals[0x60];
static U32 sSurfaceVirtuals[0x40];
static U32 sMouseVirtuals[0x10];
static U32 sGraphicsVirtuals[0x10];
static U32 sMovieVirtuals[0x10];
static U32 sEffectVirtuals[0x20];
static Made<GERasterizer> sRasterizer;
static Made<GERasterizer::Screen> sScreen;
static Made<GESurface> sSurfaces[kSurfaces];
static Made<EEMouse> sMouse;
static Made<EEGraphics> sGraphics;
static Made<GEMovie> sMovie;
static Made<UReferenceCounter> sControl;
static Made<TSCriticalSection> sSection;
static Made<EEUserInterface> sInterfaceThread;
static Made<RTSMousePointer> sPointer;
static Made<EEUIManager> sUserInterface;
static Made<EEUIFMainGame> sMainGame;
static Made<EEEffect> sEffects[kEffects];
static bool sIsYes[4];
static U32 sNow;

static U32 LowLevel(const char *name)
{
    return (U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), name);
}

static S32 SurfaceNumber(const GESurface *surface)
{
    S32 i;
    for (i = 0; i < kSurfaces && (GESurface *)sSurfaces[i] != surface; i++)
        ;
    return surface == NULL ? -1 : i;
}

static void PutRectangle(const GERectangle &rectangle) { sRun->Put(&rectangle, sizeof(rectangle)); }

static S32 Result()
{
    return sRun->OneIn(4) ? (sRun->OneIn(2) ? 9 : 3) : 0;
}

// what a function of the renderer is told, by its place in the table
template <U32 SLOT>
struct State {
    static S32 __fastcall Note1(void *, int, U32 value) { sRun->Put(SLOT); sRun->Put(value); return 0; }
    static S32 __fastcall Note2(void *, int, U32 value, U32 screen) { Note1(NULL, 0, value); sRun->Put(screen); return 0; }
};

static S32 __fastcall NoteClear(void *, int, const GEColor &color, const GERectangle &rectangle, U32 screen)
{
    sRun->Put("clear");
    sRun->Put(&color, sizeof(color));
    PutRectangle(rectangle);
    sRun->Put(screen);
    return 0;
}

static S32 __fastcall NoteClearDepth(void *, int, float depth, const GERectangle &rectangle, U32 screen)
{
    sRun->Put("depth");
    sRun->Put(depth);
    PutRectangle(rectangle);
    sRun->Put(screen);
    return 0;
}

static S32 __fastcall NoteBegin(void *, int, GESurface *surface, U32 screen)
{
    sRun->Put("begin");
    sRun->Put(SurfaceNumber(surface));
    sRun->Put(screen);
    return Result();
}

static S32 __fastcall NoteEnd(void *, int, U32 screen) { sRun->Put("end"); sRun->Put(screen); return Result(); }
static S32 __fastcall NoteShow(void *, int, U32 screen) { sRun->Put("show"); sRun->Put(screen); return 0; }

static void __fastcall NoteViewport(void *, int, const GEViewport &viewport, U32 screen)
{
    sRun->Put("viewport");
    PutRectangle(viewport.GetViewRectangle());
    sRun->Put(screen);
}

static void __fastcall NoteLight(void *, int, GETerrainMesh &mesh, U32 screen)
{
    sRun->Put("light");
    sRun->Put(&mesh == &sMap->GetTerrainMesh());
    sRun->Put(screen);
}

static void __fastcall NoteTransform(void *, int, GETerrainMesh &mesh, GEViewport &viewport, float seconds, bool isSame,
                                     bool isOrthographic)
{
    sRun->Put("transform");
    sRun->Put(&mesh == &sMap->GetTerrainMesh());
    sRun->Put(&viewport == (GERasterizer::Screen *)sScreen);
    sRun->Put(seconds);
    sRun->Put(isSame);
    sRun->Put(isOrthographic);
}

static void __fastcall NoteVisible(GETerrainMesh *mesh, int, const GETransformation &camera, GEViewport &viewport,
                                   U32 first, U32 second, U32 third, bool isOrthographic)
{
    sRun->Put("visible");
    sRun->Put(mesh == &sMap->GetTerrainMesh());
    sRun->Put(&camera == &EEWorld::DAT_00918300.mUnknown1c);
    sRun->Put(&viewport == (GERasterizer::Screen *)sScreen);
    sRun->Put(first);
    sRun->Put(second);
    sRun->Put(third);
    sRun->Put(isOrthographic);
}

static U32 __fastcall SizeOf(GESurface *surface) { return 10 + 3 * SurfaceNumber(surface); }
static S32 __fastcall NoteTextUnlock(GESurface *surface) { sRun->Put("unlock"); sRun->Put(SurfaceNumber(surface)); return 0; }

static S32 __fastcall NoteCopy(GESurface *surface, int, GESurface *to, GERectangle &from, GERectangle &where,
                               bool isTransparent)
{
    sRun->Put("copy");
    sRun->Put(SurfaceNumber(surface));
    sRun->Put(SurfaceNumber(to));
    PutRectangle(from);
    PutRectangle(where);
    sRun->Put(isTransparent);
    return Result();
}

static GESurface *__fastcall PointerOf(void *, int, U32 pointer)
{
    sRun->Put("pointer");
    sRun->Put(pointer);
    return sSurfaces[pointer];
}

static S32 __fastcall NoteLoadPointers(void *, int, GEScreen *screen) { sRun->Put("load"); sRun->Put((U32)screen); return 0; }

// before the pointer is drawn, and after
static void __fastcall NoteTake(RTSMouse *mouse)
{
    sRun->Put("take");
    EnterCriticalSection(&mouse->mRenderLock->mCriticalSection);
    mouse->mRenderLock->mThreadID = GetCurrentThreadId();
    mouse->mRenderLock->mCount = 1;
    mouse->mSurface = sSurfaces[1];
}

static void __fastcall NoteKeep(void *, int, GESurface *surface, const GE2DPoint &origin)
{
    sRun->Put("keep");
    sRun->Put(SurfaceNumber(surface));
    sRun->Put(&origin, sizeof(origin));
}

static void __fastcall NoteDraw(void *, int, GESurface *surface, const GE2DPoint &origin)
{
    sRun->Put("draw");
    sRun->Put(SurfaceNumber(surface));
    sRun->Put(&origin, sizeof(origin));
}

static S32 __fastcall NoteRestore(void *, int, GESurface *surface, const GE2DPoint &origin, bool isWindowed)
{
    sRun->Put("restore");
    sRun->Put(SurfaceNumber(surface));
    sRun->Put(&origin, sizeof(origin));
    sRun->Put(isWindowed);
    return 0;
}

static bool __fastcall Yes0(void *) { return sIsYes[0]; }
static bool __fastcall Yes1(void *) { return sIsYes[1]; }
static bool __fastcall Yes2(void *) { return sIsYes[2]; }
static S32 __fastcall NoteMovie(void *) { sRun->Put("movie"); return Result(); }
static S32 __fastcall NoteLost(void *) { sRun->Put("lost"); return Result(); }
static void __fastcall NoteBuild(void *) { sRun->Put("build"); }
static void __fastcall NoteBefore(void *) { sRun->Put("before"); }
static void __fastcall NoteScene(void *) { sRun->Put("scene"); }
static void __fastcall NoteAfter(void *) { sRun->Put("after"); }
static void NoteHold() { sRun->Put("hold"); }
static void NoteRelease() { sRun->Put("release"); }
static bool IsLobbyShown() { return sIsYes[3]; }
static void __fastcall NoteMovieOver(void *, int, UReferenceCounter *control)
{
    sRun->Put("over");
    sRun->Put(control == (UReferenceCounter *)sControl);
}
static S32 __fastcall NoteMusicVolume(void *, int, float volume) { sRun->Put("music"); sRun->Put(volume); return 0; }
static S32 __fastcall NoteSoundVolume(void *, int, float volume) { sRun->Put("sound"); sRun->Put(volume); return 0; }
static U32 Now() { return sNow; }
static void __fastcall NoteWriteLock(void *) { sRun->Put("lock"); }
static void __fastcall NoteWriteUnlock(void *) { sRun->Put("unlock"); }
static void __fastcall NoteRedraw(void *) { sRun->Put("redraw"); }
static S32 __fastcall NotePolygons(void *manager)
{
    sRun->Put("polygons");
    sRun->Put(manager == (EEUIManager *)sUserInterface);
    return 0;
}

static S32 __fastcall NotePost(void *thread, int, U32 message, void *first, void *second, bool isCritical)
{
    sRun->Put("post");
    sRun->Put((U32)thread);
    sRun->Put(message);
    sRun->Put((U32)first);
    sRun->Put((U32)second);
    sRun->Put(isCritical);
    if (message == kMousePointerHide)
        sPointer->mIsShown = false;
    return 0;
}

// a vector that never grows: its own insert isn't in the program for every type
template <class T>
static void Fill(std::vector<T> &vector, T *items, S32 count)
{
    ((T **)&vector)[1] = items;
    ((T **)&vector)[2] = items + count;
    ((T **)&vector)[3] = items + count;
}

static void SetUp(Test &t)
{
    static GERasterizer::Screen *screen;
    S32 i;

    sRun = &t;
    sRasterizerVirtuals[0x10 / 4] = (U32)NoteBegin;
    sRasterizerVirtuals[0x18 / 4] = (U32)NoteClear;
    sRasterizerVirtuals[0x1c / 4] = (U32)NoteClearDepth;
    sRasterizerVirtuals[0x70 / 4] = (U32)NoteEnd;
    sRasterizerVirtuals[0x88 / 4] = (U32)NoteLight;
    sRasterizerVirtuals[0x9c / 4] = (U32)State<0x9c>::Note2;    // the alpha test's value,
    sRasterizerVirtuals[0xb4 / 4] = (U32)State<0xb4>::Note1;    // culling,
    sRasterizerVirtuals[0xcc / 4] = (U32)State<0xcc>::Note2;    // fog,
    sRasterizerVirtuals[0xe0 / 4] = (U32)State<0xe0>::Note2;    // light,
    sRasterizerVirtuals[0xec / 4] = (U32)State<0xec>::Note2;    // where colours are from,
    sRasterizerVirtuals[0xf8 / 4] = (U32)NoteViewport;
    sRasterizerVirtuals[0x100 / 4] = (U32)State<0x100>::Note2;  // and depth
    sRasterizerVirtuals[0x108 / 4] = (U32)NoteShow;
    sRasterizerVirtuals[0x10c / 4] = (U32)NoteTransform;
    *(U32 **)(GERasterizer *)sRasterizer = sRasterizerVirtuals;
    screen = sScreen;
    Fill(sRasterizer->mScreens, &screen, 1);
    sScreen->mScreen = (GEScreen *)77;
    sScreen->mRenderTarget = sSurfaces[4];
    DAT_00919794 = sRasterizer;
    DAT_00918ea8.mValues.mScreenID = 0;

    sSurfaceVirtuals[0x10 / 4] = (U32)NoteCopy;
    sSurfaceVirtuals[0x30 / 4] = (U32)SizeOf;
    sSurfaceVirtuals[0x64 / 4] = (U32)SizeOf;
    sSurfaceVirtuals[0x78 / 4] = (U32)NoteTextUnlock;
    for (i = 0; i < kSurfaces; i++) {
        *(U32 **)(GESurface *)sSurfaces[i] = sSurfaceVirtuals;
        ((U32 *)(GESurface *)sSurfaces[i])[1] = 1000000;        // references
    }
    InitializeCriticalSection(&sSection->mCriticalSection);
    sMouseVirtuals[0x4 / 4] = (U32)NoteLoadPointers;
    sMouseVirtuals[0xc / 4] = (U32)PointerOf;
    *(U32 **)(EEMouse *)sMouse = sMouseVirtuals;
    sMouse->mRenderLock = sSection;
    gMouse = sMouse;
    gUIManager = sUserInterface;
    sUserInterface->mUnknown12c = sMainGame;
}

static void PutReferences()
{
    for (S32 i = 0; i < kSurfaces; i++)
        sRun->Put(((U32 *)(GESurface *)sSurfaces[i])[1]);
}

DIFFTEST(MouseDrawn, "RTSMouse::FUN_00510c6e")
{
    void (RTSMouse::*take)();
    t.Function(take);
    SetUp(t);
    sMouse->mBackground = &sMouse->mBackground1;
    sMouse->mLastBackground = &sMouse->mBackground2;
    while (t.Case(20000)) {
        sMouse->mPosition = GE2DPoint(t.RandomFloat(0.0f, 900.0f), t.RandomFloat(0.0f, 900.0f));
        sMouse->mPointer = t.Random(0, 8);
        sMouse->mUnknown9c = t.Random(0, 8);
        sMouse->mIsInShiftMode = t.OneIn(2);
        sMouse->mIsDrawing = false;
        (sMouse->*take)();
        t.Put(sMouse->mIsDrawing);
        t.Put(&sMouse->mDrawnPosition, sizeof(sMouse->mDrawnPosition));
        t.Put(SurfaceNumber(sMouse->mSurface));
        t.Put(sMouse->mBackground == &sMouse->mBackground1);
        t.Put(sMouse->mLastBackground == &sMouse->mBackground1);
        t.Put(sSection->mCount);
        PutReferences();
        sSection->Leave();
    }
}

DIFFTEST(Frame, "RTSGraphics::FUN_0051015d")
{
    void (RTSGraphics::*draw)(bool, bool);
    t.Function(draw);
    SetUp(t);
    sGraphicsVirtuals[0x4 / 4] = (U32)NoteLost;
    sGraphicsVirtuals[0xc / 4] = (U32)NoteBuild;
    sGraphicsVirtuals[0x14 / 4] = (U32)NoteBefore;
    sGraphicsVirtuals[0x18 / 4] = (U32)NoteScene;
    sGraphicsVirtuals[0x1c / 4] = (U32)NoteAfter;
    *(U32 **)(EEGraphics *)sGraphics = sGraphicsVirtuals;
    sMovieVirtuals[0xc / 4] = (U32)Yes0;
    sMovieVirtuals[0x10 / 4] = (U32)Yes1;
    sMovieVirtuals[0x14 / 4] = (U32)Yes2;
    sMovieVirtuals[0x18 / 4] = (U32)NoteMovie;
    *(U32 **)(GEMovie *)sMovie = sMovieVirtuals;
    ((U32 *)(GEMovie *)sMovie)[1] = 1000000;
    ((U32 *)(UReferenceCounter *)sControl)[1] = 1000000;
    Replace(t, "RTSMouse::FUN_00510c6e", NoteTake);
    Replace(t, "RTSMouse::FUN_0051078a", NoteKeep);
    Replace(t, "RTSMouse::FUN_00510bc2", NoteDraw);
    Replace(t, "RTSMouse::FUN_005108ee", NoteRestore);
    Replace(0x0067e811, NoteHold);
    Replace(0x0067e7cc, IsLobbyShown);
    Replace(0x0067e81d, NoteRelease);
    Replace(t, "EEUserInterface::FUN_00661d61", NoteMovieOver);
    Replace(LowLevel("?SetVolume@SEConductor@@QAEJM@Z"), NoteMusicVolume);
    Replace(LowLevel("?SetMasterVolume@SESoundManager@@QAEJM@Z"), NoteSoundVolume);
    gUserInterfaceThread = sInterfaceThread;
    while (t.Case(40000)) {
        for (S32 i = 0; i < 4; i++)
            sIsYes[i] = t.OneIn(2);
        sIsYes[3] = t.OneIn(5);
        sGraphics->mRasterizer = sRasterizer;
        sGraphics->mScreen = 0;
        sGraphics->mClears = t.OneIn(3);
        sGraphics->mMouse = sMouse;
        sGraphics->mSurface = sSurfaces[2];
        sGraphics->mScreenSurface = sSurfaces[3];
        sGraphics->mMovie = t.OneIn(2) ? NULL : (GEMovie *)sMovie;
        sGraphics->mMovieControl = t.OneIn(3) ? NULL : (UReferenceCounter *)sControl;
        sGraphics->mSoundVolume = t.RandomFloat(0.0f, 1.0f);
        sGraphics->mMusicVolume = t.RandomFloat(0.0f, 1.0f);
        sGraphics->mIsMovieShown = t.OneIn(2);
        sGraphics->mIsWindowed = t.OneIn(2);
        sScreen->mViewRectangle = GERectangle(0.0f, 0.0f, t.RandomFloat(1.0f, 900.0f), t.RandomFloat(1.0f, 900.0f));
        (sGraphics->*draw)(t.OneIn(2), t.OneIn(2));
        t.Put(sGraphics->mMovie == NULL);
        t.Put(sGraphics->mIsMovieShown);
        t.Put(((U32 *)(GEMovie *)sMovie)[1]);
        t.Put(((U32 *)(UReferenceCounter *)sControl)[1]);
        t.Put(SurfaceNumber(sMouse->mSurface));
        PutReferences();
    }
}

DIFFTEST(LostSurfaces, "EEGraphics::FUN_00510144")
{
    S32 (EEGraphics::*restore)();
    t.Function(restore);
    SetUp(t);
    Replace(t, "RTSGraphics::FUN_00510144", NoteLost);
    Replace(t, "RTSMouse::FUN_00510c6e", NoteTake);
    Replace(LowLevel("?Post@TSThread@@QAEJKPAX0_N@Z"), NotePost);
    Replace(LowLevel("?WriteLock@TSReadWriteLock@@QAEXXZ"), NoteWriteLock);
    Replace(LowLevel("?WriteUnlock@TSReadWriteLock@@QAEXXZ"), NoteWriteUnlock);
    Replace(LowLevel("?RedrawAll@UIManager@@QAEXXZ"), NoteRedraw);
    gMousePointerThread = sPointer;
    sPointer->mThread = (TSThread *)55;
    sGraphics->mThread = (TSThread *)66;
    while (t.Case(2000)) {
        sPointer->mIsShown = t.OneIn(2);
        t.Put((sGraphics->*restore)());
        t.Put(SurfaceNumber(sMouse->mSurface));
        PutReferences();
    }
}

DIFFTEST(GroundSeen, "EERenderObject::FUN_00503a7f")
{
    void (EERenderObject::*see)();
    static U32 object[4];
    t.Function(see);
    SetUp(t);
    Replace(LowLevel("?TMGetTime@@YAKXZ"), Now);
    Replace(LowLevel("?UpdateVisibleTerrain@GETerrainMesh@@QAEXABVGETransformation@@AAVGEViewport@@KKK_N@Z"), NoteVisible);
    Replace(t, "EERenderObject::FUN_0050130d", NoteBefore);
    Replace(t, "EERenderObject::FUN_005049d6", NoteScene);
    EEWorld::DAT_00918300.mMap = sMap;
    sNow = 1000;
    while (t.Case(20000)) {
        sNow += t.Random(0, 150);
        DAT_009128cb = t.OneIn(2);
        DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(3);
        (((EERenderObject *)(void *)object)->*see)();
        t.Put(DAT_009128cb);
    }
}

DIFFTEST(PanelsDepth, "EEROUserInterface::FUN_005067d4")
{
    void (EEROUserInterface::*clear)();
    GEViewport *viewport;
    bool *isPanelShown;
    static Made<EEROUserInterface> object;
    t.Function(clear);
    t.Find("DAT_008d2768", viewport);
    t.Find("EEROUserInterface::DAT_00912ff0", isPanelShown);
    SetUp(t);
    while (t.Case(10000)) {
        viewport->mViewRectangle = GERectangle(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f),
                                               t.RandomFloat(100.0f, 900.0f), t.RandomFloat(100.0f, 900.0f));
        DAT_0091986c = t.OneIn(4);
        sMainGame->mUnknown5c0 = t.Random(0x10, 0x12);
        DAT_00918ea8.mValues.mGameWindowHeight = t.Random(480, 1200);
        DAT_00918ea8.mValues.mGameWindowWidth = t.Random(640, 1600);
        *isPanelShown = t.OneIn(2);
        (object->*clear)();
    }
}

DIFFTEST(InterfaceDrawn, "EEROUserInterface::FUN_00508390")
{
    void (EEROUserInterface::*draw)();
    static Made<EEROUserInterface> object;
    t.Function(draw);
    SetUp(t);
    Replace(LowLevel("?DrawPolygons@UIManager@@QAEJXZ"), NotePolygons);
    object->mManager = sUserInterface;
    while (t.Case(5000)) {
        sScreen->mFog = t.Random(0, 5);
        sScreen->mAlphaTestingRefValue = t.RandomFloat(0.0f, 1.0f);
        sScreen->mRenderTarget = sSurfaces[t.Random(0, kSurfaces - 1)];
        (object->*draw)();
    }
}

DIFFTEST(ListsMade, "RenderLists::RenderLists")
{
    void (RenderLists::*make)();
    static Made<RenderLists> lists;
    t.Function(make);
    while (t.Case(3)) {
        S32 i;

        memset((RenderLists *)lists, 0x55 + t.GetCase(), sizeof(RenderLists));
        (lists->*make)();
        t.Put((U32)lists->mUnits.size());
        t.Put((U32)lists->mTransparentUnits.size());
        t.Put((U32)lists->mUnitShadows.size());
        t.Put((U32)lists->mSimpleObjects.size());
        t.Put((U32)lists->mTransparentSimpleObjects.size());
        t.Put((U32)lists->mSimpleShadows.size());
        t.Put(lists->mUnits.begin() == lists->mUnits.end());
        t.Put(lists->mSimpleShadows.begin() == lists->mSimpleShadows.end());
        t.Put((U32)lists->mPlacedBuildings.size());
        t.Put((U32)lists->mSelectedUnits.size());
        t.Put((U32)lists->mSelectedSimpleObjects.size());
        for (i = 0; i < (S32)kMaxRenderUnits; i++) {
            RenderUnit &unit = lists->mUnitEntries[i];

            t.Put(&unit.mTransform, sizeof(unit.mTransform));
            t.Put(&unit.mPlayerColor, sizeof(unit.mPlayerColor));
            t.Put(&unit.mTint, sizeof(unit.mTint));
            t.Put((U32)unit.mHealth.size());
            t.Put((U32)(unit.mTurretAngles.size() + unit.mTurretModels.size() + unit.mOrbitalAngles.size()));
            t.Put((U32)(unit.mOrbitalModels.size() + unit.mWheelAngles.size() + unit.mWheelModels.size()));
            t.Put((U32)unit.mName.GetLength());
            t.Put(&unit.mClass, sizeof(unit) - 0xdc);
        }
        t.Put(lists->mSimpleEntries, sizeof(lists->mSimpleEntries));
        t.Put(&lists->mUnitUnderMouse, 0x10);
    }
}

static EEEffect::List *sLists;

static S32 EffectNumber(void *effect)
{
    S32 i;
    for (i = 0; i < kEffects && (void *)(EEEffect *)sEffects[i] != effect; i++)
        ;
    return i;
}

static void __fastcall NoteCopied(void *effect) { sRun->Put("copied"); sRun->Put(EffectNumber(effect)); }

// The lists stay empty: how they are filled and emptied is not in this test
static S32 __fastcall ListEffect(void *effect, int, EEEffect::List *lists)
{
    S32 number = EffectNumber(effect);

    sRun->Put("listed");
    sRun->Put(number);
    sRun->Put(lists == sLists);
    return number % 7 == 0 ? 10 : 0;
}

DIFFTEST(EffectsSeen, "EERenderObject::FUN_005010a9")
{
    void (*list)();
    static Made<EEEffectsTable> table;
    static Made<RTSRegion<EEEffect *> > regions[kRegions * kRegions];
    static EEEffect *inRegions[kRegions * kRegions][kEffects];
    static S32 counts[kRegions * kRegions];
    static Made<GETerrainMesh::TileRow> rows[25];
    S32 i;

    t.Function(list);
    t.Find("EERenderObject::DAT_008d2c78", sLists);
    SetUp(t);
    sEffectVirtuals[0x24 / 4] = (U32)ListEffect;
    sEffectVirtuals[0x2c / 4] = (U32)NoteCopied;
    for (i = 0; i < kEffects; i++) {
        *(U32 **)(EEEffect *)sEffects[i] = sEffectVirtuals;
        ((U32 *)(EEEffect *)sEffects[i])[1] = 1 + i % 2;
    }
    EEWorld::DAT_00918300.mMap = sMap;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    sMap->mEffectRegions = table;
    table->mWidth = kRegions;
    table->mHeight = kRegions;
    table->mTilesPerRegion = 10;
    table->mTilesInRegion = 100;
    table->mRegions = regions[0];
    while (t.Case(4000)) {
        for (i = 0; i < kRegions * kRegions; i++)
            counts[i] = 0;
        for (i = 0; i < kEffects; i++) {
            S32 region = t.Random(0, kRegions * kRegions - 1);

            sEffects[i]->mIsForPlayer = (unsigned char)t.Random(0, 2);
            sEffects[i]->mPlayer = t.Random(0, 2);
            inRegions[region][counts[region]++] = sEffects[i];
        }
        for (i = 0; i < kRegions * kRegions; i++)
            Fill(regions[i]->mUnits, inRegions[i], counts[i]);

        S32 y = t.Random(-5, 40);
        S32 rowCount = t.Random(0, 25);

        for (i = 0; i < rowCount; i++) {
            rows[i]->first = y++;
            rows[i]->second.first = t.Random(-10, 45);
            rows[i]->second.second = rows[i]->second.first + t.Random(0, 25);
        }
        Fill(sMap->GetTerrainMesh().mVisibleTileRows, (GETerrainMesh::TileRow *)rows[0], rowCount);
        list();
        for (i = 0; i < kEffects; i++)
            t.Put(((U32 *)(EEEffect *)sEffects[i])[1]);
    }
}
