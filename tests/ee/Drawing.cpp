// What is drawn of the world: the ground with the sky and clouds, and the units
// with the trees; and what's under the mouse. The renderer and the models only
// note what they are told.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#define protected public
#include "../lle/Arrays.h"
#include "../../src/lle/GEFont.h"
#include "../../src/lle/GEMaterial.h"
#include "../../src/lle/GEModel.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GEText.h"
#include "../../src/lle/GETexture.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/TSLocks.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/Class_005900bb.h"
#include "../../src/ee/EEEffect.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/EEROTerrain.h"
#include "../../src/ee/EEROUnits.h"
#include "../../src/ee/EEROUserInterface.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEUIFScenarioEditor.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUnitPicker.h"
#undef private
#undef protected

const S32 kModels = 4;
const S32 kParts = 4;                               // of a model
const S32 kEntries = 8;
const S32 kRows = 3 * 4 * sizeof(float);            // of a GETransformation: the constructor leaves the last one

static Test *sRun;
static U32 sRasterizerVirtuals[0x60];
static Made<GERasterizer> sRasterizer;
static Made<GERasterizer::Screen> sScreen;
static bool sCanModulate;

static U32 LowLevel(const char *name)
{
    return (U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), name);
}

// a vector that never grows, with room for one more
template <class T>
static void Fill(std::vector<T> &vector, T *items, S32 count)
{
    ((T **)&vector)[1] = items;
    ((T **)&vector)[2] = items + count;
    ((T **)&vector)[3] = items + count + 1;
}

// The game's own, on this side
static GEViewport *sViewport;
static EEEffect::List *sEffects;
static RenderLight *sLight;
static std::vector<RenderLine> *sLines;
static std::vector<GEGridLine<S32> > *sEdges;
static float *sWave;
static GEColor *sHorizon;
static GEColor (*sSkyColors)[kTimesOfDay];
static GEModel **sSky;
static GEModel **sClouds;
static GETexture **sEdgeTexture;

static void FindGame(Test &t)
{
    t.Find("DAT_008d2768", sViewport);
    t.Find("EERenderObject::DAT_008d2c78", sEffects);
    t.Find("EERenderObject::DAT_00912540", sLight);
    t.Find("EERenderObject::DAT_009128b0", sLines);
    t.Find("EERenderObject::DAT_008d2b90", sWave);
    t.Find("DAT_008d2a80", sHorizon);
    t.Find("DAT_00912900", sEdges);
    t.Find("DAT_00912910", sSkyColors);
    t.Find("EEROTerrain::DAT_00912c5c", sSky);
    t.Find("EEROTerrain::DAT_00912c60", sClouds);
    t.Find("gAreaEffectTexture", sEdgeTexture);
}

// --- the renderer: what a function is told, by its place in the table. Its name must differ from Frames.cpp's State:
// the linker keeps one of two templates with the same name, and with it one file's sRun

template <U32 SLOT>
struct DrawnState {
    static S32 __fastcall Note1(void *, int, U32 value) { sRun->Put(SLOT); sRun->Put(value); return 0; }
    static S32 __fastcall Note2(void *, int, U32 value, U32 screen) { Note1(NULL, 0, value); sRun->Put(screen); return 0; }
    static S32 __fastcall Note3(void *, int, U32 value, U32 other, U32 screen)
    {
        Note2(NULL, 0, value, other);
        sRun->Put(screen);
        return 0;
    }
    static S32 __fastcall NoteColor(void *, int, const GEColor &color, U32 screen)
    {
        Note1(NULL, 0, screen);
        sRun->Put(&color, sizeof(color));
        return 0;
    }
    static S32 __fastcall NoteMesh(void *, int, GETerrainMesh &mesh, U32 screen, bool isOrthographic)
    {
        Note1(NULL, 0, screen);
        sRun->Put(&mesh == &sMap->GetTerrainMesh());
        sRun->Put(isOrthographic);
        return 0;
    }
};

static bool __fastcall CanModulate(void *, int, U32 screen) { sRun->Put(screen); return sCanModulate; }

static void __fastcall NoteViewport(void *, int, const GEViewport &viewport, U32 screen)
{
    sRun->Put("viewport");
    sRun->Put(&viewport == sViewport);
    sRun->Put(viewport.mNearestDepth);
    sRun->Put(viewport.mFarthestDepth);
    sRun->Put(viewport.GetRearClippingDistance());
    sRun->Put(screen);
}

static S32 __fastcall NoteModel(void *, int, GEModel *model, U32 screen, U32 lodScale, bool isOrthographic)
{
    sRun->Put("model");
    sRun->Put((U32)model->mSubModelCount);
    sRun->Put(screen);
    sRun->Put(lodScale);
    sRun->Put(isOrthographic);
    return 0;
}

static S32 __fastcall NoteSky(void *, int, GEModel *model, U32 screen, U32 lodScale, bool isOrthographic)
{
    sRun->Put("sky");
    sRun->Put(model == *sSky);
    sRun->Put(model == *sClouds);
    sRun->Put(screen);
    sRun->Put(lodScale);
    sRun->Put(isOrthographic);
    return 0;
}

static S32 __fastcall NoteHighlight(void *, int, GETerrainMesh &mesh, const U2DRectangle<S32> &area, U32 screen,
                                    bool isOrthographic, const GEColor &color, float opacity)
{
    sRun->Put("highlight");
    sRun->Put(&mesh == &sMap->GetTerrainMesh());
    sRun->Put(&area, sizeof(area));
    sRun->Put(screen);
    sRun->Put(isOrthographic);
    sRun->Put(&color, sizeof(color));
    sRun->Put(opacity);
    return 0;
}

static S32 __fastcall NoteGridLines(void *, int, GETerrainMesh &mesh, std::vector<GEGridLine<S32> > &lines,
                                    GETexture *texture, float wave, U32 screen, bool isOrthographic)
{
    sRun->Put("edges");
    sRun->Put(&mesh == &sMap->GetTerrainMesh());
    sRun->Put((U32)lines.size());
    sRun->Put((U32)texture);
    sRun->Put(wave);
    sRun->Put(screen);
    sRun->Put(isOrthographic);
    return 0;
}

static S32 __fastcall NoteLine(void *, int, std::vector<std::pair<GE3DPoint, float> > &points, GETexture *texture,
                               float width, U32 screen, bool isOrthographic)
{
    sRun->Put("line");
    sRun->Put((U32)points.size());
    sRun->Put((U32)texture);
    sRun->Put(width);
    sRun->Put(screen);
    sRun->Put(isOrthographic);
    return 0;
}

static void SetUpRenderer(Test &t)
{
    static GERasterizer::Screen *screen;

    sRun = &t;
    FindGame(t);
    sRasterizerVirtuals[0x4c / 4] = (U32)NoteModel;
    sRasterizerVirtuals[0x38 / 4] = (U32)DrawnState<0x38>::NoteMesh;
    sRasterizerVirtuals[0x58 / 4] = (U32)NoteLine;
    sRasterizerVirtuals[0x5c / 4] = (U32)NoteGridLines;
    sRasterizerVirtuals[0x60 / 4] = (U32)NoteSky;
    sRasterizerVirtuals[0x64 / 4] = (U32)DrawnState<0x64>::NoteMesh;
    sRasterizerVirtuals[0x68 / 4] = (U32)NoteHighlight;
    sRasterizerVirtuals[0x80 / 4] = (U32)CanModulate;
    sRasterizerVirtuals[0x94 / 4] = (U32)DrawnState<0x94>::Note2;    // the alpha test,
    sRasterizerVirtuals[0x9c / 4] = (U32)DrawnState<0x9c>::Note2;    // its value,
    sRasterizerVirtuals[0xa4 / 4] = (U32)DrawnState<0xa4>::Note2;    // ambient light,
    sRasterizerVirtuals[0xac / 4] = (U32)DrawnState<0xac>::Note3;    // blending,
    sRasterizerVirtuals[0xb4 / 4] = (U32)DrawnState<0xb4>::Note1;    // culling,
    sRasterizerVirtuals[0xcc / 4] = (U32)DrawnState<0xcc>::Note2;    // fog,
    sRasterizerVirtuals[0xd0 / 4] = (U32)DrawnState<0xd0>::NoteColor;
    sRasterizerVirtuals[0xd4 / 4] = (U32)DrawnState<0xd4>::Note3;
    sRasterizerVirtuals[0xd8 / 4] = (U32)DrawnState<0xd8>::Note2;
    sRasterizerVirtuals[0xec / 4] = (U32)DrawnState<0xec>::Note2;    // where colours are from,
    sRasterizerVirtuals[0xf8 / 4] = (U32)NoteViewport;
    sRasterizerVirtuals[0x100 / 4] = (U32)DrawnState<0x100>::Note2;  // and depth
    sRasterizerVirtuals[0x104 / 4] = (U32)DrawnState<0x104>::Note2;
    *(U32 **)(GERasterizer *)sRasterizer = sRasterizerVirtuals;
    screen = sScreen;
    Fill(sRasterizer->mScreens, &screen, 1);
    DAT_00919794 = sRasterizer;
    DAT_00918ea8.mValues.mScreenID = 0;
    EEWorld::DAT_00918300.mMap = sMap;
}

// --- the ground

static void __fastcall NoteWater(void *) { sRun->Put("water"); }
static void NoteGroundLight() { sRun->Put("ground light"); }
static void NoteFog() { sRun->Put("fog"); }
static void NoteCloudLight() { sRun->Put("cloud light"); }
static void NoteNoLight() { sRun->Put("no light"); }
static void __fastcall NoteNormals(GEModel *) { sRun->Put("normals"); }
static void __fastcall NoteVolumes(GEModel *) { sRun->Put("volumes"); }

DIFFTEST(Ground, "EEROTerrain::FUN_00508390")
{
    void (EEROTerrain::*draw)();
    static Made<EEROTerrain> terrain;
    static Made<TSCriticalSection> section;
    static Made<EEUIManager> manager;
    static Made<EEUIFScenarioEditor> editor;
    static Made<RTSHighlight> highlights[4];
    static Made<RenderLine> lines[3];
    static Made<GEGridLine<S32> > edges[2];
    static Made<Class_005900bb> brush;
    static Made<GEModel> sky;
    static Made<GEModel> clouds;
    S32 i;

    t.Function(draw);
    SetUpRenderer(t);
    Replace(t, "EERenderObject::FUN_00504881", NoteGroundLight);
    Replace(t, "EERenderObject::FUN_005047b2", NoteFog);
    Replace(t, "EERenderObject::FUN_00504915", NoteCloudLight);
    Replace(t, "EERenderObject::FUN_0050496b", NoteNoLight);
    InitializeCriticalSection(&section->mCriticalSection);
    sMap->mCriticalSectionForColoredRectangles = section;
    gUIManager = manager;
    *sSky = sky;
    *sClouds = clouds;
    new (sViewport) GEViewport;
    // no effects: a list of them can't be made here
    new (&sEffects[kEffectsWithTerrain]) EEEffect::List;
    while (t.Case(20000)) {
        S32 count = t.Random(0, 4);

        for (i = 0; i < 4; i++) {
            highlights[i]->mArea.SetLeft(t.Random(0, 50));
            highlights[i]->mArea.SetTop(t.Random(0, 50));
            highlights[i]->mArea.SetRight(t.Random(0, 50));
            highlights[i]->mArea.SetBottom(t.Random(0, 50));
            highlights[i]->mColor = GEColor(t.RandomFloat(0.0f, 1.0f), 0.5f, 0.25f);
            highlights[i]->mOpacity = t.OneIn(2) ? 0.0f : t.RandomFloat(0.0f, 1.0f);
        }
        Fill(sMap->mHighlights, (RTSHighlight *)highlights[0], count);
        for (i = 0; i < 3; i++) {
            lines[i]->mTexture = (GETexture *)t.Random(0, 9);
            lines[i]->mWidth = t.RandomFloat(0.0f, 5.0f);
        }
        Fill(*sLines, (RenderLine *)lines[0], t.Random(0, 3));
        Fill(*sEdges, (GEGridLine<S32> *)edges[0], t.Random(0, 2));
        manager->mUnknown130 = t.OneIn(2) ? NULL : (EEUIFScenarioEditor *)editor;
        editor->mBrush = brush;
        brush->mIsShown = t.OneIn(2);
        brush->mArea = GERectangle(t.RandomFloat(-9.0f, 90.0f), t.RandomFloat(-9.0f, 90.0f), t.RandomFloat(-9.0f, 90.0f),
                                  t.RandomFloat(-9.0f, 90.0f));
        terrain->mGridSize = t.Random(0, 15);
        *sEdgeTexture = (GETexture *)t.Random(0, 9);
        *sWave = t.RandomFloat(0.0f, 9.0f);
        DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(2);
        DAT_00918ea8.mValues.mDisplayClouds = t.OneIn(2);
        sScreen->mAlphaTesting = t.Random(0, 1);
        sScreen->mAlphaTestingRefValue = t.RandomFloat(0.0f, 1.0f);
        sViewport->SetRearClippingDistance(t.RandomFloat(50.0f, 500.0f));
        (terrain->*draw)();
        t.Put((U32)sMap->mHighlights.size());
        t.Put(sViewport->GetRearClippingDistance());
        t.Put(section->mCount);
    }
}

// a model of the sky or the clouds, with room for its corners
static void MakeSky(GEModel *model, Vertices &vertices, Polygons &polygons)
{
    static GEVertexArray *vertexArrays[1];
    static GEPolygonArray *polygonArrays[1];

    vertexArrays[0] = &vertices;
    polygonArrays[0] = &polygons;
    model->mVertexArrays = vertexArrays;
    model->mPolygonArrays = polygonArrays;
    Replace(LowLevel("?ComputeModelNormals@GEModel@@QAEXXZ"), NoteNormals);
    Replace(LowLevel("?ComputeBoundingVolumes@GEModel@@QAEXXZ"), NoteVolumes);
}

DIFFTEST(Clouds, "EEROTerrain::FUN_00508a49")
{
    void (*move)();
    static Made<GEModel> model;
    Vertices vertices(0, 8);
    Polygons polygons(10);

    t.Function(move);
    SetUpRenderer(t);
    MakeSky(model, vertices, polygons);
    *sClouds = model;
    memset(vertices.mVertices, 0, 8 * sizeof(ArrayVertex));
    while (t.Case(20000)) {
        sMap->mSize = t.Random(20, 400);
        sMap->mPlayableWidth = t.Random(10, sMap->mSize);
        sLight->mUnknown7c = t.OneIn(20) ? 1.0f : t.RandomFloat(0.0f, 3.0f);
        (*move)();
        t.Put(sLight->mUnknown7c);
        t.Put(vertices.mVertices, 8 * sizeof(ArrayVertex));
        t.Put(polygons.mVertices, 30 * sizeof(U32));
    }
}

DIFFTEST(Sky, "EEROTerrain::FUN_00509219")
{
    void (*color)();
    static Made<GEModel> model;
    Vertices vertices(0, 20);
    Polygons polygons(1);

    t.Function(color);
    SetUpRenderer(t);
    MakeSky(model, vertices, polygons);
    *sSky = model;
    memset(vertices.mVertices, 0, 20 * sizeof(ArrayVertex));
    while (t.Case(20000)) {
        if (t.GetCase() % 100 == 0) {
            for (S32 i = 0; i < kSkyRingCount * kTimesOfDay; i++)
                sSkyColors[0][i] = GEColor(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f),
                                                          t.RandomFloat(0.0f, 1.0f));
        }
        sMap->mSize = t.Random(20, 400);
        sMap->mPlayableWidth = t.Random(10, sMap->mSize);
        sLight->mTimeOfDay = t.OneIn(20) ? (float)t.Random(0, 1) : t.RandomFloat(0.0f, 1.0f);
        (*color)();
        t.Put(sHorizon, sizeof(GEColor));
        t.Put(vertices.mVertices, 20 * sizeof(ArrayVertex));
    }
}

// --- units and trees. A model is known by how many parts it says it has

static Made<GEModel> sModels[kModels];
static Made<GEModel> sParts[kModels][kParts];
static GEModel *sPartPointers[kModels][kParts];
static GETransformation sInternal[kModels][kParts];
static Made<GEMaterial> sMaterials[kModels][kParts];
static GEMaterial *sMaterialPointers[kModels][kParts];
static Made<GETexture> sTextures[2];
static GETexture *sFrames[2][3];
static Made<EEGraphicObject> sGraphics[2];

static S32 PartNumber(const GEModel *model)
{
    for (S32 i = 0; i < kModels * kParts; i++) {
        if ((GEModel *)sParts[0][i] == model)
            return i;
    }
    return -1;
}

static void Note(const char *name, GEModel *model, U32 value)
{
    sRun->Put(name);
    sRun->Put(model->mSubModelCount);
    sRun->Put(value);
}

static void __fastcall NoteOpacity(GEModel *model, int, U32 opacity) { Note("opacity", model, opacity); }
static void __fastcall NoteFrame(GEModel *model, int, U32 frame) { Note("frame", model, frame); }
static void __fastcall NoteNextFrame(GEModel *model, int, U32 frame) { Note("next", model, frame); }
static void __fastcall NoteFraction(GEModel *model, int, U32 fraction) { Note("fraction", model, fraction); }
static void __fastcall NoteTexture(GEModel *model, int, GETexture *texture, U32 screen)
{
    Note("texture", model, texture == NULL ? 9 : texture == (GETexture *)sTextures[1]);
    sRun->Put(screen);
}

static void __fastcall NoteMaterial(GEMaterial *material, int, GETexture *texture, U32 screen)
{
    sRun->Put("material");
    sRun->Put((U32)((Made<GEMaterial> *)material - sMaterials[0]));
    sRun->Put((U32)texture);
    sRun->Put(screen);
}

static void __fastcall NotePrepare(GEModel *model)
{
    Note("prepare", model, 0);
    sRun->Put(model->mGraphicsScale);
    sRun->Put(&model->mPostModelTransform.mElements, kRows);
    for (S32 i = 0; i < kParts; i++) {
        sRun->Put(&model->mSubModels[i]->mPreModelTransform.mElements, kRows);
        sRun->Put(&model->mSubModels[i]->mPostModelTransform.mElements, kRows);
        sRun->Put(&model->mMaterials[i]->mColor, sizeof(GEColor));
    }
}

static void RandomTransformation(Test &t, GETransformation &transformation)
{
    for (S32 row = 0; row < 3; row++) {
        for (S32 column = 0; column < 4; column++)
            transformation.mElements[row][column] = t.RandomFloat(-20.0f, 20.0f);
    }
}

static void SetUpModels(Test &t)
{
    static PlayerColorMaterials_004d38ef colors[2] = { NULL, NULL };
    static PlayerColorMaterials_004d38ef *colorPointers[2] = { &colors[0], &colors[1] };
    static U32 colored[2] = { 1, 3 };
    S32 i;
    S32 j;

    Replace(LowLevel("?SetOpacity@GEModel@@QAEXM@Z"), NoteOpacity);
    Replace(LowLevel("?SetTexture@GEModel@@QAEXPAVGETexture@@K@Z"), NoteTexture);
    Replace(LowLevel("?SetGraphicsCurrentFrame@GEModel@@QAEXK@Z"), NoteFrame);
    Replace(LowLevel("?SetGraphicsNextFrame@GEModel@@QAEXK@Z"), NoteNextFrame);
    Replace(LowLevel("?SetFractionalFramePosition@GEModel@@QAEXM@Z"), NoteFraction);
    Replace(LowLevel("?PrepareTransforms@GEModel@@QAEXXZ"), NotePrepare);
    Replace(LowLevel("?SetTexture@GEMaterial@@QAEXPAVGETexture@@K@Z"), NoteMaterial);
    for (i = 0; i < kModels; i++) {
        for (j = 0; j < kParts; j++) {
            sPartPointers[i][j] = sParts[i][j];
            sMaterialPointers[i][j] = sMaterials[i][j];
            sParts[i][j]->mInternalTransforms = &sInternal[i][j];
            sParts[i][j]->mPreModelTransform = GETransformation();
            sMaterials[i][j]->mColor = GEColor(0.0f, 0.0f, 0.0f);
            RandomTransformation(t, sInternal[i][j]);
            RandomTransformation(t, sParts[i][j]->mPostModelTransform);
        }
        sModels[i]->mSubModels = sPartPointers[i];
        sModels[i]->mMaterials = sMaterialPointers[i];
        sModels[i]->mSubModelCount = 100 + i;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++)
            sFrames[i][j] = (GETexture *)(10 * i + j + 1);
        sTextures[i]->mFrames = sFrames[i];
        colors[i].mModel = sModels[i == 0 ? 3 : 0];     // the building site's, and one of the units'
        Fill(colors[i].mMaterials, colored, i + 1);
        for (j = 0; j < kAnimationCount; j++) {
            sGraphics[i]->mModels[j] = sModels[j % 3];
            sGraphics[i]->mTextures[j] = j % 4 == 3 ? NULL : (GETexture *)sTextures[j % 2];
            Fill(sGraphics[i]->mPlayerColors[j], colorPointers, (j + 1) % 3);
        }
        sGraphics[i]->mModel = sModels[3];
        sGraphics[i]->mTexture = (GETexture *)(50 + i);
    }
}

static void RandomGraphics(Test &t)
{
    S32 i;

    for (i = 0; i < 2; i++) {
        sGraphics[i]->mField_6c = !t.OneIn(6);
        sGraphics[i]->mField_2a0 = t.RandomFloat(0.0f, 1.0f);
        sGraphics[i]->mField_2b4 = t.RandomFloat(0.0f, 2.0f);
        sTextures[i]->mFrameCount = t.Random(1, 3);
        sTextures[i]->mFrameFormat = t.Random(0, 1);
    }
    for (i = 0; i < kModels; i++) {
        sModels[i]->mMaterialCount = t.Random(1, kParts);
        for (S32 j = 0; j < kParts; j++)
            sMaterials[i][j]->mTextureIndex = t.Random(0, 3);
    }
    DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(2);
    DAT_00918ea8.mValues.mAnimationSmoothing = t.OneIn(2);
    DAT_00918ea8.mValues.mModelDetail = t.Random(0, 2);
    sCanModulate = t.OneIn(2);
}

static float RandomOpacity(Test &t) { return t.OneIn(3) ? 1.0f : t.RandomFloat(0.0f, 1.0f); }

static void RandomUnit(Test &t, RenderUnit &unit, float *angles)
{
    RandomTransformation(t, unit.mTransform);
    unit.mPlayerColor = GEColor(t.RandomFloat(0.0f, 1.0f), 0.5f, 0.75f);
    unit.mTint = GEColor(0.5f, t.RandomFloat(0.0f, 1.0f), 0.75f);
    for (S32 i = 0; i < 9; i++)
        angles[i] = t.RandomFloat(-4.0f, 4.0f);
    unit.mAnimation = t.Random(0, kAnimationCount - 1);
    // the first part is the gate
    Fill(unit.mTurretAngles, angles, t.Random(0, 3));
    Fill(unit.mTurretModels, &sPartPointers[unit.mAnimation % 3][1], 3);
    Fill(unit.mOrbitalAngles, angles + 3, t.Random(0, 3));
    Fill(unit.mOrbitalModels, &sPartPointers[unit.mAnimation % 3][1], 3);
    Fill(unit.mWheelAngles, angles + 6, t.Random(0, 3));
    Fill(unit.mWheelModels, &sPartPointers[unit.mAnimation % 3][1], 3);
    unit.mGraphic = sGraphics[t.Random(0, 1)];
    unit.mBuildingSite = t.OneIn(2) ? NULL : (EEGraphicObject *)sGraphics[t.Random(0, 1)];
    unit.mScale = t.OneIn(8) ? 0.0f : t.RandomFloat(0.1f, 3.0f);
    unit.mOpacity = RandomOpacity(t);
    if (t.OneIn(10))
        unit.mOpacity = unit.mGraphic->mField_2a0;
    unit.mFrameFraction = t.RandomFloat(0.0f, 1.0f);
    unit.mGateOpening = t.RandomFloat(0.0f, 1.0f);
    unit.mTintShare = t.RandomFloat(0.0f, 1.0f);
    unit.mIndex = t.OneIn(3) ? 260 : 100;
    unit.mFrame = t.Random(0, 30);
    unit.mNextFrame = t.Random(0, 30);
    unit.mIsRemembered = t.OneIn(2);
    unit.mHasTint = t.OneIn(2);
    unit.mIsGate = t.OneIn(3);
}

DIFFTEST(Tree, "EEROUnits::FUN_0050ae59")
{
    void (EEROUnits::*draw)(GETransformation &, RenderSimpleObject &);
    static EEROUnits *units;
    static RenderSimpleObject object;
    static GETransformation transformation;

    t.Function(draw);
    SetUpRenderer(t);
    SetUpModels(t);
    while (t.Case(40000)) {
        RandomGraphics(t);
        RandomTransformation(t, transformation);
        object.mPosition = GE3DPoint(t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f));
        object.mGraphic = sGraphics[t.Random(0, 1)];
        object.mScale = t.OneIn(8) ? 0.0f : t.RandomFloat(0.1f, 3.0f);
        object.mOpacity = t.OneIn(10) ? object.mGraphic->mField_2a0 : t.OneIn(10) ? 0.6f : RandomOpacity(t);
        object.mFrameFraction = t.RandomFloat(0.0f, 1.0f);
        object.mAnimation = t.Random(0, kAnimationCount - 1);
        object.mFrame = t.Random(0, 30);
        object.mNextFrame = t.Random(0, 30);
        (units->*draw)(transformation, object);
        t.Put(&transformation, sizeof(transformation));
    }
}

DIFFTEST(Unit, "EEROUnits::FUN_0050b4ac")
{
    void (EEROUnits::*draw)(RenderUnit &);
    static EEROUnits *units;
    static Made<RenderUnit> unit;
    static float angles[9];

    t.Function(draw);
    SetUpRenderer(t);
    SetUpModels(t);
    while (t.Case(40000)) {
        RandomGraphics(t);
        RandomUnit(t, *unit, angles);
        (units->*draw)(*unit);
    }
}

static void NoteUnlit() { sRun->Put("units' light"); }
static void NoteSeen() { sRun->Put("seen"); }
static void NoteRemembered() { sRun->Put("remembered"); }

DIFFTEST(UnitList, "EEROUnits::FUN_0050b9a4")
{
    void (EEROUnits::*draw)(RenderLists::UnitMap &);
    static EEROUnits *units;
    static Made<RenderUnit> listed[3];
    static float angles[3][9];
    S32 i;

    t.Function(draw);
    SetUpRenderer(t);
    SetUpModels(t);
    Replace(t, "EERenderObject::FUN_00504ba4", NoteUnlit);
    Replace(t, "EERenderObject::FUN_00504c8b", NoteSeen);
    Replace(t, "EERenderObject::FUN_00504d17", NoteRemembered);
    for (i = 0; i < kModels; i++)
        sModels[i]->mCenterPoint = GE3DPoint(t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f), 1.0f);
    new (sViewport) GEViewport;
    while (t.Case(10000)) {
        RenderLists::UnitMap map;
        GETransformation camera;
        S32 count = t.Random(0, 3);

        RandomGraphics(t);
        camera.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.0f, 1.0f), 0.0f);
        camera.SetPosition(t.RandomFloat(-30.0f, 30.0f), t.RandomFloat(-30.0f, 30.0f), 10.0f);
        sViewport->SetCamera(camera);
        sScreen->mFog = t.Random(0, 1);
        sScreen->mFogAttributes.mType = t.Random(0, 3);
        sScreen->mFogAttributes.mColor = GEColor(t.RandomFloat(0.0f, 1.0f), 0.25f, 0.5f);
        sScreen->mFogAttributes.mStart = t.RandomFloat(0.0f, 100.0f);
        sScreen->mFogAttributes.mEnd = t.RandomFloat(100.0f, 500.0f);
        for (i = 0; i < count; i++) {
            RandomUnit(t, *listed[i], angles[i]);
            map.insert(RenderLists::UnitMap::value_type((GETexture *)t.Random(0, 2), listed[i]));
        }
        (units->*draw)(map);
    }
}

DIFFTEST(OnScreen, "EEROUnits::FUN_0050dd81")
{
    void (*place)(const GE3DPoint &, GE2DPoint &);

    t.Function(place);
    FindGame(t);
    new (sViewport) GEViewport;
    while (t.Case(100000)) {
        GETransformation camera;
        GE2DPoint result;

        if (t.GetCase() % 10 == 0) {
            float left = t.RandomFloat(0.0f, 50.0f);
            float top = t.RandomFloat(0.0f, 50.0f);
            camera.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.0f, 1.0f), 0.0f);
            camera.SetPosition(t.RandomFloat(-30.0f, 30.0f), t.RandomFloat(-30.0f, 30.0f), 10.0f);
            sViewport->SetCamera(camera);
            sViewport->SetViewRectangle(GERectangle(top, left, top + t.RandomFloat(100.0f, 900.0f),
                                                                      left + t.RandomFloat(100.0f, 900.0f)));
        }
        DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(3);

        GE3DPoint point(t.RandomFloat(-99.0f, 99.0f), t.RandomFloat(-99.0f, 99.0f), t.RandomFloat(-9.0f, 9.0f));

        // where the camera is, w is 0
        if (t.OneIn(50))
            point = sViewport->GetCamera().GetPosition();
        (*place)(point, result);
        t.Put(&result, sizeof(result));
    }
}

// --- the names over units, and that of the unit under the mouse

static Made<GEFont> sFonts[3];
static EEUIFMainGame *const kMainGame = (EEUIFMainGame *)0x1000;        // only passed on
static EEUIFScenarioEditor *const kEditor = (EEUIFScenarioEditor *)0x2000;

static void __fastcall SetTextExtent(GEText *text)
{
    // depends on what was shown and with which font, as the size does
    text->mTextExtent = GERectangle(1.0f, 2.0f, 10.0f + 5 * (S32)(text->mFont->mReferenceCount % 3), 60.0f);
}

static S32 __fastcall NoteText(void *form, int, const GERectangle &rectangle, GEText *text, UIControl *control)
{
    sRun->Put("text");
    sRun->Put(form == kMainGame);
    sRun->Put(form == kEditor);
    sRun->Put(&rectangle, sizeof(rectangle));
    sRun->Put((const char *)UString(text->mText));
    for (S32 i = 0; i < 3; i++)
        sRun->Put(text->mFont == (GEFont *)sFonts[i]);
    sRun->Put(&text->mLocation, sizeof(text->mLocation));
    sRun->Put(&text->mFgColor, sizeof(text->mFgColor));
    sRun->Put(text->mAlignment);
    sRun->Put(text->mIsTransparent);
    sRun->Put(control == NULL);
    return 0;
}

static float sNameX;
static float sNameY;

static void PlaceName(const GE3DPoint &point, GE2DPoint &result)
{
    sRun->Put(&point, sizeof(point));
    result.SetX(sNameX);
    result.SetY(sNameY);
}

DIFFTEST(Names, "EEROUnits::FUN_0050bd9d")
{
    const S32 kNames = 3;
    static const char *const kWhat[4] = { "", " First", "Second", " " };
    static const U32 kWidths[8] = { 640, 800, 1024, 1279, 1280, 1599, 1600, 1920 };
    void (EEROUnits::*draw)(RenderUnit *, U32);
    static EEROUnits *units;
    static Made<GEWindow> window;
    static Made<EEUIManager> manager;
    RenderUnit **underMouse;
    UWideString *player;
    bool *hasPanel;
    S32 i;

    t.Function(draw);
    SetUpRenderer(t);
    SetUpModels(t);
    t.Find("EERenderObject::DAT_009128a4", underMouse);
    t.Find("EERenderObject::DAT_00912890", player);
    t.Find("EEROUserInterface::DAT_00912ff0", hasPanel);
    new (player) UWideString("Somebody");
    Replace(LowLevel("?ComputeTextExtent@GEText@@AAEXXZ"), SetTextExtent);
    Replace(LowLevel("?DrawClippedText@UIForm@@QAEJABVGERectangle@@PAVGEText@@PAVUIControl@@@Z"), NoteText);
    Replace(t, "EEROUnits::FUN_0050dd81", PlaceName);
    new (sViewport) GEViewport;
    gFontTahoma9 = sFonts[0];
    gFontTahoma12 = sFonts[1];
    gFontTahoma16 = sFonts[2];
    DAT_009197a4 = window;
    gUIManager = manager;
    manager->mUnknown12c = kMainGame;
    manager->mUnknown130 = kEditor;

    RenderUnit *listed = (RenderUnit *)calloc(kNames, sizeof(RenderUnit));

    for (i = 0; i < kNames; i++)
        new (&listed[i].mName) UWideString;
    while (t.Case(20000)) {
        static float health[4];
        U32 width = t.OneIn(3) ? t.Random(100, 3000) : kWidths[t.Random(0, 7)];
        U32 height = t.Random(100, 2000);

        for (i = 0; i < 3; i++)
            sFonts[i]->mReferenceCount = 100 + i;
        window->mWidth = width;
        window->mHeight = height;
        sViewport->SetViewRectangle(GERectangle(0.0f, 0.0f, (float)height, (float)width));
        DAT_0091986c = t.OneIn(4);
        *hasPanel = t.OneIn(2);
        *underMouse = t.OneIn(4) ? NULL : &listed[t.Random(0, kNames - 1)];
        sNameX = t.RandomFloat(-10.0f, 2000.0f);
        // around the top of the interface, where a name is in both parts
        sNameY = t.OneIn(5) ? t.RandomFloat(0.0f, 2000.0f) : height * 0.7135416865348816f + t.RandomFloat(-60.0f, 90.0f);
        for (i = 0; i < kNames; i++) {
            listed[i].mState = t.OneIn(5) ? 0 : t.Random(1, 9);
            listed[i].mName = UWideString(kWhat[t.Random(0, 3)]);
            listed[i].mPlayerColor = GEColor(t.RandomFloat(0.0f, 1.0f), 0.5f, 0.75f);
            RandomTransformation(t, listed[i].mTransform);
            listed[i].mScale = t.RandomFloat(0.1f, 3.0f);
            listed[i].mGraphic = sGraphics[t.Random(0, 1)];
            listed[i].mGraphic->mStatusBarPoint = GE3DPoint(t.RandomFloat(-9.0f, 9.0f), t.RandomFloat(-9.0f, 9.0f), 2.0f);
            Fill(listed[i].mHealth, health, t.Random(0, 3));
        }
        (units->*draw)(listed, t.Random(0, kNames));
        for (i = 0; i < 3; i++)
            t.Put(sFonts[i]->mReferenceCount);
    }
}

// --- what's under the mouse

static Made<EEUnitPicker> sPicker;
static Made<EEUnitPicker::Entry> sEntries[kEntries];
static Made<EEComplexUnit> sUnits[kEntries];
static Made<EEUnitClass> sUnitClasses[kEntries];
static U32 sUnitClassVirtuals[kEntries][0xc0];
static bool sIsTouched[kEntries];
static bool sIsHit[kEntries][3];
static float sDistances[kEntries][3];
static float sSizes[kEntries];
static U32 sPriorities[kEntries][2];
static S32 sSelected;

static S32 EntryNumber(const void *model)
{
    for (S32 i = 0; i < kEntries; i++) {
        if (model == &sEntries[i]->mModel)
            return i;
    }
    return -1;
}

static bool Yes() { return true; }
static bool No() { return false; }
static S32 __fastcall Selected(void *) { return sSelected; }
static bool Touched(const GEPhysicalModel &model, const std::vector<GE3DPlane> &)
{
    sRun->Put(EntryNumber(&model));
    return sIsTouched[EntryNumber(&model)];
}
static U32 PriorityOf(EEUnit *unit, bool isGathering)
{
    return sPriorities[(Made<EEComplexUnit> *)unit - sUnits][isGathering];
}
static void __fastcall Planes(const GEViewport *viewport, int, const GERectangle &rectangle, std::vector<GE3DPlane> &,
                              bool isOrthographic)
{
    sRun->Put(viewport == &sPicker->mViewport);
    sRun->Put(&rectangle, sizeof(rectangle));
    sRun->Put(isOrthographic);
}
static bool __fastcall Hit(const GEPhysicalModel *physical, int, const GETransformation &, const GEModel *model, U32 frame,
                           const GE3DLine &line, U32 detail, float &at, bool isWithin)
{
    S32 entry = EntryNumber(physical);

    sRun->Put(entry);
    sRun->Put(physical->GetScale());
    sRun->Put((U32)model);
    sRun->Put(frame);
    sRun->Put(&line, sizeof(line));
    sRun->Put(detail);
    sRun->Put(isWithin);
    if (sIsHit[entry][detail])
        at = sDistances[entry][detail];
    return sIsHit[entry][detail];
}
static double __fastcall SizeOf(void *, int, const GEPhysicalModel &model, GEViewport &viewport, bool isOrthographic)
{
    sRun->Put(EntryNumber(&model));
    sRun->Put(model.GetScale());
    sRun->Put(&viewport == &sPicker->mViewport);
    sRun->Put(isOrthographic);
    return sSizes[EntryNumber(&model)];
}

static void SetUpPicker(Test &t)
{
    static Made<TSCriticalSection> section;

    sRun = &t;
    InitializeCriticalSection(&section->mCriticalSection);
    sPicker->mLock = section;
    sPicker->mEntries = sEntries[0];
    new (&sPicker->mViewport) GEViewport;
    sPicker->mViewport.SetViewRectangle(GERectangle(20.0f, 10.0f, 600.0f, 800.0f));
    sPicker->mViewport.SetFieldOfView(0.5f);
    sPicker->mViewport.SetRearClippingDistance(151.0f);
    sPicker->mViewport.SetFrontClippingDistance(1.0f);
    for (S32 i = 0; i < kEntries; i++) {
        *(U32 **)(EEUnitClass *)sUnitClasses[i] = sUnitClassVirtuals[i];
        sUnits[i]->mClass = sUnitClasses[i];
        sEntries[i]->mUnit = sUnits[i];
        sEntries[i]->mModel.mModel = (GEModel *)(100 + i);
        sEntries[i]->mModel.mFrame = i;
        sUnits[i]->mReferenceCount = 1;
    }
}

static void RandomEntries(Test &t)
{
    static const U32 sTypes[] = { kClassProjectile, kClassBomb, kClassMissile, kClassTorpedo, 0, 1 };
    S32 i;

    sPicker->mCount = t.Random(0, kEntries);
    for (i = 0; i < kEntries; i++) {
        EEComplexUnit *unit = sUnits[i];

        unit->mComplexUnit = t.OneIn(8) ? NULL : unit;
        // a unit is only ever in a later one, so that it ends
        unit->mUnknown1cc = i + 1 < kEntries && t.OneIn(4) ? (EEComplexUnit *)sUnits[t.Random(i + 1, kEntries - 1)] : NULL;
        unit->mHitPoints = t.OneIn(8) ? 0 : 10;
        unit->mUnitID = 1000 + i;
        unit->mPlayer = sPlayers[t.Random(0, 1)];
        unit->mTileX = t.OneIn(10) ? -10000 : 5;
        sUnitClasses[i]->mClassType = sTypes[t.OneIn(3) ? t.Random(0, 3) : t.Random(4, 5)];
        sUnitClasses[i]->mIndex = t.Random(1, 2);
        sUnitClassVirtuals[i][0x54 / 4] = t.OneIn(2) ? (U32)Yes : (U32)No;      // a building
        sUnitClassVirtuals[i][0x60 / 4] = t.OneIn(8) ? (U32)No : (U32)Yes;
        sIsTouched[i] = !t.OneIn(3);
        sEntries[i]->mModel.SetScale(t.RandomFloat(0.5f, 2.0f));
    }
    for (i = kEntries - 1; i >= 0; i--) {
        if (sUnits[i]->mUnknown1cc != NULL)
            sUnits[i]->mUnknown1cc->mComplexUnit = sUnits[i]->mUnknown1cc;
    }
    DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(2);
}

DIFFTEST(InRectangle, "EEUnitPicker::FUN_0050e5ba")
{
    void (EEUnitPicker::*pick)(const GERectangle &, EEPlayer *, U32, std::vector<U32> &);

    t.Function(pick);
    SetUpPicker(t);
    Replace(t, "EEUnitPicker::FUN_0050e813", Touched);
    Replace(LowLevel("?GetFrustrumWorldPlanes@GEViewport@@QBEXABVGERectangle@@AAV?$vector@VGE3DPlane@@V?$allocator@VGE3DPlane@@@std@@@std@@_N@Z"),
            Planes);
    while (t.Case(40000)) {
        std::vector<U32> found;

        RandomEntries(t);
        (sPicker->*pick)(GERectangle(1.0f, 2.0f, 3.0f, t.RandomFloat(3.0f, 9.0f)),
                         t.OneIn(2) ? NULL : (EEPlayer *)sPlayers[0], t.Random(0, 2), found);
        t.Put((U32)found.size());
        for (U32 i = 0; i < found.size(); i++)
            t.Put(found[i]);
        t.Put(sPicker->mLock->mCount);
    }
}

DIFFTEST(UnderMouse, "EEUnitPicker::FUN_0050ec37")
{
    EEUnit *(EEUnitPicker::*pick)(const GE2DPoint &, bool);
    static Made<EESelectedGroup> selection;
    static U32 selectionVirtuals[0x20];
    S32 i;

    t.Function(pick);
    SetUpPicker(t);
    Replace(t, "EEUnitPicker::FUN_0050e34b", PriorityOf);
    selectionVirtuals[0x18 / 4] = (U32)Selected;
    *(U32 **)(EESelectedGroup *)selection = selectionVirtuals;
    Replace(LowLevel("?Intersects@GEPhysicalModel@@ABE_NABVGETransformation@@PBVGEModel@@KABVGE3DLine@@KAAM_N@Z"), Hit);
    Replace(LowLevel("?GetPixelSize@GERasterizer@@QAEMABVGEPhysicalModel@@AAVGEViewport@@_N@Z"), SizeOf);
    DAT_00919794 = sRasterizer;
    EEWorld::DAT_00918300.mPlayers[1] = sPlayers[1];
    EEWorld::DAT_00918300.mPlayerCount = 2;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    sPlayers[1]->mPredictedSelection = selection;
    while (t.Case(30000)) {
        EEUnit *unit;

        if (t.GetCase() % 10 == 0) {
            GETransformation camera;

            camera.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-1.0f, 0.0f), 0.0f);
            camera.SetPosition(t.RandomFloat(-30.0f, 30.0f), t.RandomFloat(-30.0f, 30.0f), 10.0f);
            sPicker->mViewport.SetCamera(camera);
        }
        RandomEntries(t);
        // distances that are about as far apart as counts as equal
        for (i = 0; i < kEntries; i++) {
            sPriorities[i][0] = t.Random(0, 6);
            sPriorities[i][1] = t.Random(0, 6);
            sIsHit[i][1] = !t.OneIn(4);
            sIsHit[i][2] = t.OneIn(2);
            sDistances[i][1] = t.Random(0, 20) * 0.002f;
            sDistances[i][2] = t.Random(0, 20) * 0.002f;
            sSizes[i] = t.RandomFloat(0.0f, 300.0f);
        }
        sPicker->mTransparency = t.OneIn(3);
        sPicker->mIsOrthographic = t.OneIn(3);
        sSelected = t.Random(0, 1);
        DAT_0091986c = t.OneIn(3);
        DAT_00918ea8.mValues.mGameWindowWidth = t.OneIn(2) ? 640 : 1024;
        unit = (sPicker->*pick)(GE2DPoint(t.RandomFloat(0.0f, 800.0f), t.RandomFloat(0.0f, 600.0f)), t.OneIn(2));
        t.Put(unit == NULL ? -1 : (S32)((Made<EEComplexUnit> *)unit - sUnits));
        for (i = 0; i < kEntries; i++) {
            t.Put(sUnits[i]->GetReferenceCount());
            t.Put(sEntries[i]->mModel.GetScale());
        }
        t.Put(sPicker->mLock->mCount);
    }
}
