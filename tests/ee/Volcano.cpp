// The mountain of a volcano, made on a made-up map from a made-up picture. The screen,
// the picture's surface and file are the test's; the model is a real one.
#include "WholeMap.h"

#include <math.h>

#define protected public
#include "../lle/Arrays.h"
#include "../../src/lle/FSPath.h"
#include "../../src/lle/GEMaterial.h"
#include "../../src/lle/GEModel.h"
#include "../../src/lle/GEModelManager.h"
#include "../../src/lle/GEPolygonArray.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GEScreen.h"
#include "../../src/lle/GESurface.h"
#include "../../src/lle/GETextureManager.h"
#include "../../src/lle/GEVertexArray.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EEE3DVolcano.h"
#include "../../src/ee/EEGraphicEffect.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"
#undef protected
#undef private

const S32 kPicture = 19;
const S32 kRowPixels = 24;                          // more than it's wide

// room for a T, which nobody constructs
template <class T>
class VolcanoRoom {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Test *sRun;
static U32 sPixels[kPicture][kRowPixels];

static U32 LowLevel(const char *name)
{
    return (U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), name);
}

template <U32 SLOT>
struct VolcanoNote {                                // a name of its own: see Drawing.cpp's DrawnState
    static S32 __fastcall Called(void *, int) { sRun->Put(SLOT); return 0; }
};

static unsigned char *__fastcall Pixels(void *, int) { return (unsigned char *)sPixels; }
static U32 __fastcall RowBytes(void *, int) { return sizeof(sPixels[0]); }

static U32 sSurfaceVirtuals[40];
static U32 sSurface[8] = { (U32)sSurfaceVirtuals };
static U32 sScreenVirtuals[40];
static U32 *sTheScreenObject[8] = { sScreenVirtuals };

static S32 __fastcall Creates(void *, int, GESurfaceDescription &description, void **surface)
{
    sRun->Put(&description, 8 * sizeof(U32));
    sRun->Put(description.mIs3DRenderable);
    sRun->Put(description.mIsTransparencyEnabled);
    sRun->Put(description.mIgnoresAlpha);
    *surface = sSurface;
    return 0;
}

static S32 __fastcall Finds(void *, int, const UString &name, FSFileSpec *&file)
{
    sRun->Put((const char *)name);
    file = new FSFileSpec();
    return 0;
}

static S32 __fastcall Loads(void *, int, FSFileSpec &, U32 kind) { sRun->Put((S32)(unsigned char)kind); return 0; }
static void __fastcall TakesTexture(void *, int, U32 texture, U32 screen) { sRun->Put(texture); sRun->Put(screen); }

// The renderer that makes the model's arrays
struct VolcanoArrays {
    GEPolygonArray *CreatePolygonArray(U32 size) { return new Polygons(size); }
    GEVertexArray *CreateVertexArray(U32 type, U32 size) { return new Vertices(type, size); }
};

static void __fastcall Placed(void *, int, const GETransformation &place) { sRun->Put(&place, 3 * 4 * sizeof(float)); }

DIFFTEST(VolcanoModel, "EEE3DVolcano::FUN_004f494b")
{
    S32 (EEE3DVolcano::*make)();
    static U32 sRoom[(sizeof(EEMap) + 3) / 4];
    static U32 sRasterizerVirtuals[0x80];
    static VolcanoRoom<GERasterizer> sRasterizer;
    static VolcanoRoom<GERasterizer::Screen> sTheScreen;
    static GERasterizer::Screen *sScreens[2];
    static VolcanoRoom<GETextureManager> sTextures;
    static U32 sVirtuals[0x60 / 4];
    static VolcanoRoom<EEE3DVolcano> sVolcano;
    static VolcanoRoom<EEGraphicEffect> sEffect;
    static VolcanoRoom<EEGraphicObject> sGraphic;
    GERasterizer **active;
    GERasterizer **rasterizer;
    GETextureManager **textures;
    GEModelManager **models;
    union {
        GEPolygonArray *(VolcanoArrays::*mPolygons)(U32);
        GEVertexArray *(VolcanoArrays::*mVertices)(U32, U32);
        void *mAddress;
    } function;
    S32 x;
    S32 y;

    t.Function(make);
    sRun = &t;
    t.Find("DAT_00919794", rasterizer);
    t.Find("gTextureManager", textures);
    t.Find("gModelManager", models);
    MapSide side(t);
    side.mMap = (EEMap *)sRoom;
    (side.mMap->*side.mConstruct)(20, 22, 3, 0);
    EEWorld::DAT_00918300.mMap = side.mMap;

    sScreenVirtuals[1] = (U32)Creates;
    sSurfaceVirtuals[0x2c / 4] = (U32)RowBytes;
    sSurfaceVirtuals[0x40 / 4] = (U32)Pixels;
    sSurfaceVirtuals[0x68 / 4] = (U32)VolcanoNote<0x68>::Called;
    sSurfaceVirtuals[0x7c / 4] = (U32)VolcanoNote<0x7c>::Called;
    function.mPolygons = &VolcanoArrays::CreatePolygonArray;
    sRasterizerVirtuals[10] = (U32)function.mAddress;
    function.mVertices = &VolcanoArrays::CreateVertexArray;
    sRasterizerVirtuals[11] = (U32)function.mAddress;
    *(U32 **)(GERasterizer *)sRasterizer = sRasterizerVirtuals;
    sTheScreen->mScreen = (GEScreen *)sTheScreenObject;
    sScreens[0] = NULL;
    sScreens[1] = sTheScreen;
    ((void **)&sRasterizer->mScreens)[1] = sScreens;
    ((void **)&sRasterizer->mScreens)[2] = ((void **)&sRasterizer->mScreens)[3] = sScreens + 2;
    active = (GERasterizer **)LowLevel("?sActiveRasterizer@GERasterizer@@1PAV1@A");
    *active = *rasterizer = sRasterizer;
    DAT_00918ea8.mValues.mScreenID = 1;
    *textures = sTextures;
    *models = new GEModelManager(NULL);
    Replace(LowLevel("?FindFile@FSPath@@QAEJABVUString@@AAPAVFSFileSpec@@@Z"), Finds);
    Replace(LowLevel("?Load@GESurface@@QAEJAAVFSFileSpec@@E@Z"), Loads);
    Replace(LowLevel("?SetTexture@GEMaterial@@QAEXPAVGETexture@@K@Z"), TakesTexture);
    sVirtuals[0x44 / 4] = (U32)Placed;
    memset((EEE3DVolcano *)sVolcano, 0, sizeof(EEE3DVolcano));  // its vectors, that the other side's run left
    *(U32 **)(EEE3DVolcano *)sVolcano = sVirtuals;
    sVolcano->mEffect = sEffect;
    sVolcano->mGraphic = sGraphic;
    sGraphic->mTextures[0] = (GETexture *)0x1234;
    sGraphic->mTextures[1] = (GETexture *)0x5678;

    while (t.Case(60)) {
        side.Make(t.OneIn(2));
        GETerrainMesh &mesh = side.mMap->mTerrainMesh;
        bool isLow = t.OneIn(6);                    // all of the ground is under 0
        for (x = 0; isLow && x <= side.mMap->mSize; x++) {
            for (y = 0; y <= side.mMap->mSize; y++) {
                if (mesh.GetIsValidPoint(x, y))
                    mesh.SetZ(x, y, -1.0f - (float)fabs(mesh.GetZ(x, y)));
            }
        }
        // six tiles of the map, at its edge now and then
        S32 left;
        S32 top;
        bool isInside;
        do {
            left = t.Random(0, side.mMap->mSize);
            top = t.Random(5, side.mMap->mSize);
            isInside = true;
            for (x = left; x <= left + 6; x++) {
                for (y = top - 5; y <= top + 1; y++) {
                    if (!mesh.GetIsValidPoint(x, y) || x < left + 6 && y <= top && !mesh.GetIsValidTile(x, y))
                        isInside = false;
                }
            }
        } while (!isInside);
        float part = t.Random(0, 3) * 0.25f;
        sVolcano->mArea = GERectangle(left + part, top + part, left + part + 6.0f, top + part - 6.0f);
        sVolcano->mCenter.SetX(left + part + 3.0f);
        sVolcano->mCenter.SetY(top + part - 2.0f);
        sVolcano->mCenter.SetZ(t.RandomFloat(-1.0f, 1.0f));
        sEffect->mField_7c = t.RandomFloat(0.5f, 12.0f);
        for (y = 0; y < kPicture; y++) {
            for (x = 0; x < kRowPixels; x++)
                sPixels[y][x] = t.OneIn(8) ? 0xffffffff : t.Random();
        }
        sSurface[1] = 2;                            // references: it isn't deleted

        t.Put((sVolcano->*make)());

        GEModel *model = sVolcano->mModel;
        GEVertexArray *vertices = model->GetVertexArray(0);
        GEPolygonArray *polygons = model->GetPolygonArray(0);
        t.Put(sSurface[1]);
        t.Put(model->GetReferenceCount());
        t.Put(vertices->GetSize());
        for (U32 i = 0; i < vertices->GetSize(); i++)
            t.Put(&((Vertices *)vertices)->At(i), sizeof(ArrayVertex));
        t.Put(polygons->GetSize());
        for (i = 0; i < polygons->GetSize(); i++) {
            t.Put(polygons->GetVertexIndex1(i));
            t.Put(polygons->GetVertexIndex2(i));
            t.Put(polygons->GetVertexIndex3(i));
        }
        GEMaterial *material = model->GetMaterial(0);
        t.Put(material->GetPolygonStartingIndex(0));
        t.Put(material->GetPolygonRangeLength(0));
        t.Put(material->GetVertexStartingIndex());
        t.Put(material->GetVertexRangeLength());
        t.Put(model->GetBoundingRadius(0));
        t.Put(&model->GetCenterPoint(), sizeof(GE3DPoint));
        t.Put((U32)sVolcano->mPoints.size());
        t.Put(&sVolcano->mPoints[0], sVolcano->mPoints.size() * sizeof(GE3DPoint));
        t.Put((U32)sVolcano->mHeights.size());
        t.Put(&sVolcano->mHeights[0], sVolcano->mHeights.size() * sizeof(float));
        t.Put(&sVolcano->mTransformation, 3 * 4 * sizeof(float));
        t.Put(&sVolcano->mCenter, sizeof(GE3DPoint));
        t.Put(sVolcano->mRadius);
    }
}
