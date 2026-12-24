// The mesh that GEModel::ComputeLODReduction (lle) takes triangles away from:
// its vertices, its triangles, and the vertices that lie in one place as one,
// whose edges are what collapses.
#ifndef LLE_GELOD_H
#define LLE_GELOD_H

#include "GE3DPoint.h"
#include "GETextureCoordinate.h"
#include "GEVector.h"
#include "UList.h"

class GELODMetaVertex;
class GELODVertex;

class LLE_API GELODPolygon {
public:
    GELODPolygon(GELODVertex *first, GELODVertex *second, GELODVertex *third);
    ~GELODPolygon() {}

    float ComputeArea();
    void ComputeNormal();
    GEVector &GetNormal() { return mNormal; }
    GELODVertex *GetVertex(U32 corner) { return mVertices[corner]; }
    bool HasVertex(GELODVertex *vertex)
    {
        return mVertices[0] == vertex || mVertices[1] == vertex || mVertices[2] == vertex;
    }
    void ReplaceVertex(GELODVertex *vertex, GELODVertex *replacement);

private:
    friend class GELODMetaVertex;

    GELODVertex *mVertices[3];
    GETextureCoordinate mTextureCoordinates[3];     // never set
    GEVector mNormal;
};

ASSERT_SIZE(GELODPolygon, 0x30);

class LLE_API GELODVertex {
public:
    GELODVertex(GE3DPoint &position, U32 index);
    ~GELODVertex() {}

    void AddAdjacentVertex(GELODVertex *vertex);
    void AddAdjacentPolygon(GELODPolygon *polygon);
    void RemoveAdjacentPolygon(GELODPolygon *polygon);
    void UpdateAdjacentVertexList();                // from its triangles

    UListNode<GELODVertex *> *GetAdjacentVertexListHead() { return mAdjacentVertices.GetFirst(); }
    UListNode<GELODPolygon *> *GetAdjacentPolygonListHead() { return mAdjacentPolygons.GetFirst(); }
    U32 GetIndex() { return mIndex; }
    GE3DPoint &GetPosition() { return mPosition; }
    void SetPosition(GE3DPoint &position) { mPosition = position; }

private:
    UList<GELODVertex *> mAdjacentVertices;
    UList<GELODPolygon *> mAdjacentPolygons;
    GE3DPoint mPosition;
    U32 mIndex;
};

ASSERT_SIZE(GELODVertex, 0x20);

class LLE_API GELODMetaVertex {
public:
    GELODMetaVertex() {}
    ~GELODMetaVertex() {}

    void AddVertex(GELODVertex *vertex);
    void AddAdjacentMetaVertex(GELODMetaVertex *vertex);
    float ComputeEdgeCollapseCost(GELODMetaVertex *other);
    bool GetIsOnBorder();
    UListNode<GELODVertex *> *GetVertexListHead() { return mVertices.GetFirst(); }
    UListNode<GELODMetaVertex *> *GetAdjacentVertexListHead() { return mAdjacentVertices.GetFirst(); }
    GELODMetaVertex *GetMinEdgeToCollapse() { return mMinEdgeToCollapse; }
    float GetMinEdgeToCollapseCost() { return mMinEdgeToCollapseCost; }

    // these make the third list anew, and delete what it held
    static void BuildMetaVertexList(UList<GELODVertex *> &vertices, UList<GELODMetaVertex *> &metaVertices);
    static void CollapseEdge(UList<GELODPolygon *> &polygons, UList<GELODVertex *> &vertices,
                             UList<GELODMetaVertex *> &metaVertices, GELODMetaVertex *vertex);
    static void ComputeAllCollapseCosts(UList<GELODMetaVertex *> &metaVertices);
    static void ComputeMetaVertexAdjacencyInfo(UList<GELODMetaVertex *> &metaVertices);
    static GELODMetaVertex *GetMinEdgeToCollapse(UList<GELODMetaVertex *> &metaVertices);

private:
    UList<GELODVertex *> mVertices;
    UList<GELODMetaVertex *> mAdjacentVertices;
    float mMinEdgeToCollapseCost;
    GELODMetaVertex *mMinEdgeToCollapse;            // the neighbour to move to, or 0
};

ASSERT_SIZE(GELODMetaVertex, 0x18);

#endif
