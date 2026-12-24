#include "GEPoint.h"

#include "GERasterizer.h"
#include "GETexture.h"

// leaves the place, the colour and the normal as the renderer made them: not
// set
GEPoint::GEPoint()
{
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();

    mTextureCount = rasterizer->GetScreenCount();
    mTextures = new GETexture *[mTextureCount];
    for (U32 i = 0; i < mTextureCount; i++)
        mTextures[i] = 0;
    mVertexArray = rasterizer->CreateVertexArray(kVertexArrayColored, 1);
    mVertexArray->SetOpacity(1.0f, 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 0);
}

GEPoint::GEPoint(GE2DPoint &point, GEColor &color, float opacity)
{
    GE3DPoint where;
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();

    mTextureCount = rasterizer->GetScreenCount();
    mTextures = new GETexture *[mTextureCount];
    for (U32 i = 0; i < mTextureCount; i++)
        mTextures[i] = 0;
    mVertexArray = rasterizer->CreateVertexArray(kVertexArrayColored, 1);
    where.SetX(point.GetX());
    where.SetY(point.GetY());
    mVertexArray->SetPoint(where, 0);
    mVertexArray->SetColor(color, 0);
    mVertexArray->SetOpacity(opacity, 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 0);
}

GEPoint::~GEPoint()
{
    delete mVertexArray;
    for (U32 i = 0; i < mTextureCount; i++)
        if (mTextures[i] != 0)
            mTextures[i]->Dereference();
    delete[] mTextures;
}

void GEPoint::SetTexture(GETexture *texture, U32 screen)
{
    if (mTextures[screen] != 0)
        mTextures[screen]->Dereference();
    mTextures[screen] = texture;
    if (texture != 0)
        texture->Reference();
}
