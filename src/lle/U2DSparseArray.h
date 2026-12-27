// U2DSparseArrayPointContainer: a set of points: for each x from the least a
// list of the ranges of y (lle's exports).
#ifndef LLE_U2DSPARSEARRAY_H
#define LLE_U2DSPARSEARRAY_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "U2DPoint.h"
#include "URandom.h"

class U2DSparseArrayPointContainerListHeader;    // U2DSparseArrayPointContainerListHeader.h

class LLE_API U2DSparseArrayPointContainer {
public:
    U2DSparseArrayPointContainer() { mSize = 0; mFirst = 0; }
    virtual ~U2DSparseArrayPointContainer() { Clear(); }

    // doesn't assign anything
    U2DSparseArrayPointContainer &operator=(const U2DSparseArrayPointContainer &) { return *this; }
    U2DPoint<S32> operator[](S32 index) const;

    void BuildPointList(std::vector<U2DPoint<S32> > &points, S32 step);
    void Clear();
    U2DPoint<S32> ComputeCenterPoint(bool isContained);
    bool Contains(const U2DPoint<S32> &point) const;
    S32 CountContainerNodes();
    void Create(const std::vector<U2DPoint<S32> > &points);
    U2DPoint<S32> GetClosestPoint(const U2DPoint<S32> &point);
    void GetOnlyExtremeEdgePoints(std::vector<U2DPoint<S32> > &points);
    U2DPoint<S32> GetRandomPoint(URandom &random);
    void Insert(const U2DPoint<S32> &point);
    void Insert(const std::vector<U2DPoint<S32> > &points);
    bool Remove(const U2DPoint<S32> &point);
    S32 Size() const { return mSize; }

    static void DumpPoolStats();
    static bool SetPoolSize(U32 itemsPerChunk, U32 maximumChunks, U32 chunks);

protected:
    void ExpandArrayForPoint(const U2DPoint<S32> &point);
    bool GetArrayBoundaryPoints(const std::vector<U2DPoint<S32> > &points, U2DPoint<S32> &low, U2DPoint<S32> &high);
    S32 GetRandomIntegerBetween(URandom &random, S32 low, S32 high) const;
    void InsertIntoBucket(S32 bucket, const U2DPoint<S32> &point);

    static bool sPoolSizeSet;

private:
    std::vector<U2DSparseArrayPointContainerListHeader *> mBuckets;    // 0 for an empty one
    S32 mFirst;                 // the x of the first bucket
    S32 mSize;
};

ASSERT_SIZE(U2DSparseArrayPointContainer, 0x1c);

#endif
