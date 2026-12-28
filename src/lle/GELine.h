// GELine: a line on the screen, in pixels, for GERasterizer::Draw (lle's
// exports).
#ifndef LLE_GELINE_H
#define LLE_GELINE_H

#include "GEVertexArray.h"

class GETexture;

class LLE_API GELine {
public:
    GELine();
    GELine(UNCHANGED GE2DPoint &start, UNCHANGED GE2DPoint &end, UNCHANGED GEColor &startColor, UNCHANGED GEColor &endColor, float opacity);
    ~GELine();

    void GetColorPerVertex(GEColor &start, GEColor &end) const
    {
        mVertexArray->GetColor(start, 0);
        mVertexArray->GetColor(end, 1);
    }
    void GetEndPoint(GE2DPoint &end) const
    {
        GE3DPoint point;
        mVertexArray->GetPoint(point, 1);
        end.SetX(point.GetX());
        end.SetY(point.GetY());
    }
    void GetOpacityPerVertex(float &start, float &end) const
    {
        start = mVertexArray->GetOpacity(0);
        end = mVertexArray->GetOpacity(1);
    }
    void GetStartPoint(GE2DPoint &start) const
    {
        GE3DPoint point;
        mVertexArray->GetPoint(point, 0);
        start.SetX(point.GetX());
        start.SetY(point.GetY());
    }
    GETexture *GetTexture(U32 screen) const { return mTextures[screen]; }
    void GetTextureCoordinatesPerVertex(GETextureCoordinate &start, GETextureCoordinate &end) const
    {
        mVertexArray->GetTextureCoordinate(start, 0);
        mVertexArray->GetTextureCoordinate(end, 1);
    }
    GEVertexArray *GetVertexArray() { return mVertexArray; }

    void SetColor(const GEColor &color)
    {
        mVertexArray->SetColor(color, 0);
        mVertexArray->SetColor(color, 1);
    }
    void SetColorPerVertex(const GEColor &start, const GEColor &end)
    {
        mVertexArray->SetColor(start, 0);
        mVertexArray->SetColor(end, 1);
    }
    void SetEndPoint(UNCHANGED GE2DPoint &end)
    {
        GE3DPoint point;
        point.SetX(end.GetX());
        point.SetY(end.GetY());
        mVertexArray->SetPoint(point, 1);
    }
    void SetOpacity(float opacity)
    {
        mVertexArray->SetOpacity(opacity, 0);
        mVertexArray->SetOpacity(opacity, 1);
    }
    void SetOpacityPerVertex(float start, float end)
    {
        mVertexArray->SetOpacity(start, 0);
        mVertexArray->SetOpacity(end, 1);
    }
    void SetStartPoint(UNCHANGED GE2DPoint &start)
    {
        GE3DPoint point;
        point.SetX(start.GetX());
        point.SetY(start.GetY());
        mVertexArray->SetPoint(point, 0);
    }
    void SetTexture(GETexture *texture, U32 screen);    // takes a reference of its own
    void SetTextureCoordinates(UNCHANGED GETextureCoordinate &start, UNCHANGED GETextureCoordinate &end)
    {
        mVertexArray->SetTextureCoordinate(start, 0);
        mVertexArray->SetTextureCoordinate(end, 1);
    }

private:
    GEVertexArray *mVertexArray;
    GETexture **mTextures;                              // one for each screen, or 0
    U32 mTextureCount;
};

ASSERT_SIZE(GELine, 0xc);

#endif
