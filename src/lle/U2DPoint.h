// U2DPoint: a point of longs or floats. A template: its members' names are
// ours, after GE2DPoint's.
#ifndef LLE_U2DPOINT_H
#define LLE_U2DPOINT_H

#include "LLEApi.h"

#include <algorithm>
#include <vector>

template <class T>
class U2DPoint {
public:
    U2DPoint() { mX = 0; mY = 0; }
    U2DPoint(T x, T y) { mX = x; mY = y; }
    U2DPoint(const U2DPoint &other) { mX = other.mX; mY = other.mY; }
    ~U2DPoint() {}
    U2DPoint &operator=(const U2DPoint &other) { mX = other.mX; mY = other.mY; return *this; }

    bool operator==(const U2DPoint &other) const;

    T GetX() const { return mX; }
    T GetY() const { return mY; }
    void SetXY(T x, T y) { mX = x; mY = y; }
    void SetX(T x) { mX = x; }
    void SetY(T y) { mY = y; }
    T DistanceToSquared(const U2DPoint &other) const;

private:
    T mX;
    T mY;
};

template <class T>
bool U2DPoint<T>::operator==(const U2DPoint &other) const
{
    return mX == other.mX && mY == other.mY;
}

template <class T>
T U2DPoint<T>::DistanceToSquared(const U2DPoint &other) const
{
    return (mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY);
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
