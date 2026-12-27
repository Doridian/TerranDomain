// GEModel::ComputeLODReduction: a model's coarser levels, from the tools that
// made the models. The game never calls it.
#include <vector>       // first: it declares the operators new[] and delete[] that lle has

#include "U2DSparseArrayPointContainerListHeader.h"     // for its lists' pool, which this object makes, too
#include "GEModel.h"

#include "GELOD.h"
#include "GERasterizer.h"

#include <float.h>

// Triangles that show whose a unit is are worth more
static const float kPlayerColorWeight = 2.0f;

void GEModel::ComputeLODReduction(U32 lodCount)
{
    GE3DPoint position;

    if (lodCount > 1) {
        GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
        U32 i;
        U32 j;
        U32 lod;
        U32 count;

        GEPolygonArray **polygonArrays = new GEPolygonArray *[lodCount];
        polygonArrays[0] = mPolygonArrays[0];
        for (lod = 1; lod < mLODCount; lod++)
            delete mPolygonArrays[lod];
        delete[] mPolygonArrays;
        mPolygonArrays = polygonArrays;
        mLODCount = lodCount;

        // the textures aren't taken over
        for (i = 0; i < mMaterialCount; i++) {
            GEMaterial *material = new GEMaterial(rasterizer->GetScreenID() + 1, lodCount);
            material->SetColor(mMaterials[i]->GetColor());
            material->SetName(mMaterials[i]->GetName());
            material->SetOpacity(mMaterials[i]->GetOpacity());
            material->SetPolygonStartingIndex(mMaterials[i]->GetPolygonStartingIndex(0), 0);
            material->SetPolygonRangeLength(mMaterials[i]->GetPolygonRangeLength(0), 0);
            material->SetVertexStartingIndex(mMaterials[i]->GetVertexStartingIndex());
            material->SetVertexRangeLength(mMaterials[i]->GetVertexRangeLength());
            material->SetTextureIndex(mMaterials[i]->GetTextureIndex());
            mMaterials[i]->Dereference();
            mMaterials[i] = material;
        }

        // for each material
        UList<GELODPolygon *> *polygons = new UList<GELODPolygon *>[mMaterialCount];
        UList<GELODVertex *> *vertices = new UList<GELODVertex *>[mMaterialCount];
        std::vector<GELODVertex *> *verticesByIndex = new std::vector<GELODVertex *>[mMaterialCount];
        UList<GELODMetaVertex *> *metaVertices = new UList<GELODMetaVertex *>[mMaterialCount];
        for (i = 0; i < mMaterialCount; i++) {
            verticesByIndex[i].resize(mMaterials[i]->GetVertexRangeLength());
            for (j = 0; j < mMaterials[i]->GetVertexRangeLength(); j++) {
                mVertexArrays[0]->GetPoint(position, mMaterials[i]->GetVertexStartingIndex() + j);
                verticesByIndex[i][j] = new GELODVertex(position, j);
                vertices[i].InsertFirst(verticesByIndex[i][j]);
            }
            for (j = 0; j < mMaterials[i]->GetPolygonRangeLength(0); j++) {
                GELODPolygon *polygon = new GELODPolygon(
                    verticesByIndex[i][mPolygonArrays[0]->GetVertexIndex1(mMaterials[i]->GetPolygonStartingIndex(0) + j)],
                    verticesByIndex[i][mPolygonArrays[0]->GetVertexIndex2(mMaterials[i]->GetPolygonStartingIndex(0) + j)],
                    verticesByIndex[i][mPolygonArrays[0]->GetVertexIndex3(mMaterials[i]->GetPolygonStartingIndex(0) + j)]);
                polygons[i].InsertFirst(polygon);
            }
            for (UListNode<GELODVertex *> *node = vertices[i].GetFirst(); node != 0; node = node->mNext)
                node->mData->UpdateAdjacentVertexList();
            GELODMetaVertex::BuildMetaVertexList(vertices[i], metaVertices[i]);
            GELODMetaVertex::ComputeAllCollapseCosts(metaVertices[i]);
        }

        for (lod = 1; lod < lodCount; lod++) {
            U32 target = (U32)((float)(mLODCount - lod) / (float)mLODCount * (float)mPolygonCount);
            if (target == 0)
                target = 1;
            count = 0;
            for (i = 0; i < mMaterialCount; i++)
                count += polygons[i].GetCount();
            while (count > target) {
                // the cheapest edge of all the materials'
                S32 cheapest = -1;
                float leastCost = FLT_MAX;
                GELODMetaVertex *vertex = 0;
                for (i = 0; i < mMaterialCount; i++)
                    if ((U32)metaVertices[i].GetCount() > 0) {
                        float weight = mMaterials[i]->GetName() == "player color" ? kPlayerColorWeight : 1.0f;
                        GELODMetaVertex *candidate = GELODMetaVertex::GetMinEdgeToCollapse(metaVertices[i]);
                        if (candidate->GetMinEdgeToCollapseCost() * weight < leastCost) {
                            cheapest = i;
                            vertex = candidate;
                            leastCost = candidate->GetMinEdgeToCollapseCost();
                        }
                    }
                GELODMetaVertex::CollapseEdge(polygons[cheapest], vertices[cheapest], metaVertices[cheapest], vertex);
                count = 0;
                for (i = 0; i < mMaterialCount; i++)
                    count += polygons[i].GetCount();
            }
            if (count > 0) {
                mPolygonArrays[lod] = rasterizer->CreatePolygonArray(count);
                U32 start = 0;
                for (i = 0; i < mMaterialCount; i++) {
                    mMaterials[i]->SetPolygonStartingIndex(start, lod);
                    mMaterials[i]->SetPolygonRangeLength(polygons[i].GetCount(), lod);
                    UListNode<GELODPolygon *> *node = polygons[i].GetFirst();
                    for (j = 0; j < (U32)polygons[i].GetCount(); j++) {
                        mPolygonArrays[lod]->SetVertexIndex1(start + j, node->mData->GetVertex(0)->GetIndex());
                        mPolygonArrays[lod]->SetVertexIndex2(start + j, node->mData->GetVertex(1)->GetIndex());
                        mPolygonArrays[lod]->SetVertexIndex3(start + j, node->mData->GetVertex(2)->GetIndex());
                        node = node->mNext;
                    }
                    start += polygons[i].GetCount();
                }
            } else {
                mPolygonArrays[lod] = rasterizer->CreatePolygonArray(mPolygonArrays[lod - 1]->GetSize());
                for (j = 0; j < mPolygonArrays[lod]->GetSize(); j++) {
                    mPolygonArrays[lod]->SetVertexIndex1(j, mPolygonArrays[lod - 1]->GetVertexIndex1(j));
                    mPolygonArrays[lod]->SetVertexIndex2(j, mPolygonArrays[lod - 1]->GetVertexIndex2(j));
                    mPolygonArrays[lod]->SetVertexIndex3(j, mPolygonArrays[lod - 1]->GetVertexIndex3(j));
                }
                for (i = 0; i < mMaterialCount; i++) {
                    mMaterials[i]->SetPolygonStartingIndex(mMaterials[i]->GetPolygonStartingIndex(lod - 1), lod);
                    mMaterials[i]->SetPolygonRangeLength(mMaterials[i]->GetPolygonRangeLength(lod - 1), lod);
                }
            }
        }

        // the three other arrays, and the meta vertices, are never deleted
        delete[] metaVertices;
        for (i = 0; i < mMaterialCount; i++) {
            for (UListNode<GELODPolygon *> *polygon = polygons[i].GetFirst(); polygon != 0; polygon = polygon->mNext)
                delete polygon->mData;
            for (UListNode<GELODVertex *> *node = vertices[i].GetFirst(); node != 0; node = node->mNext)
                delete node->mData;
        }
        for (i = 0; i < mSubModelCount; i++)
            mSubModels[i]->ComputeLODReduction(lodCount);
    }
}
