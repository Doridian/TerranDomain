// U2DPoint: a point of longs or floats. A template: its members' names are
// ours, after GE2DPoint's.
#ifndef LLE_U2DPOINT_H
#define LLE_U2DPOINT_H

#include "ErrorSystem.h"
#include "FSFile.h"
#include "LLEApi.h"

#include <algorithm>
#include <math.h>
#include <vector>

template <class T>
class U2DPoint {
public:
    U2DPoint() { mX = 0; mY = 0; }
    U2DPoint(const T &x, const T &y);
    U2DPoint(const U2DPoint &other) { mX = other.mX; mY = other.mY; }
    ~U2DPoint() {}
    U2DPoint &operator=(const U2DPoint &other) { mX = other.mX; mY = other.mY; return *this; }

    bool operator==(const U2DPoint &other) const;
    bool IsAt(const U2DPoint &other) const { return other.mX == mX && other.mY == mY; }
    bool operator<(const U2DPoint &other) const;        // the lower one first, then the one to the right

    T GetX() const { return mX; }
    T GetY() const { return mY; }
    void SetXY(T x, T y) { mX = x; mY = y; }
    void SetX(T x) { mX = x; }
    void SetY(T y) { mY = y; }
    T DistanceTo(const U2DPoint &other) const;
    T DistanceToSquared(const U2DPoint &other) const;
    float FUN_0041210d(const U2DPoint &other) const;    // the same as a float; ee's own
    // 1 when this point is to the left of the way from start to end, -1 to
    // the right, 0 on it
    S32 GetSide(const U2DPoint &start, const U2DPoint &end) const;

    // the distance, squared, in floats; ee:0041210d (our name; src/ee/Points.cpp has it)
    float FUN_0041210d(const U2DPoint &other) const;

    // the tiles on the way to another point; in ee only, ee:004ea51e (our name)
    void FUN_004ea51e(const U2DPoint &to, float width, std::vector<U2DPoint> &tiles) const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    T mX;
    T mY;
};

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
bool U2DPoint<T>::operator<(const U2DPoint &other) const
{
    return GetY() < other.GetY() || (GetY() == other.GetY() && GetX() > other.GetX());
}

template <class T>
T U2DPoint<T>::DistanceTo(const U2DPoint &other) const
{
    T squared = (mX - other.GetX()) * (mX - other.GetX()) + (mY - other.GetY()) * (mY - other.GetY());
    return (T)sqrt(squared);
}

template <class T>
T U2DPoint<T>::DistanceToSquared(const U2DPoint &other) const
{
    return (mX - other.GetX()) * (mX - other.GetX()) + (mY - other.GetY()) * (mY - other.GetY());
}

template <class T>
float U2DPoint<T>::FUN_0041210d(const U2DPoint &other) const
{
    T dy = mY - other.mY;
    T dx = mX - other.mX;
    return (float)(dx * dx) + (float)(dy * dy);
}

template <class T>
S32 U2DPoint<T>::GetSide(const U2DPoint &start, const U2DPoint &end) const
{
    T area = (mY - start.mY) * (end.mX - start.mX) - (end.mY - start.mY) * (mX - start.mX);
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
        for (S32 i = count - 1; i >= 0; i--)
            sum.SetXY(sum.GetX() + (float)points[i].GetX() / (float)(S32)count,
                      sum.GetY() + (float)points[i].GetY() / (float)(S32)count);
        result.SetXY((T)sum.GetX(), (T)sum.GetY());
        if (isOneOfThem && std::find(points.begin(), points.end(), result) == points.end()) {
            closest = points.back();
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
