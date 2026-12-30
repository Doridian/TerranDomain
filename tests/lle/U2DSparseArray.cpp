#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/U2DSparseArray.h"
#include "../../src/lle/U2DSparseArrayPointContainerListHeader.h"

typedef U2DPoint<S32> Point;
typedef U2DSparseArrayPointContainer Array;
typedef U2DSparseArrayPointContainerListHeader Ranges;
typedef UListNode<U2DSparseArrayPointContainerNode> Node;

#define INSERT "?Insert@U2DSparseArrayPointContainer@@QAEXABV?$U2DPoint@J@@@Z"

static void PutPoint(Test &t, const Point &point)
{
    t.Put(point.GetX());
    t.Put(point.GetY());
}

static void PutRanges(Test &t, const Ranges &ranges)
{
    const Node *previous = 0;
    t.Put(ranges.GetCount());
    t.Put(ranges.GetSize());
    for (const Node *node = ranges.GetFirst(); node != 0; node = node->mNext) {
        t.Put(node->mData.GetStart());
        t.Put(node->mData.GetEnd());
        t.Put(node->mPrevious == previous);
        previous = node;
    }
}

static void PutArray(Test &t, const Array &array)
{
    t.Put(array.mFirst);
    t.Put(array.mSize);
    t.Put(array.mBuckets.size());
    t.PutOwn(array.mBuckets.capacity());
    for (U32 i = 0; i < array.mBuckets.size(); i++) {
        if (array.mBuckets[i] != 0)
            PutRanges(t, *array.mBuckets[i]);
        else
            t.Put(-1);
    }
}

// An array that its own side makes, fills and destroys.
class SideArray {
public:
    SideArray(Test &test) : t(test)
    {
        void (Array::*construct)();
        t.Find("??0U2DSparseArrayPointContainer@@QAE@XZ", construct);
        t.Find("U2DSparseArrayPointContainer::~U2DSparseArrayPointContainer", mDestroy);
        t.Find(INSERT, mInsert);
        t.Find("?Remove@U2DSparseArrayPointContainer@@QAE_NABV?$U2DPoint@J@@@Z", mRemove);
        mArray = (Array *)operator new(sizeof(Array));
        (mArray->*construct)();
        // small ranges for many neighbours, big ones for many gaps
        mWidth = t.OneIn(4) ? 300 : t.Random(1, 12);
        mHeight = t.OneIn(4) ? 100000 : t.Random(1, 30);
        mLeft = t.OneIn(4) ? t.Random(-20, 5000) : t.Random(-2, 10);
        mTop = t.OneIn(2) ? t.Random(-50, 50) : 0;
        if (t.OneIn(20))
            mHeight = 0x7ffffff0 - mTop;     // sums and squares that overflow
    }
    ~SideArray()
    {
        (mArray->*mDestroy)();
        operator delete(mArray);
    }

    Point RandomPoint()
    {
        S32 x = mLeft + t.Random(0, mWidth);
        return Point(x, mTop + t.Random(0, mHeight));
    }
    void Fill(S32 count)
    {
        for (; count > 0; count--) {
            Point point = RandomPoint();
            if (t.OneIn(8))
                (mArray->*mRemove)(point);
            else
                (mArray->*mInsert)(point);
        }
    }
    Array *operator->() { return mArray; }
    Array &operator*() { return *mArray; }

private:
    Test &t;
    Array *mArray;
    S32 mLeft;
    S32 mTop;
    S32 mWidth;
    S32 mHeight;
    void (Array::*mDestroy)();
    void (Array::*mInsert)(const Point &);
    bool (Array::*mRemove)(const Point &);
};

DIFFTEST(ArrayInsert, INSERT)
{
    while (t.Case(3000)) {
        SideArray array(t);
        for (S32 i = t.Random(1, 60); i > 0; i--) {
            array.Fill(1);
            PutArray(t, *array);
        }
    }
}

DIFFTEST(ArrayExpand, "U2DSparseArrayPointContainer::ExpandArrayForPoint")
{
    void (Array::*expand)(const Point &);
    t.Function(expand);
    while (t.Case(5000)) {
        SideArray array(t);
        array.Fill(t.Random(0, 10));
        // to the left; to the right, but only past the end: as Insert does
        for (S32 i = 0; i < 4; i++) {
            Point point = array.RandomPoint();
            S32 bucket = point.GetX() - array->mFirst;
            if (bucket < 0 || bucket >= (S32)array->mBuckets.size() || bucket == 0) {
                ((*array).*expand)(point);
                PutArray(t, *array);
                PutPoint(t, point);
            }
        }
    }
}

DIFFTEST(ArrayClosest, "U2DSparseArrayPointContainer::GetClosestPoint")
{
    Point (Array::*getClosest)(const Point &);
    t.Function(getClosest);
    while (t.Case(5000)) {
        SideArray array(t);
        array.Fill(t.OneIn(10) ? 0 : t.Random(1, 60));
        if (array->mSize > 5000)        // it lists every point
            continue;
        for (S32 i = 0; i < 10; i++) {
            Point point = array.RandomPoint();
            if (t.OneIn(3)) {
                point.SetX(t.Random(-100, 400));
                point.SetY(t.Random(-100, 200));
            } else if (t.OneIn(10)) {
                point.SetX(t.Random());
                point.SetY(t.Random());
            }
            PutPoint(t, ((*array).*getClosest)(point));
            PutPoint(t, point);
        }
        PutArray(t, *array);
    }
}

DIFFTEST(ArrayCenter, "U2DSparseArrayPointContainer::ComputeCenterPoint")
{
    Point (Array::*computeCenter)(bool);
    t.Function(computeCenter);
    while (t.Case(10000)) {
        SideArray array(t);
        array.Fill(t.OneIn(10) ? 0 : t.Random(1, 60));
        PutPoint(t, ((*array).*computeCenter)(false));
        PutPoint(t, ((*array).*computeCenter)(true));
        PutArray(t, *array);
    }
}

DIFFTEST(ArrayRandom, "U2DSparseArrayPointContainer::GetRandomPoint")
{
    Point (Array::*getRandom)(URandom &);
    t.Function(getRandom);
    while (t.Case(5000)) {
        SideArray array(t);
        // few points in a wide array: 16 tries often find none
        array.Fill(t.OneIn(10) ? 0 : t.Random(1, t.OneIn(2) ? 4 : 60));
        // an array without any point, but with room for some, has no first one
        // to fall back on: a point at 0, 0
        URandom random(t.Random());
        for (S32 i = 0; i < 10; i++) {
            PutPoint(t, ((*array).*getRandom)(random));
            t.Put(random.GetSeed());
        }
        PutArray(t, *array);
    }
}

DIFFTEST(ArrayIndex, "U2DSparseArrayPointContainer::operator[]")
{
    Point (Array::*at)(S32) const;
    t.Function(at);
    while (t.Case(5000)) {
        SideArray array(t);
        array.Fill(t.OneIn(10) ? 0 : t.Random(1, 60));
        for (S32 i = -2; i < array->mSize + 2; i++)
            PutPoint(t, ((*array).*at)(i));
        PutPoint(t, ((*array).*at)(t.Random()));
        PutArray(t, *array);
    }
}

// The ranges of one x by themselves, of either side's making.
static void MakeRanges(Test &t, Ranges *ranges, S32 height, S32 count)
{
    void (Ranges::*construct)();
    void (Ranges::*insert)(const Point &);
    t.Find("??0U2DSparseArrayPointContainerListHeader@@QAE@XZ", construct);
    t.Find("U2DSparseArrayPointContainerListHeader::Insert", insert);
    (ranges->*construct)();
    for (; count > 0; count--) {
        Point point(5, t.Random(-3, height));
        // it counts a point that's there already once more, as the array's
        // Insert asks first
        if (!ranges->Contains(point) || t.OneIn(20))
            (ranges->*insert)(point);
    }
}

static void DestroyRanges(Test &t, Ranges *ranges)
{
    void (Ranges::*destroy)();
    t.Find("U2DSparseArrayPointContainerListHeader::~U2DSparseArrayPointContainerListHeader", destroy);
    (ranges->*destroy)();
}

DIFFTEST(RangesInsert, "U2DSparseArrayPointContainerListHeader::Insert")
{
    void (Ranges::*insert)(const Point &);
    t.Function(insert);
    char memory[sizeof(Ranges)];
    Ranges *ranges = (Ranges *)memory;
    while (t.Case(10000)) {
        S32 height = t.OneIn(5) ? 1000 : t.Random(1, 40);
        MakeRanges(t, ranges, height, 0);
        bool isMixed = t.OneIn(4);
        for (S32 i = t.Random(1, 60); i > 0; i--) {
            Point point(5, t.OneIn(200) ? t.Random() : t.Random(-3, height));
            // a list that isn't in order: each comparison counts there
            for (Node *node = ranges->GetFirst(); isMixed && node != 0; node = node->mNext) {
                if (t.OneIn(4)) {
                    S32 start = t.Random(0, height);
                    node->mData = U2DSparseArrayPointContainerNode(start, t.Random(0, height));
                }
            }
            (ranges->*insert)(point);
            PutRanges(t, *ranges);
            PutPoint(t, point);
        }
        DestroyRanges(t, ranges);
    }
}

DIFFTEST(RangesElement, "U2DSparseArrayPointContainerListHeader::GetArrayElement")
{
    Point (Ranges::*getElement)(S32, S32) const;
    t.Function(getElement);
    char memory[sizeof(Ranges)];
    Ranges *ranges = (Ranges *)memory;
    while (t.Case(5000)) {
        S32 height = t.OneIn(5) ? 1000 : t.Random(1, 40);
        MakeRanges(t, ranges, height, t.Random(0, 40));
        for (S32 i = -2; i < ranges->GetSize() + 2; i++)
            PutPoint(t, (ranges->*getElement)(t.Random(), i));
        S32 x = t.Random();
        PutPoint(t, (ranges->*getElement)(x, t.Random()));
        PutRanges(t, *ranges);
        DestroyRanges(t, ranges);
    }
}

// two that match byte for byte
DIFFTEST(ArrayPoints, "U2DSparseArrayPointContainer::BuildPointList")
{
    void (Array::*build)(std::vector<Point> &, S32);
    t.Function(build);
    while (t.Case(2000)) {
        SideArray array(t);
        array.Fill(t.Random(0, 60));
        std::vector<Point> points;
        ((*array).*build)(points, t.Random(1, 5));
        for (U32 i = 0; i < points.size(); i++)
            PutPoint(t, points[i]);
    }
}

DIFFTEST(ArrayCount, "U2DSparseArrayPointContainer::CountContainerNodes")
{
    S32 (Array::*count)();
    t.Function(count);
    while (t.Case(1000)) {
        SideArray array(t);
        array.Fill(t.Random(0, 60));
        t.Put(((*array).*count)());
    }
}
