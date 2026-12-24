// U2DSparseArrayPointContainer: a set of points: for each x from the least a
// list of the ranges of y (lle's exports).
#ifndef LLE_U2DSPARSEARRAY_H
#define LLE_U2DSPARSEARRAY_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "U2DPoint.h"
#include "UList.h"
#include "URandom.h"

// The y from a start to an end, both included; empty when the end is less.
class LLE_API U2DSparseArrayPointContainerNode {
public:
    U2DSparseArrayPointContainerNode() { mStart = 0; mEnd = 0; }
    U2DSparseArrayPointContainerNode(S32 start, S32 end) { mStart = start; mEnd = end; }
    ~U2DSparseArrayPointContainerNode() {}

    bool operator==(const U2DSparseArrayPointContainerNode &other) const
    {
        return mStart == other.mStart && mEnd == other.mEnd;
    }
    bool operator<(const U2DSparseArrayPointContainerNode &other) const { return mStart < other.mStart; }
    bool operator>(const U2DSparseArrayPointContainerNode &other) const { return mEnd > other.mEnd; }
    bool operator<(S32 number) const { return mEnd < number; }
    bool operator<=(S32 number) const { return mEnd <= number; }
    bool operator>(S32 number) const { return mStart > number; }
    bool operator>=(S32 number) const { return mStart >= number; }

    S32 GetStart() const { return mStart; }
    S32 GetEnd() const { return mEnd; }
    void SetStart(S32 start) { mStart = start; }
    void SetEnd(S32 end) { mEnd = end; }
    S32 Size() const { return mEnd - mStart + 1; }
    bool GetIsEmpty() const { return mStart > mEnd; }
    bool ConfirmPointsAreOk() const { return mStart <= mEnd; }
    bool Contains(S32 number) const { return number >= mStart && number <= mEnd; }
    bool Intersects(const U2DSparseArrayPointContainerNode &other)
    {
        return mStart <= other.mEnd && mEnd >= other.mStart;
    }

    // whether the number is in it or next to it
    bool ShouldAddNumber(S32 number) { return number + 1 >= mStart && number <= mEnd + 1; }
    void Add(S32 number)
    {
        if (number + 1 == mStart)
            mStart = number;
        else if (number == mEnd + 1)
            mEnd = number;
    }
    bool ShouldMerge(const U2DSparseArrayPointContainerNode &other) const
    {
        return mStart <= other.mEnd + 1 && mEnd + 1 >= other.mStart;
    }
    void Merge(const U2DSparseArrayPointContainerNode &other)
    {
        mStart = mStart < other.mStart ? mStart : other.mStart;
        mEnd = mEnd > other.mEnd ? mEnd : other.mEnd;
    }
    // false for a number that isn't at one of its ends
    bool Remove(S32 number)
    {
        bool result = false;
        if (mStart == number && mEnd == number) {
            mEnd--;
            result = true;
        } else if (mStart == number) {
            mStart++;
            result = true;
        } else if (mEnd == number) {
            mEnd--;
            result = true;
        }
        return result;
    }

private:
    S32 mStart;
    S32 mEnd;
};

// The ranges at one x, in order.
class LLE_API U2DSparseArrayPointContainerListHeader : public UList<U2DSparseArrayPointContainerNode> {
public:
    U2DSparseArrayPointContainerListHeader() { mSize = 0; }
    ~U2DSparseArrayPointContainerListHeader() {}

    S32 CountContainerNodes() const { return GetCount(); }
    bool GetIsEmpty() const { return GetFirst() == 0; }
    S32 GetSize() const { return mSize; }

    // the points at every step-th y of each range
    void BuildPointList(S32 x, std::vector<U2DPoint<S32> > &points, S32 step);
    bool Contains(const U2DPoint<S32> &point) const;
    U2DPoint<S32> GetArrayElement(S32 x, S32 index) const;
    void GetOnlyExtremeEdgePoints(S32 x, std::vector<U2DPoint<S32> > &points);
    U2DPoint<S32> GetRandomPoint(S32 x, URandom &random);
    void Insert(const U2DPoint<S32> &point);
    bool Remove(const U2DPoint<S32> &point);

protected:
    S32 GetRandomIntegerBetween(URandom &random, S32 low, S32 high) const;
    S32 GetRandomNumberBetween(URandom &random, S32 low, S32 high) const;

private:
    S32 mSize;                  // points
};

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

ASSERT_SIZE(U2DSparseArrayPointContainerNode, 0x8);
ASSERT_SIZE(U2DSparseArrayPointContainerListHeader, 0xc);
ASSERT_SIZE(U2DSparseArrayPointContainer, 0x1c);

#endif
