// The models: GEModel, its tools' optimizers and levels of detail, and
// GERhombus, with a renderer that only keeps vertices and triangles.
#include "../difftest/Difftest.h"
#include "../ee/Replace.h"

#include "../../src/lle/FSFileSpec.h"

#define private public
#include "../../src/lle/GEModel.h"
#include "../../src/lle/GEModelManager.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GERhombus.h"
#include "../../src/lle/GETextureManager.h"
#include "Arrays.h"

#include <string.h>

// --- the renderer

// A GERasterizer with the two functions that are needed, in their slots
struct Arrays {
    GEPolygonArray *CreatePolygonArray(U32 size) { return new Polygons(size); }
    GEVertexArray *CreateVertexArray(U32 type, U32 size) { return new Vertices(type, size); }
};

enum { kSlotCount = 80 };

static void UseRenderer(Test &t)
{
    static void *slots[kSlotCount];
    static void *object[sizeof(GERasterizer) / sizeof(void *)];
    GERasterizer **active;

    slots[SLOT(10, &GERasterizer::CreatePolygonArray)] = MemberAddress(&Arrays::CreatePolygonArray);
    slots[SLOT(11, &GERasterizer::CreateVertexArray)] = MemberAddress(&Arrays::CreateVertexArray);
    object[0] = slots;
    ((GERasterizer *)object)->SetScreenID(1);
    t.Find("GERasterizer::sActiveRasterizer", active);
    *active = (GERasterizer *)object;
}

// --- models

struct ModelSide {
    void (GEModel::*mConstruct)(GEModelManager *);
    void (GEModel::*mMake)(U32, U32, U32, U32, U32, U32, const UString &, U32, GEModelManager *);
    void (GEModel::*mDestroy)();

    ModelSide(Test &t)
    {
        UseRenderer(t);
        t.Find("??0GEModel@@IAE@PAVGEModelManager@@@Z", mConstruct);
        t.Find("??0GEModel@@IAE@KKKKKKABVUString@@KPAVGEModelManager@@@Z", mMake);
        t.Find("GEModel::~GEModel", mDestroy);
    }

    GEModel *Construct()
    {
        GEModel *model = (GEModel *)operator new(sizeof(GEModel));
        (model->*mConstruct)(0);
        return model;
    }
    void Delete(GEModel *model)
    {
        (model->*mDestroy)();
        operator delete(model);
    }

    // Each material has a grid of vertices, in a random order and not quite
    // flat, and some or all of its triangles
    GEModel *Make(Test &t, U32 materialCount, S32 largest)
    {
        U32 widths[8];
        U32 heights[8];
        U32 orders[8][64];
        U32 vertexCount = 0;
        U32 polygonCount = 0;
        U32 i;
        for (i = 0; i < materialCount; i++) {
            widths[i] = t.Random(2, largest);
            heights[i] = t.Random(2, largest);
            U32 count = widths[i] * heights[i];
            for (U32 j = 0; j < count; j++) {
                U32 other = t.Random(0, j);
                orders[i][j] = orders[i][other];
                orders[i][other] = j;
            }
            vertexCount += count;
            polygonCount += (widths[i] - 1) * (heights[i] - 1) * 2;
        }
        U32 frameCount = t.Random(1, 3);
        U32 tagPointCount = t.Random(0, 3);
        GEModel *model = (GEModel *)operator new(sizeof(GEModel));
        (model->*mMake)(polygonCount, vertexCount, materialCount, tagPointCount, frameCount, 0, UString("model"),
                        t.Random(0, 1), 0);
        memset(model->mClipToPlane, 0, sizeof(model->mClipToPlane));
        model->mCenterPoint = GE3DPoint(0.0f, 0.0f, 0.0f);

        U32 vertexStart = 0;
        U32 polygonStart = 0;
        float bumps = t.OneIn(3) ? 0.0f : 0.5f;
        for (i = 0; i < materialCount; i++) {
            U32 width = widths[i];
            U32 height = heights[i];
            U32 *order = orders[i];
            GEMaterial *material = model->mMaterials[i];
            material->SetName(UString(t.OneIn(3) ? "player color" : "other"));
            material->SetOpacity(t.RandomFloat(0.0f, 1.0f));
            float red = t.RandomFloat(0.0f, 1.0f);
            float green = t.RandomFloat(0.0f, 1.0f);
            material->SetColor(GEColor(red, green, 0.5f));
            material->SetTextureIndex(t.Random(0, 3));
            material->SetVertexStartingIndex(vertexStart);
            material->SetVertexRangeLength(width * height);
            material->SetPolygonStartingIndex(polygonStart, 0);
            for (U32 frame = 0; frame < frameCount; frame++) {
                for (U32 j = 0; j < width * height; j++) {
                    GEVertexArray *vertices = model->mVertexArrays[frame];
                    U32 at = vertexStart + order[j];
                    // now and then two in the same place
                    float x = (KEPT)(j % width) + t.RandomFloat(-bumps, bumps);
                    float y = (KEPT)(j / width) + t.RandomFloat(-bumps, bumps);
                    float z = t.RandomFloat(-bumps, bumps);
                    GE3DPoint point(x,
                                    y,
                                    z);
                    if (j > 0 && t.OneIn(20))
                        vertices->GetPoint(point, vertexStart + order[j - 1]);
                    float normalX = t.RandomFloat(-1.0f, 1.0f);
                    float normalY = t.RandomFloat(-1.0f, 1.0f);
                    float u = t.RandomFloat(0.0f, 1.0f);
                    float v = t.RandomFloat(0.0f, 1.0f);
                    vertices->SetVertex(GEColor(0.25f, 0.5f, 1.0f), point,
                                        GEVector(normalX, normalY, 0.5f),
                                        GETextureCoordinate(u, v),
                                        1.0f, at);
                }
            }
            U32 count = 0;
            for (U32 y = 0; y + 1 < height; y++) {
                for (U32 x = 0; x + 1 < width; x++) {
                    U32 corner = y * width + x;
                    GEPolygonArray *polygons = model->mPolygonArrays[0];
                    polygons->SetVertexIndices(polygonStart + count++, order[corner], order[corner + 1],
                                               order[corner + width]);
                    polygons->SetVertexIndices(polygonStart + count++, order[corner + 1], order[corner + width + 1],
                                               order[corner + width]);
                }
            }
            material->SetPolygonRangeLength(count, 0);
            vertexStart += width * height;
            polygonStart += count;
            model->mTextureFilenames[i] = t.OneIn(2) ? "first" : "second";
        }
        for (U32 frame = 0; frame < frameCount; frame++) {
            GETransformation &transform = model->mInternalTransforms[frame];
            for (int row = 0; row < 4; row++)
                for (int column = 0; column < 4; column++)
                    transform.mElements[row][column] = row == column ? 1.0f : 0.0f;
            for (i = 0; i < tagPointCount; i++) {
                float x = t.RandomFloat(-9.0f, 9.0f);
                model->mTagPoints[frame][i] = GE3DPoint(x, 1.0f, t.RandomFloat(-9.0f, 9.0f));
            }
        }
        for (i = 0; i < tagPointCount; i++) {
            char name[8];
            t.RandomText(name, 4, "abc");
            model->mTagPointNames[i] = name;
        }
        return model;
    }
};

static void PutModel(Test &t, GEModel *model)
{
    U32 i;
    U32 j;
    t.Put((const char *)model->mName);
    t.PutFloats(&model->mCenterPoint, sizeof(GE3DPoint));
    t.Put(&model->mGraphicsScale, 5 * sizeof(U32));     // to the next frame
    t.Put(&model->mSubModelCount, 7 * sizeof(U32));     // the counts
    t.Put(model->mSharedFrames.size());
    t.Put(model->mParentModel == 0);
    for (i = 0; i < model->mFrameCount; i++) {
        t.PutFloats(&model->mInternalTransforms[i], sizeof(GETransformation));
        t.PutFloats(&model->mBoundingBoxes[i], sizeof(GEBoundingBox));
        t.Put(model->mBoundingRadii[i]);
        // which frames share
        for (j = 0; j <= i; j++) {
            t.Put(model->mVertexArrays[i] == model->mVertexArrays[j]);
            t.Put(model->mTagPoints[i] == model->mTagPoints[j]);
        }
        Vertices *vertices = (Vertices *)model->mVertexArrays[i];
        t.Put(vertices->mType);
        t.PutFloats(vertices->mVertices, vertices->mSize * sizeof(ArrayVertex));
        if (model->mTagPointCount > 0)
            t.PutFloats(model->mTagPoints[i], model->mTagPointCount * sizeof(GE3DPoint));
    }
    t.Put(model->mGraphicsBoundingBox == model->mBoundingBoxes);
    t.Put(model->mGraphicsTagPoints == model->mTagPoints[0]);
    for (i = 0; i < model->mLODCount; i++) {
        Polygons *polygons = (Polygons *)model->mPolygonArrays[i];
        t.Put(polygons == 0);
        if (polygons != 0) {
            t.Put(polygons->mSize);
            t.Put(polygons->mVertices, polygons->mSize * 12);
        }
    }
    for (i = 0; i < model->mMaterialCount; i++) {
        GEMaterial *material = model->mMaterials[i];
        t.Put((const char *)material->mName);
        t.PutFloats(&material->mColor, sizeof(GEColor));
        t.Put(material->mOpacity);
        t.Put(material->mTextureCount);
        t.Put(material->mTextureIndex);
        t.Put(material->mVertexStartingIndex);
        t.Put(material->mVertexRangeLength);
        t.Put(material->mPolygonStartingIndices, material->mLODCount * sizeof(U32));
        t.Put(material->mPolygonRangeLengths, material->mLODCount * sizeof(U32));
        t.Put((const char *)model->mTextureFilenames[i]);
    }
    for (i = 0; i < model->mTagPointCount; i++)
        t.Put((const char *)model->mTagPointNames[i]);
}

DIFFTEST(ModelAllocate, "GEModel::AllocateInternalData")
{
    S32 (GEModel::*allocate)(U32, GEModel::FrameMap &);
    t.Function(allocate);
    ModelSide side(t);
    while (t.Case(3000)) {
        GEModel *model = side.Construct();
        GEModel::FrameMap shared;
        U32 frameCount = t.Random(1, 6);
        for (U32 i = 0; i + 1 < frameCount; i++) {
            // the frame it shares with comes later and has its own
            if (t.OneIn(4))
                shared[i] = frameCount - 1 - i;
        }
        model->mPolygonCount = t.Random(0, 9);
        model->mVertexCount = t.Random(0, 9);
        model->mMaterialCount = t.Random(1, 4);     // none crashes when the names are deleted
        model->mTagPointCount = t.OneIn(3) ? 0 : t.Random(1, 4);
        model->mFrameCount = frameCount;
        model->mSubModelCount = t.Random(0, 3);
        model->mLODCount = t.Random(1, 3);
        // no memory for one of the arrays that are checked. The renderer's
        // take two each, and there are two arrays that aren't. The last are the
        // materials' array and the first material
        bool fails = shared.empty() && t.OneIn(2);
        if (fails && t.IsNotForPort())
            continue;
        U32 which = t.Random(1, model->mTagPointCount > 0 ? 7 + frameCount : 7);
        if (fails)
            gSystem.mFailingNew = 1 + 2 * frameCount + 1 + 2 + which;
        S32 result = (model->*allocate)(t.Random(0, 1), shared);
        gSystem.mFailingNew = 0;
        t.Put(result);
        if (result == 0 && !fails) {
            PutModel(t, model);
            side.Delete(model);
        } else {
            // what's half there can't be deleted: compared by the heap
            t.Put(model->mInternalTransforms == 0);
            t.Put(model->mTagPoints == 0);
            t.Put(model->mTextureFilenames == 0);
            t.Put(model->mTagPointNames == 0);
        }
    }
}

DIFFTEST(ModelCopy, "??0GEModel@@QAE@ABV0@@Z")
{
    void (GEModel::*copy)(const GEModel &);
    t.Function(copy);
    ModelSide side(t);
    while (t.Case(500)) {
        GEModel *model = side.Make(t, t.Random(1, 3), 4);
        S32 i;
        for (i = t.Random(0, 5); i > 0; i--) {
            U32 shared = t.Random(50, 60);
            model->mSharedFrames[shared] = t.Random(0, 9);
        }
        // a number of its own in each field that is only copied
        float number = 1.0f;
        for (float *field = (float *)&model->mPreModelTransform; field < (float *)&model->mName; field++)
            *field = number += 1.0f;
        for (i = 0; i < 5; i++)                 // to the next frame
            ((U32 *)&model->mGraphicsScale)[i] = 100 + i;
        U32 *legacy;
        for (legacy = (U32 *)&model->mLegacyPolygons; legacy <= &model->mLegacyGroupCount; legacy++)
            *legacy = 200 + (legacy - (U32 *)&model->mLegacyPolygons);
        for (i = 0; i < kClipPlaneCount; i++)
            model->mClipToPlane[i] = t.OneIn(2);
        model->mManager = (GEModelManager *)300;
        model->mSubModels = (GEModel **)301;
        model->mParentModel = (GEModel *)302;
        GEModel *copied = (GEModel *)operator new(sizeof(GEModel));
        (copied->*copy)(*model);
        U32 differing = 0;                      // but the first field, the table of virtual functions
        for (i = sizeof(void *) / 4; i < sizeof(GEModel) / 4; i++) {
            if (i < ((U32 *)&model->mName - (U32 *)model) || i >= ((U32 *)&model->mInternalTransforms - (U32 *)model)) {
                bool isSame = ((U32 *)copied)[i] == ((U32 *)model)[i];
                t.PutOwn(isSame);
                differing += !isSame;
            }
        }
        t.Put(differing);
        for (legacy = (U32 *)&model->mLegacyPolygons; legacy <= &model->mLegacyGroupCount; legacy++)
            *legacy = 0;
        model->mManager = 0;
        model->mSubModels = 0;
        model->mParentModel = copied->mParentModel = 0;
        t.PutOwn(&model->mSharedFrames, 2);
        t.PutOwn(&copied->mSharedFrames, 2);
        PutModel(t, copied);
        GEModel::FrameMap::iterator frame;
        for (frame = copied->mSharedFrames.begin(); frame != copied->mSharedFrames.end(); ++frame) {
            t.Put(frame->first);
            t.Put(frame->second);
        }
        t.Put(memcmp(&model->mInternalTransforms, &copied->mInternalTransforms,
                     (char *)(&model->mLegacyGroupCount + 1) - (char *)&model->mInternalTransforms) == 0);
        // the arrays are both's: only one is deleted
        side.Delete(model);
    }
}

DIFFTEST(ModelVerify, "GEModel::Verify")
{
    bool (GEModel::*verify)() const;
    t.Function(verify);
    ModelSide side(t);
    void (GEModel::*setSubModel)(GEModel *, U32);
    t.Find("GEModel::SetSubModel", setSubModel);
    while (t.Case(5000)) {
        GEModel *model = side.Make(t, t.Random(1, 3), 3);
        GEModel *below[2] = { 0, 0 };
        if (t.OneIn(2)) {
            model->mSubModels = new GEModel *[2];
            model->mSubModels[0] = model->mSubModels[1] = 0;
            model->mSubModelCount = 2;
            for (int i = 0; i < 2; i++)
                model->mSubModels[i] = below[i] = side.Make(t, 1, 2);
        }
        t.Put((model->*verify)());
        model->mSubModelCount = 0;
        for (int i = 0; i < 2; i++) {
            if (below[i] != 0)
                side.Delete(below[i]);
        }
        side.Delete(model);
    }
}

static U32 sNativeErrors;

static U32 GetNativeError()
{
    return ++sNativeErrors;
}

DIFFTEST(ModelLoad, "GEModel::Load")
{
    Replace(t, "ESGetNativeError", (void *)GetNativeError);
    S32 (GEModel::*load)(FSFileSpec &, GEModel::FrameMap &, bool);
    S32 (GEModel::*save)(FSFileSpec &);
    t.Function(load);
    t.Find("GEModel::Save", save);
    ModelSide side(t);
    char path[MAX_PATH];
    while (t.Case(400)) {
        strcpy(path, t.EmptyDirectory());
        strcat(path, "model.cem");
        UString name(path);
        FSFileSpec file(name);
        GEModel *model = side.Make(t, t.Random(1, 3), 4);
        U32 written;
        t.Put(file.Create());
        file.Close();
        t.Put(file.Open(2));
        if (t.OneIn(3))
            file.Write("abc", 3, written);          // it doesn't have to be at the start
        S32 start = 0;
        file.GetPosition(start);
        t.Put((model->*save)(file));
        PutModel(t, model);                         // Save works some things out
        side.Delete(model);
        U32 length = 0;
        file.GetLength(length);
        file.Close();
        t.Put(length);

        // Now and then a file that isn't a model's or has another version. None
        // that's too short: Load goes on with what its variables happen to hold
        if (t.OneIn(4)) {
            HANDLE handle = CreateFile(path, GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, 0, 0);
            DWORD count;
            SetFilePointer(handle, start + t.Random(0, 7), 0, FILE_BEGIN);
            WriteFile(handle, "\x05", 1, &count, 0);
            CloseHandle(handle);
        }
        bool isOpen = !t.OneIn(10);
        if (isOpen)
            t.Put(file.Open(t.OneIn(8) ? 2 : 1));       // one that can't be read, too
        // from memory it reads from the file's place on, and starts at 0
        bool fromMemory = isOpen && start == 0 && t.OneIn(2);
        file.SetPosition(start, 0, false);
        GEModel *loaded = side.Construct();
        loaded->mFrameCount = 0;
        loaded->mSubModelCount = 0;
        loaded->mLODCount = 0;
        loaded->mMaterials = 0;
        GEModel::FrameMap shared;
        S32 result = (loaded->*load)(file, shared, fromMemory);
        t.Put(result);
        t.Put(sNativeErrors);
        t.Put(shared.size());
        S32 position = 0;
        file.GetPosition(position);
        t.Put(position);
        if (result == 0 && loaded->mFrameCount > 0)
            PutModel(t, loaded);
        side.Delete(loaded);
        if (isOpen)
            file.Close();
        sNativeErrors = 0;
    }
    t.EmptyDirectory();
}

DIFFTEST(ModelConvert, "GEModel::ConvertLegacyModel")
{
    S32 (GEModel::*convert)();
    S32 (GEModel::*allocate)(U32, GEModel::FrameMap &);
    t.Function(convert);
    t.Find("GEModel::AllocateInternalData", allocate);
    ModelSide side(t);
    while (t.Case(1500)) {
        GEModel *model = side.Construct();
        GEModel::FrameMap shared;
        U32 polygonCount = t.Random(1, 24);
        U32 vertexCount = t.Random(3, 20);
        U32 pointCount = t.Random(1, 10);
        U32 materialCount = t.Random(1, 3);
        U32 groupCount = t.Random(0, 2);
        U32 frameCount = t.Random(1, 4);
        U32 i;
        U32 j;
        for (i = 0; i + 1 < frameCount; i++) {
            if (t.OneIn(4))
                shared[i] = frameCount - 1 - i;
        }
        model->mPolygonCount = polygonCount;
        model->mVertexCount = vertexCount;
        model->mMaterialCount = materialCount;
        model->mFrameCount = frameCount;
        model->mSubModelCount = 0;
        t.Put((model->*allocate)(0, shared));
        memset(model->mClipToPlane, 0, sizeof(model->mClipToPlane));
        model->mCenterPoint = GE3DPoint(0.0f, 0.0f, 0.0f);

        model->mLegacyPolygonCount = polygonCount;
        model->mLegacyVertexCount = vertexCount;
        model->mLegacyPointCount = pointCount;
        model->mLegacyGroupCount = groupCount;
        model->mLegacyPolygons = new GEModel::LegacyPolygon[polygonCount];
        model->mLegacyVertexPoints = new U32[vertexCount];
        model->mLegacyNormals = new GEVector *[frameCount];
        model->mLegacyPoints = new GE3DPoint *[frameCount];
        model->mLegacyMaterialPolygons = new GEModel::LegacyPolygonList[materialCount];
        model->mLegacyGroups = new GEModel::LegacyPolygonList[groupCount];
        for (i = 0; i < frameCount; i++) {
            model->mLegacyNormals[i] = new GEVector[vertexCount];
            model->mLegacyPoints[i] = new GE3DPoint[pointCount];
            for (j = 0; j < vertexCount; j++)
                model->mLegacyNormals[i][j] = GEVector(t.RandomFloat(-1.0f, 1.0f), (KEPT)i, (KEPT)j);
            for (j = 0; j < pointCount; j++)
                model->mLegacyPoints[i][j] = GE3DPoint(t.RandomFloat(-9.0f, 9.0f), (KEPT)i, (KEPT)j);
        }
        for (i = 0; i < vertexCount; i++)
            model->mLegacyVertexPoints[i] = t.Random(0, pointCount - 1);
        // few different coordinates, so that some corners agree
        S32 variety = t.Random(0, 3);
        for (i = 0; i < polygonCount; i++) {
            for (j = 0; j < 3; j++) {
                float u = (KEPT)t.Random(0, variety);
                model->mLegacyPolygons[i].mTextureCoordinates[j] = GETextureCoordinate(u, (KEPT)t.Random(0, 1));
                model->mLegacyPolygons[i].mVertices[j] = t.Random(0, vertexCount - 1);
            }
        }
        // each triangle is in one material, and in a group or none
        for (i = 0; i < materialCount; i++) {
            model->mLegacyMaterialPolygons[i].mPolygons = new U32[polygonCount];
            model->mLegacyMaterialPolygons[i].mCount = 0;
            model->mMaterials[i]->SetName(UString(i == 0 ? "one" : "another"));
            model->mTextureFilenames[i] = t.OneIn(2) ? "first" : "second";
        }
        for (i = 0; i < groupCount; i++) {
            model->mLegacyGroups[i].mPolygons = new U32[polygonCount];
            model->mLegacyGroups[i].mCount = 0;
        }
        S32 grouped = t.Random(1, 4);
        for (i = 0; i < polygonCount; i++) {
            U32 of = t.Random(0, materialCount - 1);
            GEModel::LegacyPolygonList &list = model->mLegacyMaterialPolygons[of];
            list.mPolygons[list.mCount++] = i;
            // all of the first material's now and then
            if (groupCount > 0 && (t.OneIn(grouped) || (of == 0 && grouped == 2))) {
                GEModel::LegacyPolygonList &group = model->mLegacyGroups[t.Random(0, groupCount - 1)];
                group.mPolygons[group.mCount++] = i;
            }
        }
        // the function leaves these, and its first array of vertex arrays
        U32 *left[3];
        for (i = 0; i < materialCount; i++)
            left[i] = model->mLegacyMaterialPolygons[i].mPolygons;
        t.Put((model->*convert)());
        for (i = 0; i < materialCount; i++)
            delete[] left[i];
        PutModel(t, model);
        side.Delete(model);
    }
}

DIFFTEST(ModelLOD, "GEModel::ComputeLODReduction")
{
    void (GEModel::*compute)(U32);
    t.Function(compute);
    ModelSide side(t);
    while (t.Case(1500)) {
        GEModel *model = side.Make(t, t.Random(1, 3), 4);
        (model->*compute)(t.Random(0, 5));
        if (t.OneIn(5))
            (model->*compute)(t.Random(1, 4));      // once more
        PutModel(t, model);
        side.Delete(model);
    }
}

struct TriangleList {
    U32 (*mTriangles)[3];
    U32 mCount;
};

DIFFTEST(ModelTriOrder, "GEModel::ComputeInitialTriOrdering")
{
    void (GEModel::*order)(TriangleList &);
    t.Function(order);
    ModelSide side(t);
    GEModel *model = side.Construct();
    while (t.Case(3000)) {
        U32 triangles[40][3];
        TriangleList list = { triangles, t.Random(0, 40) };
        S32 last = t.Random(2, 30);
        for (U32 i = 0; i < list.mCount; i++)
            for (int j = 0; j < 3; j++)
                triangles[i][j] = t.Random(0, last);
        // One with the same vertex twice gets both sides to count beyond 0
        for (U32 k = 0; k < list.mCount; k++) {
            while (triangles[k][1] == triangles[k][0])
                triangles[k][1] = t.Random(0, last);
            while (triangles[k][2] == triangles[k][0] || triangles[k][2] == triangles[k][1])
                triangles[k][2] = t.Random(0, last);
        }
        (model->*order)(list);
        t.Put(triangles, list.mCount * 12);
    }
}

DIFFTEST(ModelMemory, "GEModel::OptimizeMemoryCoherency")
{
    void (GEModel::*optimize)(S32);
    t.Function(optimize);
    ModelSide side(t);
    while (t.Case(400)) {
        GEModel *model = side.Make(t, t.Random(1, 2), 4);
        gSystem.mTime = t.Random();
        (model->*optimize)(t.Random(0, 12));
        PutModel(t, model);
        side.Delete(model);
    }
}

// --- the managers

DIFFTEST(ModelManagerCopy, "??0GEModelManager@@QAE@ABV0@@Z")
{
    void (GEModelManager::*copy)(const GEModelManager &);
    void (GEModelManager::*construct)(FSPath *);
    void (GEModelManager::*destroy)();
    t.Function(copy);
    t.Find("??0GEModelManager@@QAE@PAVFSPath@@@Z", construct);
    t.Find("GEModelManager::~GEModelManager", destroy);
    while (t.Case(500)) {
        char name[8];
        GEModelManager *manager = (GEModelManager *)operator new(sizeof(GEModelManager));
        GEModelManager *copied = (GEModelManager *)operator new(sizeof(GEModelManager));
        (manager->*construct)(0);
        for (S32 i = t.Random(0, 20); i > 0; i--) {
            t.RandomText(name, 3, "abc");
            manager->mModels[UString(name)] = (GEModel *)t.Random();
        }
        manager->mMemoryFootprint = t.Random();
        (copied->*copy)(*manager);
        t.PutOwn(&copied->mModels, 2);
        t.Put(copied->mModels.size());
        GEModelManager::ModelMap::iterator model;
        for (model = copied->mModels.begin(); model != copied->mModels.end(); ++model) {
            t.Put((const char *)model->first);
            t.Put((U32)(UPTR)model->second);
        }
        t.Put(copied->mModelPath == 0);
        t.Put(copied->mCriticalSection == manager->mCriticalSection);
        t.Put(copied->mMemoryFootprint);
        manager->mModels.clear();
        (manager->*destroy)();
        operator delete(manager);
        operator delete(copied);
    }
}

DIFFTEST(TextureManagerCopy, "??0GETextureManager@@QAE@ABV0@@Z")
{
    void (GETextureManager::*copy)(const GETextureManager &);
    void (GETextureManager::*construct)(FSPath *);
    void (GETextureManager::*destroy)();
    t.Function(copy);
    t.Find("??0GETextureManager@@QAE@PAVFSPath@@@Z", construct);
    t.Find("GETextureManager::~GETextureManager", destroy);
    while (t.Case(500)) {
        char name[8];
        GETextureManager *manager = (GETextureManager *)operator new(sizeof(GETextureManager));
        GETextureManager *copied = (GETextureManager *)operator new(sizeof(GETextureManager));
        (manager->*construct)(0);
        for (S32 i = t.Random(0, 20); i > 0; i--) {
            t.RandomText(name, 3, "abc");
            manager->mTextures[UString(name)] = (GETexture *)t.Random();
        }
        manager->mMemoryFootprint = t.Random();
        manager->mScreen = (GEScreen *)t.Random();
        (copied->*copy)(*manager);
        t.PutOwn(&copied->mTextures, 2);
        t.Put(copied->mTextures.size());
        GETextureManager::TextureMap::iterator texture;
        for (texture = copied->mTextures.begin(); texture != copied->mTextures.end(); ++texture) {
            t.Put((const char *)texture->first);
            t.Put((U32)(UPTR)texture->second);
        }
        t.Put(copied->mTexturePath == 0);
        t.Put(copied->mCriticalSection == manager->mCriticalSection);
        t.Put((U32)(UPTR)copied->mScreen);
        t.Put(copied->mMemoryFootprint);
        manager->mTextures.clear();
        (manager->*destroy)();
        operator delete(manager);
        operator delete(copied);
    }
}

// --- GERhombus

DIFFTEST(RhombusRotation, "GERhombus::ComputeRotation")
{
    void (GERhombus::*rotate)();
    void (GERhombus::*construct)();
    void (GERhombus::*destroy)();
    t.Function(rotate);
    t.Find("GERhombus::GERhombus", construct);
    t.Find("GERhombus::~GERhombus", destroy);
    UseRenderer(t);
    GERhombus *rhombus = (GERhombus *)operator new(sizeof(GERhombus));
    (rhombus->*construct)();
    while (t.Case(50000)) {
        float left = t.RandomFloat(-900.0f, 900.0f);
        float top = t.RandomFloat(-900.0f, 900.0f);
        float right = t.RandomFloat(-900.0f, 900.0f);
        float bottom = t.RandomFloat(-900.0f, 900.0f);
        rhombus->mRectangle = GERectangle(left, top,
                                          right, bottom);
        rhombus->mRotation = t.OneIn(4) ? 0.0f : t.RandomFloat(-7.0f, 7.0f);
        float z = t.RandomFloat(-1.0f, 1.0f);               // first, as VC6 does it; others don't in one statement
        ((Vertices *)rhombus->mVertexArray)->mVertices[t.Random(0, 3)].mPoint.SetZ(z);
        (rhombus->*rotate)();
        t.PutFloats(((Vertices *)rhombus->mVertexArray)->mVertices, 4 * sizeof(ArrayVertex));
        t.Put(rhombus->mRotation);
    }
    (rhombus->*destroy)();
    operator delete(rhombus);
}
