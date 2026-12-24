// GEPoint: a point on the screen, in pixels, for GERasterizer::Draw (lle's
// exports).
#ifndef LLE_GEPOINT_H
#define LLE_GEPOINT_H

#include "GEVertexArray.h"

class GETexture;

class LLE_API GEPoint {
public:
    GEPoint();
    GEPoint(GE2DPoint &point, GEColor &color, float opacity);
    ~GEPoint();

    void GetColor(GEColor &color) const { mVertexArray->GetColor(color, 0); }
    float GetOpacity() const { return mVertexArray->GetOpacity(0); }
    void GetPoint(GE2DPoint &point) const
    {
        GE3DPoint where;
        mVertexArray->GetPoint(where, 0);
        point.SetX(where.GetX());
        point.SetY(where.GetY());
    }
    GETexture *GetTexture(U32 screen) const { return mTextures[screen]; }
    void GetTextureCoordinate(GETextureCoordinate &coordinate) { mVertexArray->GetTextureCoordinate(coordinate, 0); }
    GEVertexArray *GetVertexArray() { return mVertexArray; }

    void SetColor(const GEColor &color) { mVertexArray->SetColor(color, 0); }
    void SetOpacity(float opacity) { mVertexArray->SetOpacity(opacity, 0); }
    void SetPoint(GE2DPoint &point)
    {
        GE3DPoint where;
        where.SetX(point.GetX());
        where.SetY(point.GetY());
        mVertexArray->SetPoint(where, 0);
    }
    void SetTexture(GETexture *texture, U32 screen);    // takes a reference of its own
    void SetTextureCoordinate(GETextureCoordinate &coordinate) { mVertexArray->SetTextureCoordinate(coordinate, 0); }

private:
    GEVertexArray *mVertexArray;
    GETexture **mTextures;                              // one for each screen, or 0
    U32 mTextureCount;
};

ASSERT_SIZE(GEPoint, 0xc);

#endif
