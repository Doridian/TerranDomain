#include "U2DSparseArray.h"

#include "U2DSparseArrayPointContainerListHeader.h"
#include "GELOD.h"              // for its lists' pools, which this object makes, too

typedef UListNode<U2DSparseArrayPointContainerNode> ListNode;

// The list's own pool is UList<U2DSparseArrayPointContainerNode>::sPool:
// the size is set for one that's never used.
#define UNUSED_POOL UList<ListNode>::sPool

bool U2DSparseArrayPointContainer::sPoolSizeSet = false;

void U2DSparseArrayPointContainerListHeader::BuildPointList(S32 x, std::vector<U2DPoint<S32> > &points, S32 step)
{
    for (ListNode *node = GetFirst(); node != 0; node = node->mNext) {
        for (S32 y = node->mData.GetStart(); y <= node->mData.GetEnd(); y += step)
            points.push_back(U2DPoint<S32>(x, y));
    }
}

bool U2DSparseArrayPointContainerListHeader::Contains(const U2DPoint<S32> &point) const
{
    S32 y = point.GetY();
    bool result = false;
    for (ListNode *node = GetFirst(); node != 0; node = node->mNext) {
        result = node->mData.Contains(y);
        if (result || node->mData > y)
            break;
    }
    return result;
}

U2DPoint<S32> U2DSparseArrayPointContainerListHeader::GetArrayElement(S32 x, S32 index) const
{
    U2DPoint<S32> result;
    S32 passed = 0;
    for (ListNode *node = GetFirst(); node != 0; node = node->mNext) {
        S32 next = passed + node->mData.Size();
        if (index < next) {
            result = U2DPoint<S32>(x, node->mData.GetStart() - passed + index);
            break;
        }
        passed = next;
    }
    return result;
}

void U2DSparseArrayPointContainerListHeader::GetOnlyExtremeEdgePoints(S32 x, std::vector<U2DPoint<S32> > &points)
{
    ListNode *first = GetFirst();
    if (first != 0) {
        points.push_back(U2DPoint<S32>(x, first->mData.GetStart()));
        ListNode *last = first->mNext;
        if (last != 0) {
            while (last->mNext != 0)
                last = last->mNext;
            points.push_back(U2DPoint<S32>(x, last->mData.GetEnd()));
        } else {
            points.push_back(U2DPoint<S32>(x, first->mData.GetEnd()));
        }
    }
}

S32 U2DSparseArrayPointContainerListHeader::GetRandomIntegerBetween(URandom &random, S32 low, S32 high) const
{
    S32 end = high + 1;
    S32 result = (S32)(random.Generate() * (end - low) + low);
    if (result == end)
        result = high;
    return result;
}

S32 U2DSparseArrayPointContainerListHeader::GetRandomNumberBetween(URandom &random, S32 low, S32 high) const
{
    S32 end = high + 1;
    S32 result = (S32)(random.Generate() * (end - low) + low);
    if (result == end)
        result = high;
    return result;
}

// each range is as likely as the others, whatever its size
U2DPoint<S32> U2DSparseArrayPointContainerListHeader::GetRandomPoint(S32 x, URandom &random)
{
    ListNode *first = GetFirst();
    S32 index = GetRandomNumberBetween(random, 0, GetCount() - 1);
    ListNode *node = first;
    for (S32 i = 0; node != 0 && i < index; i++)
        node = node->mNext;
    return U2DPoint<S32>(x, GetRandomNumberBetween(random, node->mData.GetStart(), node->mData.GetEnd()));
}

void U2DSparseArrayPointContainerListHeader::Insert(const U2DPoint<S32> &point)
{
    S32 y = point.GetY();
    ListNode *previous = 0;
    ListNode *node = GetFirst();
    while (node != 0) {
        if (node->mData.ShouldAddNumber(y)) {
            node->mData.Add(y);
            if (previous != 0 && previous->mData.ShouldMerge(node->mData)) {
                previous->mData.Merge(node->mData);
                UList<U2DSparseArrayPointContainerNode>::Remove(node);
                node = previous;
            }
            if (node->mNext != 0 && node->mData.ShouldMerge(node->mNext->mData)) {
                node->mData.Merge(node->mNext->mData);
                UList<U2DSparseArrayPointContainerNode>::Remove(node->mNext);
            }
            mSize++;
            return;
        } else if (node->mData > y) {
            InsertAfter(previous, U2DSparseArrayPointContainerNode(y, y));
            mSize++;
            return;
        }
        previous = node;
        node = node->mNext;
    }
    InsertAfter(previous, U2DSparseArrayPointContainerNode(y, y));
    mSize++;
}

bool U2DSparseArrayPointContainerListHeader::Remove(const U2DPoint<S32> &point)
{
    S32 y = point.GetY();
    bool result = false;
    for (ListNode *node = GetFirst(); node != 0; node = node->mNext) {
        if (node->mData.Contains(y)) {
            result = true;
            if (node->mData.Remove(y)) {
                if (node->mData.GetIsEmpty())
                    UList<U2DSparseArrayPointContainerNode>::Remove(node);
            } else {
                InsertBefore(node, U2DSparseArrayPointContainerNode(node->mData.GetStart(), y - 1));
                node->mData.SetStart(y + 1);
            }
            mSize--;
            break;
        }
    }
    return result;
}

void U2DSparseArrayPointContainer::BuildPointList(std::vector<U2DPoint<S32> > &points, S32 step)
{
    points.clear();
    points.reserve(mSize);
    for (S32 i = mBuckets.size() - 1; i >= 0; i--) {
        if (mBuckets[i] != 0)
            mBuckets[i]->BuildPointList(mFirst + i, points, step);
    }
}

void U2DSparseArrayPointContainer::Clear()
{
    for (S32 i = mBuckets.size() - 1; i >= 0; i--)
        delete mBuckets[i];
    mBuckets.clear();
    mFirst = 0;
    mSize = 0;
}

U2DPoint<S32> U2DSparseArrayPointContainer::ComputeCenterPoint(bool isContained)
{
    std::vector<U2DPoint<S32> > points;
    BuildPointList(points, 1);

    U2DPoint<S32> center = U2DPoint<S32>(UComputeCenterPoint(points, isContained));

    return center;
}

bool U2DSparseArrayPointContainer::Contains(const U2DPoint<S32> &point) const
{
    S32 bucket = point.GetX() - mFirst;
    bool result = false;
    if (bucket >= 0 && bucket < (S32)mBuckets.size() && mBuckets[bucket] != 0)
        result = mBuckets[bucket]->Contains(point);
    return result;
}

S32 U2DSparseArrayPointContainer::CountContainerNodes()
{
    S32 result = 0;
    for (S32 i = mBuckets.size() - 1; i >= 0; i--) {
        if (mBuckets[i] != 0)
            result += mBuckets[i]->CountContainerNodes();
    }
    return result;
}

void U2DSparseArrayPointContainer::Create(const std::vector<U2DPoint<S32> > &points)
{
    U2DPoint<S32> low;
    U2DPoint<S32> high;
    SetPoolSize(2000, 65, 1);
    Clear();
    if (GetArrayBoundaryPoints(points, low, high)) {
        mFirst = low.GetX();
        mBuckets.resize(high.GetX() - low.GetX() + 1, 0);
        for (S32 i = points.size() - 1; i >= 0; i--)
            Insert(points[i]);
    }
}

void U2DSparseArrayPointContainer::DumpPoolStats()
{
    UNUSED_POOL.DumpStats(false);
}

void U2DSparseArrayPointContainer::ExpandArrayForPoint(const U2DPoint<S32> &point)
{
    std::vector<U2DSparseArrayPointContainerListHeader *> old;
    S32 added = mFirst - point.GetX();
    if (mBuckets.size() > 0) {
        if (added > 0) {
            old = mBuckets;
            mBuckets.clear();
            mBuckets.resize(old.size() + added, 0);
            for (S32 i = old.size() - 1; i >= 0; i--)
                mBuckets[i + added] = old[i];
            mFirst = point.GetX();
        } else if (added < 0) {
            mBuckets.insert(mBuckets.end(), point.GetX() - mFirst - mBuckets.size() + 1, 0);
        }
    } else {
        mFirst = point.GetX();
        mBuckets.resize(1, 0);
    }
}

// the points with the least and the greatest x
bool U2DSparseArrayPointContainer::GetArrayBoundaryPoints(const std::vector<U2DPoint<S32> > &points,
                                                          U2DPoint<S32> &low, U2DPoint<S32> &high)
{
    bool result = false;
    low.SetXY(0, 0);
    high.SetXY(0, 0);
    if (points.size() > 0) {
        result = true;
        low = points.back();
        high = points.back();
        for (S32 i = points.size() - 2; i >= 0; i--) {
            if (points[i].GetX() < low.GetX())
                low = points[i];
            if (points[i].GetX() > high.GetX())
                high = points[i];
        }
    }
    return result;
}

U2DPoint<S32> U2DSparseArrayPointContainer::GetClosestPoint(const U2DPoint<S32> &point)
{
    std::vector<U2DPoint<S32> > points;
    U2DPoint<S32> result = point;
    if (mSize > 0 && !Contains(point)) {
        BuildPointList(points, 1);
        result = points.back();
        S32 best = point.DistanceToSquared(result);
        for (S32 i = points.size() - 2; i >= 0; i--) {
            S32 distance = point.DistanceToSquared(points[i]);
            if (distance <= best) {
                result = points[i];
                best = distance;
            }
        }
    }
    return result;
}

S32 U2DSparseArrayPointContainer::GetRandomIntegerBetween(URandom &random, S32 low, S32 high) const
{
    S32 end = high + 1;
    S32 result = (S32)(random.Generate() * (end - low) + low);
    if (result == end)
        result = high;
    return result;
}

// one of a random x, or the first when none was found in 16 tries
U2DPoint<S32> U2DSparseArrayPointContainer::GetRandomPoint(URandom &random)
{
    U2DPoint<S32> result;
    if (mBuckets.size() > 0) {
        S32 tries = 15;
        do {
            S32 bucket = GetRandomIntegerBetween(random, 0, mBuckets.size() - 1);
            if (mBuckets[bucket] != 0) {
                result = mBuckets[bucket]->GetRandomPoint(mFirst + bucket, random);
                break;
            }
            tries--;
        } while (tries >= 0);
        if (tries < 0)
            result = (*this)[0];
    }
    return result;
}

void U2DSparseArrayPointContainer::GetOnlyExtremeEdgePoints(std::vector<U2DPoint<S32> > &points)
{
    points.clear();
    for (S32 i = mBuckets.size() - 1; i >= 0; i--) {
        if (mBuckets[i] != 0)
            mBuckets[i]->GetOnlyExtremeEdgePoints(mFirst + i, points);
    }
}

void U2DSparseArrayPointContainer::Insert(const U2DPoint<S32> &point)
{
    S32 bucket = point.GetX() - mFirst;
    if (bucket < 0) {
        if (point.GetX() > 0) {
            ExpandArrayForPoint(point);
            InsertIntoBucket(point.GetX() - mFirst, point);
            mSize++;
        }
    } else if (bucket < (S32)mBuckets.size()) {
        InsertIntoBucket(bucket, point);
        mSize++;
    } else {
        ExpandArrayForPoint(point);
        InsertIntoBucket(point.GetX() - mFirst, point);
        mSize++;
    }
}

void U2DSparseArrayPointContainer::Insert(const std::vector<U2DPoint<S32> > &points)
{
    for (S32 i = points.size() - 1; i >= 0; i--)
        Insert(points[i]);
}

// Insert counts the point in any case
void U2DSparseArrayPointContainer::InsertIntoBucket(S32 bucket, const U2DPoint<S32> &point)
{
    bool isNew = true;
    if (mBuckets[bucket] == 0)
        mBuckets[bucket] = new U2DSparseArrayPointContainerListHeader;
    else
        isNew = !mBuckets[bucket]->Contains(point);
    if (isNew)
        mBuckets[bucket]->Insert(point);
    if (!isNew)
        mSize--;
}

bool U2DSparseArrayPointContainer::Remove(const U2DPoint<S32> &point)
{
    S32 bucket = point.GetX() - mFirst;
    bool result = false;
    if (bucket >= 0 && bucket < (S32)mBuckets.size() && mBuckets[bucket] != 0) {
        result = mBuckets[bucket]->Remove(point);
        if (result) {
            mSize--;
            if (mBuckets[bucket]->GetIsEmpty()) {
                delete mBuckets[bucket];
                mBuckets[bucket] = 0;
            }
        }
    }
    return result;
}

bool U2DSparseArrayPointContainer::SetPoolSize(U32 itemsPerChunk, U32 maximumChunks, U32 chunks)
{
    bool result = false;
    if (!sPoolSizeSet) {
        UNUSED_POOL.SetSize(itemsPerChunk, maximumChunks, chunks);
        sPoolSizeSet = true;
        result = true;
    }
    return result;
}

U2DPoint<S32> U2DSparseArrayPointContainer::operator[](S32 index) const
{
    U2DPoint<S32> result;
    S32 passed = 0;
    for (U32 i = 0; i < mBuckets.size(); i++) {
        if (mBuckets[i] != 0) {
            if (index < mBuckets[i]->GetSize() + passed) {
                result = mBuckets[i]->GetArrayElement(mFirst + i, index - passed);
                break;
            }
            passed += mBuckets[i]->GetSize();
        }
    }
    return result;
}
