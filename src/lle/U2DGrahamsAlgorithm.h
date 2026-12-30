// U2DGrahamsAlgorithm: the convex hull of points, by Graham's scan. The class's
// name is in lle's RTTI; its members' names, and the file's, are ours.
#ifndef LLE_U2DGRAHAMSALGORITHM_H
#define LLE_U2DGRAHAMSALGORITHM_H

#include "U2DPoint.h"
#include "../common/Spend.h"

template <class T>
class U2DGrahamsAlgorithm {
public:
    U2DGrahamsAlgorithm() {}
    virtual ~U2DGrahamsAlgorithm() {}

    // hull may be points itself. Of less than three points it's not touched
    void Compute(const std::vector<U2DPoint<T> > &points, std::vector<U2DPoint<T> > &hull);

public:         // for the library's instances (*Instances.cpp)
    struct IndexedPoint {
        IndexedPoint() : mIndex(-1), mIsRemoved(false) {}

        U2DPoint<T> mPoint;
        S32 mIndex;                             // in the points given
        mutable bool mIsRemoved;                // another one is as far around, and further out
    };

private:

    // counterclockwise around the first point, and the nearer first of two in
    // the same direction, which it marks
    struct IsBefore {
        IsBefore(const U2DGrahamsAlgorithm &algorithm) : mAlgorithm(&algorithm) { mFirst = algorithm.mPoints[0].mPoint; }

        bool operator()(const IndexedPoint &point, const IndexedPoint &other) const
        {
            T side = (T)other.mPoint.GetSide(mFirst, point.mPoint);
            // the inliner's budget: a call of its own in the original
            SPEND(8, mFirst.GetX());
            if (side > 0)
                return true;
            if (side < 0)
                return false;
            return IsNearer(point, other);
        }
        bool IsNearer(const IndexedPoint &point, const IndexedPoint &other) const
        {
#ifdef PORT
            T pointX = point.mPoint.GetX() - mFirst.GetX();     // the only one that's stored
            KEPT_OF(T) x = UMAbs(pointX) - UMAbs(other.mPoint.GetX() - mFirst.GetX());
#else
            T x = UMAbs(point.mPoint.GetX() - mFirst.GetX()) - UMAbs(other.mPoint.GetX() - mFirst.GetX());
#endif
            KEPT_OF(T) y = UMAbs(point.mPoint.GetY() - mFirst.GetY()) - UMAbs(other.mPoint.GetY() - mFirst.GetY());
            if (x < 0 || y < 0) {
                point.mIsRemoved = true;
                return true;
            }
            if (x > 0 || y > 0) {
                other.mIsRemoved = true;
                return false;
            }
            if (point.mIndex > other.mIndex) {
                other.mIsRemoved = true;
                return false;
            }
            if (point.mIndex != other.mIndex)
                point.mIsRemoved = true;
            return false;
        }

        const U2DGrahamsAlgorithm *mAlgorithm;
        U2DPoint<T> mFirst;
    };
    friend struct IsBefore;                     // VC6 wants it

    void MoveLowestToFront();
    void RemoveMarked();
    void Scan(std::vector<U2DPoint<T> > &hull);

    std::vector<IndexedPoint> mPoints;
};

template <class T>
void U2DGrahamsAlgorithm<T>::Compute(const std::vector<U2DPoint<T> > &points, std::vector<U2DPoint<T> > &hull)
{
    if (points.size() >= 3) {
        mPoints.resize(points.size());
        for (S32 i = points.size() - 1; i >= 0; i--) {
            mPoints[i].mPoint = points[i];
            mPoints[i].mIndex = i;
            mPoints[i].mIsRemoved = false;
        }
        MoveLowestToFront();
        std::sort(mPoints.begin() + 1, mPoints.end(), IsBefore(*this));
        RemoveMarked();
        Scan(hull);
    }
}

template <class T>
void U2DGrahamsAlgorithm<T>::MoveLowestToFront()
{
    U32 lowest = 0;
    U32 count = mPoints.size();
    for (U32 i = 1; i < count; i++) {
        const IndexedPoint &point = mPoints[i];
        if (point.mPoint < mPoints[lowest].mPoint)
            lowest = i;
    }
    std::swap(mPoints[0], mPoints[lowest]);
}

template <class T>
void U2DGrahamsAlgorithm<T>::RemoveMarked()
{
    U32 kept = 0;
    for (U32 i = 0; i < mPoints.size(); i++) {
        if (!mPoints[i].mIsRemoved) {
            mPoints[kept] = mPoints[i];
            kept++;
        }
    }
    if (kept < mPoints.size())
        mPoints.erase(mPoints.begin() + kept, mPoints.end());
}

template <class T>
void U2DGrahamsAlgorithm<T>::Scan(std::vector<U2DPoint<T> > &hull)
{
    std::vector<IndexedPoint> stack;
    SPEND(1, mPoints.size());
    if (mPoints.size() >= 2) {
        stack.push_back(mPoints[0]);
        stack.push_back(mPoints[1]);
        S32 i = 2;
        while (i < (S32)mPoints.size()) {
            const IndexedPoint &last = stack[stack.size() - 1];
            const IndexedPoint &before = stack[stack.size() - 2];
            if (mPoints[i].mPoint.GetSide(before.mPoint, last.mPoint) > 0) {
                stack.push_back(mPoints[i]);
                i++;
            } else {
                stack.pop_back();
            }
        }
    }
    hull.resize(stack.size());
    for (S32 i = stack.size() - 1; i >= 0; i--)
        hull[i] = stack[i].mPoint;
}

#endif
