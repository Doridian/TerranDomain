// The ground: GETerrainMesh with its texture sets, and the convex hulls that
// say which tiles are in view.
#include "../difftest/Difftest.h"

#include "../../src/lle/FSMemoryFile.h"

#define private public
#include "../../src/lle/GETerrainMesh.h"
#include "../../src/lle/GETexture.h"
#include "../../src/lle/GETextureSet.h"
#include "../../src/lle/GEViewport.h"
#include "../../src/lle/U2DFractal.h"
#define protected public                // none of its virtual functions is
#include "../../src/lle/U2DConvexHull.h"
#undef protected

#include <math.h>
#include <string.h>

enum { kTextures = 24 };
enum { kOriginalPoints = 101 };              // kVisiblePoints, which is larger in the port

// the vertices as the original has them: the port's have a member more
static void PutVertices(Test &t, const GETerrainMesh::GETMRenderVertex *vertices, U32 count)
{
#ifdef PORT
    const U32 size = offsetof(GETerrainMesh::GETMRenderVertex, mClipFlags) + sizeof vertices->mClipFlags;
    std::vector<char> packed(count * size);
    for (U32 i = 0; i < count; i++)
        memcpy(&packed[i * size], (const void *)&vertices[i], size);
    t.PutFloats(&packed[0], count * size);
#else
    t.PutFloats(vertices, count * sizeof(GETerrainMesh::GETMRenderVertex));
#endif
}

// --- a mesh of this side

class MeshSide {
public:
    MeshSide(Test &t) : mTest(t)
    {
        t.Find("??0GETerrainMesh@@QAE@XZ", mConstruct);
        t.Find("GETerrainMesh::~GETerrainMesh", mDestroy);
        t.Find("GETerrainMesh::CreateFlatMesh", mCreateFlatMesh);
        t.Find("GETerrainMesh::ComputeVertexNormal", mComputeVertexNormal);
        t.Find("??0GETextureSet@@QAE@KKK@Z", mConstructSet);
        mMesh = (GETerrainMesh *)operator new(sizeof(GETerrainMesh));
        (mMesh->*mConstruct)();
        // only counted, and compared by their addresses
        memset(mTextures, 0, sizeof mTextures);
        for (int i = 0; i < kTextures; i++)
            GetTexture(i)->mReferenceCount = 1 << 20;
    }
    ~MeshSide()
    {
        (mMesh->*mDestroy)();
        operator delete(mMesh);
        for (int i = 0; i < kTextures; i++)
            mTest.Put(GetTexture(i)->mReferenceCount);
    }

    GETexture *GetTexture(U32 index) { return (GETexture *)mTextures[index]; }
    S32 GetTextureIndex(GETexture *texture)
    {
        return texture == 0 ? -1 : (S32)(((char *)texture - (char *)mTextures) / sizeof mTextures[0]);
    }

    void Create(S32 largest)
    {
        S32 width = mTest.Random(1, largest);
        (mMesh->*mCreateFlatMesh)(width, mTest.Random(1, largest));
    }
    // heights, whole numbers and equal ones often among them
    void SetHeights()
    {
        S32 kind = mTest.Random(0, 3);
        float reach = mTest.RandomFloat(0.1f, 12.0f);
        for (U32 y = 0; y < mMesh->mPointRowCount; y++) {
            GETerrainMesh::GETMPointRow &row = mMesh->mPointRows[y];
            for (U32 i = 0; i < row.mLength; i++) {
                float z = 0.0f;
                if (kind == 1 || (kind == 2 && mTest.OneIn(3)))
                    z = mTest.RandomFloat(-reach, reach);
                else if (kind == 3)
                    z = (KEPT)mTest.Random(-2, 2);
                mMesh->SetZ(row.mStart + i, y, z);
                row.mPoints[i].mColorIndex = (unsigned char)mTest.Random(0, 255);
            }
        }
    }
    void SetNormals()
    {
        for (U32 y = 0; y < mMesh->mPointRowCount; y++) {
            GETerrainMesh::GETMPointRow &row = mMesh->mPointRows[y];
            for (U32 i = 0; i < row.mLength; i++)
                (mMesh->*mComputeVertexNormal)(row.mStart + i, y);
        }
    }
    void SetTiles(U32 textureSets)
    {
        S32 water = mTest.Random(1, 4);
        S32 other = mTest.Random(1, 6);
        for (U32 y = 0; y < mMesh->mTileRowCount; y++) {
            GETerrainMesh::GETMTileRow &row = mMesh->mTileRows[y];
            for (U32 i = 0; i < row.mLength; i++) {
                row.mTiles[i].mTextureSetID = (unsigned char)(mTest.OneIn(other) ? mTest.Random(0, textureSets - 1) : 0);
                row.mTiles[i].mReferenceCount = (unsigned short)mTest.Random(0, 3);
                row.mTiles[i].mWaterInfo = (unsigned char)(mTest.OneIn(water) ? mTest.Random(0, 31) : 0);
            }
        }
    }
    void AddTextureSets(U32 count)
    {
        while (mMesh->mTextureSets.size() < count) {
            U32 width = mTest.Random(1, 3);
            U32 height = mTest.Random(1, 3);
            GETextureSet *set = (GETextureSet *)operator new(sizeof(GETextureSet));
            (set->*mConstructSet)(width, height, mTest.Random(1, 4));
            for (U32 x = 0; x < width; x++) {
                for (U32 y = 0; y < height; y++) {
                    GETexture *texture = GetTexture(mTest.Random(0, kTextures - 1));
                    texture->Reference();
                    set->mTextures[x][y] = texture;
                }
            }
            mMesh->mTextureSets.push_back(set);
        }
    }
    void AddColorSets(U32 count)
    {
        while (mMesh->mColorSets.size() < count) {
            std::vector<U32> colors;
            for (S32 i = mTest.Random(1, 9); i > 0; i--)
                colors.push_back(mTest.Random(0, 255));
            mMesh->mColorSets.push_back(colors);
        }
    }

    // --- what has to be the same

    void PutPlane(const GE3DPlane &plane) { mTest.PutFloats(&plane, sizeof plane); }
    void PutGround()
    {
        mTest.PutFloats(&mMesh->mInverseWaterDepth, 4 * sizeof(float));     // to the greatest z
        mTest.Put(&mMesh->mPlayableWidth, (char *)&mMesh->mVisibleWidth - (char *)&mMesh->mPlayableWidth);
        mTest.Put(mMesh->mPointRowCount);
        mTest.Put(mMesh->mTileRowCount);
        mTest.Put(mMesh->mFractalSeed);
        PutPlane(mMesh->mFrontPlane);
        PutPlane(mMesh->mBackPlane);
        PutPlane(mMesh->mLeftPlane);
        PutPlane(mMesh->mRightPlane);
        U32 y;
        U32 i;
        for (y = 0; y < mMesh->mPointRowCount; y++) {
            GETerrainMesh::GETMPointRow &row = mMesh->mPointRows[y];
            mTest.Put(row.mStart);
            mTest.Put(row.mLength);
            for (i = 0; i < row.mLength; i++) {
                mTest.Put(row.mPoints[i].mZ);
                mTest.Put((U32)row.mPoints[i].mColorIndex);
                mTest.PutFloats(row.mPoints[i].mNormal, sizeof(GEVector));
            }
        }
        for (y = 0; y < mMesh->mTileRowCount; y++) {
            GETerrainMesh::GETMTileRow &row = mMesh->mTileRows[y];
            mTest.Put(row.mStart);
            mTest.Put(row.mLength);
            mTest.Put(row.mTiles, row.mLength * sizeof(GETerrainMesh::GETMTile));
        }
    }
    // where one of the visible points would be in the original's array
    U32 GetPlace(U32 place) { return place / kVisiblePoints * kOriginalPoints + place % kVisiblePoints; }
    void PutVisibility(bool (&isVisible)[kVisiblePoints][kVisiblePoints])
    {
        static bool sOriginal[kOriginalPoints][kOriginalPoints];
        for (U32 x = 0; x < kVisiblePoints; x++) {
            for (U32 y = 0; y < kVisiblePoints; y++) {
                if (x < kOriginalPoints && y < kOriginalPoints)
                    sOriginal[x][y] = isVisible[x][y];
                else if (isVisible[x][y])
                    mTest.Put(-1);
            }
        }
        mTest.Put(sOriginal, sizeof sOriginal);
    }
    void PutVertex(GETerrainMesh::GETMRenderVertex *vertex)
    {
        U32 size = sizeof(GETerrainMesh::GETMRenderVertex);
        U32 at = (char *)vertex - (char *)mMesh->mTerrainVertices;
        if (at < sizeof mMesh->mTerrainVertices) {
            mTest.Put(GetPlace(at / size));
            mTest.Put(at % size);
            return;
        }
        at = (char *)vertex - (char *)mMesh->mWaterVertices;
        if (at < sizeof mMesh->mWaterVertices) {
            mTest.Put(100000 + GetPlace(at / size));
            mTest.Put(at % size);
            return;
        }
        for (U32 i = 0; i < mMesh->mEdgeRenderVertices.size(); i++) {
            if (mMesh->mEdgeRenderVertices[i] == vertex) {
                mTest.Put(200000 + i);
                return;
            }
        }
        mTest.Put(-1);
    }
    void PutMaterials(std::vector<GETerrainMesh::GETMMaterial> &materials)
    {
        mTest.Put(materials.size());
        for (U32 i = 0; i < materials.size(); i++) {
            GETerrainMesh::GETMMaterial &material = materials[i];
            mTest.Put(GetTextureIndex(material.mTexture));
            mTest.Put(material.mInsidePolygons.size());
            mTest.Put(material.mClippedPolygons.size());
            mTest.Put(material.mPolygons.size());
            for (U32 j = 0; j < material.mPolygons.size(); j++) {
                GETerrainMesh::GETMPolygon *polygon = material.mPolygons[j];
                S32 ofTerrain = polygon - mMesh->mTerrainPolygons;
                bool isWater = ofTerrain < 0 || ofTerrain >= kTerrainPolygons;
                mTest.Put(isWater ? 100000 + (S32)(polygon - mMesh->mWaterPolygons) : ofTerrain);
                for (int k = 0; k < 3; k++)
                    PutVertex(polygon->mVertices[k]);
                mTest.PutFloats(polygon->mOpacity, sizeof polygon->mOpacity);
                mTest.PutFloats(polygon->mCoordinates, sizeof polygon->mCoordinates);
            }
        }
    }
    void PutVisible()
    {
        PutMaterials(mMesh->mTerrainMaterials);
        PutMaterials(mMesh->mWaterMaterials);
        std::map<GETexture *, U32>::iterator found;
        for (found = mMesh->mTerrainMaterialMap.begin(); found != mMesh->mTerrainMaterialMap.end(); ++found) {
            mTest.Put(GetTextureIndex((*found).first));
            mTest.Put((*found).second);
        }
        U32 i;
        mTest.Put(mMesh->mVisibleTileRows.size());
        for (i = 0; i < mMesh->mVisibleTileRows.size(); i++)
            mTest.Put(&mMesh->mVisibleTileRows[i], sizeof(GETerrainMesh::TileRow));
        mTest.Put(mMesh->mEdgeRenderVertices.size());
        for (i = 0; i < mMesh->mEdgeRenderVertices.size(); i++)
            PutVertices(mTest, mMesh->mEdgeRenderVertices[i], 1);
        mTest.Put(mMesh->mEdgeWorldPoints.size());
        for (i = 0; i < mMesh->mEdgeWorldPoints.size(); i++)
            mTest.PutFloats(&mMesh->mEdgeWorldPoints[i], sizeof(GE3DPoint));
        mTest.Put(&mMesh->mVisibleWidth, 4 * sizeof(U32));
        mTest.Put(mMesh->mVisiblePolyCount);
        mTest.Put(mMesh->mVisibleTileCount);
        PutVisibility(mMesh->mTerrainPointVisibility);
        PutVisibility(mMesh->mWaterPointVisibility);
    }

    Test &mTest;
    GETerrainMesh *mMesh;
    void (GETerrainMesh::*mConstruct)();
    void (GETerrainMesh::*mDestroy)();
    void (GETerrainMesh::*mCreateFlatMesh)(S32, S32);
    void (GETerrainMesh::*mComputeVertexNormal)(U32, U32);
    void (GETextureSet::*mConstructSet)(U32, U32, U32);
    char mTextures[kTextures][sizeof(GETexture)];
};

// a place on the ground, whole and half numbers often
static KEPT Place(Test &t, U32 start, U32 length)
{
    float at = start + t.RandomFloat(0.0f, 0.9999f) * length;
    if (t.OneIn(4))
        at = (KEPT)floor(at);
    else if (t.OneIn(8))
        at = (KEPT)floor(at) + 0.5f;
    return at;
}

DIFFTEST(TerrainConstruct, "??0GETerrainMesh@@QAE@XZ")
{
    void (GETerrainMesh::*construct)();
    void (GETerrainMesh::*destroy)();
    t.Function(construct);
    t.Find("GETerrainMesh::~GETerrainMesh", destroy);
    while (t.Case(3)) {
        GETerrainMesh *mesh = (GETerrainMesh *)operator new(sizeof(GETerrainMesh));
        (mesh->*construct)();
        t.Put(mesh->mTerrainMaterialMap.size());
        t.Put(mesh->mTerrainMaterials.size() + mesh->mWaterMaterials.size() + mesh->mVisibleTileRows.size());
        t.Put(mesh->mTextureSets.size() + mesh->mColorSets.size() + mesh->mEdgeRenderVertices.size()
              + mesh->mEdgeWorldPoints.size());
        // from the colours to the vertices, but the fractal and the rows
        t.PutFloats(&mesh->mWaterColor, BYTES_TO(mesh, mWaterColor, mRightPlane));
        t.PutOwn(mesh->mTerrainPolygons, sizeof mesh->mTerrainPolygons);
        PutVertices(t, mesh->mTerrainVertices[0], kOriginalPoints * kOriginalPoints);
        t.PutOwn(mesh->mWaterPolygons, sizeof mesh->mWaterPolygons);
        PutVertices(t, mesh->mWaterVertices[0], kOriginalPoints * kOriginalPoints);
        t.Put(mesh->mFractal->mSquareDimension);
        t.Put(mesh->mPointRows == 0);
        t.Put(mesh->mTileRows == 0);
        t.PutFloats(&mesh->mInverseWaterDepth, 4 * sizeof(float));
        t.Put(&mesh->mPlayableWidth, (char *)&mesh->mFractalSeed - (char *)&mesh->mPlayableWidth);
        for (U32 x = 0; x < mesh->mFractal->mSquareDimension; x++)
            t.PutFloats(mesh->mFractal->mValues[x], mesh->mFractal->mSquareDimension * sizeof(float));
        (mesh->*destroy)();
        operator delete(mesh);
    }
}

DIFFTEST(TerrainDestroy, "GETerrainMesh::~GETerrainMesh")
{
    void (GETerrainMesh::*destroy)();
    t.Function(destroy);
    while (t.Case(6)) {
        MeshSide side(t);                       // its destructor: the heap is compared
        side.Create(9);
        side.AddTextureSets(t.Random(0, 3));
        side.AddColorSets(t.Random(0, 3));
        S32 i;
        for (i = t.Random(1, 4); i > 0; i--) {
            void *vertex = operator new(sizeof(GETerrainMesh::GETMRenderVertex));
            side.mMesh->mEdgeRenderVertices.push_back((GETerrainMesh::GETMRenderVertex *)vertex);
        }
        // the textures' counts are compared, too
        for (i = t.Random(0, 9); i > 0; i--)
            side.mMesh->mTerrainMaterialMap[t.OneIn(4) ? 0 : side.GetTexture(t.Random(0, kTextures - 1))] = i;
        t.Put(destroy != 0);
    }
}

DIFFTEST(TerrainCreate, "GETerrainMesh::CreateFlatMesh")
{
    void (GETerrainMesh::*create)(S32, S32);
    t.Function(create);
    MeshSide side(t);
    while (t.Case(400)) {
        S32 largest = t.OneIn(10) ? 60 : 9;
        S32 width = t.Random(1, largest);
        (side.mMesh->*create)(width, t.Random(1, largest));
        side.PutGround();
        side.SetHeights();                      // for the next one to throw away
    }
}

DIFFTEST(TerrainShorelines, "GETerrainMesh::ComputeShorelines")
{
    void (GETerrainMesh::*compute)(U32, U32);
    t.Function(compute);
    MeshSide side(t);
    while (t.Case(500)) {
        side.Create(6);
        side.SetTiles(4);
        // a border of dry tiles that aren't the map's, but are in memory: who
        // goes one too far finds a shore there
        U32 rows = side.mMesh->mTileRowCount;
        U32 y;
        U32 i;
        if (rows > 1)
            side.mMesh->mTileRowCount--;
        for (y = 0; y < rows; y++) {
            GETerrainMesh::GETMTileRow &row = side.mMesh->mTileRows[y];
            if (row.mLength > 1)
                row.mTiles[--row.mLength].mWaterInfo = 0;
            if (y >= side.mMesh->mTileRowCount)
                for (i = 0; i < row.mLength; i++)
                    row.mTiles[i].mWaterInfo = 0;
        }
        for (y = 0; y < side.mMesh->mTileRowCount; y++) {
            GETerrainMesh::GETMTileRow &row = side.mMesh->mTileRows[y];
            for (i = 0; i < row.mLength; i++)
                (side.mMesh->*compute)(row.mStart + i, y);
        }
        side.PutGround();
    }
}

DIFFTEST(TerrainMeshZ, "GETerrainMesh::GetMeshZ")
{
    FloatResult (GETerrainMesh::*getMeshZ)(float, float) const;
    t.Function(getMeshZ);
    MeshSide side(t);
    while (t.Case(200)) {
        side.Create(20);
        side.SetHeights();
        for (int i = 0; i < 100; i++) {
            U32 y = t.Random(0, side.mMesh->mTileRowCount - 1);
            GETerrainMesh::GETMTileRow &row = side.mMesh->mTileRows[y];
            float x = Place(t, row.mStart, row.mLength);
            t.PutFloat((side.mMesh->*getMeshZ)(x, Place(t, y, 1)));
        }
    }
}

DIFFTEST(TerrainMeshNormal, "GETerrainMesh::GetMeshNormal")
{
    void (GETerrainMesh::*getMeshNormal)(float, float, GEVector &) const;
    t.Function(getMeshNormal);
    MeshSide side(t);
    while (t.Case(100)) {
        side.Create(12);
        side.SetHeights();
        side.SetNormals();
        for (int i = 0; i < 100; i++) {
            U32 y = t.Random(0, side.mMesh->mTileRowCount - 1);
            GETerrainMesh::GETMTileRow &row = side.mMesh->mTileRows[y];
            GEVector normal;
            float x = Place(t, row.mStart, row.mLength);
            (side.mMesh->*getMeshNormal)(x, Place(t, y, 1), normal);
            t.PutFloats(&normal, sizeof normal);
        }
    }
}

// from above the map, or beside it, to somewhere on it
static GE3DLine RandomLine(Test &t, GETerrainMesh *mesh)
{
    float size = (KEPT)mesh->mPointRowCount;
    float x = t.RandomFloat(-0.2f, 1.2f) * size;
    float y = t.RandomFloat(-0.2f, 1.2f) * size;
    GE3DPoint start(x, y, t.RandomFloat(-3.0f, 30.0f));
    float endX = t.RandomFloat(0.0f, 1.0f) * size;
    float endY = t.RandomFloat(0.0f, 1.0f) * size;
    GE3DPoint end(endX, endY, t.RandomFloat(-15.0f, 5.0f));
    if (t.OneIn(6))                             // along an axis, or straight down
        end.SetX(start.GetX());
    if (t.OneIn(6))
        end.SetY(start.GetY());
    if (t.OneIn(6)) {
        start.SetX((KEPT)floor(start.GetX()));
        start.SetY((KEPT)floor(start.GetY()));
    }
    return GE3DLine(start, end);
}

DIFFTEST(TerrainIntersects, "GETerrainMesh::Intersects")
{
    bool (GETerrainMesh::*intersects)(const GE3DLine &, float &) const;
    t.Function(intersects);
    MeshSide side(t);
    U32 found = 0;
    while (t.Case(200)) {
        side.Create(16);
        side.SetHeights();
        for (int i = 0; i < 50; i++) {
            float at = -7.0f;
            bool result = (side.mMesh->*intersects)(RandomLine(t, side.mMesh), at);
            t.Put(result);
            t.Put(at);
            found += result;
        }
    }
    t.Put(found);
}

DIFFTEST(TerrainTileIntersects, "GETerrainMesh::DoesLineIntersectTile")
{
    bool (GETerrainMesh::*intersects)(const GE3DLine &, U32, U32, float &) const;
    t.Function(intersects);
    MeshSide side(t);
    while (t.Case(200)) {
        side.Create(6);
        side.SetHeights();
        for (int i = 0; i < 50; i++) {
            U32 y = t.Random(0, side.mMesh->mTileRowCount - 1);
            GETerrainMesh::GETMTileRow &row = side.mMesh->mTileRows[y];
            U32 x = row.mStart + t.Random(0, row.mLength - 1);
            if (t.OneIn(12))                    // beside the map
                x = row.mStart + row.mLength + t.Random(-1, 1);
            else if (t.OneIn(20))
                y = side.mMesh->mTileRowCount + t.Random(0, 1);
            // through the tile, or by it
            float startX = x + t.RandomFloat(-9.0f, 9.0f);
            float startY = y + t.RandomFloat(-9.0f, 9.0f);
            GE3DPoint start(startX, startY, t.RandomFloat(5.0f, 30.0f));
            float endX = x + t.RandomFloat(-0.3f, 1.3f);
            float endY = y + t.RandomFloat(-0.3f, 1.3f);
            GE3DPoint end(endX, endY, t.RandomFloat(-15.0f, 1.0f));
            if (t.OneIn(6)) {                   // straight through a corner or an edge
                start.SetX((KEPT)(x + t.Random(0, 1)));
                end.SetX(start.GetX());
            }
            if (t.OneIn(6)) {                   // straight down, on a corner too
                float cornerX = x + t.Random(0, 4) * 0.25f;
                start = GE3DPoint(cornerX, y + t.Random(0, 4) * 0.25f, 16.0f);
                end = GE3DPoint(start.GetX(), start.GetY(), -16.0f);
            }
            float at = -7.0f;
            t.Put((side.mMesh->*intersects)(GE3DLine(start, end), x, y, at));
            t.Put(at);
        }
    }
}

DIFFTEST(TerrainWaterState, "GETerrainMesh::SetGlobalWaterState")
{
    void (GETerrainMesh::*set)(U32, U32, U32, float);
    t.Function(set);
    MeshSide side(t);
    side.AddTextureSets(5);
    side.AddColorSets(5);
    while (t.Case(100)) {
        side.Create(6);
        side.SetHeights();
        U32 textureSet = t.Random(0, 4);
        U32 colorSet = t.Random(0, 4);
        U32 frameTime = t.Random(1, 500);
        (side.mMesh->*set)(textureSet, colorSet, frameTime, t.RandomFloat(0.5f, 20.0f));
        side.PutMaterials(side.mMesh->mWaterMaterials);
        side.PutGround();
        t.Put(side.mMesh->mGlobalWaterSetID);
        t.Put(side.mMesh->mWaterColorSetID);
        t.Put(side.mMesh->mWaterFrameTime);
        t.Put(side.mMesh->mWaterPattern, sizeof side.mMesh->mWaterPattern);
    }
}

class FileSide {
public:
    FileSide(Test &t)
    {
        t.Find("??0FSMemoryFile@@QAE@K_NK@Z", mConstruct);
        t.Find("FSMemoryFile::~FSMemoryFile", mDestroy);
    }
    FSMemoryFile *Make()
    {
        FSMemoryFile *file = (FSMemoryFile *)operator new(sizeof(FSMemoryFile));
        (file->*mConstruct)(1000, true, 1);
        return file;
    }
    void Delete(FSMemoryFile *file)
    {
        (file->*mDestroy)();
        operator delete(file);
    }

    void (FSMemoryFile::*mConstruct)(U32, bool, U32);
    void (FSMemoryFile::*mDestroy)();
};

static void PutFile(Test &t, FSMemoryFile *file)
{
    U32 length = 0;
    file->GetLength(length);
    t.Put(length);
    file->SetPosition(0, 0, false);
    for (U32 i = 0; i < length; i++) {
        unsigned char value = 0;
        file->Read(value);
        t.Put((U32)value);
    }
}

DIFFTEST(TerrainSave, "GETerrainMesh::Save")
{
    S32 (GETerrainMesh::*save)(FSFile &) const;
    t.Function(save);
    MeshSide side(t);
    FileSide files(t);
    while (t.Case(100)) {
        side.Create(5);
        side.SetHeights();
        side.SetTiles(4);
        side.mMesh->mFractalSeed = t.Random();
        FSMemoryFile *file = files.Make();
        t.Put((side.mMesh->*save)(*file));
        PutFile(t, file);
        files.Delete(file);
    }
}

DIFFTEST(TerrainLoad, "GETerrainMesh::Load")
{
    S32 (GETerrainMesh::*load)(U32, U32, FSFile &);
    t.Function(load);
    MeshSide side(t);
    FileSide files(t);
    side.AddTextureSets(3);
    side.mMesh->mTextureSets.push_back(0);      // a place without one
    while (t.Case(100)) {
        S32 width = t.Random(1, 5);
        S32 height = t.Random(1, 5);
        FSMemoryFile *file = files.Make();
        file->Write(width);
        file->Write(height);
        // enough for the tiles, the points and the seed, or not
        U32 count = 2 * (4 * width * height + 200) * 5;
        if (t.OneIn(4))
            count = t.Random(0, 600);
        for (U32 i = 0; i < count; i++)
            file->Write((unsigned char)(t.OneIn(2) ? t.Random(0, 4) : t.Random(0x3e, 0x42)));
        file->SetPosition(0, 0, false);
        t.Put((side.mMesh->*load)(1, 0, *file));
        side.PutGround();
        S32 position = 0;
        file->GetPosition(position);
        t.Put(position);
        files.Delete(file);
    }
}

DIFFTEST(TerrainCopy, "??4GETerrainMesh@@QAEAAV0@ABV0@@Z")
{
    GETerrainMesh &(GETerrainMesh::*copy)(const GETerrainMesh &);
    t.Function(copy);
    MeshSide side(t);
    MeshSide other(t);
    side.AddTextureSets(3);
    while (t.Case(5)) {
        side.AddColorSets(t.GetCase() + 1);
        side.mMesh->mVisibleTileRows.push_back(std::make_pair(1L, std::make_pair(2L, 3L)));
        side.mMesh->mEdgeWorldPoints.push_back(GE3DPoint(1.0f, 2.0f, 3.0f));
        GETexture *texture = side.GetTexture(t.Random(0, kTextures - 1));
        side.mMesh->mTerrainMaterialMap[texture] = t.Random(0, 9);
        side.Create(6);
        side.SetHeights();
        side.SetTiles(2);
        // All that is only copied: numbers that are all different, and others
        // each time. The mesh's own come back below
        U32 number = 1000000 * (t.GetCase() + 1);
        U32 pointRows = side.mMesh->mPointRowCount;
        U32 tileRows = side.mMesh->mTileRowCount;
        U32 *field;
        for (field = (U32 *)&side.mMesh->mWaterColor; field < (U32 *)&side.mMesh->mFractal; field++)
            *(float *)field = (KEPT)number++;
        for (field = (U32 *)&side.mMesh->mInverseWaterDepth; field <= &side.mMesh->mFractalSeed; field++)
            *field = number++;
        bool *end = (bool *)&side.mMesh->mWaterPointVisibility + sizeof side.mMesh->mWaterPointVisibility;
        for (bool *shown = &side.mMesh->mTerrainPointVisibility[0][0]; shown < end; shown++)
            *shown = t.OneIn(2);
        side.mMesh->mEdgeRenderVertices.push_back(side.mMesh->mTerrainVertices[t.Random(0, 9)]);
        t.Put(&(other.mMesh->*copy)(*side.mMesh) == other.mMesh);
        t.Put(other.mMesh->mPointRows == side.mMesh->mPointRows);
        t.Put(other.mMesh->mTileRows == side.mMesh->mTileRows);
        t.Put(other.mMesh->mFractal == side.mMesh->mFractal);
        t.PutOwn(other.mMesh->mPointRowCount);
        // which aren't the same
        U32 *copied = (U32 *)&other.mMesh->mWaterColor;
        for (field = (U32 *)&side.mMesh->mWaterColor; field < (U32 *)(side.mMesh + 1); field++, copied++)
            if (*copied != *field)
                t.PutOwn(field - (U32 *)side.mMesh);
        t.Put(other.mMesh->mTextureSets.size());
        t.Put(other.mMesh->mTextureSets[2] == side.mMesh->mTextureSets[2]);
        t.Put(other.mMesh->mColorSets.size());
        t.Put(other.mMesh->mColorSets.back().size());
        t.Put(other.mMesh->mVisibleTileRows.size());
        t.Put(other.mMesh->mEdgeWorldPoints.size());
        t.Put(other.mMesh->mTerrainMaterialMap.size());
        U32 i;
        for (i = 0; i < other.mMesh->mColorSets.size(); i++)
            t.Put(&other.mMesh->mColorSets[i][0], other.mMesh->mColorSets[i].size() * sizeof(U32));
        for (i = 0; i < other.mMesh->mVisibleTileRows.size(); i++)
            t.Put(&other.mMesh->mVisibleTileRows[i], sizeof(GETerrainMesh::TileRow));
        for (i = 0; i < other.mMesh->mEdgeWorldPoints.size(); i++)
            t.PutFloats(&other.mMesh->mEdgeWorldPoints[i], sizeof(GE3DPoint));
        t.Put(other.mMesh->mEdgeRenderVertices.size());
        t.Put(other.mMesh->mEdgeRenderVertices.back() == side.mMesh->mEdgeRenderVertices.back());
        t.Put(other.mMesh->mTerrainMaterials.size());
        t.Put(other.mMesh->mWaterMaterials.size());
        for (std::map<GETexture *, U32>::iterator each = other.mMesh->mTerrainMaterialMap.begin();
             each != other.mMesh->mTerrainMaterialMap.end(); ++each) {
            t.Put(side.GetTextureIndex(each->first));
            t.Put(each->second);
        }
        side.mMesh->mPointRowCount = pointRows;
        side.mMesh->mTileRowCount = tileRows;
        // both have the first one's arrays now: only one may delete them
        other.mMesh->mPointRows = 0;
        other.mMesh->mTileRows = 0;
        other.mMesh->mFractal = 0;
        other.mMesh->mTextureSets.clear();
        other.mMesh->mEdgeRenderVertices.clear();       // the mesh's own array's
        side.mMesh->mEdgeRenderVertices.clear();
    }
    side.mMesh->mTerrainMaterialMap.clear();    // it holds no reference to them
    other.mMesh->mTerrainMaterialMap.clear();
}

DIFFTEST(TerrainTileRows, "GETerrainMesh::GetTileRowsInVolume")
{
    void (GETerrainMesh::*getRows)(const std::vector<GE3DPoint> &, std::vector<GETerrainMesh::TileRow> &,
                                   U2DPoint<S32> &, U2DPoint<S32> &);
    t.Function(getRows);
    MeshSide side(t);
    while (t.Case(3000)) {
        if (t.GetCase() % 20 == 0)
            side.Create(t.OneIn(4) ? 40 : 8);
        std::vector<GE3DPoint> points;
        float size = (KEPT)side.mMesh->mTileRowCount;
        float reach = t.OneIn(4) ? 1.5f : t.RandomFloat(0.05f, 0.7f);
        float x = t.RandomFloat(0.0f, 1.0f) * size;
        float y = t.RandomFloat(0.0f, 1.0f) * size;
        bool isWhole = t.OneIn(5);
        U32 i;
        for (S32 count = t.OneIn(10) ? t.Random(1, 30) : 8; count > 0; count--) {
            float pointX = x + t.RandomFloat(-reach, reach) * size;
            GE3DPoint point(pointX, y + t.RandomFloat(-reach, reach) * size, 0.0f);
            if (isWhole) {
                point.SetX((KEPT)floor(point.GetX()));
                point.SetY((KEPT)floor(point.GetY()));
            }
            points.push_back(point);
            if (t.OneIn(8))
                points.push_back(point);
        }
        std::vector<GETerrainMesh::TileRow> rows;
        U2DPoint<S32> bottomLeft(-5, -5);
        U2DPoint<S32> topRight(-5, -5);
        (side.mMesh->*getRows)(points, rows, bottomLeft, topRight);
        t.Put(&bottomLeft, sizeof bottomLeft);
        t.Put(&topRight, sizeof topRight);
        t.Put(rows.size());
        for (i = 0; i < rows.size(); i++)
            t.Put(&rows[i], sizeof rows[i]);
    }
}

static GEViewport *RandomViewport(Test &t, float size)
{
    void (GEViewport::*construct)(const GERectangle &, const GERectangle &, const GETransformation &, float, float,
                                  float);
    t.Find("??0GEViewport@@QAE@ABVGERectangle@@0ABVGETransformation@@MMM@Z", construct);
    GETransformation camera;
    float turn = t.OneIn(3) ? 0.0f : t.RandomFloat(-3.1f, 3.1f);
    float down = t.RandomFloat(0.3f, 1.5f);
    // its columns: to the right, forward, up
    camera.SetElement(0, 0, (KEPT)cos(turn));
    camera.SetElement(1, 0, (KEPT)sin(turn));
    camera.SetElement(2, 0, 0.0f);
    camera.SetElement(0, 1, (KEPT)(-sin(turn) * cos(down)));
    camera.SetElement(1, 1, (KEPT)(cos(turn) * cos(down)));
    camera.SetElement(2, 1, (KEPT)-sin(down));
    camera.SetElement(0, 2, (KEPT)(-sin(turn) * sin(down)));
    camera.SetElement(1, 2, (KEPT)(cos(turn) * sin(down)));
    camera.SetElement(2, 2, (KEPT)cos(down));
    camera.SetElement(0, 3, t.RandomFloat(-0.2f, 1.2f) * size);
    camera.SetElement(1, 3, t.RandomFloat(-0.2f, 1.2f) * size);
    camera.SetElement(2, 3, t.RandomFloat(5.0f, 25.0f));
    GERectangle view(0.0f, 0.0f, 639.0f, 479.0f);
    float left = t.RandomFloat(5.0f, 15.0f);
    GERectangle orthographic(-left, -8.0f, t.RandomFloat(5.0f, 15.0f), 8.0f);
    GEViewport *viewport = (GEViewport *)operator new(sizeof(GEViewport));
    float nearest = t.RandomFloat(0.5f, 5.0f);
    float farthest = t.RandomFloat(20.0f, 60.0f);
    (viewport->*construct)(view, orthographic, camera, nearest, farthest,
                           t.RandomFloat(0.5f, 1.5f));
    return viewport;
}

DIFFTEST(TerrainVisible, "GETerrainMesh::UpdateVisibleTerrain")
{
    void (GETerrainMesh::*update)(const GETransformation &, GEViewport &, U32, U32, U32, bool);
    void (GETerrainMesh::*setWater)(U32, U32, U32, float);
    void (GETerrainMesh::*updateFog)(bool);
    t.Function(update);
    t.Find("GETerrainMesh::SetGlobalWaterState", setWater);
    t.Find("GETerrainMesh::UpdateFogOfWar", updateFog);
    MeshSide side(t);
    side.AddTextureSets(6);
    side.AddColorSets(2);
    side.Create(20);
    (side.mMesh->*setWater)(5, 1, 100, 5.0f);
    while (t.Case(300)) {
        if (t.GetCase() % 5 == 0) {
            side.Create(t.OneIn(3) ? 45 : t.OneIn(2) ? 14 : 5);     // of small ones all edges are seen
            side.SetHeights();
            side.SetTiles(5);
        }
        GEViewport *viewport = RandomViewport(t, (KEPT)side.mMesh->mTileRowCount);
        (side.mMesh->*update)(viewport->GetCamera(), *viewport, 1, 2, 3, t.OneIn(5));
        side.PutVisible();
        operator delete(viewport);
    }
}

DIFFTEST(TextureSetConstruct, "??0GETextureSet@@QAE@KKK@Z")
{
    void (GETextureSet::*construct)(U32, U32, U32);
    void (GETextureSet::*destroy)();
    t.Function(construct);
    t.Find("GETextureSet::~GETextureSet", destroy);
    while (t.Case(300)) {
        GETextureSet *set = (GETextureSet *)operator new(sizeof(GETextureSet));
        U32 width = t.Random(0, 9);
        U32 height = t.Random(0, 9);
        (set->*construct)(width, height, t.Random(1, 9));
        t.Put(set->mNumTexturesInWidth);
        t.Put(set->mNumTexturesInHeight);
        t.Put(set->mTextureTileCoverage);
        t.Put(set->mTextures.size());
        for (U32 i = 0; i < set->mTextures.size(); i++) {
            t.Put(set->mTextures[i].size());
            for (U32 j = 0; j < set->mTextures[i].size(); j++)
                t.Put(set->mTextures[i][j] == 0);
        }
        (set->*destroy)();
        operator delete(set);
    }
}

// --- polygons

typedef U2DConvexHull<float> Hull;
typedef U2DPoint<float> Point;

static Point RandomPoint(Test &t, float reach)
{
    float x = t.RandomFloat(-reach, reach);
    Point point(x, t.RandomFloat(-reach, reach));
    if (t.OneIn(3)) {
        x = (KEPT)t.Random(-3, 3);
        point.SetXY(x, (KEPT)t.Random(-3, 3));
    }
    return point;
}

// The points as they are, in any order: SetPoints isn't called.
class HullSide {
public:
    HullSide(Test &t) : mTest(t)
    {
        t.Find("??0?$U2DPolygon@M@@QAE@XZ", mConstruct);
        mTable = t.Address("U2DConvexHull<float>::vftable");
    }
    Hull *Make(S32 least, S32 most)
    {
        Hull *hull = (Hull *)operator new(sizeof(Hull));
        (hull->*mConstruct)();
        *(void **)hull = mTable;
        hull->mArea = 0.0f;
        for (S32 count = mTest.Random(least, most); count > 0; count--)
            hull->mPoints.push_back(RandomPoint(mTest, 10.0f));
        return hull;
    }
    void Put(Hull *hull)
    {
        mTest.Put(hull->mPoints.size());
        for (U32 i = 0; i < hull->mPoints.size(); i++)
            mTest.PutFloats(&hull->mPoints[i], sizeof(Point));
        mTest.PutFloats(&hull->mBounds, sizeof hull->mBounds);
        mTest.PutFloats(&hull->mCenter, sizeof hull->mCenter);
        mTest.Put(hull->mArea);
    }

    Test &mTest;
    void (U2DPolygon<float>::*mConstruct)();
    void *mTable;
};

DIFFTEST(HullSetPoints, "U2DConvexHull<float>::SetPoints")
{
    void (Hull::*setPoints)(const std::vector<Point> &, bool);
    t.Function(setPoints);
    HullSide side(t);
    while (t.Case(5000)) {
        Hull *hull = side.Make(0, 5);
        std::vector<Point> points;
        bool isValid = t.OneIn(4);              // with the same point twice it reads and writes before the scan's stack
        for (S32 count = t.OneIn(10) ? t.Random(17, 40) : t.Random(0, 9); count > 0; count--) {
            if (isValid) {
                float x = t.RandomFloat(-10.0f, 10.0f);
                points.push_back(Point(x, t.RandomFloat(-10.0f, 10.0f)));
            } else {
                points.push_back(RandomPoint(t, 10.0f));
                if (t.OneIn(6))
                    points.push_back(points[t.Random(0, points.size() - 1)]);
            }
        }
        (hull->*setPoints)(points, isValid);
        side.Put(hull);
        delete hull;
    }
}

DIFFTEST(HullValidate, "U2DConvexHull<float>::Validate")
{
    void (Hull::*validate)(bool);
    t.Function(validate);
    HullSide side(t);
    while (t.Case(5000)) {
        Hull *hull = side.Make(0, t.OneIn(10) ? 40 : 9);
        (hull->*validate)(t.OneIn(2));
        side.Put(hull);
        delete hull;
    }
}

DIFFTEST(GrahamsScan, "U2DGrahamsAlgorithm<float>::Scan")
{
    void (U2DGrahamsAlgorithm<float>::*scan)(std::vector<Point> &);
    t.Function(scan);
    HullSide side(t);
    while (t.Case(3000)) {
        U2DGrahamsAlgorithm<float> algorithm;
        // in order around the first, or the first two get lost
        S32 count = t.Random(0, 12);
        double angle = 0.0;
        for (S32 i = 0; i < count; i++) {
            U2DGrahamsAlgorithm<float>::IndexedPoint point;
            if (i > 0) {
                angle += t.RandomFloat(0.01f, 0.25f);
                float distance = t.RandomFloat(1.0f, 10.0f);
                point.mPoint.SetXY((KEPT)cos(angle) * distance, (KEPT)sin(angle) * distance);
            }
            algorithm.mPoints.push_back(point);
        }
        std::vector<Point> hull;
        (algorithm.*scan)(hull);
        t.Put(hull.size());
        for (U32 j = 0; j < hull.size(); j++)
            t.PutFloats(&hull[j], sizeof(Point));
    }
}

DIFFTEST(GrahamsNearer, "U2DGrahamsAlgorithm<float>::IsBefore::IsNearer")
{
    typedef U2DGrahamsAlgorithm<float> Algorithm;
    bool (Algorithm::IsBefore::*isNearer)(const Algorithm::IndexedPoint &, const Algorithm::IndexedPoint &) const;
    t.Function(isNearer);
    while (t.Case(3000)) {
        Algorithm algorithm;
        algorithm.mPoints.resize(3);
        for (int i = 0; i < 3; i++) {
            algorithm.mPoints[i].mPoint = RandomPoint(t, 3.0f);
            algorithm.mPoints[i].mIndex = t.Random(0, 3);
        }
        if (t.OneIn(3))
            algorithm.mPoints[2].mPoint = algorithm.mPoints[1].mPoint;
        Algorithm::IsBefore isBefore(algorithm);
        t.Put((isBefore.*isNearer)(algorithm.mPoints[1], algorithm.mPoints[2]));
        t.Put(algorithm.mPoints[1].mIsRemoved);
        t.Put(algorithm.mPoints[2].mIsRemoved);
    }
}

DIFFTEST(HullTileRows, "U2DConvexHull<float>::GetTileRows")
{
    void (Hull::*getRows)(Hull::Rows &) const;
    t.Function(getRows);
    HullSide side(t);
    while (t.Case(3000)) {
        Hull *hull = side.Make(0, 8);
        Hull::Rows rows;
        (hull->*getRows)(rows);
        t.Put(rows.size());
        for (Hull::Rows::iterator row = rows.begin(); row != rows.end(); ++row) {
            t.Put((*row).first);
            t.Put((*row).second.first);
            t.Put((*row).second.second);
        }
        delete hull;
    }
}

DIFFTEST(PolygonContains, "U2DPolygon<float>::Contains")
{
    bool (U2DPolygon<float>::*contains)(const Point &) const;
    t.Function(contains);
    HullSide side(t);
    while (t.Case(5000)) {
        Hull *hull = side.Make(0, 8);
        for (int i = 0; i < 5; i++)
            t.Put((hull->*contains)(RandomPoint(t, 10.0f)));
        delete hull;
    }
}

DIFFTEST(PolygonClosestPoint, "U2DPolygon<float>::GetClosestPoint")
{
    Point (U2DPolygon<float>::*getClosest)(const Point &) const;
    t.Function(getClosest);
    HullSide side(t);
    while (t.Case(5000)) {
        Hull *hull = side.Make(0, 7);
        for (int i = 0; i < 5; i++) {
            Point closest = (hull->*getClosest)(RandomPoint(t, 12.0f));
            t.PutFloats(&closest, sizeof closest);
        }
        delete hull;
    }
}

DIFFTEST(PolygonClosestPoints, "U2DPolygon<float>::GetClosestPoints")
{
    void (U2DPolygon<float>::*getClosest)(const U2DPolygon<float> &, Point &, Point &) const;
    t.Function(getClosest);
    HullSide side(t);
    while (t.Case(4000)) {
        Hull *hull = side.Make(0, 6);
        Hull *other = side.Make(1, 6);
        Point point(5.0f, 5.0f);
        Point othersPoint(5.0f, 5.0f);
        (hull->*getClosest)(*other, point, othersPoint);
        t.PutFloats(&point, sizeof point);
        t.PutFloats(&othersPoint, sizeof othersPoint);
        delete hull;
        delete other;
    }
}
