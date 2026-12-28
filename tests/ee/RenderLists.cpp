// The lists of what is drawn in a frame: which units are in it, how they fade,
// and the entries of the trees and of what a player is about to build. The low-
// level engine's models and ground, and the picker's list, give way to notes.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/lle/TSLocks.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EEDoppelganger.h"
#include "../../src/ee/EEGhostUnit.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/UnitAIWords.h"
#undef private

const S32 kClassesOfUnits = 300;

static Test *sRun;
static Made<EEGraphicObject> sGraphic;
static Made<GEModel> sModels[4];
static float sRadii[16];
static U32 sUnitVirtuals[0x80];
static U32 sClassVirtuals[0x80];
static U32 sMemoryVirtuals[0x40];
static Made<EEUnitAction> sActions[kThings];
static EEUnitClassUpgrade *sUpgradesOf[kClassesOfUnits];
static bool sIsYes[4];

static S32 ModelNumber(GEModel *model)
{
    S32 i;
    for (i = 0; i < 4 && (GEModel *)sModels[i] != model; i++)
        ;
    return i;
}

static S32 ThingNumber(const EEUnit *unit)
{
    S32 i;
    for (i = 0; i < kThings && (EEComplexUnit *)sThings[i] != unit; i++)
        ;
    return unit == NULL ? -1 : i;
}

static bool __fastcall NoteIntersects(GEPhysicalModel *model, int, const GEViewport &viewport, bool isOrthographic)
{
    sRun->Put("intersects");
    sRun->Put(&model->mLocation, sizeof(model->mLocation));
    sRun->Put(ModelNumber(model->mModel));
    sRun->Put(model->mScale);
    sRun->Put(model->mFrame);
    sRun->Put(isOrthographic);
    return !sRun->OneIn(4);
}

static float __fastcall Height(GETerrainMesh *, int, float x, float y)
{
    sRun->Put("height");
    sRun->Put(x);
    sRun->Put(y);
    return sRun->RandomFloat(-3.0f, 9.0f);
}

static void __fastcall KeepModel(GEPhysicalModel *model, int, GEModel *of) { model->mModel = of; }
static void __fastcall ForgetModel(GEPhysicalModel *) {}

static void __fastcall NotePick(void *, int, EEUnit *unit, const GETransformation &place, float opacity)
{
    sRun->Put("pick");
    sRun->Put(ThingNumber(unit));
    sRun->Put(&place, sizeof(place));
    sRun->Put(opacity);
}

static void __fastcall NoteSound(void *, int, EEUnit *unit)
{
    sRun->Put("sound");
    sRun->Put(ThingNumber(unit));
}

static S32 __fastcall NoteLoad(EEGraphicObject *) { sRun->Put("load"); return 0; }
static EEGraphicObject *__fastcall GraphicOf(void *) { return sGraphic; }
static bool __fastcall Yes0(void *) { return sIsYes[0]; }
static bool __fastcall Yes1(void *) { return sIsYes[1]; }
static bool __fastcall Yes2(void *) { return sIsYes[2]; }
static U32 __fastcall AnimationOf(void *) { return 2; }
static U32 __fastcall FrameOf(void *) { return sRun->GetCase() % 3; }
static S32 __fastcall HitPointsOf(void *) { return sRun->GetCase() % 50; }

static U32 LowLevel(const char *name)
{
    return (U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), name);
}

static void SetUpLists(Test &t)
{
    sRun = &t;
    Replace(LowLevel("?Intersects@GEPhysicalModel@@QBE_NABVGEViewport@@_N@Z"), NoteIntersects);
    Replace(LowLevel("?GetMeshZ@GETerrainMesh@@QBEMMM@Z"), Height);
    Replace(LowLevel("?SetModel@GEPhysicalModel@@QAEXPAVGEModel@@@Z"), KeepModel);
    Replace(LowLevel("??1GEPhysicalModel@@QAE@XZ"), ForgetModel);
    Replace(t, "EEUnitPicker::FUN_0050f6e2", NotePick);
    Replace(t, "EEAmbientWorldAnalyzer::FUN_0051a5d5", NoteSound);
    Replace(t, "EEGraphicObject::FUN_004d29bc", NoteLoad);
    sUnitVirtuals[0x40 / 4] = (U32)Yes0;
    sUnitVirtuals[0x54 / 4] = (U32)GraphicOf;
    sUnitVirtuals[0x58 / 4] = (U32)Yes1;
    sClassVirtuals[0x54 / 4] = (U32)Yes2;
    sMemoryVirtuals[0x18 / 4] = (U32)AnimationOf;
    sMemoryVirtuals[0x24 / 4] = (U32)FrameOf;
    sMemoryVirtuals[0x28 / 4] = (U32)GraphicOf;
    sMemoryVirtuals[0x3c / 4] = (U32)HitPointsOf;
    for (S32 i = 0; i < 4; i++) {
        sGraphic->mModels[i] = sModels[i];
        sGraphic->mTextures[i] = (GETexture *)(100 + i);
        sModels[i]->mBoundingRadii = sRadii;
    }
    sGraphic->mOtherTexture = (GETexture *)200;
}

static void MakeUnits(Test &t)
{
    S32 i;

    MakeWorld(t);
    for (i = 0; i < 16; i++)
        sRadii[i] = t.RandomFloat(0.1f, 4.0f);
    for (i = 0; i < 4; i++) {
        sIsYes[i] = !t.OneIn(3);
        sModels[i]->mFrameCount = t.Random(0, 3);
        sModels[i]->mCenterPoint
            = GE3DPoint(t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(0.0f, 2.0f));
    }
    for (i = 0; i < kClassesOfUnits; i++)
        sUpgradesOf[i] = sUpgrades[i % kThings];
    for (i = 0; i < 3; i++) {
        ((EEUnitClassUpgrade ***)&sPlayers[i]->mUpgrades)[1] = sUpgradesOf;
        ((EEUnitClassUpgrade ***)&sPlayers[i]->mUpgrades)[2] = sUpgradesOf + kClassesOfUnits;
        sPlayers[i]->mUnknown467 = t.OneIn(5);
        sPlayers[i]->mColor = GEColor(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f), 0.5f);
    }
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];

        *(U32 **)thing = sUnitVirtuals;
        *(U32 **)(EEUnitClass *)sClasses[i] = sClassVirtuals;
        sClasses[i]->mClassType = t.OneIn(4) ? (S32)kClassGate : sClasses[i]->mClassType;
        sClasses[i]->mIndex = t.OneIn(4) ? (S32)kUnitPathPoint : t.Random(0, 299);
        sClasses[i]->mUnknown619 = t.OneIn(3);
        sClasses[i]->mIsInSet8a = t.OneIn(4);
        sClasses[i]->mField_1a8 = t.OneIn(4) ? 0 : t.Random(1, 5000);
        sClasses[i]->mField_1f4 = t.RandomFloat(0.0f, 4.0f);
        sClasses[i]->mField_1f8 = t.RandomFloat(0.0f, 4.0f);
        sClasses[i]->mField_1fc = t.RandomFloat(0.0f, 4.0f);
        sClasses[i]->mField_e8 = t.RandomFloat(0.1f, 2.0f);
        sClasses[i]->mField_198 = t.OneIn(2) ? 3 : 1;
        sUpgrades[i]->mField_e8 = t.OneIn(8) ? 0.0f : t.RandomFloat(0.1f, 2.0f);
        sUpgrades[i]->mHitPoints = t.Random(1, 100);
        thing->mResource = t.OneIn(2) ? 2 : t.Random(0, 3);
        thing->mUnitID = t.Random() & 0x7fffffff;
        thing->mUnknown29 = t.OneIn(3);
        thing->mTileX = t.Random(0, kSize - 1);
        thing->mTileY = t.Random(0, kSize - 1);
        thing->mFlags = (unsigned char)t.Random();
        thing->mAnimation = t.Random(0, 3);
        thing->mRottingAwayTime = t.Random(0, 5000);
        thing->mUnknown339 = !t.OneIn(3);
        thing->mUnknown218 = t.OneIn(5) ? 1.0f : t.RandomFloat(0.0f, 1.2f);
        thing->mModel.mLocation = GETransformation();
        thing->mModel.mLocation.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 1.0f);
        thing->mModel.mScale = t.RandomFloat(0.5f, 2.0f);
        thing->mModel.mFrame = t.Random(0, 15);
        thing->mModel.mModel = sModels[0];
        sActions[i]->mState = t.OneIn(4) ? (S32)kStateDead : t.OneIn(3) ? (S32)kStateUnitRotting : 1;
        thing->mAction = t.OneIn(4) ? NULL : (EEUnitAction *)sActions[i];

        RTSTileUnit *node = &sNodes[i];
        RTSTile *tile = sTiles[thing->mTileY * kSize + thing->mTileX];
        node->mUnit = thing;
        node->mNext = tile->mFirstUnit;
        tile->mFirstUnit = node;
    }
    DAT_0091986c = t.OneIn(4);
    DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(4);
}

static EEUnit *AnyUnit(Test &t) { return (EEComplexUnit *)sThings[t.Random(0, kThings - 1)]; }

DIFFTEST(IsUnitDrawn, "EERenderObject::FUN_005008b8")
{
    bool (EERenderObject::*isDrawn)(EEUnit *, RTSTile *, std::set<EEUnit *> &);
    RenderLists *lists;
    RenderLight *light;
    static U32 object[4];

    t.Function(isDrawn);
    t.Find("EERenderObject::DAT_008d2cb8", lists);
    t.Find("EERenderObject::DAT_00912540", light);
    SetUpLists(t);
    while (t.Case(40000)) {
        std::set<EEUnit *> seen;

        MakeUnits(t);
        light->mCameraYaw = t.RandomFloat(-3.0f, 3.0f);
        lists->mUnitCount = t.OneIn(8) ? kMaxRenderUnits : t.Random(0, kMaxRenderUnits - 1);
        lists->mSimpleCount = t.OneIn(8) ? kMaxRenderSimpleObjects : t.Random(0, kMaxRenderSimpleObjects - 1);
        for (S32 i = 0; i < 4; i++) {
            EEUnit *unit = AnyUnit(t);

            t.Put((((EERenderObject *)(void *)object)->*isDrawn)(unit, sTiles[t.Random(0, kSize * kSize - 1)], seen));
            t.Put((U32)seen.size());
        }
    }
}

DIFFTEST(PlacedBuildings, "EERenderObject::FUN_00501c29")
{
    void (EERenderObject::*make)();
    RenderLists *lists;
    static Made<EEGhostUnit> ghosts[3];
    static Made<TSCriticalSection> section;
    static U32 object[4];

    t.Function(make);
    t.Find("EERenderObject::DAT_008d2cb8", lists);
    SetUpLists(t);
    InitializeCriticalSection(&section->mCriticalSection);
    EEWorld::DAT_00918300.mUnknownb18 = section;
    while (t.Case(3000)) {
        S32 i;

        MakeUnits(t);
        EEWorld::DAT_00918300.mUnknown9c0.clear();
        for (i = t.Random(0, 3) - 1; i >= 0; i--) {
            EEGhostUnit *ghost = ghosts[i];
            U32 *words = (U32 *)ghost;

            for (U32 j = 0; j < sizeof(EEGhostUnit) / 4; j++)
                words[j] = t.Random(0, 1000);
            ghost->mLocation = GETransformation();
            ghost->mLocation.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f));
            ghost->mPlayer = sPlayers[t.Random(0, 2)];
            ghost->mClass = sClasses[t.Random(0, kThings - 1)];
            ghost->mCanBeThere = t.OneIn(2);
            EEWorld::DAT_00918300.mUnknown9c0.push_back(ghost);
        }
        for (i = 0; i < kThings; i++)
            sUpgrades[i]->mGraphic = sGraphic;
        DAT_00941444 = !t.OneIn(5);
        (((EERenderObject *)(void *)object)->*make)();
        t.Put((U32)lists->mPlacedBuildings.size());
        for (i = 0; i < (S32)lists->mPlacedBuildings.size(); i++) {
            RenderPlacedBuilding &building = lists->mPlacedBuildings[i];

            t.Put(&building.mTransform, sizeof(building.mTransform));
            t.Put(&building.mPlayerColor, sizeof(building.mPlayerColor));
            t.Put(building.mGraphic == (EEGraphicObject *)sGraphic);
            t.Put(building.mBuildingSite == NULL);
            t.Put(building.mClass->mIndex);
            t.Put(building.mScale);
            t.Put(building.mFrameFraction);
            t.Put(building.mType);
            t.Put(building.mAnimation);
            t.Put(building.mSize);
            t.Put(building.mFrame);
            t.Put(building.mNextFrame);
            t.Put(building.mTileX);
            t.Put(building.mTileY);
            t.Put(building.mHeights, sizeof(building.mHeights));
            t.Put(building.mIsFree, sizeof(building.mIsFree));
        }
        lists->mPlacedBuildings.clear();
    }
}

static void PutObjects(Test &t, const char *name, RenderLists::SimpleMap &objects, RenderSimpleObject *first)
{
    t.Put(name);
    for (RenderLists::SimpleMap::iterator i = objects.begin(); i != objects.end(); ++i) {
        t.Put((U32)i->first);
        t.Put((S32)(i->second - first));
    }
    objects.clear();
}

static void PutObject(Test &t, RenderSimpleObject *object)
{
    t.Put(object->mGraphic == (EEGraphicObject *)sGraphic);
    object->mGraphic = NULL;
    t.Put(object, sizeof(*object));
}

static void PutLists(Test &t, RenderLists *lists)
{
    PutObjects(t, "objects", lists->mSimpleObjects, lists->mSimpleEntries);
    PutObjects(t, "shadows", lists->mSimpleShadows, lists->mSimpleEntries);
    t.Put((U32)lists->mSelectedSimpleObjects.size());
    lists->mSelectedSimpleObjects.clear();
}

DIFFTEST(SimpleObject, "EERenderObject::FUN_00501dff")
{
    void (EERenderObject::*make)(EEUnit *, RenderSimpleObject *, RenderLists::SimpleMap &, RenderFrame &);
    RenderLists *lists;
    std::vector<U32> *chosen;
    U32 *sway;
    static U32 self[4];

    t.Function(make);
    t.Find("EERenderObject::DAT_008d2cb8", lists);
    t.Find("DAT_008d2a90", chosen);
    t.Find("EERenderObject::DAT_009128e8", sway);
    SetUpLists(t);
    while (t.Case(20000)) {
        RenderFrame frame;
        S32 i;

        MakeUnits(t);
        memset(&frame, 0, sizeof(frame));
        frame.mCameraYaw = t.RandomFloat(-3.0f, 3.0f);
        frame.mCountsSounds = t.OneIn(2);
        *sway = t.Random(0, 100000);
        sPlayers[1]->mUnknown9d8 = t.OneIn(3) ? NULL : (EEComplexUnit *)AnyUnit(t);
        chosen->clear();
        for (i = t.Random(0, 4); i > 0; i--)
            chosen->push_back(AnyUnit(t)->mUnitID);
        for (i = 0; i < 3; i++) {
            RenderSimpleObject *object = &lists->mSimpleEntries[i];

            memset(object, 0x3e, sizeof(*object));
            object->mOpacity = t.RandomFloat(0.0f, 1.0f);
            (((EERenderObject *)(void *)self)->*make)(AnyUnit(t), object, lists->mSimpleObjects, frame);
            PutObject(t, object);
        }
        PutLists(t, lists);
    }
}

DIFFTEST(RememberedSimpleObject, "EERenderObject::FUN_00502224")
{
    void (EERenderObject::*make)(EEDoppelganger *, RenderSimpleObject *, U32 &, RenderLists::SimpleMap &, U32, S32,
                                 S32, RenderFrame &);
    RenderLists *lists;
    U32 *sway;
    static Made<EEDoppelganger> memory;
    static U32 self[4];

    t.Function(make);
    t.Find("EERenderObject::DAT_008d2cb8", lists);
    t.Find("EERenderObject::DAT_009128e8", sway);
    SetUpLists(t);
    while (t.Case(20000)) {
        RenderFrame frame;
        U32 count = t.Random(0, 5);
        RenderSimpleObject *object = &lists->mSimpleEntries[count];

        MakeUnits(t);
        memset(&frame, 0, sizeof(frame));
        frame.mCameraYaw = t.RandomFloat(-3.0f, 3.0f);
        frame.mCountsSounds = t.OneIn(2);
        *sway = t.Random(0, 100000);
        *(U32 **)(EEDoppelganger *)memory = sMemoryVirtuals;
        memory->mUnit = AnyUnit(t);
        memset(object, 0x3e, sizeof(*object));
        (((EERenderObject *)(void *)self)->*make)(memory, object, count, lists->mSimpleObjects, t.Random(3, 6),
                                                  t.Random(0, kSize - 1), t.Random(0, kSize - 1), frame);
        t.Put(count);
        PutObject(t, object);
        PutLists(t, lists);
    }
}
