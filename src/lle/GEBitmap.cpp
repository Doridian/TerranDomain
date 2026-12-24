#include "GEBitmap.h"

#include "GERasterizer.h"
#include "GETexture.h"

GEBitmap::GEBitmap()
{
    GEColor color(1.0f, 1.0f, 1.0f);
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
    GE3DPoint point;
    GEVector normal(0.0f, 0.0f, -1.0f);

    mTextureCount = rasterizer->GetScreenCount();
    mTextures = new GETexture *[mTextureCount];
    for (U32 i = 0; i < mTextureCount; i++)
        mTextures[i] = 0;
    mVertexArray = rasterizer->CreateVertexArray(kVertexArrayColored, 4);
    mRotation = 0.0f;
    mXScale = 1.0f;
    mYScale = 1.0f;
    mHeight = 0.0f;
    mWidth = 0.0f;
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
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 0.0f), 1);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 1.0f), 2);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 1.0f), 3);
    ComputeRotation();
}

GEBitmap::~GEBitmap()
{
    delete mVertexArray;
    for (U32 i = 0; i < mTextureCount; i++)
        if (mTextures[i] != 0)
            mTextures[i]->Dereference();
    delete[] mTextures;
}

// half a pixel up and left: where Direct3D 7 has the pixels' corners
void GEBitmap::ComputeRotation()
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
    leftTop.SetXY(mLocation.GetX(), mLocation.GetY());
    leftTop.SetX(leftTop.GetX() - 0.5f);
    leftTop.SetY(leftTop.GetY() - 0.5f);
    rightTop.SetX(mXScale * mWidth + leftTop.GetX());
    rightTop.SetY(leftTop.GetY());
    leftBottom.SetX(leftTop.GetX());
    leftBottom.SetY(mYScale * mHeight + leftTop.GetY());
    rightBottom.SetX(rightTop.GetX());
    rightBottom.SetY(leftBottom.GetY());
    if (mRotation != 0.0f) {
        center.SetX((rightTop.GetX() + leftTop.GetX()) * 0.5f);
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

// The rectangle's pixels are the file's, whatever levels were left out. The
// scale is what makes the texture's own size the part's.
void GEBitmap::ComputeStretchedCoordsAndScale(const GERectangle &whole, const GERectangle &part,
                                              const GERectangle &textureRectangle, U32 screen)
{
    GETextureCoordinate leftTop;
    GETextureCoordinate rightBottom;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETexture *texture = mTextures[screen];
    float fullWidth = (float)(texture->GetWidth() << texture->GetNumMipLevelsToDrop());
    float fullHeight = (float)(texture->GetHeight() << texture->GetNumMipLevelsToDrop());
    float width = (float)texture->GetWidth();
    float height = (float)texture->GetHeight();

    leftTop.SetU(((part.GetLeft() - whole.GetLeft()) / (whole.GetWidth() + 1.0f) * textureRectangle.GetWidth()
                  + textureRectangle.GetLeft()) / fullWidth);
    leftTop.SetV(((part.GetTop() - whole.GetTop()) / (whole.GetHeight() + 1.0f) * textureRectangle.GetHeight()
                  + textureRectangle.GetTop()) / fullHeight);
    rightBottom.SetU(((part.GetRight() + 1.0f - whole.GetLeft()) / (whole.GetWidth() + 1.0f)
                      * textureRectangle.GetWidth() + textureRectangle.GetLeft()) / fullWidth);
    rightBottom.SetV(((part.GetBottom() + 1.0f - whole.GetTop()) / (whole.GetHeight() + 1.0f)
                      * textureRectangle.GetHeight() + textureRectangle.GetTop()) / fullHeight);
    rightTop.SetU(rightBottom.GetU());
    rightTop.SetV(leftTop.GetV());
    leftBottom.SetU(leftTop.GetU());
    leftBottom.SetV(rightBottom.GetV());
    SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    SetXYScale((part.GetWidth() + 1.0f) / width, (part.GetHeight() + 1.0f) / height);
}

void GEBitmap::FlipHorizontally()
{
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 0.0f), 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 1);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 1.0f), 2);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 1.0f), 3);
}

void GEBitmap::FlipVertically()
{
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 1.0f), 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 1.0f), 1);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 2);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 0.0f), 3);
}

void GEBitmap::SetTexture(GETexture *texture, U32 screen)
{
    if (mTextures[screen] == texture)
        return;
    if (mTextures[screen] != 0)
        mTextures[screen]->Dereference();
    mTextures[screen] = texture;
    if (texture != 0) {
        texture->Reference();
        mHeight = texture->GetFrameHeight();
        mWidth = texture->GetFrameWidth();
    }
    ComputeRotation();
}
