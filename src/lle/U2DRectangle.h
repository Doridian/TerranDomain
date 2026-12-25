// U2DRectangle: a rectangle of longs or floats. A template: its members' names
// are ours, after GERectangle's, and so is the file's.
#ifndef LLE_U2DRECTANGLE_H
#define LLE_U2DRECTANGLE_H

#include "U2DPoint.h"

template <class T>
class U2DRectangle {
public:
    U2DRectangle() { mTop = 0; mLeft = 0; mBottom = 0; mRight = 0; }
    ~U2DRectangle() {}

    T GetLeft() const { return mLeft; }
    T GetTop() const { return mTop; }
    T GetRight() const { return mRight; }
    T GetBottom() const { return mBottom; }
    U2DPoint<T> GetTopLeft() const { return U2DPoint<T>(mLeft, mTop); }
    U2DPoint<T> GetTopRight() const { return U2DPoint<T>(mRight, mTop); }
    U2DPoint<T> GetBottomLeft() const { return U2DPoint<T>(mLeft, mBottom); }
    U2DPoint<T> GetBottomRight() const { return U2DPoint<T>(mRight, mBottom); }
    void SetLeft(T left) { mLeft = left; }
    void SetTop(T top) { mTop = top; }
    void SetRight(T right) { mRight = right; }
    void SetBottom(T bottom) { mBottom = bottom; }
    void SetTopLeft(const U2DPoint<T> &point) { mTop = point.GetY(); mLeft = point.GetX(); }
    void SetBottomRight(const U2DPoint<T> &point) { mBottom = point.GetY(); mRight = point.GetX(); }
    void Clear() { mTop = 0; mLeft = 0; mBottom = 0; mRight = 0; }
    void Extend(const U2DPoint<T> &point);

    // ee's own
    bool FUN_0040ddc6(const U2DPoint<T> &point) const;      // is the point in it?
    void FUN_0045f734(U2DPoint<T> &center) const;
    U2DPoint<T> FUN_005f82b4(const U2DPoint<T> &point) const;   // the corner that's nearest to the point

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    T mBottom;
    T mLeft;
    T mRight;
    T mTop;
};

template <class T>
void U2DRectangle<T>::Extend(const U2DPoint<T> &point)
{
    mLeft = GetLeft() < point.GetX() ? GetLeft() : point.GetX();
    mRight = GetRight() > point.GetX() ? GetRight() : point.GetX();
    mTop = GetTop() < point.GetY() ? GetTop() : point.GetY();
    mBottom = point.GetY() < mBottom ? mBottom : point.GetY();
}

template <class T>
bool U2DRectangle<T>::FUN_0040ddc6(const U2DPoint<T> &point) const
{
    return point.GetX() >= mLeft && point.GetX() <= mRight && point.GetY() >= mTop && point.GetY() <= mBottom;
}

template <class T>
void U2DRectangle<T>::FUN_0045f734(U2DPoint<T> &center) const
{
    center.SetX(mLeft + (mRight - mLeft) / 2);
    center.SetY(mTop + (mBottom - mTop) / 2);
}

template <class T>
U2DPoint<T> U2DRectangle<T>::FUN_005f82b4(const U2DPoint<T> &point) const
{
    U2DPoint<T> corner = GetTopLeft();
    U2DPoint<T> closest = corner;
    float least = point.FUN_0041210d(corner);
    float distance;

    corner = GetBottomLeft();
    distance = point.FUN_0041210d(corner);
    if (distance < least) {
        least = distance;
        closest = corner;
    }
    corner = GetTopRight();
    distance = point.FUN_0041210d(corner);
    if (distance < least) {
        least = distance;
        closest = corner;
    }
    corner = GetBottomRight();
    distance = point.FUN_0041210d(corner);
    if (distance < least)
        closest = corner;
    return closest;
}

template <class T>
S32 U2DRectangle<T>::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mLeft);
        if (result == keseOK) {
            result = file.Read(mTop);
            if (result == keseOK) {
                result = file.Read(mRight);
                if (result == keseOK)
                    result = file.Read(mBottom);
            }
        }
        return result;
    }
    return kErrorNotOpen;
}

template <class T>
S32 U2DRectangle<T>::Save(FSFile &file) const
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mLeft);
        if (result == keseOK) {
            result = file.Write(mTop);
            if (result == keseOK) {
                result = file.Write(mRight);
                if (result == keseOK)
                    result = file.Write(mBottom);
            }
        }
        return result;
    }
    return kErrorNotOpen;
}

#endif
