// U2DRectangle: a rectangle of longs or floats. A template: its members' names
// are ours, after GERectangle's, and so is the file's.
#ifndef LLE_U2DRECTANGLE_H
#define LLE_U2DRECTANGLE_H

#include "U2DPoint.h"

template <class T>
class U2DRectangle {
public:
    U2DRectangle() { mTop = 0; mLeft = 0; mBottom = 0; mRight = 0; }
    U2DRectangle(T left, T top, T right, T bottom) { mBottom = bottom; mLeft = left; mRight = right; mTop = top; }
    U2DRectangle(const U2DPoint<T> &topLeft, const U2DPoint<T> &bottomRight)
    {
        mTop = topLeft.GetY();
        mLeft = topLeft.GetX();
        mBottom = bottomRight.GetY();
        mRight = bottomRight.GetX();
    }
    ~U2DRectangle() {}
    U2DRectangle &operator=(const U2DRectangle &other)
    {
        mTop = other.mTop;
        mLeft = other.mLeft;
        mBottom = other.mBottom;
        mRight = other.mRight;
        return *this;
    }

    T GetLeft() const { return mLeft; }
    T GetTop() const { return mTop; }
    T GetRight() const { return mRight; }
    T GetBottom() const { return mBottom; }
    T GetWidth() const { return mRight - mLeft; }
    T GetHeight() const { return mBottom - mTop; }
    U2DPoint<T> GetTopLeft() const { U2DPoint<T> corner(mLeft, mTop); return corner; }
    U2DPoint<T> GetTopRight() const { U2DPoint<T> corner(mRight, mTop); return corner; }
    U2DPoint<T> GetBottomLeft() const { U2DPoint<T> corner(mLeft, mBottom); return corner; }
    U2DPoint<T> GetBottomRight() const { U2DPoint<T> corner(mRight, mBottom); return corner; }
    void SetLeft(T left) { mLeft = left; }
    void SetTop(T top) { mTop = top; }
    void SetRight(T right) { mRight = right; }
    void SetBottom(T bottom) { mBottom = bottom; }
    void SetTopLeft(const U2DPoint<T> &point) { mTop = point.GetY(); mLeft = point.GetX(); }
    void SetBottomRight(const U2DPoint<T> &point) { mBottom = point.GetY(); mRight = point.GetX(); }
    void SetTopLeft(T top, T left) { mTop = top; mLeft = left; }
    void SetBottomRight(T bottom, T right) { mBottom = bottom; mRight = right; }
    void Clear() { mTop = 0; mLeft = 0; mBottom = 0; mRight = 0; }
    void Extend(const U2DPoint<T> &point);

    bool IsInside(T x, T y) const { return x >= mLeft && x <= mRight && y >= mTop && y <= mBottom; }

    // ee's own
    bool FUN_0040ddc6(const U2DPoint<T> &point) const;      // is the point in it?
    void FUN_0041da0d(S32 amount, bool notNegative);        // grow on every side
    bool FUN_00473774(const U2DRectangle &other, U2DRectangle &both) const;  // what both have, if anything
    void FUN_0045f734(U2DPoint<T> &center) const;
    U2DPoint<T> FUN_005f82b4(const U2DPoint<T> &point) const;   // the corner that's nearest to the point

    // the point of its edge that's nearest to a point outside
    U2DPoint<T> FUN_005dfafc(const U2DPoint<T> &point) const;
    // the nearest corner, and the two next to it
    U2DPoint<T> FUN_005dfdd8(const U2DPoint<T> &point, U2DPoint<T> &left, U2DPoint<T> &right) const;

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
    mBottom = mBottom > point.GetY() ? mBottom : point.GetY();
}

template <class T>
bool U2DRectangle<T>::FUN_0040ddc6(const U2DPoint<T> &point) const
{
    return point.GetX() >= mLeft && point.GetX() <= mRight && point.GetY() >= mTop && point.GetY() <= mBottom;
}

template <class T>
bool U2DRectangle<T>::FUN_00473774(const U2DRectangle<T> &other, U2DRectangle<T> &both) const
{
    bool result = mLeft <= other.mRight && mRight >= other.mLeft && mTop <= other.mBottom && mBottom >= other.mTop;

    if (result) {
        if (mLeft < other.mLeft)
            both.mLeft = other.mLeft;
        else
            both.mLeft = mLeft;
        if (mRight > other.mRight)
            both.mRight = other.mRight;
        else
            both.mRight = mRight;
        if (mTop < other.mTop)
            both.mTop = other.mTop;
        else
            both.mTop = mTop;
        if (mBottom > other.mBottom)
            both.mBottom = other.mBottom;
        else
            both.mBottom = mBottom;
    }
    return result;
}

template <class T>
void U2DRectangle<T>::FUN_0041da0d(S32 amount, bool notNegative)
{
    mLeft -= amount;
    mTop -= amount;
    mRight += amount;
    mBottom += amount;
    if (notNegative) {
        mLeft = mLeft > 0 ? mLeft : 0;
        mTop = mTop > 0 ? mTop : 0;
    }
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
U2DPoint<T> U2DRectangle<T>::FUN_005dfafc(const U2DPoint<T> &point) const
{
    U2DPoint<T> left;
    U2DPoint<T> right;
    U2DPoint<T> onLeft;
    U2DPoint<T> corner = FUN_005dfdd8(point, left, right);
    U2DPoint<T> closest = corner;

    onLeft = point.FUN_005dffe3(corner, left);
    T distance = onLeft.DistanceToSquared(point);
    closest = point.FUN_005dffe3(corner, right);
    if (distance < closest.DistanceToSquared(point))
        closest = onLeft;
    return closest;
}

template <class T>
U2DPoint<T> U2DRectangle<T>::FUN_005dfdd8(const U2DPoint<T> &point, U2DPoint<T> &left, U2DPoint<T> &right) const
{
    U2DPoint<T> corner = GetTopLeft();
    U2DPoint<T> closest = corner;
    float distance = point.FUN_0041210d(corner);
    float least = distance;

    left = GetBottomLeft();
    right = GetTopRight();
    corner = GetBottomLeft();
    distance = point.FUN_0041210d(corner);
    if (distance < least) {
        closest = corner;
        least = distance;
        left = GetBottomRight();
        right = GetTopLeft();
    }
    corner = GetTopRight();
    distance = point.FUN_0041210d(corner);
    if (distance < least) {
        closest = corner;
        least = distance;
        left = GetTopLeft();
        right = GetBottomRight();
    }
    corner = GetBottomRight();
    distance = point.FUN_0041210d(corner);
    if (distance < least) {
        closest = corner;
        left = GetBottomLeft();
        right = GetTopRight();
    }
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
