// U2DPoint: a point of longs or floats. A template: its members' names are
// ours, after GE2DPoint's.
#ifndef LLE_U2DPOINT_H
#define LLE_U2DPOINT_H

#include "../common/Spend.h"
#include "ErrorSystem.h"
#include "FSFile.h"
#include "GE2DPoint.h"
#include "GEVector.h"
#include "LLEApi.h"
#include "UMath.h"

#include <algorithm>
#include <math.h>
#include <vector>

template <class T>
class U2DPoint {
public:
    U2DPoint() { mX = 0; mY = 0; }
    U2DPoint(const T &x, const T &y);
    explicit U2DPoint(const GE2DPoint &point) { mX = (T)point.GetX(); mY = (T)point.GetY(); }  // its tile
    U2DPoint(const U2DPoint &other) { mX = other.mX; mY = other.mY; }
    ~U2DPoint() {}
    U2DPoint &operator=(const U2DPoint &other) { mX = other.mX; mY = other.mY; return *this; }

    bool operator==(const U2DPoint &other) const;
    bool operator!=(const U2DPoint &other) const;
    bool IsAt(const U2DPoint &other) const { return other.mX == mX && other.mY == mY; }
    bool operator<(const U2DPoint &other) const;        // the lower one first, then the one to the right

    T GetX() const { return mX; }
    T GetY() const { return mY; }
    T &X() { return mX; }                               // to change them
    const T &X() const { return mX; }                   // or to pass them on
    T &Y() { return mY; }
    const T &Y() const { return mY; }
    void SetXY(T x, T y) { mX = x; mY = y; }
    void SetX(const T &x) { mX = x; }
    void SetY(const T &y) { mY = y; }
    T DistanceToSquared(const U2DPoint &other) const;
    float FUN_0041210d(const U2DPoint &other) const;    // the same as a float: not cut off, whatever T is
    float FUN_004120d7(const U2DPoint &other) const;    // the distance
    // 1 when this point is to the left of the way from start to end, -1 to
    // the right, 0 on it
    S32 GetSide(const U2DPoint &start, const U2DPoint &end) const;

    // ee's own
    T FUN_00489d4c(const U2DPoint &other) const;        // the distance, whole
    float FUN_005df3d5(const U2DPoint &other) const;    // the way to the other, as a yaw
    U2DPoint FUN_005dffe3(const U2DPoint &start, const U2DPoint &end) const;    // where the line between them is nearest
    // the same with the cosine of the angle at start known
    U2DPoint FUN_005e04d1(float cosine, const U2DPoint &start, const U2DPoint &end) const;

    // the tiles on the way to another point; in ee only, ee:004ea51e (our name)
    void FUN_004ea51e(const U2DPoint &to, float width, std::vector<U2DPoint> &tiles) const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    T mX;
    T mY;
};

// A point as one of floats, and one of floats as one of T
inline const U2DPoint<float> &U2DToFloat(const U2DPoint<float> &point) { return point; }

inline U2DPoint<float> U2DToFloat(const U2DPoint<S32> &point)
{
    U2DPoint<float> result;
    result.SetXY((float)point.GetX(), (float)point.GetY());
    return result;
}

inline void U2DSetFromFloat(U2DPoint<float> &point, const U2DPoint<float> &from) { point = from; }

inline void U2DSetFromFloat(U2DPoint<S32> &point, const U2DPoint<float> &from)
{
    point.SetXY((S32)from.GetX(), (S32)from.GetY());
}

// ee calls it (ee:0047e9a3), lle has it inline
#if defined(LLE_BUILD) || defined(PORT) || defined(U2DPOINT_INLINE)
template <class T>
inline U2DPoint<T>::U2DPoint(const T &x, const T &y)
{
    mX = x;
    mY = y;
}
#endif

template <class T>
bool U2DPoint<T>::operator==(const U2DPoint &other) const
{
    return mX == other.mX && mY == other.mY;
}

template <class T>
bool U2DPoint<T>::operator!=(const U2DPoint &other) const
{
    return mX != other.mX || mY != other.mY;
}

template <class T>
bool U2DPoint<T>::operator<(const U2DPoint &other) const
{
    return GetY() < other.GetY() || (GetY() == other.GetY() && GetX() > other.GetX());
}

template <class T>
T U2DPoint<T>::DistanceToSquared(const U2DPoint &other) const
{
    return (mX - other.GetX()) * (mX - other.GetX()) + (mY - other.GetY()) * (mY - other.GetY());
}

template <class T>
float U2DPoint<T>::FUN_0041210d(const U2DPoint &other) const
{
    return (float)((mX - other.GetX()) * (mX - other.GetX())) + (float)((mY - other.GetY()) * (mY - other.GetY()));
}

template <class T>
float U2DPoint<T>::FUN_005df3d5(const U2DPoint &other) const
{
    float y = (float)other.mY - (float)mY;
    float x = -((float)other.mX - (float)mX);
    return UMArcTan2(x, y);
}

template <class T>
T U2DPoint<T>::FUN_00489d4c(const U2DPoint &other) const
{
    T dy = mY - other.GetY();
    T dx = mX - other.GetX();
    return (T)sqrt((float)(dx * dx) + (float)(dy * dy));
}

template <class T>
U2DPoint<T> U2DPoint<T>::FUN_005e04d1(float cosine, const U2DPoint &start, const U2DPoint &end) const
{
    U2DPoint result(*this);
    GEVector line;
    GEVector toPoint;

    if (!(start == end)) {
        toPoint.SetX((float)GetX() - (float)start.GetX());
        toPoint.SetY((float)GetY() - (float)start.GetY());
        toPoint.Normalize();
        line.SetX((float)end.GetX() - (float)start.GetX());
        line.SetY((float)end.GetY() - (float)start.GetY());
        line.Normalize();
        float along = start.FUN_004120d7(result) * cosine;
        result.SetX(line.GetX() * along + start.GetX());
        result.SetY(line.GetY() * along + start.GetY());
    }
    return result;
}

template <class T>
U2DPoint<T> U2DPoint<T>::FUN_005dffe3(const U2DPoint &start, const U2DPoint &end) const
{
    GEVector line;
    U2DPoint result(*this);
    GEVector toPoint;

    if (!(result == start) && !(result == end)) {
        if (start == end) {
            result = start;
        } else {
            toPoint.SetX((float)mX - (float)start.mX);
            toPoint.SetY((float)mY - (float)start.mY);
            toPoint.Normalize();
            line.SetX((float)end.mX - (float)start.mX);
            line.SetY((float)end.mY - (float)start.mY);
            line.Normalize();
            float cosine = line.DotProduct(toPoint);
            if (cosine >= 0.0f)
                result = FUN_005e04d1(cosine, start, end);
            else
                result = FUN_0041210d(start) < FUN_0041210d(end) ? start : end;
        }
    }
    return result;
}

template <class T>
float U2DPoint<T>::FUN_004120d7(const U2DPoint &other) const
{
    float squared = (float)((mX - other.GetX()) * (mX - other.GetX())) + (float)((mY - other.GetY()) * (mY - other.GetY()));
    return (float)sqrt(squared);
}

template <class T>
S32 U2DPoint<T>::GetSide(const U2DPoint &start, const U2DPoint &end) const
{
    double area = (double)(mY - start.mY) * (double)(end.mX - start.mX) - (double)(end.mY - start.mY) * (double)(mX - start.mX);
    if (area > 0.0)
        return 1;
    if (area < 0.0)
        return -1;
    return 0;
}

template <class T>
S32 U2DPoint<T>::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mX);
        if (result == keseOK)
            result = file.Read(mY);
        return result;
    }
    return kErrorNotOpen;
}

template <class T>
S32 U2DPoint<T>::Save(FSFile &file) const
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mX);
        if (result == keseOK)
            result = file.Write(mY);
        return result;
    }
    return kErrorNotOpen;
}

// The average, or the point that's closest to it when it has to be one of
// them. (Our name.)
template <class T>
U2DPoint<T> UComputeCenterPoint(const std::vector<U2DPoint<T> > &points, bool isOneOfThem)
{
    U2DPoint<float> sum;
    U2DPoint<T> result;
    U2DPoint<T> closest;
    U32 count = points.size();
    if (points.size() > 0) {
        for (S32 i = count - 1; i >= 0; i--) {
            float x = (float)points[i].GetX() / (float)(S32)count;
            sum.SetX(sum.GetX() + x);
            float y = (float)points[i].GetY() / (float)(S32)count;
            sum.SetY(sum.GetY() + y);
        }
        result.SetXY((T)sum.GetX(), (T)sum.GetY());
        if (isOneOfThem && std::find(points.begin(), points.end(), result) == points.end()) {
            closest = points.back();
            // for the inliner: it leaves back() alone in the original
            SPEND(6, points.size());
            T best = result.DistanceToSquared(closest);
            for (S32 i = points.size() - 2; i >= 0; i--) {
                T distance = result.DistanceToSquared(points[i]);
                if (distance <= best) {
                    closest = points[i];
                    best = distance;
                }
            }
            result = closest;
        }
    }
    return result;
}

#endif
