// GERectangle: a rectangle on the screen or the ground (lle's exports). Its top
// is less than its bottom, and both edges belong to it.
#ifndef LLE_GERECTANGLE_H
#define LLE_GERECTANGLE_H

#include "GE2DPoint.h"

struct tagRECT;

class LLE_API GERectangle {
public:
    GERectangle() { mTop = 0.0f; mLeft = 0.0f; mBottom = 0.0f; mRight = 0.0f; }
    GERectangle(const GE2DPoint &topLeft, const GE2DPoint &bottomRight)
    {
        mTop = topLeft.GetY();
        mLeft = topLeft.GetX();
        mBottom = bottomRight.GetY();
        mRight = bottomRight.GetX();
    }
    GERectangle(const GE2DPoint &point)
    {
        mTop = point.GetY();
        mLeft = point.GetX();
        mBottom = point.GetY();
        mRight = point.GetX();
    }
    GERectangle(const tagRECT &rectangle);
    GERectangle(S32 left, S32 top, S32 right, S32 bottom)
    {
        mLeft = (float)left;
        mTop = (float)top;
        mRight = (float)right;
        mBottom = (float)bottom;
    }
    GERectangle(float left, float top, float right, float bottom)
    {
        mLeft = left;
        mTop = top;
        mRight = right;
        mBottom = bottom;
    }
    // in pixels: the last one is in it
    GERectangle(const GE2DPoint &topLeft, float width, float height)
    {
        mLeft = topLeft.GetX();
        mRight = mLeft + (width - 1.0f);
        mTop = topLeft.GetY();
        mBottom = mTop + (height - 1.0f);
    }
    ~GERectangle() {}

    // operator= inline (our name)
    void Copy(const GERectangle &other) { mTop = other.mTop; mLeft = other.mLeft; mBottom = other.mBottom; mRight = other.mRight; }
#if defined(GERECTANGLE_ASSIGN_IMPORTED) && !defined(PORT)
    // as GE3DPOINT_ASSIGN_IMPORTED (GE3DPoint.h)
    GERectangle &operator=(const GERectangle &other);
#else
    GERectangle &operator=(const GERectangle &other)
    {
        mTop = other.mTop;
        mLeft = other.mLeft;
        mBottom = other.mBottom;
        mRight = other.mRight;
        return *this;
    }
#endif
    bool operator==(const GERectangle &other) const
    {
        return mTop == other.mTop && mLeft == other.mLeft && mRight == other.mRight && mBottom == other.mBottom;
    }
    bool operator!=(const GERectangle &other) const
    {
        return mTop != other.mTop || mLeft != other.mLeft || mRight != other.mRight || mBottom != other.mBottom;
    }

    bool Contains(const GE2DPoint &point) const
    {
        return point.GetX() >= mLeft && point.GetX() <= mRight && point.GetY() >= mTop && point.GetY() <= mBottom;
    }
    bool Contains(const GERectangle &other) const
    {
        return other.mLeft >= mLeft && other.mRight <= mRight && other.mTop >= mTop && other.mBottom <= mBottom;
    }
    bool Intersects(const GERectangle &other) const
    {
        return mLeft <= other.mRight && mRight >= other.mLeft && mTop <= other.mBottom && mBottom >= other.mTop;
    }
    // what both have; false, and nothing done, when there is nothing
    bool And(const GERectangle &other);
    bool And(const GERectangle &other, GERectangle &result) const;
    // adds what other leaves of this one, in up to four pieces
    void RemoveIntersectingRectangle(const GERectangle &other, std::vector<GERectangle> &pieces) const;
    void Extend(const GE2DPoint &point)
    {
        mLeft = GetLeft() < point.GetX() ? GetLeft() : point.GetX();
        mRight = GetRight() > point.GetX() ? GetRight() : point.GetX();
        mTop = GetTop() < point.GetY() ? GetTop() : point.GetY();
        mBottom = point.GetY() < mBottom ? mBottom : point.GetY();
    }
    void RoundToNearest()
    {
        mTop = (float)UMRoundToNearest(mTop);
        mLeft = (float)UMRoundToNearest(mLeft);
        mRight = (float)UMRoundToNearest(mRight);
        mBottom = (float)UMRoundToNearest(mBottom);
    }

    float GetLeft() const { return mLeft; }
    float GetTop() const { return mTop; }
    float GetRight() const { return mRight; }
    float GetBottom() const { return mBottom; }
    float GetWidth() const { return mRight - mLeft; }
    float GetHeight() const { return mBottom - mTop; }
    GE2DPoint GetTopLeft() const { GE2DPoint point(mLeft, mTop); return point; }
    GE2DPoint GetTopRight() const { GE2DPoint point(mRight, mTop); return point; }
    GE2DPoint GetBottomLeft() const { GE2DPoint point(mLeft, mBottom); return point; }
    GE2DPoint GetBottomRight() const { GE2DPoint point(mRight, mBottom); return point; }
    void GetCenter(GE2DPoint &center) const
    {
        center.SetX((mRight - mLeft) * 0.5f + mLeft);
        center.SetY((mBottom - mTop) * 0.5f + mTop);
    }
    void SetLeft(float left) { mLeft = left; }
    void SetLeft(S32 left) { mLeft = (float)left; }
    void SetTop(float top) { mTop = top; }
    void SetTop(S32 top) { mTop = (float)top; }
    void SetRight(float right) { mRight = right; }
    void SetRight(S32 right) { mRight = (float)right; }
    void SetBottom(float bottom) { mBottom = bottom; }
    void SetBottom(S32 bottom) { mBottom = (float)bottom; }
    void SetTopLeft(const GE2DPoint &point) { mTop = point.GetY(); mLeft = point.GetX(); }
    void SetBottomRight(const GE2DPoint &point) { mBottom = point.GetY(); mRight = point.GetX(); }

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    float mBottom;
    float mLeft;
    float mRight;
    float mTop;

    static const UString sLeftID;
    static const UString sTopID;
    static const UString sRightID;
    static const UString sBottomID;
};

ASSERT_SIZE(GERectangle, 16);

#include <windows.h>

inline GERectangle::GERectangle(const tagRECT &rectangle)
{
    mTop = (float)rectangle.top;
    mLeft = (float)rectangle.left;
    mBottom = (float)rectangle.bottom;
    mRight = (float)rectangle.right;
}

#endif
