// What a frame is made of: the camera's way, and the time, the light and the view.
#include "Replace.h"
#include "SmallWorld.h"

#include "../../src/lle/GERasterizer.h"
#define private public
#include "../../src/lle/TSLocks.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EECameraControl.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/EEUIManager.h"
#undef private

static Test *sRun;

static void PutPoint(const GE3DPoint &point) { sRun->Put(&point, sizeof(point)); }

static GETransformation RandomTurn(Test &t)
{
    GETransformation turn;
    turn.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.5f, 1.5f), 0.0f);
    return turn;
}

static GE3DPoint RandomPoint(Test &t, float size)
{
    return GE3DPoint(t.RandomFloat(-size, size), t.RandomFloat(-size, size), t.RandomFloat(-size, size));
}

// a camera on its way from one random state to another
static void MakeCamera(Test &t, EECameraControl *camera)
{
    memset((char *)camera + 4, 0, sizeof(*camera) - 4);
    camera->mStartTurn.ConvertFrom(RandomTurn(t));
    camera->mStartOrientation.ConvertFrom(RandomTurn(t));
    camera->mTurn.ConvertFrom(RandomTurn(t));
    camera->mOrientation.ConvertFrom(RandomTurn(t));
    camera->mStartOffset = RandomPoint(t, 30.0f);
    camera->mOffset = RandomPoint(t, 30.0f);
    camera->mStartPlace = RandomPoint(t, 100.0f);
    camera->mPlace = RandomPoint(t, 100.0f);
    camera->mCamera = RandomTurn(t);
    camera->mUnknownc4 = t.OneIn(2) ? GE3DPoint(-10000.0f, 0.0f, 0.0f) : RandomPoint(t, 100.0f);
    camera->mProgress = t.RandomFloat(0.0f, 1.0f);
    camera->mSpeed = t.RandomFloat(0.1f, 3.0f);
    camera->mZoom = t.RandomFloat(0.0f, 1.0f);
    camera->mUnknownec = t.OneIn(2) ? 0.0f : t.RandomFloat(-3.0f, 3.0f);
    camera->mUnknownf0 = t.RandomFloat(-1.0f, 1.0f);
    camera->mMode = (t.Random() % kNumCameraModes);
    camera->mWaypoint = -1;
    camera->mUnknownfd = t.OneIn(2);
    camera->mIsAtOnce = t.OneIn(2);
}

static void __fastcall KeepAbove(EECameraControl *, int, GETransformation &camera)
{
    sRun->Put(&camera, sizeof(camera));
    camera.SetZ(camera.GetZ() + 1.0f);
}

DIFFTEST(CameraWay, "EECameraControl::FUN_0051d2f2")
{
    void (EECameraControl::*way)(GETransformation &, float);
    static Made<EECameraControl> camera;
    t.Function(way);
    sRun = &t;
    Replace(t, "EECameraControl::FUN_0051cc45", KeepAbove);
    while (t.Case(10000)) {
        GETransformation result;
        MakeCamera(t, camera);
        (camera->*way)(result, t.OneIn(4) ? 1.0f : camera->mProgress);
        t.Put(&result, sizeof(result));
    }
}

static void __fastcall UnitPlace(EECameraControl *, int, EEUnit *unit, GE3DPoint &place)
{
    sRun->Put("place");
    sRun->Put(unit->mTileX);
    place = RandomPoint(*sRun, 100.0f);
}

static void __fastcall UnitOrientation(EECameraControl *, int, EEUnit *unit, GETransformation &orientation)
{
    sRun->Put("orientation");
    sRun->Put(unit->mTileX);
    orientation = RandomTurn(*sRun);
}

static S32 ThingNumber(const EEUnit *unit)
{
    S32 i;
    for (i = 0; i < kThings && (EEComplexUnit *)sThings[i] != unit; i++)
        ;
    return unit == NULL ? -1 : i;
}

DIFFTEST(CameraFly, "EECameraControl::FUN_0051ddd7")
{
    void (EECameraControl::*fly)(EEUnit *, GE3DPoint, bool, float, EEUnit *, GE3DPoint, bool, float, float, float);
    static Made<EECameraControl> camera;
    t.Function(fly);
    sRun = &t;
    Replace(t, "EECameraControl::FUN_0051d890", UnitPlace);
    Replace(t, "EECameraControl::FUN_0051d95f", UnitOrientation);
    while (t.Case(20000)) {
        S32 i;
        MakeWorld(t);
        for (i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.OneIn(8) ? kOffTheMap : i;
            sThings[i]->mTileY = t.OneIn(8) ? kOffTheMap : i;
            sThings[i]->mHitPoints = t.OneIn(8) ? 0 : 10;
            sThings[i]->mReferenceCount = 5;
            sThings[i]->mComplexUnit = t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[i];
            sThings[i]->mUnknown1d8 = t.OneIn(4) ? (EEComplexUnit *)sThings[(t.Random() % kThings)] : NULL;
        }
        MakeCamera(t, camera);
        camera->mUnknownd0 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[(t.Random() % kThings)];
        camera->mUnknownd4 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[(t.Random() % kThings)];
        camera->mIsOnItsWay = t.OneIn(16);
        DAT_0091986c = t.OneIn(4);
        DAT_00918ea8.mValues.mUnknown5a6 = t.OneIn(4);
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(4);
        EEWorld::DAT_00918300.mUnknownc4 = t.RandomFloat(-3.0f, 3.0f);
        EEWorld::DAT_00918300.mGameSpeed = 1.0f;

        EEUnit *unit = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[(t.Random() % kThings)];
        EEUnit *target = t.OneIn(3) ? NULL : t.OneIn(3) ? unit : (EEComplexUnit *)sThings[(t.Random() % kThings)];
        GE3DPoint none(-10000.0f, 0.0f, 0.0f);
        GE3DPoint at = t.OneIn(2) ? none : RandomPoint(t, 100.0f);
        GE3DPoint to = t.OneIn(2) ? none : RandomPoint(t, 100.0f);
        bool stays = t.OneIn(2);
        bool follows = t.OneIn(2);
        float seconds = t.OneIn(3) ? 0.0f : t.RandomFloat(0.1f, 3.0f);
        float zoom = t.OneIn(4) ? -1.1f : t.RandomFloat(-1.0f, 1.0f);
        float yaw = t.OneIn(2) ? 0.0f : t.RandomFloat(-3.0f, 3.0f);
        (camera->*fly)(unit, at, stays, seconds, target, to, follows, zoom, yaw, t.RandomFloat(-1.0f, 1.0f));
        t.Put(ThingNumber(camera->mUnknownd0));
        t.Put(ThingNumber(camera->mUnknownd4));
        camera->mUnknownd0 = NULL;
        camera->mUnknownd4 = NULL;
        t.Put((char *)(EECameraControl *)camera + 4, sizeof(EECameraControl) - 4);
        for (i = 0; i < kThings; i++)
            t.Put(sThings[i]->mReferenceCount);
    }
}

static U32 sRasterizerVirtuals[0x80];
static Made<EEUIManager> sUserInterface;
static U32 sMainGame[0x400];

static S32 __fastcall NoteClear(GERasterizer *, int, const GEColor &color, const GERectangle &rectangle, U32 screen)
{
    sRun->Put("clear");
    sRun->Put(&color, sizeof(color));
    sRun->Put(&rectangle, sizeof(rectangle));
    sRun->Put(screen);
    return 0;
}

static void __fastcall NoteLight(GERasterizer *, int, GETerrainMesh &, U32 screen)
{
    sRun->Put("light");
    sRun->Put(screen);
}

static void __fastcall NoteViewport(GERasterizer *, int, const GEViewport &viewport, U32 screen)
{
    sRun->Put("viewport");
    sRun->Put(&viewport.GetCamera(), sizeof(GETransformation));
    sRun->Put(screen);
}

static void NoteView(const GERectangle &rectangle)
{
    sRun->Put("view");
    sRun->Put(&rectangle, sizeof(rectangle));
}

static void NoteTerrain() { sRun->Put("terrain"); }
static void __fastcall NoteShow(void *) { sRun->Put("show"); }
static void __fastcall NoteHide(void *) { sRun->Put("hide"); }

static void RandomFloats(Test &t, void *values, U32 count, float least, float most)
{
    for (U32 i = 0; i < count; i++)
        ((float *)values)[i] = t.RandomFloat(least, most);
}

DIFFTEST(FrameSetUp, "EERenderObject::FUN_0050130d")
{
    void (EERenderObject::*setUp)();
    RenderLight *light;
    GEVector *direction;
    GEVector *sides;
    float *forUnits;
    float *forTerrain;
    float *suns;
    float *waves;
    GEColor *ambient;
    GEColor *colors;
    float *brightness;
    float *oldBrightness;
    U32 *goesOut;
    float *fadePart;
    float *fadeTime;
    U32 *barsGo;
    float *bars;
    float *oldBars;
    float *barsPart;
    float *barsTime;
    bool *clearsAgain;
    static U32 object[4];
    static U32 environment[0x20];
    static void *rasterizer = sRasterizerVirtuals;
    static Made<TSCriticalSection> section;

    t.Function(setUp);
    t.Find("EERenderObject::DAT_00912540", light);
    t.Find("DAT_008d2a70", direction);
    t.Find("DAT_008d2aa0", sides);
    t.Find("EERenderObject::DAT_008d2ac4", forUnits);
    t.Find("EERenderObject::DAT_008d2b08", forTerrain);
    t.Find("EERenderObject::DAT_008d2b4c", suns);
    t.Find("EERenderObject::DAT_008d2b90", waves);
    t.Find("DAT_008d2b98", ambient);
    t.Find("DAT_008d2ba8", colors);
    t.Find("EERenderObject::DAT_008a7f68", brightness);
    t.Find("EERenderObject::DAT_008a7f6c", oldBrightness);
    t.Find("EERenderObject::DAT_009128d4", goesOut);
    t.Find("EERenderObject::DAT_009128d8", fadePart);
    t.Find("EERenderObject::DAT_009128dc", fadeTime);
    t.Find("EERenderObject::DAT_008a7f70", barsGo);
    t.Find("EERenderObject::DAT_008a7f74", bars);
    t.Find("EERenderObject::DAT_008a7f78", oldBars);
    t.Find("EERenderObject::DAT_009128e0", barsPart);
    t.Find("EERenderObject::DAT_009128e4", barsTime);
    t.Find("EERenderObject::DAT_009128ec", clearsAgain);
    sRun = &t;
    Replace(t, "EERenderObject::FUN_005049d6", NoteTerrain);
    Replace(t, "FUN_005351e8", NoteView);
    Replace(t, "EEUIFMainGame::FUN_0064ea61", NoteShow);
    Replace(t, "EEUIFMainGame::FUN_0064fc73", NoteHide);
    sRasterizerVirtuals[0x18 / 4] = (U32)NoteClear;
    sRasterizerVirtuals[0x88 / 4] = (U32)NoteLight;
    sRasterizerVirtuals[0xf8 / 4] = (U32)NoteViewport;
    DAT_00919794 = (GERasterizer *)(void *)&rasterizer;
    gUIManager = sUserInterface;
    InitializeCriticalSection(&section->mCriticalSection);
    sUserInterface->mCriticalSection = section;                     // it has no forms to redraw
    sUserInterface->mUnknown12c = (EEUIFMainGame *)(void *)sMainGame;
    EEWorld::DAT_00918300.mMap = sMap;
    EEWorld::DAT_00918300.mEnvironment = (EEEnvironmentManager *)(void *)environment;
    gSystem.mTime = 1000;
    while (t.Case(10000)) {
        gSystem.mTime += t.OneIn(8) ? 0 : (t.Random() % 200);
        RandomFloats(t, sides, 9, -1.0f, 1.0f);
        RandomFloats(t, forUnits, kTimesOfDay, 0.0f, 1.0f);
        RandomFloats(t, forTerrain, kTimesOfDay, 0.0f, 1.0f);
        RandomFloats(t, suns, kTimesOfDay, 0.0f, 1.0f);
        RandomFloats(t, ambient, 3, 0.0f, 1.0f);
        RandomFloats(t, colors, 3 * kTimesOfDay, 0.0f, 1.0f);
        RandomFloats(t, &EEWorld::DAT_00918300.mUnknown980, 6, -1.0f, 1.0f);
        RandomFloats(t, &EEWorld::DAT_00918300.mWind, 3, -1.0f, 1.0f);
        *(float *)&environment[0x34 / 4] = t.RandomFloat(0.0f, 0.01f);
        EEWorld::DAT_00918300.mUnknown1c = RandomTurn(t);
        EEWorld::DAT_00918300.mTimeOfDay = t.OneIn(4) ? light->mTimeOfDay : t.RandomFloat(0.0f, 1.0f);
        *waves = t.RandomFloat(0.0f, 1.0f);
        *oldBrightness = t.RandomFloat(0.0f, 1.0f);
        *goesOut = (t.Random() % 2);
        *fadePart = 1.0f / t.RandomFloat(100.0f, 2000.0f);
        *fadeTime = t.RandomFloat(0.0f, 1000.0f);
        *barsGo = (t.Random() % 2);
        *oldBars = t.OneIn(2) ? (float)(t.Random() % 2) : t.RandomFloat(0.0f, 1.0f);
        *bars = t.OneIn(2) ? (float)(t.Random() % 2) : t.RandomFloat(0.0f, 1.0f);
        *barsPart = 1.0f / t.RandomFloat(100.0f, 2000.0f);
        *barsTime = t.RandomFloat(0.0f, 1000.0f);
        *clearsAgain = t.OneIn(2);
        DAT_00918ea8.mValues.mGameWindowHeight = 768;
        DAT_00918ea8.mValues.mGameWindowWidth = 1024;
        DAT_00918ea8.mValues.mScreenID = 0;
        DAT_00918ea8.mValues.mUnknown59c = (t.Random() % 3);
        DAT_009128ca = t.OneIn(16);
        DAT_009128cb = t.OneIn(2);
        (((EERenderObject *)(void *)object)->*setUp)();
        t.Put(light, sizeof(*light));
        t.Put(direction, sizeof(*direction));
        t.Put(*waves);
        t.Put(*brightness);
        t.Put(*fadeTime);
        t.Put(*bars);
        t.Put(*barsTime);
        t.Put(*clearsAgain);
        t.Put(DAT_009128ca);
    }
}
