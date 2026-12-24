#include "GERhombus.h"

#include "GERasterizer.h"

GERhombus::GERhombus()
{
    GEColor color(1.0f, 1.0f, 1.0f);
    GE3DPoint point;
    GEVector normal(0.0f, 0.0f, -1.0f);

    mVertexArray = GERasterizer::GetActiveRasterizer()->CreateVertexArray(kVertexArrayColored, 4);
    mVertexArray->SetPoint(point, 0);
    mVertexArray->SetPoint(point, 1);
    mVertexArray->SetPoint(point, 2);
    mVertexArray->SetPoint(point, 3);
    mVertexArray->SetNormal(normal, 0);
    mVertexArray->SetNormal(normal, 1);
    mVertexArray->SetNormal(normal, 2);
    mVertexArray->SetNormal(normal, 3);
    mVertexArray->SetColor(color, 0);
    mVertexArray->SetColor(color, 1);
    mVertexArray->SetColor(color, 2);
    mVertexArray->SetColor(color, 3);
    mVertexArray->SetOpacity(1.0f, 0);
    mVertexArray->SetOpacity(1.0f, 1);
    mVertexArray->SetOpacity(1.0f, 2);
    mVertexArray->SetOpacity(1.0f, 3);
    mRotation = 0.0f;
    ComputeRotation();
}

void GERhombus::ComputeRotation()
{
    GE2DPoint leftTop;
    GE2DPoint rightTop;
    GE2DPoint leftBottom;
    GE2DPoint rightBottom;
    GE2DPoint center;
    GE3DPoint point0;
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;

    mVertexArray->GetPoint(point0, 0);
    mVertexArray->GetPoint(point1, 1);
    mVertexArray->GetPoint(point2, 2);
    mVertexArray->GetPoint(point3, 3);
    leftTop = mRectangle.GetTopLeft();
    rightTop = mRectangle.GetTopRight();
    leftBottom = mRectangle.GetBottomLeft();
    rightBottom = mRectangle.GetBottomRight();
    if (mRotation != 0.0f) {
        center.SetX((leftTop.GetX() + rightTop.GetX()) * 0.5f);
        center.SetY((leftBottom.GetY() + leftTop.GetY()) * 0.5f);
        leftTop.RotatePoint(mRotation, center);
        rightTop.RotatePoint(mRotation, center);
        leftBottom.RotatePoint(mRotation, center);
        rightBottom.RotatePoint(mRotation, center);
    }
    point0.SetX(leftTop.GetX());
    point0.SetY(leftTop.GetY());
    point1.SetX(rightTop.GetX());
    point1.SetY(rightTop.GetY());
    point2.SetX(leftBottom.GetX());
    point2.SetY(leftBottom.GetY());
    point3.SetX(rightBottom.GetX());
    point3.SetY(rightBottom.GetY());
    mVertexArray->SetPoint(point0, 0);
    mVertexArray->SetPoint(point1, 1);
    mVertexArray->SetPoint(point2, 2);
    mVertexArray->SetPoint(point3, 3);
}
