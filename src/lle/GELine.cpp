#include "GELine.h"

#include "GERasterizer.h"
#include "GETexture.h"

GELine::GELine()
{
    GEVector normal(0.0f, 0.0f, -1.0f);
    GE3DPoint point;
    GEColor color;
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();

    mTextureCount = rasterizer->GetScreenCount();
    mTextures = new GETexture *[mTextureCount];
    for (U32 i = 0; i < mTextureCount; i++)
        mTextures[i] = 0;
    mVertexArray = rasterizer->CreateVertexArray(kVertexArrayColored, 2);
    mVertexArray->SetPoint(point, 0);
    mVertexArray->SetPoint(point, 1);
    mVertexArray->SetNormal(normal, 0);
    mVertexArray->SetNormal(normal, 1);
    mVertexArray->SetColor(color, 0);
    mVertexArray->SetColor(color, 1);
    mVertexArray->SetOpacity(1.0f, 0);
    mVertexArray->SetOpacity(1.0f, 1);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 1.0f), 1);
}

GELine::GELine(UNCHANGED GE2DPoint &start, UNCHANGED GE2DPoint &end, UNCHANGED GEColor &startColor, UNCHANGED GEColor &endColor, float opacity)
{
    GE3DPoint startPoint;
    GE3DPoint endPoint;
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();

    mTextureCount = rasterizer->GetScreenCount();
    mTextures = new GETexture *[mTextureCount];
    for (U32 i = 0; i < mTextureCount; i++)
        mTextures[i] = 0;
    mVertexArray = rasterizer->CreateVertexArray(kVertexArrayColored, 2);
    startPoint.SetX(start.GetX());
    startPoint.SetY(start.GetY());
    endPoint.SetX(end.GetX());
    endPoint.SetY(end.GetY());
    mVertexArray->SetPoint(startPoint, 0);
    mVertexArray->SetPoint(endPoint, 1);
    mVertexArray->SetColor(startColor, 0);
    mVertexArray->SetColor(endColor, 1);
    mVertexArray->SetOpacity(opacity, 0);
    mVertexArray->SetOpacity(opacity, 1);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(0.0f, 0.0f), 0);
    mVertexArray->SetTextureCoordinate(GETextureCoordinate(1.0f, 1.0f), 1);
}

GELine::~GELine()
{
    delete mVertexArray;
    for (U32 i = 0; i < mTextureCount; i++)
        if (mTextures[i] != 0)
            mTextures[i]->Dereference();
    delete[] mTextures;
}

void GELine::SetTexture(GETexture *texture, U32 screen)
{
    if (mTextures[screen] != 0)
        mTextures[screen]->Dereference();
    mTextures[screen] = texture;
    if (texture != 0)
        texture->Reference();
}
