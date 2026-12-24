// GEModel's optimizers: orders of the triangles and the vertices that suit a
// graphics card's caches, found by breeding them. The game never calls them;
// they are of the tools that made its models.
#include <vector>       // first: it declares the operators new[] and delete[] that lle has

#include "GEModel.h"

#include "ErrorSystem.h"
#include "URandom.h"

#include <map>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>

enum { kVertexCacheSize = 6 };          // what the cards then had for sure (our name)

struct Triangle {
    U32 mVertices[3];
};

// one order of a material's triangles
struct GEModel::TriListGenome {
    Triangle *mTriangles;
    U32 mCount;
};

// for each of a material's vertices, its new index
struct GEModel::VertexListGenome {
    U32 *mOrder;
    U32 mCount;
};

struct Vertex {
    GE3DPoint mPoint;
    GEVector mNormal;
    GETextureCoordinate mTextureCoordinate;
};

typedef std::multimap<U32, U32> CostMap;        // a genome's index by its cost

static inline S32 Absolute(S32 value)
{
    return value < 0 ? -value : value;
}

// Always the triangle next that needs the fewest new vertices, and whose new
// ones push out those that the fewest others need
void GEModel::ComputeInitialTriOrdering(TriListGenome &genome)
{
    CostMap costs;
    std::vector<Triangle> rest;
    U32 oldest = 0;
    U32 cache[kVertexCacheSize];
    U32 i;

    for (i = 0; i < kVertexCacheSize; i++)
        cache[i] = 0xffffffff;
    rest.resize(genome.mCount);
    for (i = 0; i < genome.mCount; i++)
        rest[i] = genome.mTriangles[i];
    for (i = 0; i < genome.mCount; i++) {
        costs.clear();
        for (U32 j = 0; j < rest.size(); j++) {
            U32 uses = 0;
            U32 misses = 3;
            U32 k;
            for (k = 0; k < kVertexCacheSize; k++)
                if (rest[j].mVertices[0] == cache[k] || rest[j].mVertices[1] == cache[k]
                    || rest[j].mVertices[2] == cache[k])
                    misses--;
            for (k = 0; k < misses; k++) {
                U32 place = (oldest + k) % kVertexCacheSize;
                for (U32 l = 0; l < rest.size(); l++)
                    if (rest[l].mVertices[0] == cache[place] || rest[l].mVertices[1] == cache[place]
                        || rest[l].mVertices[2] == cache[place])
                        uses++;
            }
            costs.insert(CostMap::value_type(misses + uses, j));
        }
        genome.mTriangles[i] = rest[(*costs.begin()).second];
        rest.erase(rest.begin() + (*costs.begin()).second);

        bool isCached[3] = { false, false, false };
        for (U32 k = 0; k < kVertexCacheSize; k++) {
            if (genome.mTriangles[i].mVertices[0] == cache[k])
                isCached[0] = true;
            else if (genome.mTriangles[i].mVertices[1] == cache[k])
                isCached[1] = true;
            else if (genome.mTriangles[i].mVertices[2] == cache[k])
                isCached[2] = true;
        }
        if (!isCached[0]) {
            cache[oldest] = genome.mTriangles[i].mVertices[0];
            oldest = (oldest + 1) % kVertexCacheSize;
        }
        if (!isCached[1]) {
            cache[oldest] = genome.mTriangles[i].mVertices[1];
            oldest = (oldest + 1) % kVertexCacheSize;
        }
        if (!isCached[2]) {
            cache[oldest] = genome.mTriangles[i].mVertices[2];
            oldest = (oldest + 1) % kVertexCacheSize;
        }
    }
}

// The vertices as the triangles need them
void GEModel::ComputeInitialVertexOrdering(VertexListGenome &genome, U32 material)
{
    U32 next = 0;
    U32 i;
    U32 start = mMaterials[material]->GetPolygonStartingIndex(0);
    U32 end = start + mMaterials[material]->GetPolygonRangeLength(0);

    for (i = 0; i < genome.mCount; i++)
        genome.mOrder[i] = 0xffffffff;
    for (i = start; i < end; i++) {
        if (genome.mOrder[mPolygonArrays[0]->GetVertexIndex1(i)] == 0xffffffff)
            genome.mOrder[mPolygonArrays[0]->GetVertexIndex1(i)] = next++;
        if (genome.mOrder[mPolygonArrays[0]->GetVertexIndex2(i)] == 0xffffffff)
            genome.mOrder[mPolygonArrays[0]->GetVertexIndex2(i)] = next++;
        if (genome.mOrder[mPolygonArrays[0]->GetVertexIndex3(i)] == 0xffffffff)
            genome.mOrder[mPolygonArrays[0]->GetVertexIndex3(i)] = next++;
    }
}

// How far apart in memory the vertices are that are needed one after another
U32 GEModel::ComputeMemoryCoherency(const VertexListGenome &genome, U32 material)
{
    U32 start = mMaterials[material]->GetPolygonStartingIndex(0);
    U32 end = start + mMaterials[material]->GetPolygonRangeLength(0);
    U32 sum;
    U32 i = start;

    sum = Absolute(genome.mOrder[mPolygonArrays[0]->GetVertexIndex1(i)]
                   - genome.mOrder[mPolygonArrays[0]->GetVertexIndex2(i)]);
    sum += Absolute(genome.mOrder[mPolygonArrays[0]->GetVertexIndex2(i)]
                    - genome.mOrder[mPolygonArrays[0]->GetVertexIndex3(i)]);
    for (i++; i < end; i++) {
        sum += Absolute(genome.mOrder[mPolygonArrays[0]->GetVertexIndex3(i - 1)]
                        - genome.mOrder[mPolygonArrays[0]->GetVertexIndex1(i)]);
        sum += Absolute(genome.mOrder[mPolygonArrays[0]->GetVertexIndex1(i)]
                        - genome.mOrder[mPolygonArrays[0]->GetVertexIndex2(i)]);
        sum += Absolute(genome.mOrder[mPolygonArrays[0]->GetVertexIndex2(i)]
                        - genome.mOrder[mPolygonArrays[0]->GetVertexIndex3(i)]);
    }
    return sum;
}

// 1 when each vertex is next to the one before
float GEModel::ComputeMemoryLocalityEfficiency(U32 material)
{
    U32 start = mMaterials[material]->GetPolygonStartingIndex(0);
    U32 end = start + mMaterials[material]->GetPolygonRangeLength(0);
    U32 sum;
    U32 i = start;

    sum = Absolute(mPolygonArrays[0]->GetVertexIndex1(i) - mPolygonArrays[0]->GetVertexIndex2(i));
    sum += Absolute(mPolygonArrays[0]->GetVertexIndex2(i) - mPolygonArrays[0]->GetVertexIndex3(i));
    for (i++; i < end; i++) {
        sum += Absolute(mPolygonArrays[0]->GetVertexIndex3(i - 1) - mPolygonArrays[0]->GetVertexIndex1(i));
        sum += Absolute(mPolygonArrays[0]->GetVertexIndex1(i) - mPolygonArrays[0]->GetVertexIndex2(i));
        sum += Absolute(mPolygonArrays[0]->GetVertexIndex2(i) - mPolygonArrays[0]->GetVertexIndex3(i));
    }
    float efficiency = (float)(mMaterials[material]->GetPolygonRangeLength(0) * 3) / (float)sum;
    return efficiency;
}

void GEModel::ComputeOptimalDataOrdering(S32 generations, S32 repeats)
{
    S32 i;

    for (i = 0; i < repeats; i++)
        OptimizeVertexCaching(generations);
    for (i = 0; i < repeats; i++)
        OptimizeMemoryCoherency(generations);
    for (i = 0; i < (S32)mSubModelCount; i++)
        mSubModels[i]->ComputeOptimalDataOrdering(generations, repeats);
}

// How often a vertex is needed that isn't in the cache: for each time that it
// has to be, and as a part of what more could be saved
void GEModel::ComputeVertexCacheEfficiency(U32 material, float &missesPerVertex, float &efficiency)
{
    TriListGenome genome;
    U32 count = mMaterials[material]->GetPolygonRangeLength(0);
    U32 start = mMaterials[material]->GetPolygonStartingIndex(0);
    U32 worst = count * 3;
    S32 savings = worst - mMaterials[material]->GetVertexRangeLength();

    genome.mTriangles = new Triangle[count];
    genome.mCount = count;
    for (U32 i = 0; i < count; i++) {
        genome.mTriangles[i].mVertices[0] = mPolygonArrays[0]->GetVertexIndex1(start + i);
        genome.mTriangles[i].mVertices[1] = mPolygonArrays[0]->GetVertexIndex2(start + i);
        genome.mTriangles[i].mVertices[2] = mPolygonArrays[0]->GetVertexIndex3(start + i);
    }
    U32 misses = ComputeVertexCacheMisses(genome);
    missesPerVertex = (float)mMaterials[material]->GetVertexRangeLength() / (float)misses;
    if (savings > 0)
        efficiency = (float)(worst - misses) / (float)savings;
    else
        efficiency = 0.0f;
    delete[] genome.mTriangles;
}

U32 GEModel::ComputeVertexCacheMisses(const TriListGenome &genome)
{
    U32 cache[kVertexCacheSize];
    U32 oldest = 0;
    U32 misses = 0;

    U32 i;

    for (i = 0; i < kVertexCacheSize; i++)
        cache[i] = 0xffffffff;
    for (i = 0; i < genome.mCount; i++) {
        bool isCached[3] = { false, false, false };
        U32 j;
        for (j = 0; j < kVertexCacheSize; j++) {
            if (genome.mTriangles[i].mVertices[0] == cache[j])
                isCached[0] = true;
            else if (genome.mTriangles[i].mVertices[1] == cache[j])
                isCached[1] = true;
            else if (genome.mTriangles[i].mVertices[2] == cache[j])
                isCached[2] = true;
        }
        for (j = 0; j < 3; j++)
            if (!isCached[j]) {
                misses++;
                cache[oldest] = genome.mTriangles[i].mVertices[j];
                oldest = (oldest + 1) % kVertexCacheSize;
            }
    }
    return misses;
}

// Each time, swaps two triangles no further apart than distance, and turns one
void GEModel::MutateTriGenes(TriListGenome &genome, URandomIntegers &random, U32 distance, U32 count)
{
    S32 last = genome.mCount - 1;

    for (U32 i = 0; i < count; i++) {
        S32 first = random.Generate(0, last);
        S32 high = last < (S32)(first + distance) ? last : first + distance;
        S32 low = (S32)(first - distance) < 0 ? 0 : first - distance;
        S32 second = random.Generate(low, high);
        Triangle triangle = genome.mTriangles[first];
        genome.mTriangles[first] = genome.mTriangles[second];
        genome.mTriangles[second] = triangle;

        S32 turned = random.Generate(0, last);
        U32 vertex = genome.mTriangles[turned].mVertices[0];
        genome.mTriangles[turned].mVertices[0] = genome.mTriangles[turned].mVertices[1];
        genome.mTriangles[turned].mVertices[1] = genome.mTriangles[turned].mVertices[2];
        genome.mTriangles[turned].mVertices[2] = vertex;
    }
}

void GEModel::MutateVertexGenes(VertexListGenome &genome, URandomIntegers &random, U32 distance, U32 count)
{
    S32 last = genome.mCount - 1;

    for (U32 i = 0; i < count; i++) {
        S32 first = random.Generate(0, last);
        S32 high = last < (S32)(first + distance) ? last : first + distance;
        S32 low = (S32)(first - distance) < 0 ? 0 : first - distance;
        S32 second = random.Generate(low, high);
        U32 vertex = genome.mOrder[first];
        genome.mOrder[first] = genome.mOrder[second];
        genome.mOrder[second] = vertex;
    }
}

// Each generation has the best tenth of the last one as it was, a tenth wholly
// mixed up, and others changed the more the worse they were. The best of the
// last one is taken over.
void GEModel::OptimizeMemoryCoherency(S32 generations)
{
    URandom random;
    URandomIntegers integers;
    CostMap costs;
    CostMap::iterator cost;

    random.SetSeed(timeGetTime());
    integers.SetSeed(timeGetTime());
    for (U32 material = 0; material < mMaterialCount; material++) {
        S32 generation = generations;
        U32 count = mMaterials[material]->GetVertexRangeLength();
        U32 kept = URound((float)count * 0.1f);
        U32 all = URound((float)count);
        float last = (float)(count - 1);
        VertexListGenome *genomes = new VertexListGenome[count];
        VertexListGenome *others = new VertexListGenome[count];
        U32 i;

        for (i = 0; i < count; i++) {
            genomes[i].mOrder = new U32[count];
            others[i].mOrder = new U32[count];
            genomes[i].mCount = count;
            others[i].mCount = count;
        }
        U32 *ranks = new U32[count];
        for (i = 0; i < count; i++)
            genomes[0].mOrder[i] = i;
        U32 least = ComputeMemoryCoherency(genomes[0], material);
        U32 best = 0;
        ESDebugOut("Material %d, Initial Data Spread = %d\n", material, least);
        memcpy(genomes[1].mOrder, genomes[0].mOrder, count * sizeof(U32));
        ComputeInitialVertexOrdering(genomes[1], material);
        U32 spread = ComputeMemoryCoherency(genomes[1], material);
        if (spread < least) {
            least = spread;
            best = 1;
        }
        ESDebugOut("Material %d, 1stPass Data Spread = %d\n", material, least);
        for (i = 2; i < count; i++)
            memcpy(genomes[i].mOrder, genomes[best].mOrder, count * sizeof(U32));
        for (i = 0; i < count; i++)
            memcpy(others[i].mOrder, genomes[best].mOrder, count * sizeof(U32));
        for (i = 2; i < count; i++) {
            float rank = (float)i;
            U32 changes = URound(rank * 0.01f);
            U32 distance = URound(rank * 0.5f);
            MutateVertexGenes(genomes[i], integers, distance + 1, changes + 1);
        }

        VertexListGenome *current = genomes;
        VertexListGenome *next = others;
        for (; generation >= 0; generation--) {
            costs.clear();
            for (i = 0; i < count; i++)
                costs.insert(CostMap::value_type(ComputeMemoryCoherency(current[i], material), i));
            cost = costs.begin();
            if ((*cost).first < least) {
                least = (*cost).first;
                ESDebugOut("Material %d, Minimum Data Spread = %d\n", material, least);
            }
            if (generation % 1000 == 0)
                ESDebugOut("%d iterations left\n", generation);
            for (i = 0; i < count; i++, ++cost)
                ranks[i] = (*cost).second;
            for (i = 0; i < kept; i++)
                memcpy(next[i].mOrder, current[ranks[i]].mOrder, count * sizeof(U32));
            for (i = kept; i < kept * 2; i++)
                MutateVertexGenes(next[i], integers, count - 1, all);
            for (i = kept * 2; i < count; i++) {
                float chance = random.Generate();
                float rank = chance * chance * last;
                U32 parent = URound(rank);
                U32 changes = URound(rank * 0.01f);
                U32 distance = URound(rank * 0.5f);
                memcpy(next[i].mOrder, current[ranks[parent]].mOrder, count * sizeof(U32));
                MutateVertexGenes(next[i], integers, distance + 1, changes + 1);
            }
            VertexListGenome *swapped = current;
            current = next;
            next = swapped;
        }

        cost = costs.begin();
        VertexListGenome &winner = next[(*cost).second];
        U32 start = mMaterials[material]->GetVertexStartingIndex();
        Vertex *vertices = new Vertex[count];
        for (U32 frame = 0; frame < mFrameCount; frame++) {
            for (i = 0; i < count; i++) {
                mVertexArrays[frame]->GetPoint(vertices[i].mPoint, start + i);
                mVertexArrays[frame]->GetNormal(vertices[i].mNormal, start + i);
                mVertexArrays[frame]->GetTextureCoordinate(vertices[i].mTextureCoordinate, start + i);
            }
            for (i = 0; i < count; i++) {
                mVertexArrays[frame]->SetPoint(vertices[i].mPoint, winner.mOrder[i] + start);
                mVertexArrays[frame]->SetNormal(vertices[i].mNormal, winner.mOrder[i] + start);
                mVertexArrays[frame]->SetTextureCoordinate(vertices[i].mTextureCoordinate, winner.mOrder[i] + start);
            }
        }
        for (U32 lod = 0; lod < mLODCount; lod++) {
            U32 begin = mMaterials[material]->GetPolygonStartingIndex(lod);
            U32 end = begin + mMaterials[material]->GetPolygonRangeLength(lod);
            for (U32 polygon = begin; polygon < end; polygon++) {
                mPolygonArrays[lod]->SetVertexIndex1(polygon, winner.mOrder[mPolygonArrays[lod]->GetVertexIndex1(polygon)]);
                mPolygonArrays[lod]->SetVertexIndex2(polygon, winner.mOrder[mPolygonArrays[lod]->GetVertexIndex2(polygon)]);
                mPolygonArrays[lod]->SetVertexIndex3(polygon, winner.mOrder[mPolygonArrays[lod]->GetVertexIndex3(polygon)]);
            }
        }
        delete[] ranks;
        delete[] vertices;
        for (i = 0; i < count; i++) {
            delete[] genomes[i].mOrder;
            delete[] others[i].mOrder;
        }
        delete[] genomes;
        delete[] others;
        ESDebugOut("\n");
    }
}

void GEModel::OptimizeVertexCaching(S32 generations)
{
    URandom random;
    URandomIntegers integers;
    CostMap costs;
    CostMap::iterator cost;

    random.SetSeed(timeGetTime());
    integers.SetSeed(timeGetTime());
    for (U32 lod = 0; lod < mLODCount; lod++)
        for (U32 material = 0; material < mMaterialCount; material++)
            if (mMaterials[material]->GetPolygonRangeLength(lod) > 1) {
                S32 generation = generations;
                U32 count = mMaterials[material]->GetPolygonRangeLength(lod);
                U32 size = count * sizeof(Triangle);
                U32 kept = URound((float)count * 0.1f);
                U32 all = URound((float)count);
                float last = (float)(count - 1);
                TriListGenome *genomes = new TriListGenome[count];
                TriListGenome *others = new TriListGenome[count];
                U32 i;

                for (i = 0; i < count; i++) {
                    genomes[i].mTriangles = new Triangle[count];
                    others[i].mTriangles = new Triangle[count];
                    genomes[i].mCount = count;
                    others[i].mCount = count;
                }
                U32 *ranks = new U32[count];
                U32 start = mMaterials[material]->GetPolygonStartingIndex(lod);
                for (i = 0; i < count; i++) {
                    genomes[0].mTriangles[i].mVertices[0] = mPolygonArrays[lod]->GetVertexIndex1(start + i);
                    genomes[0].mTriangles[i].mVertices[1] = mPolygonArrays[lod]->GetVertexIndex2(start + i);
                    genomes[0].mTriangles[i].mVertices[2] = mPolygonArrays[lod]->GetVertexIndex3(start + i);
                }
                U32 least = ComputeVertexCacheMisses(genomes[0]);
                U32 best = 0;
                ESDebugOut("Material %d, LOD %d, Initial Cache Misses = %d\n", material, lod, least);
                memcpy(genomes[1].mTriangles, genomes[0].mTriangles, size);
                ComputeInitialTriOrdering(genomes[1]);
                U32 misses = ComputeVertexCacheMisses(genomes[1]);
                if (misses < least) {
                    least = misses;
                    best = 1;
                }
                ESDebugOut("Material %d, LOD %d, 1stPass Cache Misses = %d\n", material, lod, least);
                for (i = 2; i < count; i++)
                    memcpy(genomes[i].mTriangles, genomes[best].mTriangles, size);
                for (i = 0; i < count; i++)
                    memcpy(others[i].mTriangles, genomes[best].mTriangles, size);
                for (i = 2; i < count; i++) {
                    float rank = (float)i;
                    U32 changes = URound(rank * 0.025f);
                    U32 distance = URound(rank * 2.0f);
                    MutateTriGenes(genomes[i], integers, distance + 1, changes + 1);
                }

                TriListGenome *current = genomes;
                TriListGenome *next = others;
                for (; generation >= 0; generation--) {
                    costs.clear();
                    for (i = 0; i < count; i++)
                        costs.insert(CostMap::value_type(ComputeVertexCacheMisses(current[i]), i));
                    cost = costs.begin();
                    if ((*cost).first < least) {
                        least = (*cost).first;
                        ESDebugOut("Material %d, LOD %d, Minimum Cache Misses = %d\n", material, lod, least);
                    }
                    if (generation % 1000 == 0)
                        ESDebugOut("%d iterations left\n", generation);
                    for (i = 0; i < count; i++, ++cost)
                        ranks[i] = (*cost).second;
                    for (i = 0; i < kept; i++)
                        memcpy(next[i].mTriangles, current[ranks[i]].mTriangles, size);
                    for (i = kept; i < kept * 2; i++)
                        MutateTriGenes(next[i], integers, count - 1, all);
                    for (i = kept * 2; i < count; i++) {
                        float chance = random.Generate();
                        float rank = chance * chance * last;
                        U32 parent = URound(rank);
                        U32 changes = URound(rank * 0.025f);
                        U32 distance = URound(rank * 2.0f);
                        memcpy(next[i].mTriangles, current[ranks[parent]].mTriangles, size);
                        MutateTriGenes(next[i], integers, distance + 1, changes + 1);
                    }
                    TriListGenome *swapped = current;
                    current = next;
                    next = swapped;
                }

                cost = costs.begin();
                start = mMaterials[material]->GetPolygonStartingIndex(lod);
                for (i = 0; i < count; i++) {
                    mPolygonArrays[lod]->SetVertexIndex1(start + i, next[(*cost).second].mTriangles[i].mVertices[0]);
                    mPolygonArrays[lod]->SetVertexIndex2(start + i, next[(*cost).second].mTriangles[i].mVertices[1]);
                    mPolygonArrays[lod]->SetVertexIndex3(start + i, next[(*cost).second].mTriangles[i].mVertices[2]);
                }
                delete[] ranks;
                for (i = 0; i < count; i++) {
                    delete[] genomes[i].mTriangles;
                    delete[] others[i].mTriangles;
                }
                delete[] genomes;
                delete[] others;
                ESDebugOut("\n");
            }
}
