#include "U2DSparseArrayPointContainerListHeader.h"     // for its lists' pool, which this object makes, too
#include "GELOD.h"

#include <float.h>
#include <string.h>

#pragma intrinsic(memcpy)

static const float kGreatestCurvature = 1.0f;
static const float kFlat = 0.001f;

#define GE_MIN(a, b) ((a) < (b) ? (a) : (b))

GELODPolygon::GELODPolygon(GELODVertex *first, GELODVertex *second, GELODVertex *third)
{
    mVertices[0] = first;
    mVertices[1] = second;
    mVertices[2] = third;
    ComputeNormal();
    mVertices[0]->AddAdjacentPolygon(this);
    mVertices[1]->AddAdjacentPolygon(this);
    mVertices[2]->AddAdjacentPolygon(this);
}

float GELODPolygon::ComputeArea()
{
    GEVector first;
    GEVector second;
    GEVector product;

    first.SetX(mVertices[1]->GetPosition().GetX() - mVertices[0]->GetPosition().GetX());
    first.SetY(mVertices[1]->GetPosition().GetY() - mVertices[0]->GetPosition().GetY());
    first.SetZ(mVertices[1]->GetPosition().GetZ() - mVertices[0]->GetPosition().GetZ());
    second.SetX(mVertices[2]->GetPosition().GetX() - mVertices[0]->GetPosition().GetX());
    second.SetY(mVertices[2]->GetPosition().GetY() - mVertices[0]->GetPosition().GetY());
    second.SetZ(mVertices[2]->GetPosition().GetZ() - mVertices[0]->GetPosition().GetZ());
    first.CrossProduct(second, product);
    return product.GetMagnitude() * 0.5f;
}

void GELODPolygon::ComputeNormal()
{
    GEVector toFirst;
    GEVector toSecond;
    GE3DPoint first; first = mVertices[0]->GetPosition();
    GE3DPoint second; second = mVertices[1]->GetPosition();
    GE3DPoint third; third = mVertices[2]->GetPosition();

    toFirst.SetX(first.GetX() - second.GetX());
    toFirst.SetY(first.GetY() - second.GetY());
    toFirst.SetZ(first.GetZ() - second.GetZ());
    toSecond.SetX(second.GetX() - third.GetX());
    toSecond.SetY(second.GetY() - third.GetY());
    toSecond.SetZ(second.GetZ() - third.GetZ());
    toSecond.CrossProduct(toFirst, mNormal);
    mNormal.Normalize();
}

void GELODPolygon::ReplaceVertex(GELODVertex *vertex, GELODVertex *replacement)
{
    if (mVertices[0] == vertex)
        mVertices[0] = replacement;
    else if (mVertices[1] == vertex)
        mVertices[1] = replacement;
    else
        mVertices[2] = replacement;
    vertex->RemoveAdjacentPolygon(this);
    replacement->AddAdjacentPolygon(this);
    ComputeNormal();
}

GELODVertex::GELODVertex(GE3DPoint &position, U32 index)
{
    mPosition = position;
    mIndex = index;
}

void GELODVertex::AddAdjacentVertex(GELODVertex *vertex)
{
    if (this != vertex) {
        if (mAdjacentVertices.Find(vertex) == 0)
            mAdjacentVertices.InsertFirst(vertex);
    }
}

void GELODVertex::AddAdjacentPolygon(GELODPolygon *polygon)
{
    if (mAdjacentPolygons.Find(polygon) == 0)
        mAdjacentPolygons.InsertFirst(polygon);
}

void GELODVertex::RemoveAdjacentPolygon(GELODPolygon *polygon)
{
    UListNode<GELODPolygon *> *node = mAdjacentPolygons.Find(polygon);
    if (node != 0)
        mAdjacentPolygons.Remove(node);
}

void GELODVertex::UpdateAdjacentVertexList()
{
    UListNode<GELODPolygon *> *node = mAdjacentPolygons.GetFirst();

    mAdjacentVertices.Clear();
    while (node != 0) {
        AddAdjacentVertex(node->mData->GetVertex(0));
        AddAdjacentVertex(node->mData->GetVertex(1));
        AddAdjacentVertex(node->mData->GetVertex(2));
        node = node->mNext;
    }
}

void GELODMetaVertex::AddVertex(GELODVertex *vertex)
{
    if (mVertices.Find(vertex) == 0)
        mVertices.InsertFirst(vertex);
}

void GELODMetaVertex::AddAdjacentMetaVertex(GELODMetaVertex *vertex)
{
    if (this != vertex) {
        if (mAdjacentVertices.Find(vertex) == 0)
            mAdjacentVertices.InsertFirst(vertex);
    }
}

void GELODMetaVertex::BuildMetaVertexList(UList<GELODVertex *> &vertices, UList<GELODMetaVertex *> &metaVertices)
{
    GELODMetaVertex *added;
    UListNode<GELODMetaVertex *> *old;
    for (old = metaVertices.GetFirst(); old != 0; old = old->mNext)
        delete old->mData;
    metaVertices.Clear();

    for (UListNode<GELODVertex *> *node = vertices.GetFirst(); node != 0; node = node->mNext) {
        UListNode<GELODMetaVertex *> *meta;
        for (meta = metaVertices.GetFirst(); meta != 0; meta = meta->mNext) {
            if (node->mData->GetPosition() == meta->mData->GetVertexListHead()->mData->GetPosition())
                break;
        }
        if (meta != 0) {
            meta->mData->AddVertex(node->mData);
        } else {
            added = new GELODMetaVertex;
            added->AddVertex(node->mData);
            metaVertices.InsertFirst(added);
        }
    }
    ComputeMetaVertexAdjacencyInfo(metaVertices);
}

void GELODMetaVertex::CollapseEdge(UList<GELODPolygon *> &polygons, UList<GELODVertex *> &vertices,
                                   UList<GELODMetaVertex *> &metaVertices, GELODMetaVertex *vertex)
{
    UListNode<GELODVertex *> *node;
    UListNode<GELODPolygon *> *polygon;
    UListNode<GELODPolygon *> *nextPolygon;

    // each vertex to a neighbour in the other place, or to any there
    if (vertex->mMinEdgeToCollapse != 0) {
        for (node = vertex->mVertices.GetFirst(); node != 0; node = node->mNext) {
            UListNode<GELODVertex *> *replacement = 0;
            UListNode<GELODVertex *> *target = vertex->mMinEdgeToCollapse->mVertices.GetFirst();
            for (; target != 0 && replacement == 0; target = target->mNext) {
                UListNode<GELODVertex *> *adjacent = node->mData->GetAdjacentVertexListHead();
                for (; adjacent != 0 && replacement == 0; adjacent = adjacent->mNext) {
                    if (target->mData == adjacent->mData)
                        replacement = target;
                }
            }
            if (replacement == 0)
                replacement = vertex->mMinEdgeToCollapse->mVertices.GetFirst();
            for (polygon = node->mData->GetAdjacentPolygonListHead(); polygon != 0; polygon = nextPolygon) {
                nextPolygon = polygon->mNext;
                polygon->mData->ReplaceVertex(node->mData, replacement->mData);
            }
        }
    }

    // the triangles that are lines or points now
    for (polygon = polygons.GetFirst(); polygon != 0; polygon = nextPolygon) {
        nextPolygon = polygon->mNext;
        GELODPolygon *data = polygon->mData;
        if (data->GetVertex(0)->GetPosition() == data->GetVertex(1)->GetPosition()
            || data->GetVertex(0)->GetPosition() == data->GetVertex(2)->GetPosition()
            || data->GetVertex(1)->GetPosition() == data->GetVertex(2)->GetPosition()) {
            GELODVertex *corners[3];
            memcpy(corners, data->mVertices, sizeof(corners));
            UListNode<GELODPolygon *> *found = 0;
            for (UListNode<GELODPolygon *> *candidate = polygons.GetFirst(); candidate != 0;
                 candidate = candidate->mNext) {
                if (candidate->mData == data) {
                    found = candidate;
                    break;
                }
            }
            data = found->mData;
            delete data;
            polygons.Remove(found);
            for (U32 i = 0; i < 3; i++)
                corners[i]->RemoveAdjacentPolygon(data);
        }
    }

    for (node = vertex->mVertices.GetFirst(); node != 0; node = node->mNext) {
        UListNode<GELODVertex *> *found = 0;
        for (UListNode<GELODVertex *> *candidate = vertices.GetFirst(); candidate != 0;
             candidate = candidate->mNext) {
            if (candidate->mData == node->mData) {
                found = candidate;
                break;
            }
        }
        vertices.Remove(found);
        delete node->mData;
    }
    for (node = vertices.GetFirst(); node != 0; node = node->mNext)
        node->mData->UpdateAdjacentVertexList();

    BuildMetaVertexList(vertices, metaVertices);
    ComputeAllCollapseCosts(metaVertices);
}

void GELODMetaVertex::ComputeAllCollapseCosts(UList<GELODMetaVertex *> &metaVertices)
{
    for (UListNode<GELODMetaVertex *> *node = metaVertices.GetFirst(); node != 0; node = node->mNext) {
        node->mData->mMinEdgeToCollapse = 0;
        node->mData->mMinEdgeToCollapseCost = FLT_MAX;
        UListNode<GELODMetaVertex *> *adjacent = node->mData->GetAdjacentVertexListHead();
        for (; adjacent != 0; adjacent = adjacent->mNext) {
            float cost = node->mData->ComputeEdgeCollapseCost(adjacent->mData);
            if (cost < node->mData->mMinEdgeToCollapseCost) {
                node->mData->mMinEdgeToCollapseCost = cost;
                node->mData->mMinEdgeToCollapse = adjacent->mData;
            }
        }
        if (node->mData->mMinEdgeToCollapse == 0)
            node->mData->mMinEdgeToCollapseCost = 0.0f;
    }
}

// The length of the edge, times how much its triangles bend: 0 when they lie in
// one plane, 1 on a border.
float GELODMetaVertex::ComputeEdgeCollapseCost(GELODMetaVertex *other)
{
    GEVector sum;
    UList<GELODPolygon *> polygons;
    float curvature = 0.0f;
    UList<GELODPolygon *> shared;
    float length = GetVertexListHead()->mData->GetPosition().DistanceTo(other->GetVertexListHead()->mData->GetPosition());

    UListNode<GELODPolygon *> *polygon;
    UListNode<GELODPolygon *> *side;
    for (UListNode<GELODVertex *> *node = mVertices.GetFirst(); node != 0; node = node->mNext) {
        for (polygon = node->mData->GetAdjacentPolygonListHead(); polygon != 0; polygon = polygon->mNext) {
            polygons.InsertFirst(polygon->mData);
            for (UListNode<GELODVertex *> *end = other->mVertices.GetFirst(); end != 0; end = end->mNext) {
                GELODPolygon *data = polygon->mData;
                if (data->HasVertex(end->mData))
                    shared.InsertFirst(polygon->mData);
            }
        }
    }

    for (polygon = polygons.GetFirst(); polygon != 0; polygon = polygon->mNext) {
        float least = 1.0f;
        for (side = shared.GetFirst(); side != 0; side = side->mNext)
            least = GE_MIN(least, (1.0f - polygon->mData->GetNormal().DotProduct(side->mData->GetNormal())) * 0.5f);
        if (curvature <= least)
            curvature = least;
    }

    if (GetIsOnBorder() || (U32)shared.GetCount() > 2) {
        curvature = kGreatestCurvature;
    } else {
        for (side = shared.GetFirst(); side != 0; side = side->mNext)
            sum += side->mData->GetNormal();
        if (sum.GetX() < kFlat && sum.GetY() < kFlat && sum.GetZ() < kFlat)
            curvature = kGreatestCurvature;
    }
    return length * curvature;
}

void GELODMetaVertex::ComputeMetaVertexAdjacencyInfo(UList<GELODMetaVertex *> &metaVertices)
{
    for (UListNode<GELODMetaVertex *> *first = metaVertices.GetFirst(); first != 0; first = first->mNext) {
        for (UListNode<GELODMetaVertex *> *second = metaVertices.GetFirst(); second != 0; second = second->mNext) {
            if (first != second) {
                bool isAdjacent = false;
                UListNode<GELODVertex *> *from = first->mData->GetVertexListHead();
                for (; from != 0 && !isAdjacent; from = from->mNext) {
                    UListNode<GELODVertex *> *to = second->mData->GetVertexListHead();
                    for (; to != 0 && !isAdjacent; to = to->mNext) {
                        UListNode<GELODVertex *> *adjacent = to->mData->GetAdjacentVertexListHead();
                        for (; adjacent != 0 && !isAdjacent; adjacent = adjacent->mNext) {
                            if (from->mData == adjacent->mData)
                                isAdjacent = true;
                        }
                    }
                }
                if (isAdjacent) {
                    first->mData->AddAdjacentMetaVertex(second->mData);
                    second->mData->AddAdjacentMetaVertex(first->mData);
                }
            }
        }
    }
}

// whether one of its edges has a triangle on one side only
bool GELODMetaVertex::GetIsOnBorder()
{
    bool result = false;
    for (UListNode<GELODMetaVertex *> *adjacent = mAdjacentVertices.GetFirst(); adjacent != 0;
         adjacent = adjacent->mNext) {
        U32 count = 0;
        for (UListNode<GELODVertex *> *node = mVertices.GetFirst(); node != 0; node = node->mNext) {
            UListNode<GELODPolygon *> *polygon = node->mData->GetAdjacentPolygonListHead();
            for (; polygon != 0; polygon = polygon->mNext) {
                UListNode<GELODVertex *> *end = adjacent->mData->GetVertexListHead();
                for (; end != 0; end = end->mNext) {
                    if (polygon->mData->HasVertex(end->mData))
                        count++;
                }
            }
        }
        if (count == 1) {
            result = true;
            break;
        }
    }
    return result;
}

GELODMetaVertex *GELODMetaVertex::GetMinEdgeToCollapse(UList<GELODMetaVertex *> &metaVertices)
{
    UListNode<GELODMetaVertex *> *node = metaVertices.GetFirst();
    GELODMetaVertex *result = node->mData;
    for (; node != 0; node = node->mNext) {
        if (node->mData->GetMinEdgeToCollapseCost() < result->GetMinEdgeToCollapseCost())
            result = node->mData;
    }
    return result;
}
