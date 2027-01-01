#include "EEE3DFarm.h"

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEDoppelgangerManager.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "UnitAIWords.h"

#include <float.h>

UString EEE3DFarm::DAT_008d2420("EEE3DFarm-Data");
std::vector<std::pair<float, float> > EEE3DFarm::DAT_008d2408;
bool EEE3DFarm::DAT_008d2430 = false;

EEE3DFarm::EEE3DFarm(EEUnit *unit, EEGraphicEffect *effect) : EEEffect3D(unit, effect, kEffectFarm, false)
{
    FUN_004e6926();
    mModel = NULL;
    mDrawnGround = NULL;
    mDrawnCorn = NULL;
    mUnknownb4 = false;
    mNeedsCorn = true;
    mHasCorn = false;
    mDrawnHasCorn = false;
    mIsRemembered = false;
    FUN_004e6bcd();
}

EEE3DFarm::EEE3DFarm() : EEEffect3D(kEffectFarm)
{
    mModel = NULL;
    mDrawnGround = NULL;
    mDrawnCorn = NULL;
    mHasCorn = false;
    mDrawnHasCorn = false;
    mOddSway = 0;
    mEvenSway = 0;
    mIsRemembered = false;
}

EEE3DFarm::~EEE3DFarm()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    if (mModel != NULL)
        mModel->Dereference();
    if (mDrawnGround != NULL)
        mDrawnGround->Dereference();
    if (mDrawnCorn != NULL)
        mDrawnCorn->Dereference();
}

#ifdef PORT
// The ground under a farm. Beyond the map's edge there is none: there it's as high as the farm's own tile, and level
class FarmGround {
public:
    FarmGround(EEUnit *unit)
        : mMesh(EEWorld::DAT_00918300.GetMap()->GetTerrainMesh()), mUp(0.0f, 0.0f, 1.0f),
          mHeight(unit->GetTile() != NULL ? unit->GetTile()->GetHeight() : 0.0f)
    {
    }

    KEPT GetZ(U32 x, U32 y) const { return IsThere(x, y) ? mMesh.GetZ(x, y) : mHeight; }
    const GEVector *GetVertexNormal(U32 x, U32 y) const { return IsThere(x, y) ? mMesh.GetVertexNormal(x, y) : &mUp; }
    KEPT GetMeshZ(float x, float y) const
    {
        U32 left = UMFloor(x);
        U32 bottom = UMFloor(y);

        return IsThere(left, bottom) && IsThere(left + 1, bottom) && IsThere(left, bottom + 1) && IsThere(left + 1, bottom + 1)
            ? mMesh.GetMeshZ(x, y) : mHeight;
    }

private:
    bool IsThere(U32 x, U32 y) const { return !IsFixed(kFixBuildingsEndAtTheMapsEdge) || mMesh.GetIsValidPoint(x, y); }

    GETerrainMesh &mMesh;
    GEVector mUp;
    float mHeight;
};
#endif

S32 EEE3DFarm::FUN_004e4f45()
{
    return FUN_004e4f4a();
}

S32 EEE3DFarm::FUN_004e4f4a()
{
    GETransformation transformation;
#ifdef PORT
    FarmGround mesh(mUnit);
#else
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
#endif
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;
    GE3DPoint point4;
    GEVector normal1;
    GEVector normal2;
    GEVector normal3;
    GEVector normal4;
    GETextureCoordinate coordinate1;
    GETextureCoordinate coordinate2;
    GETextureCoordinate coordinate3;
    GETextureCoordinate coordinate4;
    float size = mUnit->mClass->mField_194;
    float scale = 1.0f / size;
    float v = 0.0f;
    float highest = FLT_MIN;
    float offsetX = (mArea.GetRight() - mArea.GetLeft() + 1.0f) * -0.5f;
    float offsetY = (mArea.GetBottom() - mArea.GetTop() + 1.0f) * -0.5f;
    S32 left = UMFloor(mArea.GetLeft());
    S32 right = UMFloor(mArea.GetRight());
    S32 top = UMFloor(mArea.GetTop());
    U32 polygonCount = UMFloor(mArea.GetWidth() + 1.0f) * UMFloor(mArea.GetWidth() + 1.0f) * 2;
    U32 vertexCount = mPointCount * mPointCount;
    S32 vertex = 0;
    float step = 1.0f / (mPointCount - 1);
    S32 polygon = 0;

    if (mModel != NULL)
        mModel->Dereference();
    mModel = gModelManager->CreateModel(polygonCount, vertexCount, 1, 0, 1, 1, UString("farm ground model"), kVertexArrayStandard);
    mModel->Reference();

    GEModel *corn = gModelManager->CreateSubModel(1, 3, 1, 0, 1, 0, 0, 0, mModel);

    corn->Reference();
    corn->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    corn->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    corn->GetPolygonArray(0)->SetVertexIndex3(0, 2);
    {
        GE3DPoint corner;

        corn->GetVertexArray(0)->SetPoint(corner, 0);
        corner.SetXYZ(0.0001f, 0.0f, 0.0f);
        corn->GetVertexArray(0)->SetPoint(corner, 1);
        corner.SetXYZ(0.0f, 0.0001f, 0.0f);
        corn->GetVertexArray(0)->SetPoint(corner, 2);
    }
    corn->GetVertexArray(0)->SetOpacity(0.0f, 0);
    corn->GetVertexArray(0)->SetOpacity(0.0f, 1);
    corn->GetVertexArray(0)->SetOpacity(0.0f, 2);
    corn->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    corn->GetMaterial(0)->SetPolygonRangeLength(1, 0);
    corn->GetMaterial(0)->SetVertexStartingIndex(0);
    corn->GetMaterial(0)->SetVertexRangeLength(3);

    float ground = mesh.GetZ(UMFloorUnsigned(mArea.GetLeft()), UMFloorUnsigned(mArea.GetBottom()));

    mModel->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mModel->GetMaterial(0)->SetPolygonRangeLength(polygonCount, 0);
    mModel->GetMaterial(0)->SetVertexStartingIndex(0);
    mModel->GetMaterial(0)->SetVertexRangeLength(vertexCount);
    mDrawnGround->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mDrawnGround->GetMaterial(0)->SetPolygonRangeLength(polygonCount, 0);
    mDrawnGround->GetMaterial(0)->SetVertexStartingIndex(0);
    mDrawnGround->GetMaterial(0)->SetVertexRangeLength(vertexCount);
    for (S32 y = UMFloor(mArea.GetBottom()); y >= top; y--) {
        S32 x = UMFloor(mArea.GetLeft());
        float u = 0.0f;

        for (; x <= right; x++) {
            float height1 = mesh.GetZ(x, y) - ground + 0.001f;
            float height2 = mesh.GetZ(x, y + 1) - ground + 0.001f;
            float height3 = mesh.GetZ(x + 1, y + 1) - ground + 0.001f;
            KEPT height4 = mesh.GetZ(x + 1, y) - ground + 0.001f;

            normal1 = *mesh.GetVertexNormal(x, y);
            normal2 = *mesh.GetVertexNormal(x, y + 1);
            normal3 = *mesh.GetVertexNormal(x + 1, y + 1);
            normal4 = *mesh.GetVertexNormal(x + 1, y);
            highest = highest > height1 ? highest : height1;
            highest = highest > height2 ? highest : height2;
            highest = highest > height3 ? highest : height3;
            highest = highest > height4 ? highest : height4;
            point1.SetX(((x - left) + offsetX) * scale);
            point1.SetY(((y - top) + offsetY) * scale);
            point1.SetZ(height1 * scale);
            point2.SetX(((x - left) + offsetX) * scale);
            point2.SetY(((y - top + 1) + offsetY) * scale);
            point2.SetZ(height2 * scale);
            point3.SetX(((x - left + 1) + offsetX) * scale);
            point3.SetY(((y - top + 1) + offsetY) * scale);
            point3.SetZ(height3 * scale);
            point4.SetX(((x - left + 1) + offsetX) * scale);
            point4.SetY(((y - top) + offsetY) * scale);
            point4.SetZ(height4 * scale);
            mModel->GetVertexArray(0)->SetPoint(point1, vertex + mPointCount);
            mModel->GetVertexArray(0)->SetPoint(point2, vertex);
            mModel->GetVertexArray(0)->SetPoint(point3, vertex + 1);
            mModel->GetVertexArray(0)->SetPoint(point4, vertex + 1 + mPointCount);
            mDrawnGround->GetVertexArray(0)->SetPoint(point1, vertex + mPointCount);
            mDrawnGround->GetVertexArray(0)->SetPoint(point2, vertex);
            mDrawnGround->GetVertexArray(0)->SetPoint(point3, vertex + 1);
            mDrawnGround->GetVertexArray(0)->SetPoint(point4, vertex + 1 + mPointCount);
            mModel->GetVertexArray(0)->SetNormal(normal1, vertex + mPointCount);
            mModel->GetVertexArray(0)->SetNormal(normal2, vertex);
            mModel->GetVertexArray(0)->SetNormal(normal3, vertex + 1);
            mModel->GetVertexArray(0)->SetNormal(normal4, vertex + 1 + mPointCount);
            mDrawnGround->GetVertexArray(0)->SetNormal(normal1, vertex + mPointCount);
            mDrawnGround->GetVertexArray(0)->SetNormal(normal2, vertex);
            mDrawnGround->GetVertexArray(0)->SetNormal(normal3, vertex + 1);
            mDrawnGround->GetVertexArray(0)->SetNormal(normal4, vertex + 1 + mPointCount);
            coordinate1.SetU(u);
            coordinate1.SetV(v + step);
            coordinate2.SetU(u);
            coordinate2.SetV(v);
            coordinate3.SetU(u + step);
            coordinate3.SetV(v);
            coordinate4.SetU(u + step);
            coordinate4.SetV(v + step);
            mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate2, vertex);
            mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate3, vertex + 1);
            mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate1, vertex + mPointCount);
            mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate4, vertex + 1 + mPointCount);
            mDrawnGround->GetVertexArray(0)->SetTextureCoordinate(coordinate2, vertex);
            mDrawnGround->GetVertexArray(0)->SetTextureCoordinate(coordinate3, vertex + 1);
            mDrawnGround->GetVertexArray(0)->SetTextureCoordinate(coordinate1, vertex + mPointCount);
            mDrawnGround->GetVertexArray(0)->SetTextureCoordinate(coordinate4, vertex + 1 + mPointCount);
            mModel->GetPolygonArray(0)->SetVertexIndex1(polygon, vertex + mPointCount);
            mModel->GetPolygonArray(0)->SetVertexIndex2(polygon, vertex + 1);
            mModel->GetPolygonArray(0)->SetVertexIndex3(polygon, vertex + 1 + mPointCount);
            mModel->GetPolygonArray(0)->SetVertexIndex1(polygon + 1, vertex + mPointCount);
            mModel->GetPolygonArray(0)->SetVertexIndex2(polygon + 1, vertex);
            mModel->GetPolygonArray(0)->SetVertexIndex3(polygon + 1, vertex + 1);
            mDrawnGround->GetPolygonArray(0)->SetVertexIndex1(polygon, vertex + mPointCount);
            mDrawnGround->GetPolygonArray(0)->SetVertexIndex2(polygon, vertex + 1);
            mDrawnGround->GetPolygonArray(0)->SetVertexIndex3(polygon, vertex + 1 + mPointCount);
            mDrawnGround->GetPolygonArray(0)->SetVertexIndex1(polygon + 1, vertex + mPointCount);
            mDrawnGround->GetPolygonArray(0)->SetVertexIndex2(polygon + 1, vertex);
            mDrawnGround->GetPolygonArray(0)->SetVertexIndex3(polygon + 1, vertex + 1);
            polygon += 2;
            u += step;
            vertex++;
        }
        vertex++;
        v += step;
    }
    corn->Dereference();
    mModel->ComputeBoundingVolumes();
    mDrawnGround->ComputeBoundingVolumes();
    transformation.SetX(mArea.GetLeft() - offsetX);
    transformation.SetY(mArea.GetTop() - offsetY);
    transformation.SetZ(ground);
    mDrawnGround->SetGraphicsPostModelTransform(transformation);
    mDrawnGround->SetGraphicsScale(size);
    mDrawnGround->PrepareTransforms();
    SetTransformation(transformation);
    mRadius = mModel->GetBoundingRadius(0) * size;

    GETexture *texture = mGraphic->mTextures[0];

    mModel->GetMaterial(0)->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
    mDrawnGround->GetMaterial(0)->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
    return keseOK;
}

S32 EEE3DFarm::FUN_004e5ce1()
{
    GETransformation transformation;
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;
    GE3DPoint point4;
    GETextureCoordinate coordinate1;
    GETextureCoordinate coordinate2;
    GETextureCoordinate coordinate3;
    GETextureCoordinate coordinate4;
    GEVector normal(1.0f, -1.0f, 1.0f);
    S32 vertex = 0;
    float size = mUnit->mClass->mField_194;
    U32 rowCount = mEffect->mField_90;
    float scale = 1.0f / size;
    float step = 1.0f / rowCount;
    float highest = FLT_MIN;
    float offsetX = (mArea.GetRight() - mArea.GetLeft() + 1.0f) * -0.5f;
    float offsetY = (mArea.GetBottom() - mArea.GetTop() + 1.0f) * -0.5f;
#ifdef PORT
    FarmGround mesh(mUnit);
#else
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
#endif
    S32 left = UMFloor(mArea.GetLeft());
    S32 right = UMFloor(mArea.GetRight());
    S32 top = UMFloor(mArea.GetTop());
    U32 polygonCount = UMFloor(mArea.GetWidth() + 1.0f) * UMFloor(mArea.GetWidth() + 1.0f) * rowCount * 2;
    U32 vertexCount = UMFloor(mArea.GetWidth() + 1.0f) * rowCount * mPointCount * 2;
    S32 polygon = 0;

    normal.Normalize();

    GEModel *corn = gModelManager->CreateSubModel(polygonCount, vertexCount, 1, 0, 1, 0, 0, 0, mModel);
    float ground = mesh.GetZ(UMFloorUnsigned(mArea.GetLeft()), UMFloorUnsigned(mArea.GetBottom()));

    corn->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    corn->GetMaterial(0)->SetPolygonRangeLength(polygonCount, 0);
    corn->GetMaterial(0)->SetVertexStartingIndex(0);
    corn->GetMaterial(0)->SetVertexRangeLength(vertexCount);
    mDrawnCorn->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mDrawnCorn->GetMaterial(0)->SetPolygonRangeLength(polygonCount, 0);
    mDrawnCorn->GetMaterial(0)->SetVertexStartingIndex(0);
    mDrawnCorn->GetMaterial(0)->SetVertexRangeLength(vertexCount);
    for (S32 y = UMFloor(mArea.GetBottom()); y >= top; y--) {
        float line = y - step + 1.0f;

        for (U32 row = 0; row < (U32)mEffect->mField_90; row++) {
            S32 x = UMFloor(mArea.GetLeft());
            float u = 0.0f;

            for (; x <= right; x++) {
                float height1 = mesh.GetZ(x, y) - ground + 0.001f;
                float height2 = mesh.GetZ(x, y + 1) - ground + 0.001f;
                float height3 = mesh.GetZ(x + 1, y + 1) - ground + 0.001f;
                KEPT height4 = mesh.GetZ(x + 1, y) - ground + 0.001f;
    
                highest = highest > height1 ? highest : height1;
                highest = highest > height2 ? highest : height2;
                highest = highest > height3 ? highest : height3;
                highest = highest > height4 ? highest : height4;
                float bottom1 = mesh.GetMeshZ(x, line) - ground + 0.001f;
                KEPT bottom4 = mesh.GetMeshZ(x + 1, line) - ground + 0.001f;
                point1.SetX(((x - left) + offsetX) * scale);
                point1.SetY((line + offsetY - top) * scale);
                point1.SetZ(bottom1 * scale);
                point2.SetX(((x - left) + offsetX) * scale);
                point2.SetY((line + offsetY - top) * scale);
                point2.SetZ((mEffect->GetField_7c() + bottom1) * scale);
                point3.SetX(((x - left + 1) + offsetX) * scale);
                point3.SetY((line + offsetY - top) * scale);
                point3.SetZ((mEffect->GetField_7c() + bottom4) * scale);
                point4.SetX(((x - left + 1) + offsetX) * scale);
                point4.SetY((line + offsetY - top) * scale);
                point4.SetZ(bottom4 * scale);
                corn->GetVertexArray(0)->SetOpacity(1.0f, vertex);
                corn->GetVertexArray(0)->SetOpacity(1.0f, vertex + 1);
                corn->GetVertexArray(0)->SetOpacity(1.0f, vertex + mPointCount);
                corn->GetVertexArray(0)->SetOpacity(1.0f, vertex + 1 + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetOpacity(1.0f, vertex);
                mDrawnCorn->GetVertexArray(0)->SetOpacity(1.0f, vertex + 1);
                mDrawnCorn->GetVertexArray(0)->SetOpacity(1.0f, vertex + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetOpacity(1.0f, vertex + 1 + mPointCount);
                corn->GetVertexArray(0)->SetPoint(point1, vertex + mPointCount);
                corn->GetVertexArray(0)->SetPoint(point2, vertex);
                corn->GetVertexArray(0)->SetPoint(point3, vertex + 1);
                corn->GetVertexArray(0)->SetPoint(point4, vertex + 1 + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetPoint(point1, vertex + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetPoint(point2, vertex);
                mDrawnCorn->GetVertexArray(0)->SetPoint(point3, vertex + 1);
                mDrawnCorn->GetVertexArray(0)->SetPoint(point4, vertex + 1 + mPointCount);
                corn->GetVertexArray(0)->SetNormal(normal, vertex + mPointCount);
                corn->GetVertexArray(0)->SetNormal(normal, vertex);
                corn->GetVertexArray(0)->SetNormal(normal, vertex + 1);
                corn->GetVertexArray(0)->SetNormal(normal, vertex + 1 + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetNormal(normal, vertex + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetNormal(normal, vertex);
                mDrawnCorn->GetVertexArray(0)->SetNormal(normal, vertex + 1);
                mDrawnCorn->GetVertexArray(0)->SetNormal(normal, vertex + 1 + mPointCount);
                coordinate1.SetU(u);
                coordinate1.SetV(0.0f);
                coordinate2.SetU(u);
                coordinate2.SetV(1.0f);
                coordinate3.SetU(u + 2.0f);
                coordinate3.SetV(1.0f);
                coordinate4.SetU(u + 2.0f);
                coordinate4.SetV(0.0f);
                corn->GetVertexArray(0)->SetTextureCoordinate(coordinate2, vertex);
                corn->GetVertexArray(0)->SetTextureCoordinate(coordinate3, vertex + 1);
                corn->GetVertexArray(0)->SetTextureCoordinate(coordinate1, vertex + mPointCount);
                corn->GetVertexArray(0)->SetTextureCoordinate(coordinate4, vertex + 1 + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetTextureCoordinate(coordinate2, vertex);
                mDrawnCorn->GetVertexArray(0)->SetTextureCoordinate(coordinate3, vertex + 1);
                mDrawnCorn->GetVertexArray(0)->SetTextureCoordinate(coordinate1, vertex + mPointCount);
                mDrawnCorn->GetVertexArray(0)->SetTextureCoordinate(coordinate4, vertex + 1 + mPointCount);
                corn->GetPolygonArray(0)->SetVertexIndex1(polygon, vertex + mPointCount);
                corn->GetPolygonArray(0)->SetVertexIndex2(polygon, vertex);
                corn->GetPolygonArray(0)->SetVertexIndex3(polygon, vertex + 1 + mPointCount);
                corn->GetPolygonArray(0)->SetVertexIndex1(polygon + 1, vertex);
                corn->GetPolygonArray(0)->SetVertexIndex2(polygon + 1, vertex + 1);
                corn->GetPolygonArray(0)->SetVertexIndex3(polygon + 1, vertex + 1 + mPointCount);
                mDrawnCorn->GetPolygonArray(0)->SetVertexIndex1(polygon, vertex + mPointCount);
                mDrawnCorn->GetPolygonArray(0)->SetVertexIndex2(polygon, vertex);
                mDrawnCorn->GetPolygonArray(0)->SetVertexIndex3(polygon, vertex + 1 + mPointCount);
                mDrawnCorn->GetPolygonArray(0)->SetVertexIndex1(polygon + 1, vertex);
                mDrawnCorn->GetPolygonArray(0)->SetVertexIndex2(polygon + 1, vertex + 1);
                mDrawnCorn->GetPolygonArray(0)->SetVertexIndex3(polygon + 1, vertex + 1 + mPointCount);
                polygon += 2;
                u += 2.0f;
                vertex++;
            }
            line -= step;
            vertex += mPointCount + 1;
        }
    }
    corn->ComputeBoundingVolumes();
    mDrawnCorn->ComputeBoundingVolumes();
    transformation.SetX(mArea.GetLeft() - offsetX);
    transformation.SetY(mArea.GetTop() - offsetY);
    transformation.SetZ(ground);
    mDrawnCorn->SetGraphicsPostModelTransform(transformation);
    mDrawnCorn->SetGraphicsScale(size);
    mDrawnCorn->PrepareTransforms();

    GETexture *texture = mGraphic->mTextures[13];

    texture->SetStageTextureAddressingMode(2, (U32)-1);
    corn->GetMaterial(0)->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
    mDrawnCorn->GetMaterial(0)->SetTexture(texture, DAT_00918ea8.mValues.mScreenID);
    return keseOK;
}

void EEE3DFarm::FUN_004e68aa(float size, float width)
{
    KEPT angle;

    DAT_008d2430 = true;
    width = 1.0f / size * width;
    for (angle = 0.0f; angle < kTwoPi; angle = (float)angle + kPi / 32.0f) {
        std::pair<float, float> point;

        point.first = UMCos(angle) * width;
        point.second = UMSin(angle) * width;
        DAT_008d2408.push_back(std::pair<float, float>(point));
    }
}

void EEE3DFarm::FUN_004e6926()
{
    EEUnit *unit = mUnit;
    KEPT left = unit->mTileX;
    KEPT top = unit->mTileY;
    KEPT size = unit->mClass->mField_194;

    mArea = GERectangle(left, top, left + size - 1.0f, top + size - 1.0f);
    mCenter.SetX((KEPT)((unit->mClass->mField_194 + 1) / 2) + unit->mTileX);
    mCenter.SetY((KEPT)((unit->mClass->mField_194 + 1) / 2) + unit->mTileY);
    mPointCount = unit->mClass->mField_194 + 1;
}

S32 EEE3DFarm::FUN_004f8512(List *lists)
{
    GEVector normal;
    GE3DPoint point;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    GEVertexArray *vertices = mModel->GetVertexArray(0);
    GEVertexArray *drawnVertices = mDrawnGround->GetVertexArray(0);
    S32 result = EEEffect3D::FUN_004f8512(lists);
    U32 i;

    if (result == keseOK && mDrawnGround != NULL && mDrawnCorn != NULL) {
        EEDoppelganger *remembered = mUnit->GetTile() != NULL ? DAT_00913b60.FUN_0040e257(mUnit->GetTile(), mUnit, player->GetPlayerNumber()) : NULL;

        if (remembered != NULL && !DAT_0091986c && !player->mUnknown465) {
            mDrawnHasCorn = remembered->FUN_00406a7d();
            mIsRemembered = true;
        } else {
            mIsRemembered = false;
            mDrawnHasCorn = mHasCorn;
        }
        if (mHasCorn) {
            GEVertexArray *corn = mModel->GetSubModel(0)->GetVertexArray(0);
            GEVertexArray *drawnCorn = mDrawnCorn->GetVertexArray(0);

            for (i = 0; i < corn->GetSize(); i++) {
                corn->GetPoint(point, i);
                drawnCorn->SetPoint(point, i);
            }
            mDrawnCorn->ComputeBoundingVolumes();
        }
        for (i = 0; i < vertices->GetSize(); i++) {
            vertices->GetPoint(point, i);
            drawnVertices->SetPoint(point, i);
            vertices->GetNormal(normal, i);
            drawnVertices->SetNormal(normal, i);
        }
        mDrawnGround->ComputeBoundingVolumes();

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithShadows][texture].push_back(this);
    } else {
        result = kEffectNotSeen;
    }
    return result;
}

void EEE3DFarm::FUN_004e6bcd()
{
    S32 i;

    mDrawnGround = gModelManager->CreateModel(UMFloor((mArea.GetWidth() + 1.0f) * UMFloor(mArea.GetWidth() + 1.0f)) * 2, mPointCount * mPointCount, 1, 0, 1, 0, UString("graphics farm ground model"), kVertexArrayColored);
    mDrawnGround->Reference();
    for (i = 0; i < mPointCount * mPointCount; i += 3) {
        mDrawnGround->GetPolygonArray(0)->SetVertexIndex1(0, i);
        mDrawnGround->GetPolygonArray(0)->SetVertexIndex2(0, i + 1);
        mDrawnGround->GetPolygonArray(0)->SetVertexIndex3(0, i + 2);
        mDrawnGround->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), i);
        mDrawnGround->GetVertexArray(0)->SetPoint(GE3DPoint(0.0001f, 0.0f, 0.0f), i + 1);
        mDrawnGround->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0001f, 0.0f), i + 2);
        mDrawnGround->GetVertexArray(0)->SetOpacity(0.0f, i);
        mDrawnGround->GetVertexArray(0)->SetOpacity(0.0f, i + 1);
        mDrawnGround->GetVertexArray(0)->SetOpacity(0.0f, i + 2);
    }
    mDrawnGround->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mDrawnGround->GetMaterial(0)->SetPolygonRangeLength(UMFloor((mArea.GetWidth() + 1.0f) * UMFloor(mArea.GetWidth() + 1.0f)) * 2, 0);
    mDrawnGround->GetMaterial(0)->SetVertexStartingIndex(0);
    mDrawnGround->GetMaterial(0)->SetVertexRangeLength(mPointCount * mPointCount);
    mDrawnGround->ComputeBoundingVolumes();
    mDrawnCorn = gModelManager->CreateModel(UMFloor(mArea.GetWidth() + 1.0f) * UMFloor(mArea.GetWidth() + 1.0f) * mEffect->GetField_90() * 2, mEffect->GetField_90() * UMFloor(mArea.GetWidth() + 1.0f) * mPointCount * 2, 1, 0, 1, 0, UString("graphics farm stalk model"), kVertexArrayColored);
    mDrawnCorn->Reference();
    for (i = 0; i < mEffect->GetField_90() * UMFloor(mArea.GetWidth() + 1.0f) * mPointCount * 2; i += 3) {
        mDrawnCorn->GetPolygonArray(0)->SetVertexIndex1(0, i);
        mDrawnCorn->GetPolygonArray(0)->SetVertexIndex2(0, i + 1);
        mDrawnCorn->GetPolygonArray(0)->SetVertexIndex3(0, i + 2);
        mDrawnCorn->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), i);
        mDrawnCorn->GetVertexArray(0)->SetPoint(GE3DPoint(0.0001f, 0.0f, 0.0f), i + 1);
        mDrawnCorn->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0001f, 0.0f), i + 2);
        mDrawnCorn->GetVertexArray(0)->SetOpacity(0.0f, i);
        mDrawnCorn->GetVertexArray(0)->SetOpacity(0.0f, i + 1);
        mDrawnCorn->GetVertexArray(0)->SetOpacity(0.0f, i + 2);
    }
    mDrawnCorn->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mDrawnCorn->GetMaterial(0)->SetPolygonRangeLength(UMFloor(mArea.GetWidth() + 1.0f) * UMFloor(mArea.GetWidth() + 1.0f) * mEffect->GetField_90() * 2, 0);
    mDrawnCorn->GetMaterial(0)->SetVertexStartingIndex(0);
    mDrawnCorn->GetMaterial(0)->SetVertexRangeLength(mEffect->GetField_90() * UMFloor(mArea.GetWidth() + 1.0f) * mPointCount * 2);
    mDrawnCorn->ComputeBoundingVolumes();
}

bool EEE3DFarm::FUN_004e7180()
{
    EEUnit *unit = mUnit;

    return UMFloor(mCenter.GetX()) != (unit->mClass->mField_194 + 1) / 2 + unit->mTileX
        || UMFloor(mCenter.GetY()) != (unit->mClass->mField_194 + 1) / 2 + unit->mTileY;
}

bool EEE3DFarm::FUN_004fac04(RTSTile *tile)
{
    bool result = false;

    if (EEWorld::DAT_00918300.GetMap() != NULL) {
        if (mUnit->GetHitPoints() > 0) {
            U32 size = mUnit->mClass->mField_194;

            for (U32 y = 0; y < size && !result; y++) {
                for (U32 x = 0; x < size && !result; x++) {
                    RTSTile *other = EEWorld::DAT_00918300.GetMap()->GetTile(mUnit->GetTileX() + x, mUnit->GetTileY() + y);

                    if (other != NULL)
                        result = EEEffect3D::FUN_004fac04(other);
                }
            }
        }
        if (!result)
            {
                U32 player = EEWorld::DAT_00918300.mOwnPlayer;
                EEUnit *unit = mUnit->mComplexUnit;

                result = DAT_00913b60.FUN_0040e1b5(tile, unit, player);
            }
    }
    return result;
}

S32 EEE3DFarm::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK)
        result = FUN_004e4f45();
    mHasCorn = mUnit->mComplexUnit->GetUnknown340();
    mModel->GetSubModel(0)->GetVertexArray(0)->GetSize();
    mTime = 0.0f;
    mOddSway = 0;
    mEvenSway = 0;
    return result;
}

S32 EEE3DFarm::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = mArea.Load(*file);

    if (result == keseOK) {
        result = mCenter.Load(*file);
        if (result == keseOK) {
            result = file->Read(mNeedsCorn);
            if (result == keseOK) {
                result = file->Read(mUnknownb4);
                mUnknownb4 = false;
            }
        }
    }
    return result;
}

S32 EEE3DFarm::Slot08()
{
    SPEND(34, EEGraphicEffect::DAT_008d1d40.size());
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    S32 result = keseOK;

    if (DAT_0091986c && FUN_004e7180() && mUnit->mTileX != kOffTheMap && mUnit->mTileY != kOffTheMap) {
        FUN_004e6926();
        Slot30();
        if (mUnit->mComplexUnit->GetUnknown340())
            FUN_004e5ce1();
    }
    if ((mUnit->GetHitPoints() > 0 || !DAT_0091986c) && mUnit->mTileX != kOffTheMap && mUnit->mTileY != kOffTheMap) {
        U32 source;
        U32 destination;

        DAT_00919794->GetBlending(source, destination, screen);

        U32 zBuffer = DAT_00919794->GetZBuffer(screen);
        float alphaReference = DAT_00919794->GetAlphaTestingRefValue(screen);

        if (mEffect->mGraphic != NULL)
            DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
        else
            DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
        DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
        if (!mIsRemembered)
            EERenderObject::FUN_005049d6();
        else
            EERenderObject::FUN_00504d17();

        bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

        result = DAT_00919794->Draw(mDrawnGround, screen, 1.0f, isOrthographic);
        if (mDrawnHasCorn) {
            bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

            result = DAT_00919794->Draw(mDrawnCorn, screen, 1.0f, isOrthographic);
        }
        DAT_00919794->SetAlphaTestingRefValue(alphaReference, screen);
        DAT_00919794->SetZBuffer(zBuffer, screen);
        DAT_00919794->SetBlending(source, destination, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    }
    return result;
}

S32 EEE3DFarm::FUN_004f9733()
{
    S32 result = EEEffect::FUN_004f9733();

    if (result == keseOK) {
        float size = mUnit->mClass->mField_194;

        mPointCount = mUnit->mClass->mField_194 + 1;
        if (mArea.GetWidth() > size - 1.0f && mArea.GetHeight() > size - 1.0f) {
            mArea.SetRight(mArea.GetLeft() + size - 1.0f);
            mArea.SetTop(mArea.GetBottom() - size + 1.0f);
        }
        FUN_004e6bcd();
        result = FUN_004e4f45();
        mHasCorn = mUnit->mComplexUnit->GetUnknown340();
        if (mHasCorn == true) {
            FUN_004e5ce1();
            mNeedsCorn = false;
        } else {
            mNeedsCorn = true;
        }
        mTime = 0.0f;
    }
    return result;
}

S32 EEE3DFarm::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = mArea.Save(*file);

    if (result == keseOK) {
        result = mCenter.Save(*file);
        if (result == keseOK) {
            result = file->Write(mNeedsCorn);
            if (result == keseOK)
                result = file->Write(mUnknownb4);
        }
    }
    return result;
}

S32 EEE3DFarm::Slot4c()
{
    S32 result = keseOK;
    GE3DPoint point;
    GE3DPoint root;

    if (!DAT_008d2430)
    {
        float width = mEffect->mField_b4;
        float size = mUnit->mClass->mField_194;

        FUN_004e68aa(size, width);
    }
    if (mUnit->GetHitPoints() <= 0 && DAT_00913b60.FUN_0040e218(mUnit->GetTile(), mUnit) != true) {
        result = kEffectIsOver;
    } else {
        EEComplexUnit *unit = mUnit->mComplexUnit;
        U32 size = unit->mClass->mField_194;

        if (mNeedsCorn == true && unit->GetUnknown340() == true) {
            FUN_004e5ce1();
            mNeedsCorn = false;
        }
        mHasCorn = unit->GetUnknown340();
        if (mHasCorn) {
            GEModel *corn = mModel->GetSubModel(0);

            KEPT time = mTime + gPhysicsThread->GetTickTime() / mEffect->GetField_b0();

            mTime = time;
            if (time > 1.0f) {
                mEvenSway++;
                mOddSway--;
                mTime = time - 1.0f;
                if (mOddSway < 0)
                    mOddSway = 63;
                mOddSway %= 64;
                mEvenSway %= 64;

                U32 count = corn->GetVertexArray(0)->GetSize();

                for (U32 i = 0; i < count; i++) {
                    if (i % (U32)(mPointCount * 2) <= size) {
                        corn->GetVertexArray(0)->GetPoint(point, i);
                        corn->GetVertexArray(0)->GetPoint(root, i + mPointCount);

                        S32 sway = (i & 1) == 1 ? mOddSway : mEvenSway;

                        point.SetX(root.GetX() + DAT_008d2408[sway].first);
                        point.SetY(root.GetY() + DAT_008d2408[sway].second);
                        corn->GetVertexArray(0)->SetPoint(point, i);
                    }
                }
                corn->ComputeBoundingVolumes();
            }
        }
        unit->FUN_005f010d(mModel);
    }
    return result;
}

void EEE3DFarm::FUN_004d84ab(S32 left, S32 top, S32 right, S32 bottom)
{
    GERectangle area(left, bottom, right, top);

    if (area.Intersects(mArea)) {
        FUN_004e6926();
        Slot30();
        if (mUnit->mComplexUnit->GetUnknown340())
            FUN_004e5ce1();
    }
}
