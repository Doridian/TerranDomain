#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/GE3DLine.h"
#include "../../src/lle/GELOD.h"
#include "../../src/lle/GEQuaternion.h"
#include "../../src/lle/GETransformation.h"

// the map's coordinates, small numbers, whole ones, and all bits
static KEPT Coordinate(Test &t)
{
    switch (t.Random(0, 7)) {
    case 0:
        return (KEPT)t.Random(-3, 3);
    case 1:
    case 2:
        return t.RandomFloat(-1.0f, 1.0f);
    case 3:
        return t.OneIn(5) ? t.RandomFloat() : 0.0f;
    }
    return t.RandomFloat(-500.0f, 500.0f);
}

static GE3DPoint RandomPoint(Test &t)
{
    float x = Coordinate(t);
    float y = Coordinate(t);
    float z = Coordinate(t);
    return GE3DPoint(x, y, z);
}
static GEVector RandomVector(Test &t)
{
    float x = Coordinate(t);
    float y = Coordinate(t);
    float z = Coordinate(t);
    return GEVector(x, y, z);
}
static GE3DLine RandomLine(Test &t)
{
    GE3DPoint start = RandomPoint(t);
    GEVector direction = RandomVector(t);
    return GE3DLine(start, direction);
}

template <class T>
static bool IsInReach(const T &place)
{
    return UMAbs(place.GetX()) < 1e6f && UMAbs(place.GetY()) < 1e6f && UMAbs(place.GetZ()) < 1e6f;
}

DIFFTEST(LineSphere, "?Intersects@GE3DLine@@QBE_NABVGE3DPoint@@MAAM@Z")
{
    bool (GE3DLine::*intersects)(const GE3DPoint &, float, float &) const;
    t.Function(intersects);
    while (t.Case(100000)) {
        GE3DLine line = RandomLine(t);
        GE3DPoint center = RandomPoint(t);
        float radius = t.OneIn(3) ? Coordinate(t) : t.RandomFloat(0.0f, 1000.0f);
        float at = 1234.0f;
        bool result = (line.*intersects)(center, radius, at);
        // what comes to infinity or no number: VC6 takes that for less than, equal to and not more than any
        // other, and other compilers for none of it
        if (IsInReach(line.GetStart()) && IsInReach(line.GetDirection()) && IsInReach(center)
            && UMAbs(radius) < 1e6f) {
            t.Put(result);
            t.Put(at);
        } else {
            t.PutOwn(result);
            t.PutOwn(&at, sizeof(at));
        }
    }
}

DIFFTEST(LineLine2D, "GE3DLine::IntersectsIn2D")
{
    bool (GE3DLine::*intersects)(const GE3DLine &, float &, float &) const;
    t.Function(intersects);
    while (t.Case(100000)) {
        GE3DLine line = RandomLine(t);
        GE3DLine other = RandomLine(t);
        if (t.OneIn(10))
            other.SetDirection(line.GetDirection());
        float at = 1234.0f;
        float otherAt = 1235.0f;
        t.Put((line.*intersects)(other, at, otherAt));
        t.Put(at);
        t.Put(otherAt);
    }
}

DIFFTEST(QuaternionNormalize, "GEQuaternion::Normalize")
{
    void (GEQuaternion::*normalize)();
    t.Function(normalize);
    while (t.Case(100000)) {
        GEQuaternion quaternion;
        quaternion.mX = Coordinate(t);
        quaternion.mY = Coordinate(t);
        quaternion.mZ = Coordinate(t);
        quaternion.mW = Coordinate(t);
        (quaternion.*normalize)();
        t.PutFloats(&quaternion, sizeof(quaternion));
    }
}

static void Fill(Test &t, GETransformation &transformation)
{
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            transformation.mElements[i][j] = Coordinate(t);
    }
}

DIFFTEST(TransformationApply, "?Apply@GETransformation@@QBEXABV1@AAV1@@Z")
{
    void (GETransformation::*apply)(const GETransformation &, GETransformation &) const;
    t.Function(apply);
    while (t.Case(50000)) {
        GETransformation first(true);
        GETransformation second(true);
        GETransformation result(true);
        Fill(t, first);
        Fill(t, second);
        Fill(t, result);
        // the result may be either of the two
        S32 which = t.Random(0, 4);
        (first.*apply)(which == 0 ? first : second, which == 1 ? first : which == 2 ? second : result);
        t.PutFloats(&first, sizeof(first));
        t.PutFloats(&second, sizeof(second));
        t.PutFloats(&result, sizeof(result));
    }
}

static void TestOrientation(Test &t)
{
    void (GETransformation::*set)(float, float, float);
    t.Function(set);
    while (t.Case(50000)) {
        GETransformation transformation(true);
        Fill(t, transformation);
        float angles[3];
        // as UMCos turns an angle until it's small, no huge ones
        for (int i = 0; i < 3; i++)
            angles[i] = t.OneIn(8) ? 0.0f : t.OneIn(8) ? t.Random(-4, 4) * 1.5707964f : t.RandomFloat(-20.0f, 20.0f);
        (transformation.*set)(angles[0], angles[1], angles[2]);
        t.PutFloats(&transformation, sizeof(transformation));
    }
}

DIFFTEST(OrientationRPY, "?SetOrientationRPY@GETransformation@@QAEXMMM@Z") { TestOrientation(t); }
DIFFTEST(OrientationRYP, "?SetOrientationRYP@GETransformation@@QAEXMMM@Z") { TestOrientation(t); }

DIFFTEST(CollapseCost, "GELODMetaVertex::ComputeEdgeCollapseCost")
{
    typedef UList<GELODVertex *> Vertices;
    typedef UList<GELODMetaVertex *> MetaVertices;
    FloatResult (GELODMetaVertex::*computeCost)(GELODMetaVertex *);
    void (GELODVertex::*constructVertex)(GE3DPoint &, U32);
    void (GELODPolygon::*constructPolygon)(GELODVertex *, GELODVertex *, GELODVertex *);
    void (Vertices::*insert)(GELODVertex *const &);
    void (*build)(Vertices &, MetaVertices &);
    t.Function(computeCost);
    t.Find("GELODVertex::GELODVertex", constructVertex);
    t.Find("??0GELODPolygon@@QAE@PAVGELODVertex@@00@Z", constructPolygon);
    t.Find("?InsertFirst@?$UList@PAVGELODVertex@@@@QAEXABQAVGELODVertex@@@Z", insert);
    t.Find("GELODMetaVertex::BuildMetaVertexList", build);
    while (t.Case(300)) {
        // a grid, its points shared or a corner's own, flat or not. What it
        // makes stays: the lists' memory is in pools
        enum { kSide = 4 };
        GELODVertex *corners[kSide][kSide][2];
        Vertices &vertices = *new Vertices;
        MetaVertices &metaVertices = *new MetaVertices;
        float height = t.OneIn(4) ? 0.0f : t.RandomFloat(0.0f, 3.0f);
        S32 x;
        S32 y;
        for (x = 0; x < kSide; x++) {
            for (y = 0; y < kSide; y++) {
                float side = y * t.RandomFloat(0.9f, 1.1f);
                float z = t.RandomFloat(-height, height);
                GE3DPoint position((KEPT)x, side, z);
                for (S32 copy = 0; copy < 2; copy++) {
                    GELODVertex *vertex = (GELODVertex *)operator new(sizeof(GELODVertex));
                    (vertex->*constructVertex)(position, x * kSide + y);
                    (vertices.*insert)(vertex);
                    corners[x][y][copy] = vertex;
                }
            }
        }
        for (x = 0; x + 1 < kSide; x++) {
            for (y = 0; y + 1 < kSide; y++) {
                for (S32 half = 0; half < 2; half++) {
                    if (t.OneIn(10))
                        continue;       // a hole
                    GELODVertex *first = corners[x + half][y][t.OneIn(5)];
                    GELODVertex *second = corners[x + 1][y + half][t.OneIn(5)];
                    GELODVertex *third = corners[x][y + 1][t.OneIn(5)];
                    // sometimes twice, for an edge with three
                    for (S32 left = t.OneIn(6) ? 2 : 1; left > 0; left--) {
                        GELODPolygon *polygon = (GELODPolygon *)operator new(sizeof(GELODPolygon));
                        (polygon->*constructPolygon)(first, second, third);
                        t.Put(polygon->mNormal.GetX());
                    }
                }
            }
        }
        build(vertices, metaVertices);
        UListNode<GELODMetaVertex *> *from;
        UListNode<GELODMetaVertex *> *to;
        for (from = metaVertices.GetFirst(); from != 0; from = from->mNext) {
            for (to = metaVertices.GetFirst(); to != 0; to = to->mNext)
                t.PutFloat((from->mData->*computeCost)(to->mData));
        }
    }
}
