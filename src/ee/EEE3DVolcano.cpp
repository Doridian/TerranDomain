#include "EEE3DVolcano.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/FSPath.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEPixelFormat.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEVertexArray.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/URandom.h"
#include "Class_0052aa81.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EETerrainTable.h"
#include "EEUnit.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <float.h>

#define SOURCE "C:\\sssi development\\Empire Earth\\Graphics Thread\\EEE3DVolcano.cpp"

const S32 kPicturePixels = 19;                      // Volcano.tga is so wide and high: three for each of six tiles, and one (our names)
static inline KEPT Clamp(float value) { return value >= 1.0f ? 1.0f : value <= 0.0f ? 0.0f : value; }      // (our name)

const S32 kStepsPerTile = 3;                        // a tile of the ground is nine squares of the model

UString EEE3DVolcano::DAT_008d25c8("EEE3DVolcano-Data");

EEE3DVolcano::EEE3DVolcano(GE3DPoint location, EEGraphicEffect *effect) : EEEffect3D(NULL, effect, kEffectVolcano, false)
{
    mArea = GERectangle(location.GetX() - 3.0f, location.GetY() + 3.0f, location.GetX() + 3.0f, location.GetY() - 3.0f);
    mCenter.SetX(mArea.GetWidth() * 0.5f + mArea.GetLeft());
    mCenter.SetY(mArea.GetHeight() * 0.5f + mArea.GetTop() + 1.0f);
    mGrown = 0.0f;
    mIsGrown = false;
    mIsDrawnGrown = false;
    mUntilShake = 0;
    mTimeLeft = 0;
}

EEE3DVolcano::EEE3DVolcano() : EEEffect3D(kEffectVolcano)
{
}

EEE3DVolcano::~EEE3DVolcano()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
#ifdef PORT                                     // a saved game that breaks off
    if (mModel != NULL)
#endif
    mModel->Dereference();
}

S32 EEE3DVolcano::FUN_004f8512(List *lists)
{
    SPEND(2, EEGraphicEffect::DAT_008d1d40.size());
    static URandom random;
    SPEND(5, EEGraphicEffect::DAT_008d1d40.begin());
    GE3DPoint point;
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        if (!mIsDrawnGrown) {
            if (mUntilShake > (S32)mEffect->GetField_88()) {
                mUntilShake = 0;
                point.SetX(mCenter.GetX());
                point.SetY(mArea.GetTop() - 0.2f);
                point.SetZ(mCenter.GetZ());

                float shake = mEffect->mField_78;
                float nearness = 1.0f / mCenter.DistanceToSquared(point);

                for (U32 i = 0; i < mModel->GetVertexArray(0)->GetSize(); i++) {
                    mModel->GetVertexArray(0)->GetPoint(point, i);
                    mCenter.SetZ(mPoints[i].GetZ());

                    float amount = 1.0f - mCenter.DistanceToSquared(mPoints[i]) * nearness;

                    amount = amount >= 1.0f ? 1.0f : amount <= 0.0f ? 0.0f : amount;
                    point.SetX(mPoints[i].GetX() + (random.Generate() * 2.0f - 1.0f) * (1.0f - mGrown) * amount * shake);
                    point.SetY(mPoints[i].GetY() + (random.Generate() * 2.0f - 1.0f) * (1.0f - mGrown) * amount * shake);
                    point.SetZ(mPoints[i].GetZ() * (1.0f - mGrown) + mHeights[i] * mGrown);
                    mModel->GetVertexArray(0)->SetPoint(point, i);
                }
            } else {
                for (U32 i = 0; i < mModel->GetVertexArray(0)->GetSize(); i++) {
                    mModel->GetVertexArray(0)->GetPoint(point, i);
                    point.SetZ(mPoints[i].GetZ() * (1.0f - mGrown) + mHeights[i] * mGrown);
                    mModel->GetVertexArray(0)->SetPoint(point, i);
                }
            }
            mModel->ComputeBoundingVolumes();
            mModel->ComputeModelNormals();
            if (mGrown == 1.0f)
                mIsDrawnGrown = true;
        }

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithTerrain][texture].push_back(this);
    }
    return result;
}

S32 EEE3DVolcano::FUN_004f494b()
{
    GESurfaceDescription description;
    UString name;
    std::vector<GEColor> colors;                    // of the picture
    std::vector<std::vector<GEColor> > tileColors;  // of the ground, in one tile
    std::vector<std::vector<float> > tileHeights;
    GEColor bottomLeft;
    GEColor topLeft;
    GEColor topRight;
    GEColor bottomRight;
    GETransformation place;
    GE3DPoint point;
    GE3DPoint bottomLeftPoint;
    GE3DPoint topLeftPoint;
    GE3DPoint topRightPoint;
    GE3DPoint bottomRightPoint;
    GETextureCoordinate bottomLeftCoordinate;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GETextureCoordinate topLeftCoordinate;
    FSFileSpec *theFile = NULL;
    GESurface *surface = NULL;
#ifdef PORT
    float highest = -FLT_MAX;
#else
    float highest = FLT_MIN;
#endif
    GETextureCoordinate topRightCoordinate;
    GETextureCoordinate bottomRightCoordinate;
    GE2DPoint middle;
    GE2DPoint at;
    float height = mEffect->mField_7c;
    float v = 0.0f;
    S32 right = URoundDownS32(mArea.GetRight());
    S32 bottom = URoundDownS32(mArea.GetBottom());
    S32 polygonCount = URoundDownS32(mArea.GetWidth()) * URoundDownS32(mArea.GetWidth()) * 18;
    S32 size = URoundDownS32(mArea.GetWidth()) * kStepsPerTile + 1;
    U32 vertexCount = size * size;
    S32 firstVertex = 0;
    S32 polygon = 0;
    S32 theResult;

    mPoints.resize(vertexCount);
    mHeights.resize(vertexCount);
    colors.resize(vertexCount);
    tileColors.resize(kStepsPerTile + 1);
    U32 i = 0;
    for (; i <= kStepsPerTile; i++)
        tileColors[i].resize(kStepsPerTile + 1);
    tileHeights.resize(kStepsPerTile + 1);
    for (i = 0; i <= kStepsPerTile; i++)
        tileHeights[i].resize(kStepsPerTile + 1);

    description.mType = kSurfacePlain;
    description.mPixelFormat = kPixelFormatA8R8G8B8;
    description.mVolatility = 0;
    description.mWidth = kPicturePixels;
    description.mHeight = kPicturePixels;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mPixelDepth = 32;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    theResult = DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->CreateSurface(description, &surface);
    ES_VERIFY_AT(SOURCE, 231, theResult == keseOK);

    name = UString("textures\\Volcano.tga");
    theResult = gTextureManager->GetTexturePath()->FindFile(name, theFile);
    ES_VERIFY_AT(SOURCE, 236, theResult == keseOK);
    ES_VERIFY_AT(SOURCE, 237, theFile != NULL);
    surface->Load(*theFile, kImageFileTGA);
    ES_VERIFY_AT(SOURCE, 239, theResult == keseOK);
    delete theFile;

    surface->Lock();

    U32 *pixels = (U32 *)surface->GetMemoryAddress();
    S32 pixelsPerRow = surface->GetBytesPerRow() / sizeof(U32);

    S32 x = 0;
    for (; x < kPicturePixels; x++) {
        for (S32 y = 0; y < kPicturePixels; y++) {
            U32 pixel = pixels[y * pixelsPerRow + x];

            colors[y * size + x] = GEColor(GEUnpackRed(kPixelFormatA8R8G8B8, pixel) * (float)(1.0f / 255.0f),
                                           GEUnpackGreen(kPixelFormatA8R8G8B8, pixel) * (float)(1.0f / 255.0f),
                                           GEUnpackBlue(kPixelFormatA8R8G8B8, pixel) * (float)(1.0f / 255.0f));
            mHeights[y * size + x] = GEUnpackAlpha(kPixelFormatA8R8G8B8, pixel) * height * (float)(1.0f / 255.0f);
        }
    }
    surface->Unlock();
    surface->Dereference();

    mModel = gModelManager->CreateModel(polygonCount, vertexCount, 1, 0, 1, 0, "volcano model", kVertexArrayColored);
    mModel->Reference();
    mModel->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mModel->GetMaterial(0)->SetPolygonRangeLength(polygonCount, 0);
    mModel->GetMaterial(0)->SetVertexStartingIndex(0);
    mModel->GetMaterial(0)->SetVertexRangeLength(vertexCount);

    point.SetX(mCenter.GetX());
    point.SetY(mArea.GetTop() + 1.0f);
    float opacitySlope = 1.0f / mCenter.DistanceTo(point) * 4.0f;

    point.SetX(mCenter.GetX());
    point.SetY(mArea.GetTop() + 1.0f);
    float colorSlope = 1.0f / mCenter.DistanceTo(point) * 4.0f;

    for (S32 tileY = URoundDownS32(mArea.GetTop()), row = 0; tileY > bottom; tileY--, row++) {
        S32 tileX = URoundDownS32(mArea.GetLeft());
        float u = 0.0f;

        for (S32 column = 0; tileX < right; tileX++, column++) {
            map->FUN_004039ac(tileX, tileY);

            GETerrainMesh &mesh = map->GetTerrainMesh();
            float bottomLeftZ = mesh.GetZ(tileX, tileY);
            float topLeftZ = mesh.GetZ(tileX, tileY + 1);
            float topRightZ = mesh.GetZ(tileX + 1, tileY + 1);
            float bottomRightZ = mesh.GetZ(tileX + 1, tileY);

            highest = highest > bottomLeftZ ? highest : bottomLeftZ;
            highest = highest > topLeftZ ? highest : topLeftZ;
            highest = highest > topRightZ ? highest : topRightZ;
            highest = highest > bottomRightZ ? highest : bottomRightZ;

            bottomLeft = EETerrainTable::FUN_004d5d21(mesh.GetTextureSetID(tileX, tileY))->mColor;
            if (mesh.GetIsValidTile(tileX, tileY + 1))
                topLeft = EETerrainTable::FUN_004d5d21(mesh.GetTextureSetID(tileX, tileY + 1))->mColor;
            else
                topLeft = bottomLeft;
            if (mesh.GetIsValidTile(tileX + 1, tileY + 1))
                topRight = EETerrainTable::FUN_004d5d21(mesh.GetTextureSetID(tileX + 1, tileY + 1))->mColor;
            else
                topRight = bottomLeft;
            if (mesh.GetIsValidTile(tileX + 1, tileY))
                bottomRight = EETerrainTable::FUN_004d5d21(mesh.GetTextureSetID(tileX + 1, tileY))->mColor;
            else
                bottomRight = bottomLeft;

            GEColor bottomLeftLight;
            bottomLeftLight = map->FUN_00518b3c(tileX, tileY, 2);
            GEColor topLeftLight;
            topLeftLight = map->FUN_00518b3c(tileX, tileY, 0);
            GEColor topRightLight;
            topRightLight = map->FUN_00518b3c(tileX, tileY, 1);
            GEColor bottomRightLight;
            bottomRightLight = map->FUN_00518b3c(tileX, tileY, 3);

            bottomLeft.SetRed(bottomLeft.GetRed() * bottomLeftLight.GetRed() * 0.65f + 0.35f);
            bottomLeft.SetGreen(bottomLeft.GetGreen() * bottomLeftLight.GetGreen() * 0.65f + 0.35f);
            bottomLeft.SetBlue(bottomLeft.GetBlue() * bottomLeftLight.GetBlue() * 0.65f + 0.35f);
            topLeft.SetRed(topLeft.GetRed() * topLeftLight.GetRed() * 0.65f + 0.35f);
            topLeft.SetGreen(topLeft.GetGreen() * topLeftLight.GetGreen() * 0.65f + 0.35f);
            topLeft.SetBlue(topLeft.GetBlue() * topLeftLight.GetBlue() * 0.65f + 0.35f);
            topRight.SetRed(topRight.GetRed() * topRightLight.GetRed() * 0.65f + 0.35f);
            topRight.SetGreen(topRight.GetGreen() * topRightLight.GetGreen() * 0.65f + 0.35f);
            topRight.SetBlue(topRight.GetBlue() * topRightLight.GetBlue() * 0.65f + 0.35f);
            bottomRight.SetRed(bottomRight.GetRed() * bottomRightLight.GetRed() * 0.65f + 0.35f);
            bottomRight.SetGreen(bottomRight.GetGreen() * bottomRightLight.GetGreen() * 0.65f + 0.35f);
            bottomRight.SetBlue(bottomRight.GetBlue() * bottomRightLight.GetBlue() * 0.65f + 0.35f);

            S32 j = 0;
            for (; j <= kStepsPerTile; j++) {
                KEPT down = j * (1.0f / kStepsPerTile);
                KEPT up = 1.0f - down;
                GEColor left(bottomLeft.GetRed() * down + topLeft.GetRed() * up,
                             bottomLeft.GetGreen() * down + topLeft.GetGreen() * up,
                             bottomLeft.GetBlue() * down + topLeft.GetBlue() * up);
                GEColor right(bottomRight.GetRed() * down + topRight.GetRed() * up,
                              bottomRight.GetGreen() * down + topRight.GetGreen() * up,
                              bottomRight.GetBlue() * down + topRight.GetBlue() * up);
                float leftZ = bottomLeftZ * down + topLeftZ * up;
                float rightZ = bottomRightZ * down + topRightZ * up;

                for (S32 i = 0; i <= kStepsPerTile; i++) {
                    float across = i * (1.0f / kStepsPerTile);
                    float back = 1.0f - across;

                    tileColors[i][j] = GEColor(right.GetRed() * across + left.GetRed() * back,
                                               right.GetGreen() * across + left.GetGreen() * back,
                                               right.GetBlue() * across + left.GetBlue() * back);
                    tileHeights[i][j] = rightZ * across + leftZ * back;
                }
            }

            S32 vertex = firstVertex;

            for (j = 0; j < kStepsPerTile; j++) {
                for (S32 i = 0; i < kStepsPerTile; i++) {
                    float across = i * (1.0f / kStepsPerTile);
                    KEPT down = j * (1.0f / kStepsPerTile);

                    bottomLeftPoint.SetX(across + tileX);
                    bottomLeftPoint.SetY(tileY + 1.0f - (j + 1) * (1.0f / kStepsPerTile));
                    bottomLeftPoint.SetZ(tileHeights[i][j + 1]);
                    topLeftPoint.SetX(across + tileX);
                    topLeftPoint.SetY(tileY + 1.0f - down);
                    topLeftPoint.SetZ(tileHeights[i][j]);
                    topRightPoint.SetX(tileX + (i + 1) * (1.0f / kStepsPerTile));
                    topRightPoint.SetY(tileY + 1.0f - down);
                    topRightPoint.SetZ(tileHeights[i + 1][j]);
                    bottomRightPoint.SetX(tileX + (i + 1) * (1.0f / kStepsPerTile));
                    bottomRightPoint.SetY(tileY + 1.0f - (j + 1) * (1.0f / kStepsPerTile));
                    bottomRightPoint.SetZ(tileHeights[i + 1][j + 1]);

                    mPoints[vertex + size] = bottomLeftPoint;
                    mPoints[vertex] = topLeftPoint;
                    mPoints[vertex + 1] = topRightPoint;
                    mPoints[vertex + size + 1] = bottomRightPoint;
                    mModel->GetVertexArray(0)->SetPoint(bottomLeftPoint, vertex + size);
                    mModel->GetVertexArray(0)->SetPoint(topLeftPoint, vertex);
                    mModel->GetVertexArray(0)->SetPoint(topRightPoint, vertex + 1);
                    mModel->GetVertexArray(0)->SetPoint(bottomRightPoint, vertex + size + 1);

                    mModel->GetPolygonArray(0)->SetVertexIndex1(polygon, vertex + size);
                    mModel->GetPolygonArray(0)->SetVertexIndex2(polygon, vertex);
                    mModel->GetPolygonArray(0)->SetVertexIndex3(polygon, vertex + size + 1);
                    mModel->GetPolygonArray(0)->SetVertexIndex1(polygon + 1, vertex);
                    mModel->GetPolygonArray(0)->SetVertexIndex2(polygon + 1, vertex + 1);
                    mModel->GetPolygonArray(0)->SetVertexIndex3(polygon + 1, vertex + size + 1);

                    topLeftCoordinate.SetU(across * 0.5f + u);
                    topLeftCoordinate.SetV(down * 0.5f + v);
                    topRightCoordinate.SetU((i + 1) * (0.5f / kStepsPerTile) + u);
                    topRightCoordinate.SetV(down * 0.5f + v);
                    bottomLeftCoordinate.SetU(across * 0.5f + u);
                    bottomLeftCoordinate.SetV((j + 1) * (0.5f / kStepsPerTile) + v);
                    bottomRightCoordinate.SetU((i + 1) * (0.5f / kStepsPerTile) + u);
                    bottomRightCoordinate.SetV((j + 1) * (0.5f / kStepsPerTile) + v);
                    mModel->GetVertexArray(0)->SetTextureCoordinate(topLeftCoordinate, vertex);
                    mModel->GetVertexArray(0)->SetTextureCoordinate(topRightCoordinate, vertex + 1);
                    mModel->GetVertexArray(0)->SetTextureCoordinate(bottomLeftCoordinate, vertex + size);
                    mModel->GetVertexArray(0)->SetTextureCoordinate(bottomRightCoordinate, vertex + size + 1);

                    float bottomLeftPart = Clamp(4.0f - mCenter.DistanceTo(bottomLeftPoint) * opacitySlope);
                    float topLeftPart = Clamp(4.0f - mCenter.DistanceTo(topLeftPoint) * opacitySlope);
                    float topRightPart = Clamp(4.0f - mCenter.DistanceTo(topRightPoint) * opacitySlope);
                    float bottomRightPart = Clamp(4.0f - mCenter.DistanceTo(bottomRightPoint) * opacitySlope);
                    mModel->GetVertexArray(0)->SetOpacity(bottomLeftPart, vertex + size);
                    mModel->GetVertexArray(0)->SetOpacity(topLeftPart, vertex);
                    mModel->GetVertexArray(0)->SetOpacity(topRightPart, vertex + 1);
                    mModel->GetVertexArray(0)->SetOpacity(bottomRightPart, vertex + size + 1);

                    mCenter.SetZ(bottomLeftPoint.GetZ());
                    bottomLeftPart = Clamp(4.0f - mCenter.DistanceTo(bottomLeftPoint) * colorSlope - 1.0f);
                    mCenter.SetZ(topLeftPoint.GetZ());
                    topLeftPart = Clamp(4.0f - mCenter.DistanceTo(topLeftPoint) * colorSlope - 1.0f);
                    mCenter.SetZ(topRightPoint.GetZ());
                    topRightPart = Clamp(4.0f - mCenter.DistanceTo(topRightPoint) * colorSlope - 1.0f);
                    mCenter.SetZ(bottomRightPoint.GetZ());
                    bottomRightPart = Clamp(4.0f - mCenter.DistanceTo(bottomRightPoint) * colorSlope - 1.0f);

                    bottomLeft.SetRed(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + size].GetRed() * bottomLeftPart + tileColors[i][j + 1].GetRed() * (1.0f - bottomLeftPart));
                    bottomLeft.SetGreen(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + size].GetGreen() * bottomLeftPart + tileColors[i][j + 1].GetGreen() * (1.0f - bottomLeftPart));
                    bottomLeft.SetBlue(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + size].GetBlue() * bottomLeftPart + tileColors[i][j + 1].GetBlue() * (1.0f - bottomLeftPart));
                    topLeft.SetRed(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i].GetRed() * topLeftPart + tileColors[i][j].GetRed() * (1.0f - topLeftPart));
                    topLeft.SetGreen(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i].GetGreen() * topLeftPart + tileColors[i][j].GetGreen() * (1.0f - topLeftPart));
                    topLeft.SetBlue(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i].GetBlue() * topLeftPart + tileColors[i][j].GetBlue() * (1.0f - topLeftPart));
                    topRight.SetRed(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + 1].GetRed() * topRightPart + tileColors[i + 1][j].GetRed() * (1.0f - topRightPart));
                    topRight.SetGreen(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + 1].GetGreen() * topRightPart + tileColors[i + 1][j].GetGreen() * (1.0f - topRightPart));
                    topRight.SetBlue(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + 1].GetBlue() * topRightPart + tileColors[i + 1][j].GetBlue() * (1.0f - topRightPart));
                    bottomRight.SetRed(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + size + 1].GetRed() * bottomRightPart + tileColors[i + 1][j + 1].GetRed() * (1.0f - bottomRightPart));
                    bottomRight.SetGreen(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + size + 1].GetGreen() * bottomRightPart + tileColors[i + 1][j + 1].GetGreen() * (1.0f - bottomRightPart));
                    bottomRight.SetBlue(colors[(row * kStepsPerTile + j) * size + column * kStepsPerTile + i + size + 1].GetBlue() * bottomRightPart + tileColors[i + 1][j + 1].GetBlue() * (1.0f - bottomRightPart));
                    mModel->GetVertexArray(0)->SetColor(bottomLeft, vertex + size);
                    mModel->GetVertexArray(0)->SetColor(topLeft, vertex);
                    mModel->GetVertexArray(0)->SetColor(topRight, vertex + 1);
                    mModel->GetVertexArray(0)->SetColor(bottomRight, vertex + size + 1);

                    vertex++;
                    polygon += 2;
                }
                vertex += size - kStepsPerTile;
            }
            firstVertex += kStepsPerTile;
            u += 0.5f;
        }
        v += 0.5f;
        firstVertex += 2 * size + 1;
    }

    middle.SetX((size - 1.0f) * 0.5f);
    middle.SetY((size - 1.0f) * 0.5f);
    at.SetX((size - 1.0f) * 0.5f);
    at.SetY(0.0f);

    float nearness = 1.0f / middle.DistanceToSquared(at);

    for (x = 0; x < size; x++) {
        for (S32 y = 0; y < size; y++) {
            at.SetX((KEPT)y);
            at.SetY((KEPT)x);

            float ground = middle.DistanceToSquared(at) * nearness;

            if (ground > 1.0f)
                ground = 1.0f;
            mHeights[y * size + x] = mPoints[y * size + x].GetZ() * ground + (mHeights[y * size + x] + highest) * (1.0f - ground);
        }
    }

    mModel->ComputeModelNormals();
    mModel->ComputeBoundingVolumes();
    mModel->SetGraphicsPostModelTransform(place);
    mModel->PrepareTransforms();
    place.SetX(mModel->GetCenterPoint().GetX());
    place.SetY(mModel->GetCenterPoint().GetY());
    place.SetZ(mModel->GetCenterPoint().GetZ());
    SetTransformation(place);
    point.SetX(mModel->GetCenterPoint().GetX());
    point.SetY(mModel->GetCenterPoint().GetY());
    point.SetZ(height + highest);

    KEPT radius = mModel->GetCenterPoint().DistanceTo(point);

    mRadius = radius > mModel->GetBoundingRadius(0) ? radius : mModel->GetBoundingRadius(0);
    if (theResult == keseOK)
        mModel->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], DAT_00918ea8.mValues.mScreenID);
    return theResult;
}

S32 EEE3DVolcano::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK)
        result = FUN_004f494b();
    return result;
}

S32 EEE3DVolcano::Slot10()
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_008d2768.SetDepthRange(0.0f, 1.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    EERenderObject::FUN_005049d6();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;
    S32 result = DAT_00919794->Draw(mModel, screen, 1.0f, isOrthographic);

    DAT_008d2768.SetDepthRange(0.0f, 0.0f);
    DAT_00919794->SetViewport(DAT_008d2768, screen);
    DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
    return result;
}

S32 EEE3DVolcano::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();
    mIsDrawnGrown = false;

    S32 result = mArea.Load(*file);

    if (result == keseOK) {
        result = mCenter.Load(*file);
        if (result == keseOK) {
            result = file->Read(mGrown);
            if (result == keseOK) {
                result = file->Read(mTimeLeft);
                if (result == keseOK) {
                    result = file->Read(mUntilShake);
                    if (result == keseOK)
                        result = file->Read(mIsGrown);
                }
            }
        }
    }
    return result;
}

S32 EEE3DVolcano::FUN_004f9733()
{
    S32 result = EEEffect3D::FUN_004f9733();

    if (result == keseOK)
        result = FUN_004f494b();
    return result;
}

S32 EEE3DVolcano::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = mArea.Save(*file);

    if (result == keseOK) {
        result = mCenter.Save(*file);
        if (result == keseOK) {
            result = file->Write(mGrown);
            if (result == keseOK) {
                result = file->Write(mTimeLeft);
                if (result == keseOK) {
                    result = file->Write(mUntilShake);
                    if (result == keseOK)
                        result = file->Write(mIsGrown);
                }
            }
        }
    }
    return result;
}

S32 EEE3DVolcano::Slot4c()
{
    S32 result = keseOK;
    S32 time = URound(gPhysicsThread->GetTickTime());

    if (time <= 0)
        time = 1;
    if (!mIsGrown) {
        mGrown = gPhysicsThread->GetTickTime() / mEffect->GetField_84() + mGrown;
        mUntilShake += time;
        if (mGrown >= 1.0f) {
            mGrown = 1.0f;
            mTimeLeft = mEffect->GetField_8c() + mEffect->GetField_84();
            mIsGrown = true;
        }
    } else {
        mTimeLeft -= time;
        if (mTimeLeft < (S32)mEffect->GetField_84()) {
            mIsDrawnGrown = false;
            mGrown = (KEPT)mTimeLeft / mEffect->GetField_84();
        }
        if (mTimeLeft < 0)
            result = kEffectIsOver;
    }
    return result;
}
