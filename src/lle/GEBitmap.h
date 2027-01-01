// GEBitmap: a picture on the screen, at a place in pixels, that can be scaled
// and turned, for GERasterizer::Draw (lle's exports). Its vertices are the left
// top, right top, left bottom and right bottom.
#ifndef LLE_GEBITMAP_H
#define LLE_GEBITMAP_H

#include "GERectangle.h"
#include "GEVertexArray.h"
#include "UReferenceCounter.h"

class GETexture;

class LLE_API GEBitmap : public UReferenceCounter {
public:
    GEBitmap();

    void GetColorPerVertex(GEColor &leftTop, GEColor &rightTop, GEColor &leftBottom, GEColor &rightBottom) const
    {
        mVertexArray->GetColor(leftTop, 0);
        mVertexArray->GetColor(rightTop, 1);
        mVertexArray->GetColor(leftBottom, 2);
        mVertexArray->GetColor(rightBottom, 3);
    }
    KEPT GetHeight() const { return mYScale * mHeight; }
    const GE2DPoint &GetLocation() const { return mLocation; }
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
    float GetRotation() const { return mRotation; }
    GETexture *GetTexture(U32 screen) const { return mTextures[screen]; }
    void GetTextureCoordinatesPerVertex(GETextureCoordinate &leftTop, GETextureCoordinate &rightTop,
                                        GETextureCoordinate &leftBottom, GETextureCoordinate &rightBottom) const
    {
        mVertexArray->GetTextureCoordinate(leftTop, 0);
        mVertexArray->GetTextureCoordinate(rightTop, 1);
        mVertexArray->GetTextureCoordinate(leftBottom, 2);
        mVertexArray->GetTextureCoordinate(rightBottom, 3);
    }
    GEVertexArray *GetVertexArray() { return mVertexArray; }
    KEPT GetWidth() const { return mXScale * mWidth; }
    float GetXScale() const { return mXScale; }
    float GetYScale() const { return mYScale; }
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

    // shows the part of the whole, which has all of textureRectangle, given in
    // the texture's pixels, on it
    void ComputeStretchedCoordsAndScale(const GERectangle &whole, const GERectangle &part,
                                        const GERectangle &textureRectangle, U32 screen);
    // of the whole texture
    void FlipHorizontally();
    void FlipVertically();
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
    void SetLocation(const GE2DPoint &location)
    {
        mLocation = location;
        ComputeRotation();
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
    void SetRotation(float rotation)            // in radians
    {
        mRotation = rotation;
        ComputeRotation();
    }
    void SetScale(float scale)
    {
        mYScale = mXScale = scale;
        ComputeRotation();
    }
    void SetScale(float xScale, float yScale)
    {
        mXScale = xScale;
        mYScale = yScale;
        ComputeRotation();
    }
    void SetTexture(GETexture *texture, U32 screen);    // takes a reference of its own; its size is ours
    void SetTextureCoordinates(UNCHANGED GETextureCoordinate &leftTop, UNCHANGED GETextureCoordinate &rightTop,
                               UNCHANGED GETextureCoordinate &leftBottom, UNCHANGED GETextureCoordinate &rightBottom)
    {
        mVertexArray->SetTextureCoordinate(leftTop, 0);
        mVertexArray->SetTextureCoordinate(rightTop, 1);
        mVertexArray->SetTextureCoordinate(leftBottom, 2);
        mVertexArray->SetTextureCoordinate(rightBottom, 3);
    }
#ifdef PORT
    void Stretch(float x, float y) { SetXYScale(mXScale * x, mYScale * y); }
#endif
    void SetXYScale(float x, float y)
    {
        mXScale = x;
        mYScale = y;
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
    virtual ~GEBitmap();

    void ComputeRotation();

    GE2DPoint mLocation;
    GEVertexArray *mVertexArray;
    GETexture **mTextures;                      // one for each screen, or 0
    float mHeight;                              // the texture's
    float mWidth;
    float mRotation;
    float mXScale;
    float mYScale;
    U32 mTextureCount;
};

ASSERT_SIZE(GEBitmap, 0x30);

#endif
