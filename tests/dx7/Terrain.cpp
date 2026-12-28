// The ground, the water and what is drawn on them: a real mesh of the engine's, and a device that
// writes down what it's told (Device.h).
#define private public
#define protected public
#include "../difftest/Difftest.h"

#include "Device.h"

#include "../../src/lle/GETextureSet.h"
#include "../../src/lle/U2DRectangle.h"

#include <math.h>
#include <new.h>

typedef GETerrainMesh::GETMRenderVertex Vertex;

enum { kSets = 5, kWaterSet = kSets - 1 };

static U32 sMeshMemory[sizeof(GETerrainMesh) / 4];
static GETerrainMesh *const sMesh = (GETerrainMesh *)sMeshMemory;
static S32 sMeshSide = -1;                      // whose it is: each side begins with a new one

static bool HasMesh(Test &t) { return sMeshSide == t.IsOriginal(); }

// A map with hills, lakes and several kinds of ground. The engine is the original's on both sides
static void MakeMesh(Test &t)
{
    U32 x;
    U32 y;
    U32 i;

    if (!HasMesh(t)) {
        sMeshSide = t.IsOriginal();
        memset(sMeshMemory, 0, sizeof sMeshMemory);
        new (sMesh) GETerrainMesh;
        for (i = 0; i < kSets; i++) {
            U32 width = t.Random(1, 3);
            U32 height = t.Random(1, 3);
            GETextureSet *set = new GETextureSet(width, height, t.Random(1, 4));
            U32 id;

            for (x = 0; x < width; x++) {
                for (y = 0; y < height; y++)
                    set->SetTexture(x, y, gDevice.GetTexture(t.Random(0, kDeviceTextures - 1)));
            }
            sMesh->RegisterTextureSet(set, id);
        }
        std::vector<GEColor> colors;
        GEColor table[kTerrainColors];
        for (i = 0; i < kTerrainColors; i++)
            table[i] = GEColor(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f));
        SetVector(colors, table, kTerrainColors);
        sMesh->SetColorTable(colors);
        SetVector(colors, (GEColor *)NULL, 0);

        std::vector<U32> set;
        U32 places[4] = { 3, 60, 120, 255 };
        SetVector(set, places, 4);
        sMesh->RegisterColorSet(set, i);
        SetVector(set, (U32 *)NULL, 0);
    }
    sMesh->CreateFlatMesh(t.OneIn(4) ? 40 : t.Random(3, 16), t.OneIn(4) ? 40 : t.Random(3, 16));
    sMesh->SetGlobalWaterState(kWaterSet, 0, 100, 5.0f);

    S32 kind = t.Random(0, 3);
    float reach = t.RandomFloat(0.1f, 6.0f);
    S32 water = t.Random(1, 4);

    for (y = 0; y < sMesh->mPointRowCount; y++) {
        GETerrainMesh::GETMPointRow &row = sMesh->mPointRows[y];
        for (i = 0; i < row.mLength; i++) {
            float z = 0.0f;
            if (kind == 1 || (kind == 2 && t.OneIn(3)))
                z = t.RandomFloat(-reach, reach);
            else if (kind == 3)
                z = (float)t.Random(-3, 3) * 0.5f;
            sMesh->SetZ(row.mStart + i, y, z);
            row.mPoints[i].mColorIndex = (unsigned char)t.Random(0, 255);
        }
    }
    for (y = 0; y < sMesh->mPointRowCount; y++) {
        GETerrainMesh::GETMPointRow &row = sMesh->mPointRows[y];
        for (i = 0; i < row.mLength; i++)
            sMesh->ComputeVertexNormal(row.mStart + i, y);
    }
    for (y = 0; y < sMesh->mTileRowCount; y++) {
        GETerrainMesh::GETMTileRow &row = sMesh->mTileRows[y];
        for (i = 0; i < row.mLength; i++) {
            row.mTiles[i].mTextureSetID = (unsigned char)(t.OneIn(3) ? t.Random(0, kSets - 2) : 0);
            row.mTiles[i].mReferenceCount = (unsigned short)t.Random(0, 3);
            row.mTiles[i].mWaterInfo = (unsigned char)(t.OneIn(water) ? t.Random(1, 31) : 0);
        }
    }
}

static GEViewport MakeViewport(Test &t)
{
    GETransformation camera;
    float size = (float)sMesh->mTileRowCount;
    float turn = t.OneIn(3) ? 0.0f : t.RandomFloat(-3.1f, 3.1f);
    float down = t.RandomFloat(0.3f, 1.5f);
    float away = t.OneIn(8) ? 5.0f : 0.0f;          // sees nothing of the map

    // its columns: to the right, forward, up
    camera.SetElement(0, 0, (float)cos(turn));
    camera.SetElement(1, 0, (float)sin(turn));
    camera.SetElement(2, 0, 0.0f);
    camera.SetElement(0, 1, (float)(-sin(turn) * cos(down)));
    camera.SetElement(1, 1, (float)(cos(turn) * cos(down)));
    camera.SetElement(2, 1, (float)-sin(down));
    camera.SetElement(0, 2, (float)(-sin(turn) * sin(down)));
    camera.SetElement(1, 2, (float)(cos(turn) * sin(down)));
    camera.SetElement(2, 2, (float)cos(down));
    camera.SetElement(0, 3, (t.RandomFloat(0.1f, 0.9f) + away) * size);
    camera.SetElement(1, 3, (t.RandomFloat(0.1f, 0.9f) + away) * size);
    camera.SetElement(2, 3, t.RandomFloat(3.0f, 20.0f));
    return GEViewport(GERectangle(0.0f, 0.0f, 639.0f, 479.0f),
                      GERectangle(-t.RandomFloat(3.0f, 12.0f), -t.RandomFloat(3.0f, 9.0f), t.RandomFloat(3.0f, 12.0f),
                                  t.RandomFloat(3.0f, 9.0f)),
                      camera, t.RandomFloat(0.5f, 6.0f), t.RandomFloat(10.0f, 40.0f), t.RandomFloat(0.5f, 1.5f));
}

// A map, what is seen of it, and the renderer; its screen
static U32 MakeScene(Test &t, bool &isOrthographic)
{
    U32 screen = t.Random(0, kDeviceScreens - 1);

    gDevice.Start(t);
    if (t.GetCase() % 4 == 0 || !HasMesh(t))
        MakeMesh(t);
    isOrthographic = t.OneIn(3);
    for (U32 i = 0; i < kDeviceScreens; i++)
        *(GEViewport *)gDevice.mScreenList[i] = MakeViewport(t);

    GEViewport &viewport = *gDevice.mScreenList[screen];

    sMesh->UpdateVisibleTerrain(viewport.GetCamera(), viewport, 1, 2, 3, isOrthographic);
    sMesh->UpdateFogOfWar(t.OneIn(3));
    gDevice.Get()->SetWaterRippleEffect(t.OneIn(6) ? 0.0f : t.RandomFloat(0.0f, 5.0f), t.RandomFloat(-1.0f, 1.0f),
                                        t.RandomFloat(-1.0f, 1.0f));
    return screen;
}

// The triangles sorted, colours and points for what is drawn later: made up, the same on both sides
static void FillVertices(Test &t, bool withPolygons)
{
    U32 i;
    U32 j;

    for (i = 0; i < kVisiblePoints; i++) {
        for (j = 0; j < kVisiblePoints; j++) {
            Vertex *both[2] = { &sMesh->mTerrainVertices[i][j], &sMesh->mWaterVertices[i][j] };
            for (U32 k = 0; k < 2; k++) {
                if (i > sMesh->mVisibleWidth + 2 || j > sMesh->mVisibleHeight + 2)
                    continue;
                both[k]->mPoint = GE3DPoint(t.RandomFloat(-20.0f, 20.0f), t.RandomFloat(-20.0f, 20.0f),
                                            t.RandomFloat(-20.0f, 20.0f));
                both[k]->mColor = GEColor(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f));
            }
        }
    }
    if (!withPolygons)
        return;

    std::vector<GETerrainMesh::GETMMaterial> *lists[2] = { &sMesh->mTerrainMaterials, &sMesh->mWaterMaterials };
    for (U32 list = 0; list < 2; list++) {
        for (i = 0; i < lists[list]->size(); i++) {
            GETerrainMesh::GETMMaterial &material = (*lists[list])[i];
            U32 inside = 0;
            U32 clipped = 0;

            // no more than the vertex buffer holds
            for (j = 0; j < material.mPolygons.size() && j < VERTEX_BUFFER_SIZE / 3; j++) {
                if (t.OneIn(2))
                    material.mInsidePolygons[inside++] = material.mPolygons[j];
                else
                    material.mClippedPolygons[clipped++] = material.mPolygons[j];
            }
            material.mInsidePolygons[inside] = NULL;
            material.mClippedPolygons[clipped] = NULL;
            material.mInsidePolygons.mLast[-1] = (GETerrainMesh::GETMPolygon *)inside;
            material.mClippedPolygons.mLast[-1] = (GETerrainMesh::GETMPolygon *)clipped;
        }
    }
}

// but mUnused, which has what was in the memory
static void PutVertex(Test &t, const Vertex &vertex)
{
    t.Put(&vertex, (const char *)&vertex.mUnused - (const char *)&vertex);
    t.Put(vertex.mClipFlags);
}

static void PutVertices(Test &t)
{
    U32 i;

    for (i = 0; i < kVisiblePoints && i < sMesh->mVisibleWidth + 3; i++) {
        U32 count = sMesh->mVisibleHeight + 3 < kVisiblePoints ? sMesh->mVisibleHeight + 3 : kVisiblePoints;
        for (U32 j = 0; j < count; j++) {
            PutVertex(t, sMesh->mTerrainVertices[i][j]);
            PutVertex(t, sMesh->mWaterVertices[i][j]);
        }
    }
    for (i = 0; i < sMesh->mEdgeRenderVertices.size(); i++)
        PutVertex(t, *sMesh->mEdgeRenderVertices[i]);
}

static void PutPolygons(Test &t, std::vector<GETerrainMesh::GETMPolygon *> &polygons, GETerrainMesh::GETMPolygon *first)
{
    U32 i;

    if (polygons.size() == 0)
        return;
    t.Put((U32)polygons.mLast[-1]);
    for (i = 0; i < polygons.size() && polygons[i] != NULL && i < (U32)polygons.mLast[-1]; i++)
        t.Put((S32)(polygons[i] - first));
    t.Put(i);
}

DIFFTEST(TerrainToCamera, "DX7Rasterizer::TransformToCamera")
{
    void (DX7Rasterizer::*transform)(GETerrainMesh &, GEViewport &, float, bool, bool);
    bool isOrthographic;

    t.Function(transform);
    while (t.Case(100)) {
        U32 screen = MakeScene(t, isOrthographic);
        U32 i;

        FillVertices(t, true);
        // the first time all of it, then what moves by itself
        for (S32 round = 0; round < 3; round++) {
            if (t.OneIn(4))
                sMesh->SetVisibileWaterTilePercentage(0.0f);
            if (t.OneIn(2)) {                   // sees less than was thought: points beyond each of the planes
                GEViewport &viewport = *gDevice.mScreenList[screen];

                viewport.SetFieldOfView(t.RandomFloat(0.2f, 0.6f));
                viewport.SetRearClippingDistance(viewport.GetFrontClippingDistance() + t.RandomFloat(5.0f, 20.0f));
                viewport.SetOrthographicRectangle(GERectangle(-t.RandomFloat(0.5f, 3.0f), -t.RandomFloat(0.5f, 3.0f),
                                                              t.RandomFloat(0.5f, 3.0f), t.RandomFloat(0.5f, 3.0f)));
            }
            (gDevice.Get()->*transform)(*sMesh, *gDevice.mScreenList[screen], t.RandomFloat(0.0f, 0.5f),
                                        round > 0 || t.OneIn(8), isOrthographic);
            PutVertices(t);
            for (i = 0; i < sMesh->mTerrainMaterials.size(); i++) {
                PutPolygons(t, sMesh->mTerrainMaterials[i].mInsidePolygons, sMesh->mTerrainPolygons);
                PutPolygons(t, sMesh->mTerrainMaterials[i].mClippedPolygons, sMesh->mTerrainPolygons);
            }
            for (i = 0; i < sMesh->mWaterMaterials.size(); i++) {
                PutPolygons(t, sMesh->mWaterMaterials[i].mInsidePolygons, sMesh->mWaterPolygons);
                PutPolygons(t, sMesh->mWaterMaterials[i].mClippedPolygons, sMesh->mWaterPolygons);
            }
        }
        gDevice.Finish();
    }
}

DIFFTEST(TerrainLight, "DX7Rasterizer::Light")
{
    void (DX7Rasterizer::*light)(GETerrainMesh &, U32);
    S32 *lights;
    bool isOrthographic;

    t.Function(light);
    t.Find("DX7Rasterizer::sLights", lights);
    while (t.Case(60)) {
        U32 screen = MakeScene(t, isOrthographic);

        for (S32 i = 0; i < MAX_LIGHTS; i++) {
            D3DLIGHT7 &one = gDevice.mLights[i];

            lights[i] = t.Random(0, 2);
            one.dltType = t.OneIn(4) ? D3DLIGHT_POINT : D3DLIGHT_DIRECTIONAL;
            one.dcvDiffuse.r = t.OneIn(2) ? 0.0f : t.RandomFloat(0.0f, 0.6f);
            one.dcvDiffuse.g = t.OneIn(2) ? 0.0f : t.RandomFloat(0.0f, 0.6f);
            one.dcvDiffuse.b = t.OneIn(2) ? 0.0f : t.RandomFloat(0.0f, 0.6f);
            one.dvDirection.x = t.RandomFloat(-1.0f, 1.0f);
            one.dvDirection.y = t.RandomFloat(-1.0f, 1.0f);
            one.dvDirection.z = t.RandomFloat(-1.0f, 0.4f);
        }
        gDevice.Get()->mComputedAmbientColor = GEColor(t.RandomFloat(0.0f, 0.5f), t.RandomFloat(0.0f, 0.5f),
                                                       t.RandomFloat(0.0f, 0.5f));
        FillVertices(t, false);
        (gDevice.Get()->*light)(*sMesh, screen);
        PutVertices(t);
        gDevice.Finish();
        for (S32 k = 0; k < MAX_LIGHTS; k++) {
            t.Put(lights[k]);
            lights[k] = 0;
        }
    }
}

static void DrawMesh(Test &t)
{
    S32 (DX7Rasterizer::*draw)(GETerrainMesh &, U32, bool);
    bool isOrthographic;

    t.Function(draw);
    while (t.Case(100)) {
        U32 screen = MakeScene(t, isOrthographic);

        FillVertices(t, true);
        t.Put((gDevice.Get()->*draw)(*sMesh, screen, isOrthographic));
        gDevice.Finish();
    }
}

DIFFTEST(TerrainDraw, "?Draw@DX7Rasterizer@@UAEJAAVGETerrainMesh@@K_N@Z") { DrawMesh(t); }

DIFFTEST(TerrainDrawWater, "DX7Rasterizer::DrawWater") { DrawMesh(t); }

DIFFTEST(TerrainDrawGrid, "DX7Rasterizer::DrawTerrainGrid") { DrawMesh(t); }

// somewhere around what is seen
static S32 Near(Test &t, U32 first, U32 length)
{
    return (S32)first + t.Random(-2, (S32)length + 3);
}

DIFFTEST(TerrainDrawGridLines, "DX7Rasterizer::DrawGridLines")
{
    S32 (DX7Rasterizer::*draw)(GETerrainMesh &, std::vector<GEGridLine<S32> > &, GETexture *, float, U32, bool);
    static U32 lines[1400][sizeof(GEGridLine<S32>) / 4];
    bool isOrthographic;

    t.Function(draw);
    while (t.Case(100)) {
        U32 screen = MakeScene(t, isOrthographic);
        U32 count = t.OneIn(8) ? t.Random(1200, 1400) : t.Random(0, 80);
        std::vector<GEGridLine<S32> > all;

        for (U32 i = 0; i < count; i++) {
            GEGridLine<S32> &line = *(GEGridLine<S32> *)lines[i];
            S32 x = Near(t, sMesh->mVisibleLeft, sMesh->mVisibleWidth);
            S32 y = Near(t, sMesh->mVisibleBottom, sMesh->mVisibleHeight);
            bool isAcross = t.OneIn(2);

            line.mStart.SetXY(x, y);
            line.mEnd.SetXY(isAcross ? x + 1 : x, isAcross ? y : y + 1);
        }
        SetVector(all, (GEGridLine<S32> *)lines, count);
        t.Put((gDevice.Get()->*draw)(*sMesh, all, t.OneIn(4) ? NULL : gDevice.GetTexture(t.Random(0, 23)),
                                     t.RandomFloat(-1.0f, 1.0f), screen, isOrthographic));
        SetVector(all, (GEGridLine<S32> *)NULL, 0);
        gDevice.Finish();
    }
}

DIFFTEST(TerrainDrawHighlight, "DX7Rasterizer::DrawTerrainHighlight")
{
    S32 (DX7Rasterizer::*draw)(GETerrainMesh &, const U2DRectangle<S32> &, U32, bool, const GEColor &, float);
    bool isOrthographic;

    t.Function(draw);
    while (t.Case(150)) {
        U32 screen = MakeScene(t, isOrthographic);
        U2DRectangle<S32> area;
        GEColor color(t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f), t.RandomFloat(0.0f, 1.0f));
        S32 size = t.OneIn(3) ? 35 : 6;             // more than the vertex buffer holds, or not

        area.SetLeft(Near(t, sMesh->mVisibleLeft, size == 35 ? 0 : sMesh->mVisibleWidth));
        area.SetTop(Near(t, sMesh->mVisibleBottom, size == 35 ? 0 : sMesh->mVisibleHeight));
        area.SetRight(area.GetLeft() + t.Random(t.OneIn(8) ? -3 : size / 2, size));
        area.SetBottom(area.GetTop() + t.Random(t.OneIn(8) ? -3 : size / 2, size));
        FillVertices(t, false);
        t.Put((gDevice.Get()->*draw)(*sMesh, area, screen, isOrthographic, color, t.RandomFloat(0.0f, 1.0f)));
        gDevice.Finish();
    }
}

DIFFTEST(Line3D, "DX7Rasterizer::Draw3DLine")
{
    typedef std::pair<GE3DPoint, float> Point;
    S32 (DX7Rasterizer::*draw)(std::vector<Point> &, GETexture *, float, U32, bool);
    static U32 points[1400][sizeof(Point) / 4];
    bool isOrthographic;

    t.Function(draw);
    while (t.Case(200)) {
        U32 screen = t.Random(0, kDeviceScreens - 1);
        U32 count = t.OneIn(8) ? t.Random(1200, 1400) : t.Random(1, 30);
        float longest = t.OneIn(3) ? 3.0f : 0.4f;
        std::vector<Point> all;

        gDevice.Start(t);
        if (!HasMesh(t))
            MakeMesh(t);
        isOrthographic = t.OneIn(2);
        *(GEViewport *)gDevice.mScreenList[screen] = MakeViewport(t);
        for (U32 i = 0; i < count; i++) {
            Point &point = *(Point *)points[i];

            point.first.SetX(t.RandomFloat(0.0f, 50.0f));
            point.first.SetY(t.RandomFloat(0.0f, 50.0f));
            point.first.SetZ(t.RandomFloat(-5.0f, 10.0f));
            point.second = t.OneIn(5) ? (float)t.Random(-2, 2) : t.RandomFloat(-longest, longest);
        }
        SetVector(all, (Point *)points, count);
        t.Put((gDevice.Get()->*draw)(all, t.OneIn(4) ? NULL : gDevice.GetTexture(t.Random(0, 23)),
                                     t.RandomFloat(-1.5f, 1.5f), screen, isOrthographic));
        SetVector(all, (Point *)NULL, 0);
        gDevice.Finish();
    }
}
