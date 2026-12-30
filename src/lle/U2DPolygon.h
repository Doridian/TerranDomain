// U2DPolygon: a polygon of longs or floats, any (U2DPolygon) or convex
// (U2DConvexHull, U2DConvexHull.h). The classes' names are in lle's RTTI; their
// members' names, and the files', are ours.
#ifndef LLE_U2DPOLYGON_H
#define LLE_U2DPOLYGON_H

#include "GEVector.h"
#include "U2DGrahamsAlgorithm.h"
#include "U2DRectangle.h"

#include <map>

template <class T>
class U2DPolygon {
public:
    U2DPolygon() {}
    virtual ~U2DPolygon() {}
    virtual KEPT ComputeArea() = 0;
    // isValid: counterclockwise and each only once
    virtual void SetPoints(const std::vector<U2DPoint<T> > &points, bool isValid) = 0;
    virtual void VirtualAt12();                 // goes through the points and does nothing
    // point's place on the line from start to end, cosine that of the angle
    // between the ways from start to point and to end
    virtual U2DPoint<T> GetProjectedPoint(const U2DPoint<T> &point, float cosine, const U2DPoint<T> &start,
                                          const U2DPoint<T> &end) const;
    virtual U2DPoint<T> GetClosestPoint(const U2DPoint<T> &point) const;
    // of the two polygons to each other
    virtual void GetClosestPoints(const U2DPolygon &other, U2DPoint<T> &point, U2DPoint<T> &othersPoint) const;
    virtual U2DPoint<T> GetClosestVertex(const U2DPoint<T> &point) const;
    virtual S32 GetClosestVertexIndex(const U2DPoint<T> &point) const;     // -1 without any
    virtual S32 Load(FSFile &file);
    virtual S32 Save(FSFile &file) const;
    virtual bool Contains(const U2DPoint<T> &point) const;
    virtual void ComputeCenter();
    virtual void MakeConvex();

    // ee's own: the box first
    bool FUN_0040dda4(const U2DPoint<T> &point) const
    {
        bool result = mBounds.FUN_0040ddc6(point);
        if (result)
            result = Contains(point);
        return result;
    }
    U32 GetPointCount() const;
    U32 FUN_00412187() const { return mPoints.size(); }         // the same, ee's own
    const U2DRectangle<T> &GetBounds() const { return mBounds; }
    const U2DPoint<T> &GetCenter() const { return mCenter; }
    std::vector<U2DPoint<T> > &GetPoints() { return mPoints; }      // and these
    U2DPoint<T> &GetPoint(U32 index) { return mPoints[index]; }

protected:
    // A point's order by y, then from right to left
    struct IsLower {
        bool operator()(const U2DPoint<T> &point, const U2DPoint<T> &other) const
        {
            return point.GetY() < other.GetY() || (point.GetY() == other.GetY() && point.GetX() > other.GetX());
        }
    };

    void SortPoints(const IsLower &isLower);

    std::vector<U2DPoint<T> > mPoints;
    U2DRectangle<T> mBounds;
    U2DPoint<T> mCenter;                        // the points' average
};

template <class T>
void U2DPolygon<T>::VirtualAt12()
{
    for (U32 i = 0; i < mPoints.size(); i++)
        ;
}

template <class T>
U2DPoint<T> U2DPolygon<T>::GetProjectedPoint(const U2DPoint<T> &point, float cosine, const U2DPoint<T> &start,
                                             const U2DPoint<T> &end) const
{
    U2DPoint<T> result(point);
    GEVector toEnd;
    GEVector toPoint;
    if (!(start == end) && !(point == start) && !(point == end)) {
        toPoint.SetX((KEPT)point.GetX() - (KEPT)start.GetX());
        toPoint.SetY((KEPT)point.GetY() - (KEPT)start.GetY());
        toPoint.Normalize();
        toEnd.SetX((KEPT)end.GetX() - (KEPT)start.GetX());
        toEnd.SetY((KEPT)end.GetY() - (KEPT)start.GetY());
        toEnd.Normalize();
        KEPT distance = start.FUN_004120d7(point) * cosine;
        result.SetX((T)(toEnd.GetX() * distance + start.GetX()));
        result.SetY((T)(toEnd.GetY() * distance + start.GetY()));
    }
    return result;
}

template <class T>
U2DPoint<T> U2DPolygon<T>::GetClosestPoint(const U2DPoint<T> &point) const
{
    U2DPoint<T> result;
    U2DPoint<T> other;
    GEVector toNeighbor;
    GEVector toPoint;
    float cosine;
    float distance = 0;
    S32 closest = GetClosestVertexIndex(point);
    S32 previous = closest > 0 ? closest - 1 : mPoints.size() - 1;
    S32 next = closest < (S32)(mPoints.size() - 1) ? closest + 1 : 0;
    bool isFound = false;
    if (closest >= 0 && closest < (S32)mPoints.size() && !(mPoints[closest] == point)) {
        if (mPoints.size() > 1) {
            if (mPoints.size() > 2) {
                if (next != previous) {
                    if (point == mPoints[closest]) {
                        isFound = true;
                    } else {
                        toPoint.SetX(point.GetX() - mPoints[closest].GetX());
                        toPoint.SetY(point.GetY() - mPoints[closest].GetY());
                        toPoint.Normalize();
                        toNeighbor.SetX(mPoints[previous].GetX() - mPoints[closest].GetX());
                        toNeighbor.SetY(mPoints[previous].GetY() - mPoints[closest].GetY());
                        toNeighbor.Normalize();
                        cosine = toPoint.DotProduct(toNeighbor);
                        if (cosine >= 0.0f) {
                            result = GetProjectedPoint(point, cosine, mPoints[closest], mPoints[previous]);
                            distance = point.FUN_0041210d(result);
                            isFound = true;
                        }
                        toNeighbor.SetX(mPoints[next].GetX() - mPoints[closest].GetX());
                        toNeighbor.SetY(mPoints[next].GetY() - mPoints[closest].GetY());
                        toNeighbor.Normalize();
                        cosine = toPoint.DotProduct(toNeighbor);
                        if (cosine >= 0.0f) {
                            other = GetProjectedPoint(point, cosine, mPoints[closest], mPoints[next]);
                            if (distance == 0.0f || point.FUN_0041210d(other) < distance) {
                                result = other;
                                isFound = true;
                            }
                        }
                    }
                    if (!isFound)
                        result = mPoints[closest];
                } else {
                    result = mPoints[closest];
                }
            } else {
                toPoint.SetX(point.GetX() - mPoints[closest].GetX());
                toPoint.SetY(point.GetY() - mPoints[closest].GetY());
                toPoint.Normalize();
                toNeighbor.SetX(mPoints[previous].GetX() - mPoints[closest].GetX());
                toNeighbor.SetY(mPoints[previous].GetY() - mPoints[closest].GetY());
                toNeighbor.Normalize();
                cosine = toPoint.DotProduct(toNeighbor);
                if (cosine >= 0.0f) {
                    result = GetProjectedPoint(point, cosine, mPoints[closest], mPoints[previous]);
                    distance = point.FUN_0041210d(result);
                } else {
                    result = mPoints[closest];
                }
            }
        } else {
            result = *mPoints.begin();
        }
    } else {
        result = point;
    }
    return result;
}

template <class T>
void U2DPolygon<T>::GetClosestPoints(const U2DPolygon &other, U2DPoint<T> &point, U2DPoint<T> &othersPoint) const
{
    std::multimap<float, std::pair<S32, S32> > distances;
    U2DPoint<T> onOther;
    U2DPoint<T> onThis;
    float distance = 0;
    point.SetXY(0, 0);
    othersPoint.SetXY(0, 0);
    for (S32 i = mPoints.size() - 1; i >= 0; i--) {
        S32 closest = other.GetClosestVertexIndex(mPoints[i]);
        if (closest < (S32)other.mPoints.size())
            distance = other.mPoints[closest].FUN_0041210d(mPoints[i]);
        distances.insert(std::make_pair(distance, std::make_pair(i, closest)));
    }
    if (distances.size() > 0) {
        std::pair<S32, S32> closest = (*distances.begin()).second;
        onOther = other.GetClosestPoint(mPoints[closest.first]);
        onThis = GetClosestPoint(other.mPoints[closest.second]);
        distance = mPoints[closest.first].FUN_0041210d(onOther);
        if (other.mPoints[closest.second].FUN_0041210d(onThis) < distance) {
            point = onThis;
            othersPoint = other.mPoints[closest.second];
        } else {
            point = mPoints[closest.first];
            othersPoint = onOther;
        }
    }
}

template <class T>
U2DPoint<T> U2DPolygon<T>::GetClosestVertex(const U2DPoint<T> &point) const
{
    U2DPoint<T> result;
    if (mPoints.size() > 0) {
        T least = point.DistanceToSquared(mPoints.back());
        result = mPoints.back();
        for (S32 i = mPoints.size() - 2; i >= 0; i--) {
            KEPT_OF(T) distance = point.DistanceToSquared(mPoints[i]);
            if (distance < least) {
                least = distance;
                result = mPoints[i];
            }
        }
    }
    return result;
}

template <class T>
S32 U2DPolygon<T>::GetClosestVertexIndex(const U2DPoint<T> &point) const
{
    S32 result = -1;
    if (mPoints.size() > 0) {
        T least = point.DistanceToSquared(mPoints.back());
        result = mPoints.size() - 1;
        for (S32 i = mPoints.size() - 2; i >= 0; i--) {
            KEPT_OF(T) distance = point.DistanceToSquared(mPoints[i]);
            if (distance < least) {
                least = distance;
                result = i;
            }
        }
    }
    return result;
}

template <class T>
S32 U2DPolygon<T>::Load(FSFile &file)
{
    S32 count = 0;
    if (file.GetIsOpen()) {
        S32 result = file.Read(count);
        if (result != keseOK)
            return result;
        mPoints.resize(count);
        for (S32 i = 0; i < count; i++) {
            result = mPoints[i].Load(file);
            if (result != keseOK)
                return result;
        }
        return mBounds.Load(file);
    }
    return kErrorNotOpen;
}

template <class T>
S32 U2DPolygon<T>::Save(FSFile &file) const
{
    S32 count = mPoints.size();
    if (file.GetIsOpen()) {
        S32 result = file.Write(count);
        if (result != keseOK)
            return result;
        for (S32 i = 0; i < count; i++) {
            result = mPoints[i].Save(file);
            if (result != keseOK)
                return result;
        }
        return mBounds.Save(file);
    }
    return kErrorNotOpen;
}

// Counts the edges that a line through the point crosses to either side.
// O'Rourke's test for a point that is a corner compares the wrong one here: the
// corner with where the one before is seen from the point.
template <class T>
bool U2DPolygon<T>::Contains(const U2DPoint<T> &point) const
{
    U2DPoint<T> corner;
    S32 rightCrossings = 0;
    S32 leftCrossings = 0;
    S32 count = mPoints.size();
    bool result = false;
    if (count != 0) {
        for (S32 i = 0; i < count; i++) {
            if (corner == mPoints[i]) {
                result = true;
                break;
            }
            corner.SetXY(mPoints[i].GetX() - point.GetX(), mPoints[i].GetY() - point.GetY());
            S32 before = (i + count - 1) % count;
            U2DPoint<T> previous(mPoints[before].GetX() - point.GetX(), mPoints[before].GetY() - point.GetY());
            bool isRight = (corner.GetY() > 0) != (previous.GetY() > 0);
            bool isLeft = (corner.GetY() < 0) != (previous.GetY() < 0);
            if (isRight || isLeft) {
                float x = (KEPT)(corner.GetX() * previous.GetY() - previous.GetX() * corner.GetY()) /
                          (KEPT)(previous.GetY() - corner.GetY());
                if (isRight && x > 0.0f)
                    rightCrossings++;
                if (isLeft && x < 0.0f)
                    leftCrossings++;
            }
        }
        if (rightCrossings % 2 != leftCrossings % 2 || rightCrossings % 2 == 1)
            result = true;
    }
    return result;
}

template <class T>
void U2DPolygon<T>::ComputeCenter()
{
    U2DPoint<float> center;
    S32 count = mPoints.size();
#ifdef PORT
    KEPT x = 0.0f;
#endif
    for (S32 i = count - 1; i >= 0; i--) {
#ifdef PORT
        // x stays in the register to the end, y doesn't
        x += mPoints[i].GetX() / (KEPT)count;
#else
        center.SetX(center.GetX() + mPoints[i].GetX() / (KEPT)count);
#endif
        center.SetY(center.GetY() + mPoints[i].GetY() / (KEPT)count);
    }
    U2DSetFromFloat(mCenter, center);
#ifdef PORT
    mCenter.SetX((T)x);                     // and is cut off there, where T is whole
#endif
}

template <class T>
void U2DPolygon<T>::MakeConvex()
{
    U2DGrahamsAlgorithm<T> algorithm;
    SortPoints(IsLower());
    algorithm.Compute(mPoints, mPoints);
}

template <class T>
U32 U2DPolygon<T>::GetPointCount() const
{
    return mPoints.size();
}

template <class T>
void U2DPolygon<T>::SortPoints(const IsLower &isLower)
{
    std::sort(mPoints.begin(), mPoints.end(), isLower);
}

#endif
