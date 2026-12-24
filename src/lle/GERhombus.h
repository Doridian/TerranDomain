// GERhombus: a rectangle on the screen, in pixels, that can be turned around
// its centre, for GERasterizer::Draw (lle's exports). Its vertices are the
// left top, right top, left bottom and right bottom.
#ifndef LLE_GERHOMBUS_H
#define LLE_GERHOMBUS_H

#include "GERectangle.h"
#include "GEVertexArray.h"

class LLE_API GERhombus {
public:
    GERhombus();
    ~GERhombus() { delete mVertexArray; }

    GERhombus &operator=(const GERhombus &other)
    {
        mVertexArray->CopyFrom(*other.mVertexArray);
        mRectangle = other.mRectangle;
        mRotation = other.mRotation;
        return *this;
    }

    void GetColorPerVertex(GEColor &leftTop, GEColor &rightTop, GEColor &leftBottom, GEColor &rightBottom) const
    {
        mVertexArray->GetColor(leftTop, 0);
        mVertexArray->GetColor(rightTop, 1);
        mVertexArray->GetColor(leftBottom, 2);
        mVertexArray->GetColor(rightBottom, 3);
    }
    void GetLocationPerVertex(GE2DPoint &leftTop, GE2DPoint &rightTop, GE2DPoint &leftBottom,
                              GE2DPoint &rightBottom) const
    {
        GE3DPoint point0;
        GE3DPoint point1;
        GE3DPoint point2;
        GE3DPoint point3;
        mVertexArray->GetPoint(point0, 0);
        mVertexArray->GetPoint(point1, 1);
        mVertexArray->GetPoint(point2, 2);
        mVertexArray->GetPoint(point3, 3);
        leftTop.SetXY(point0.GetX(), point0.GetY());
        rightTop.SetXY(point1.GetX(), point1.GetY());
        leftBottom.SetXY(point2.GetX(), point2.GetY());
        rightBottom.SetXY(point3.GetX(), point3.GetY());
    }
    void GetOpacityPerVertex(float &leftTop, float &rightTop, float &leftBottom, float &rightBottom) const
    {
        leftTop = mVertexArray->GetOpacity(0);
        rightTop = mVertexArray->GetOpacity(1);
        leftBottom = mVertexArray->GetOpacity(2);
        rightBottom = mVertexArray->GetOpacity(3);
    }
    const GERectangle &GetRectangle() const { return mRectangle; }
    float GetRotation() const { return mRotation; }
    GEVertexArray *GetVertexArray() { return mVertexArray; }
    void GetZPerVertex(float &leftTop, float &rightTop, float &leftBottom, float &rightBottom) const
    {
        GE3DPoint point0;
        GE3DPoint point1;
        GE3DPoint point2;
        GE3DPoint point3;
        mVertexArray->GetPoint(point0, 0);
        mVertexArray->GetPoint(point1, 1);
        mVertexArray->GetPoint(point2, 2);
        mVertexArray->GetPoint(point3, 3);
        leftTop = point0.GetZ();
        rightTop = point1.GetZ();
        leftBottom = point2.GetZ();
        rightBottom = point3.GetZ();
    }

    void SetColor(const GEColor &color)
    {
        mVertexArray->SetColor(color, 0);
        mVertexArray->SetColor(color, 1);
        mVertexArray->SetColor(color, 2);
        mVertexArray->SetColor(color, 3);
    }
    void SetColorPerVertex(const GEColor &leftTop, const GEColor &rightTop, const GEColor &leftBottom,
                           const GEColor &rightBottom)
    {
        mVertexArray->SetColor(leftTop, 0);
        mVertexArray->SetColor(rightTop, 1);
        mVertexArray->SetColor(leftBottom, 2);
        mVertexArray->SetColor(rightBottom, 3);
    }
    void SetOpacity(float opacity)
    {
        mVertexArray->SetOpacity(opacity, 0);
        mVertexArray->SetOpacity(opacity, 1);
        mVertexArray->SetOpacity(opacity, 2);
        mVertexArray->SetOpacity(opacity, 3);
    }
    void SetOpacityPerVertex(float leftTop, float rightTop, float leftBottom, float rightBottom)
    {
        mVertexArray->SetOpacity(leftTop, 0);
        mVertexArray->SetOpacity(rightTop, 1);
        mVertexArray->SetOpacity(leftBottom, 2);
        mVertexArray->SetOpacity(rightBottom, 3);
    }
    void SetRectangle(const GERectangle &rectangle)
    {
        mRectangle = rectangle;
        ComputeRotation();
    }
    void SetRotation(float rotation)            // in radians
    {
        mRotation = rotation;
        ComputeRotation();
    }
    void SetZ(float z) { SetZPerVertex(z, z, z, z); }
    void SetZPerVertex(float leftTop, float rightTop, float leftBottom, float rightBottom)
    {
        GE3DPoint point0;
        GE3DPoint point1;
        GE3DPoint point2;
        GE3DPoint point3;
        mVertexArray->GetPoint(point0, 0);
        mVertexArray->GetPoint(point1, 1);
        mVertexArray->GetPoint(point2, 2);
        mVertexArray->GetPoint(point3, 3);
        point0.SetZ(leftTop);
        point1.SetZ(rightTop);
        point2.SetZ(leftBottom);
        point3.SetZ(rightBottom);
        mVertexArray->SetPoint(point0, 0);
        mVertexArray->SetPoint(point1, 1);
        mVertexArray->SetPoint(point2, 2);
        mVertexArray->SetPoint(point3, 3);
    }

private:
    void ComputeRotation();

    GEVertexArray *mVertexArray;
    GERectangle mRectangle;
    float mRotation;
};

ASSERT_SIZE(GERhombus, 0x18);

#endif
