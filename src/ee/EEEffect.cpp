#include "EEEffect.h"

#include "../common/Spend.h"
#include "../lle/UMath.h"
#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEPolygonArray.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEVertexArray.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EERenderObject.h"
#include "EETile.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

UString EEEffect::DAT_008d2650("EEEffect-Data");
URandomIntegers EEEffect::DAT_008d2638;

EEEffect::Pictures EEEffect::DAT_008d2618;
EEEffect::Pictures EEEffect::DAT_008d2628;
GEPolygonArray *EEEffect::DAT_008d2660;
GEModel *EEEffect::DAT_008d2664;
GEModel *EEEffect::DAT_008d2668;

EEEffect::EEEffect(EEUnit *unit, EEGraphicEffect *effect, U32 kind, bool keepsUnit)
{
    FUN_004f8d0b();
    mUnit = unit;
    if (mUnit != NULL)
        mUnit->Reference();
    mEffect = effect;
    if (mEffect != NULL)
        mEffect->Reference();
    mRegionX = -1;
    mRegionY = -1;
    mKind = kind;
    mKeepsUnit = keepsUnit;
    mIsForPlayer = false;
    mPlayer = 0;
    mIsSaved = true;
    mID = DAT_0082c15c;
    FUN_004f8dc6(!EEWorld::DAT_00918300.mUnknownb98);
}

EEEffect::~EEEffect()
{
    if (mEffect != NULL) {
        FUN_004f9a31();
        mEffect->Dereference();
        mEffect = NULL;
    }
    if (EEWorld::DAT_00918300.GetMap() != NULL && mRegionX != -1 && mRegionY != -1)
        EEWorld::DAT_00918300.GetMap()->mEffectRegions->Remove(this, mRegionX, mRegionY);
    if (mUnit != NULL) {
        mUnit->FUN_004fcad3();
        mUnit = NULL;
    }
    mRegionX = -1;
    mRegionY = -1;
    mNext = NULL;
    mPrevious = NULL;
}

void EEEffect::FUN_004f83a7()
{
    DAT_008d2660 = DAT_00919794->CreatePolygonArray(2 * kPicturesTogether);

    for (U32 i = 0; i < 2 * kPicturesTogether; i += 2) {
        U32 vertex = i * 2;
        DAT_008d2660->SetVertexIndices(i, vertex, vertex + 1, vertex + 2);
        DAT_008d2660->SetVertexIndices(i + 1, vertex, vertex + 2, vertex + 3);
    }
    DAT_008d2628.mVertices = DAT_00919794->CreateVertexArray(kVertexArrayColored, 4 * kPicturesTogether);
    DAT_008d2618.mVertices = DAT_00919794->CreateVertexArray(kVertexArrayColored, 4 * kPicturesTogether);
}

void EEEffect::FUN_004f842f(GETexture *texture)
{
    DAT_008d2628.mTexture = texture;
    DAT_008d2618.mTexture = texture;
    if (texture != NULL) {
        texture->Reference();
        texture->Reference();
    }
    DAT_008d2628.mVertexCount = 0;
    DAT_008d2618.mVertexCount = 0;
    DAT_008d2628.mAlphaReference = 1.0f;
    DAT_008d2618.mAlphaReference = 1.0f;
}

const GE3DPoint &EEEffect::FUN_004f8464() const
{
    static GE3DPoint location;

    EEUnit *unit = mUnit;

    if (unit != NULL) {
        EEComplexUnit *complexUnit = unit->GetComplexUnit();

        if (complexUnit != NULL) {
            location.SetX(complexUnit->mModel.GetLocation().GetX());
            location.SetY(complexUnit->mModel.GetLocation().GetY());
            location.SetZ(complexUnit->mModel.GetLocation().GetZ());
        } else {
            location.SetX(unit->GetTileX() + 0.5f);
            location.SetY(unit->GetTileY() + 0.5f);
            if (unit->GetTile() != NULL)
                location.SetZ(unit->GetTile()->mHeight);
            else
                location.SetZ(0.0f);
        }
    } else {
        location.SetX(0.0f);
        location.SetY(0.0f);
        location.SetZ(0.0f);
    }
    return location;
}

S32 EEEffect::FUN_004f8512(List *lists)
{
    S32 result = keseOK;

    if (mIsForPlayer && mPlayer != EEWorld::DAT_00918300.mOwnPlayer)
        result = kEffectNotSeen;
    return result;
}

void EEEffect::FUN_004f852a()
{
    GEColor white(1.0f, 1.0f, 1.0f);
    GE3DPoint point0(-0.5f, 0.5f, 0.0f);
    GE3DPoint point1(0.5f, 0.5f, 0.0f);
    GE3DPoint point2(-0.5f, -0.5f, 0.0f);
    GE3DPoint point3(0.5f, -0.5f, 0.0f);
    GETextureCoordinate coordinate0(0.0f, 0.0f);
    GETextureCoordinate coordinate1(1.0f, 0.0f);
    GETextureCoordinate coordinate2(0.0f, 1.0f);
    GETextureCoordinate coordinate3(1.0f, 1.0f);
    GEVector normal(0.0f, 0.0f, 1.0f);
    GEModel *model;

    if (DAT_008d2664 != NULL) {
        DAT_008d2664->Dereference();
        DAT_008d2664 = NULL;
    }
    {
        UString name("EEEffect::sHorizontalPlane");

        model = gModelManager->CreateModel(2, 4, 1, 0, 1, 0, name, kVertexArrayColored);
    }
    DAT_008d2664 = model;
    model->Reference();
    model->GetVertexArray(0)->SetPoint(point0, 0);
    model->GetVertexArray(0)->SetPoint(point1, 1);
    model->GetVertexArray(0)->SetPoint(point2, 2);
    model->GetVertexArray(0)->SetPoint(point3, 3);
    model->GetVertexArray(0)->SetNormal(normal, 0);
    model->GetVertexArray(0)->SetNormal(normal, 1);
    model->GetVertexArray(0)->SetNormal(normal, 2);
    model->GetVertexArray(0)->SetNormal(normal, 3);
    model->GetVertexArray(0)->SetColor(white, 0);
    model->GetVertexArray(0)->SetColor(white, 1);
    model->GetVertexArray(0)->SetColor(white, 2);
    model->GetVertexArray(0)->SetColor(white, 3);
    model->GetVertexArray(0)->SetOpacity(1.0f, 0);
    model->GetVertexArray(0)->SetOpacity(1.0f, 1);
    model->GetVertexArray(0)->SetOpacity(1.0f, 2);
    model->GetVertexArray(0)->SetOpacity(1.0f, 3);
    model->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    model->GetMaterial(0)->SetPolygonRangeLength(2, 0);
    model->GetMaterial(0)->SetVertexStartingIndex(0);
    model->GetMaterial(0)->SetVertexRangeLength(4);
    model->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    model->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    model->GetPolygonArray(0)->SetVertexIndex3(0, 2);
    model->GetPolygonArray(0)->SetVertexIndex1(1, 2);
    model->GetPolygonArray(0)->SetVertexIndex2(1, 1);
    model->GetPolygonArray(0)->SetVertexIndex3(1, 3);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 0);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 1);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 2);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate3, 3);
    model->ComputeBoundingVolumes();
}

void EEEffect::FUN_004f8827()
{
    GEColor white(1.0f, 1.0f, 1.0f);
    GE3DPoint point0(-0.5f, 0.0f, 0.5f);
    GE3DPoint point1(0.5f, 0.0f, 0.5f);
    GE3DPoint point2(-0.5f, 0.0f, -0.5f);
    GE3DPoint point3(0.5f, 0.0f, -0.5f);
    GETextureCoordinate coordinate0(0.0f, 0.0f);
    GETextureCoordinate coordinate1(1.0f, 0.0f);
    GETextureCoordinate coordinate2(0.0f, 1.0f);
    GETextureCoordinate coordinate3(1.0f, 1.0f);
    GEVector normal(0.0f, -1.0f, 0.0f);
    GEModel *model;

    if (DAT_008d2668 != NULL) {
        DAT_008d2668->Dereference();
        DAT_008d2668 = NULL;
    }
    {
        UString name("EEEffect::sHorizontalPlane");

        model = gModelManager->CreateModel(2, 4, 1, 0, 1, 0, name, kVertexArrayColored);
    }
    DAT_008d2668 = model;
    model->Reference();
    model->GetVertexArray(0)->SetPoint(point0, 0);
    model->GetVertexArray(0)->SetPoint(point1, 1);
    model->GetVertexArray(0)->SetPoint(point2, 2);
    model->GetVertexArray(0)->SetPoint(point3, 3);
    model->GetVertexArray(0)->SetNormal(normal, 0);
    model->GetVertexArray(0)->SetNormal(normal, 1);
    model->GetVertexArray(0)->SetNormal(normal, 2);
    model->GetVertexArray(0)->SetNormal(normal, 3);
    model->GetVertexArray(0)->SetColor(white, 0);
    model->GetVertexArray(0)->SetColor(white, 1);
    model->GetVertexArray(0)->SetColor(white, 2);
    model->GetVertexArray(0)->SetColor(white, 3);
    model->GetVertexArray(0)->SetOpacity(1.0f, 0);
    model->GetVertexArray(0)->SetOpacity(1.0f, 1);
    model->GetVertexArray(0)->SetOpacity(1.0f, 2);
    model->GetVertexArray(0)->SetOpacity(1.0f, 3);
    model->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    model->GetMaterial(0)->SetPolygonRangeLength(2, 0);
    model->GetMaterial(0)->SetVertexStartingIndex(0);
    model->GetMaterial(0)->SetVertexRangeLength(4);
    model->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    model->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    model->GetPolygonArray(0)->SetVertexIndex3(0, 2);
    model->GetPolygonArray(0)->SetVertexIndex1(1, 2);
    model->GetPolygonArray(0)->SetVertexIndex2(1, 1);
    model->GetPolygonArray(0)->SetVertexIndex3(1, 3);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 0);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 1);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 2);
    model->GetVertexArray(0)->SetTextureCoordinate(coordinate3, 3);
    model->ComputeBoundingVolumes();
}

void EEEffect::FUN_004f8b26()
{
    delete DAT_008d2660;
    delete DAT_008d2628.mVertices;
    delete DAT_008d2618.mVertices;
    DAT_008d2660 = NULL;
    DAT_008d2628.mVertices = NULL;
    DAT_008d2618.mVertices = NULL;
}

void EEEffect::FUN_004f8b6c()
{
    if (mEffect != NULL) {
        FUN_004f9a31();
        mEffect->Dereference();
        mEffect = NULL;
    }
    if (EEWorld::DAT_00918300.GetMap() != NULL && mRegionX != -1 && mRegionY != -1)
        EEWorld::DAT_00918300.GetMap()->mEffectRegions->Remove(this, mRegionX, mRegionY);
    if (mUnit != NULL) {
        mUnit->FUN_004fcad3();
        mUnit = NULL;
    }
    mRegionX = -1;
    mRegionY = -1;
    mNext = NULL;
    mPrevious = NULL;
}

void EEEffect::FUN_004f8bfb()
{
    if (DAT_008d2664 != NULL)
        DAT_008d2664->Dereference();
    DAT_008d2664 = NULL;
}

void EEEffect::FUN_004f8c13()
{
    if (DAT_008d2668 != NULL)
        DAT_008d2668->Dereference();
    DAT_008d2668 = NULL;
}

void EEEffect::FUN_004f8c2b()
{
    if (DAT_008d2628.mTexture != NULL) {
        DAT_008d2628.mTexture->Dereference();
        DAT_008d2628.mTexture->Dereference();
    }
}

KEPT EEEffect::FUN_004f8c48(float low, float high)
{
    return DAT_008d2638.URandom::Generate(low, high);
}

S32 EEEffect::FUN_004f8c62(S32 low, S32 high)
{
    return DAT_008d2638.Generate(low, high);
}

KEPT EEEffect::FUN_004f8c9c()
{
    return DAT_008d2638.URandom::Generate();
}

EEGraphicObject *EEEffect::FUN_004f8ca7() const
{
    return mEffect != NULL ? mEffect->FUN_004d1516() : NULL;
}

void EEEffect::FUN_004f8cb7(EEUnit *unit, EEGraphicEffect *effect, bool keepsUnit)
{
    FUN_004f8d0b();
    mUnit = unit;
    if (mUnit != NULL)
        mUnit->Reference();
    mEffect = effect;
    if (mEffect != NULL)
        mEffect->Reference();
    mKeepsUnit = keepsUnit;
    FUN_004f8dc6(!EEWorld::DAT_00918300.mUnknownb98);
}

void EEEffect::FUN_004f8cf8(bool keepsUnit)
{
    FUN_004f8d0b();
    mKeepsUnit = keepsUnit;
}

void EEEffect::FUN_004f8d0b()
{
    mUnit = NULL;
    mEffect = NULL;
    mNext = NULL;
    mPrevious = NULL;
    mID = DAT_0082c15c;
    mRegionX = -1;
    mRegionY = -1;
    mPlayer = 0;
    mKeepsUnit = false;
    mIsSaved = true;
    mIsForPlayer = false;
}

S32 EEEffect::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    U32 value;
    S32 result = file->Read(value);

    if (result != keseOK)
        return result;
    mEffect = EEGraphicEffect::FUN_00404c83(value);
    mEffect->Reference();
    FUN_004f8dc6(false);
    result = file->Read(mRegionX);
    if (result != keseOK)
        return result;
    result = file->Read(mRegionY);
    if (result != keseOK)
        return result;
    result = file->Read(value);
    mUnitID = value;
    if (result != keseOK)
        return result;
    result = file->Read(mID);
    if (result != keseOK)
        return result;
    return file->Read(mKeepsUnit);
}

void EEEffect::FUN_004f8dbc()
{
    FUN_004f852a();
    FUN_004f8827();
}

void EEEffect::FUN_004f8dc6(bool used)
{
    if (mEffect != NULL)
        mEffect->FUN_004d15a2(used);
}

KEPT EEEffect::FUN_004f8dd9(const GE3DPoint &point, U32 fog)
{
    GERFogAttributes attributes;
    KEPT left;
    if (fog == 1) {
        DAT_00919794->GetFogAttributes(attributes, DAT_00918ea8.mValues.mScreenID);

        const GETransformation &camera = DAT_008d2768.GetCameraInverse();
        // the way in front of the camera
        KEPT distance = point.GetX() * camera.GetElement(1, 0) + point.GetY() * camera.GetElement(1, 1)
            + point.GetZ() * camera.GetElement(1, 2) + camera.GetElement(1, 3);

        if (distance <= attributes.mStart)
            left = 1.0f;
        else if (distance <= attributes.mEnd) {
            left = 1.0f - (distance - attributes.mStart) * attributes.mInverseRange;
            if (left < 0.0f)
                left = 0.0f;
        } else
            left = 0.0f;
    } else {
        left = 1.0f;
    }
    return left;
}

void EEEffect::FUN_004f8e65(const GE3DPoint &location, const GEColor &color, float roll, float size, float opacity,
                            float brightness, float alphaReference)
{
    SPEND(1, EEGraphicEffect::DAT_008d1d40.size());
    GE3DPoint corner;
    GE3DPoint point;
    GEVector normal(0.0f, -1.0f, 0.0f);
    GEVector turned;
    GETransformation transformation(false);
    KEPT inFog = FUN_004f8dd9(location, DAT_00919794->GetFog(DAT_00918ea8.mValues.mScreenID));
    KEPT left = inFog * opacity * brightness;
    float high = size * 0.5f;
    GEColor shade(color.GetRed() * left, color.GetGreen() * left, color.GetBlue() * left);
    U32 vertex = DAT_008d2628.mVertexCount;

    if (vertex == 4 * kPicturesTogether) {
        FUN_004f9569();
        vertex = 0;
    }
    if (alphaReference < DAT_008d2628.mAlphaReference)
        DAT_008d2628.mAlphaReference = alphaReference;

    KEPT yaw = EEWorld::DAT_00918300.mUnknownc4;
    KEPT pitch = EEWorld::DAT_00918300.mUnknownc8;

    transformation.SetOrientationYPR(yaw, pitch, roll);
    transformation.SetPosition(location);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    transformation.Apply(normal, turned);

    float low = -high;

    corner.SetX(low);
    corner.SetZ(high);
    transformation.Apply(corner, point);
    DAT_008d2628.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(0.0f, 0.0f), 1.0f, vertex);
    vertex++;
    corner.SetX(high);
    corner.SetZ(high);
    transformation.Apply(corner, point);
    DAT_008d2628.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(1.0f, 0.0f), 1.0f, vertex);
    vertex++;
    corner.SetX(high);
    corner.SetZ(low);
    transformation.Apply(corner, point);
    DAT_008d2628.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(1.0f, 1.0f), 1.0f, vertex);
    vertex++;
    corner.SetX(low);
    corner.SetZ(low);
    transformation.Apply(corner, point);
    DAT_008d2628.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(0.0f, 1.0f), 1.0f, vertex);
    DAT_008d2628.mVertexCount += 4;
}

void EEEffect::FUN_004f90d9(const GE3DPoint &location, const GEColor &color, float yaw, float size, float opacity,
                            float brightness, float alphaReference)
{
    GE3DPoint corner;
    GE3DPoint point;
    GEVector normal(0.0f, 0.0f, 1.0f);
    GEVector turned;
    GETransformation transformation(false);

    GEColor shade(color.GetRed() * brightness, color.GetGreen() * brightness, color.GetBlue() * brightness);
    float high = size * 0.5f;
    U32 vertex = DAT_008d2618.mVertexCount;

    if (vertex == 4 * kPicturesTogether) {
        FUN_004f9658();
        vertex = 0;
    }
    if (alphaReference < DAT_008d2618.mAlphaReference)
        DAT_008d2618.mAlphaReference = alphaReference;
    transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    transformation.SetPosition(location);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    transformation.Apply(normal, turned);

    float low = -high;

    corner.SetX(low);
    corner.SetY(high);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(0.0f, 0.0f), opacity, vertex);
    vertex++;
    corner.SetX(high);
    corner.SetY(high);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(1.0f, 0.0f), opacity, vertex);
    vertex++;
    corner.SetX(high);
    corner.SetY(low);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(1.0f, 1.0f), opacity, vertex);
    vertex++;
    corner.SetX(low);
    corner.SetY(low);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(0.0f, 1.0f), opacity, vertex);
    DAT_008d2618.mVertexCount += 4;
}

void EEEffect::FUN_004f931c(const GE3DPoint &location, const GEColor &color, float roll, float size, float opacity,
                            float brightness, float alphaReference)
{
    GE3DPoint corner;
    GE3DPoint point;
    GEVector normal(0.0f, -1.0f, 0.0f);
    GEVector turned;
    GETransformation transformation(false);

    GEColor shade(color.GetRed() * brightness, color.GetGreen() * brightness, color.GetBlue() * brightness);
    float high = size * 0.5f;
    U32 vertex = DAT_008d2618.mVertexCount;

    if (vertex == 4 * kPicturesTogether) {
        FUN_004f9658();
        vertex = 0;
    }
    if (alphaReference < DAT_008d2618.mAlphaReference)
        DAT_008d2618.mAlphaReference = alphaReference;

    KEPT yaw = EEWorld::DAT_00918300.mUnknownc4;
    KEPT pitch = EEWorld::DAT_00918300.mUnknownc8;

    transformation.SetOrientationYPR(yaw, pitch, roll);
    transformation.SetPosition(location);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    transformation.Apply(normal, turned);

    float low = -high;

    corner.SetX(low);
    corner.SetZ(high);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(0.0f, 0.0f), opacity, vertex);
    vertex++;
    corner.SetX(high);
    corner.SetZ(high);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(1.0f, 0.0f), opacity, vertex);
    vertex++;
    corner.SetX(high);
    corner.SetZ(low);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(1.0f, 1.0f), opacity, vertex);
    vertex++;
    corner.SetX(low);
    corner.SetZ(low);
    transformation.Apply(corner, point);
    DAT_008d2618.mVertices->SetVertex(shade, point, turned, GETextureCoordinate(0.0f, 1.0f), opacity, vertex);
    DAT_008d2618.mVertexCount += 4;
}

#ifdef PORT
void EEEffect::AddWall(const GE3DPoint &from, const GE3DPoint &to, float height, const GEColor &color,
                       const GETextureCoordinate &corner, const GETextureCoordinate &size, float opacity,
                       float alphaReference)
{
    if (DAT_008d2618.mVertexCount == 4 * kPicturesTogether)
        FUN_004f9658();
    if (alphaReference < DAT_008d2618.mAlphaReference)
        DAT_008d2618.mAlphaReference = alphaReference;

    GEVector normal(0.0f, -1.0f, 0.0f);
    float left = corner.GetU();
    float right = left + size.GetU();
    float top = corner.GetV();
    float bottom = top + size.GetV();
    U32 vertex = DAT_008d2618.mVertexCount;

    DAT_008d2618.mVertices->SetVertex(color, GE3DPoint(to.GetX(), to.GetY(), to.GetZ() + height), normal,
                                      GETextureCoordinate(left, top), opacity, vertex);
    DAT_008d2618.mVertices->SetVertex(color, GE3DPoint(from.GetX(), from.GetY(), from.GetZ() + height), normal,
                                      GETextureCoordinate(right, top), opacity, vertex + 1);
    DAT_008d2618.mVertices->SetVertex(color, from, normal, GETextureCoordinate(right, bottom), opacity, vertex + 2);
    DAT_008d2618.mVertices->SetVertex(color, to, normal, GETextureCoordinate(left, bottom), opacity, vertex + 3);
    DAT_008d2618.mVertexCount += 4;
}

void EEEffect::AddFading(const GE3DPoint &location, const GEColor &color, float size, const float opacities[4],
                         float brightness, float alphaReference)
{
    const float kColumns[] = { -0.5f, 0.5f, 0.5f, -0.5f };
    const float kRows[] = { 0.5f, 0.5f, -0.5f, -0.5f };
    GEColor shade(color.GetRed() * brightness, color.GetGreen() * brightness, color.GetBlue() * brightness);
    GEVector normal(0.0f, 0.0f, 1.0f);

    if (DAT_008d2618.mVertexCount == 4 * kPicturesTogether)
        FUN_004f9658();
    if (alphaReference < DAT_008d2618.mAlphaReference)
        DAT_008d2618.mAlphaReference = alphaReference;
    for (U32 i = 0; i < 4; i++)
        DAT_008d2618.mVertices->SetVertex(shade, GE3DPoint(location.GetX() + kColumns[i] * size, location.GetY() + kRows[i] * size,
                                                           location.GetZ()),
                                          normal, GETextureCoordinate(kColumns[i] + 0.5f, 0.5f - kRows[i]), opacities[i],
                                          DAT_008d2618.mVertexCount + i);
    DAT_008d2618.mVertexCount += 4;
}
#endif

void EEEffect::FUN_004f9569()
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    U32 culling = DAT_00919794->GetCulling();

    DAT_00919794->SetCulling(kCullNone);

    U32 fog = DAT_00919794->GetFog(screen);

    DAT_00919794->SetFog(0, screen);
    DAT_00919794->SetAlphaTestingRefValue(DAT_008d2628.mAlphaReference, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
    EERenderObject::FUN_0050496b();
    DAT_00919794->Draw(*DAT_008d2660, DAT_008d2628.mVertexCount / 2, *DAT_008d2628.mVertices, DAT_008d2628.mVertexCount,
                       DAT_008d2628.mTexture, screen, DAT_00918ea8.mValues.mUnknown5b5);
    DAT_00919794->SetFog(fog, screen);
    DAT_00919794->SetCulling(culling);
    DAT_008d2628.mVertexCount = 0;
    DAT_008d2628.mAlphaReference = 1.0f;
}

void EEEffect::FUN_004f9658()
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    U32 culling = DAT_00919794->GetCulling();

    DAT_00919794->SetCulling(kCullNone);
    DAT_00919794->SetAlphaTestingRefValue(DAT_008d2618.mAlphaReference, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorVertex, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    EERenderObject::FUN_005048bf();
    DAT_00919794->Draw(*DAT_008d2660, DAT_008d2618.mVertexCount / 2, *DAT_008d2618.mVertices, DAT_008d2618.mVertexCount,
                       DAT_008d2618.mTexture, screen, DAT_00918ea8.mValues.mUnknown5b5);
    DAT_00919794->SetCulling(culling);
    DAT_008d2618.mVertexCount = 0;
    DAT_008d2618.mAlphaReference = 1.0f;
}

void EEEffect::FUN_004f9716()
{
    if (DAT_008d2618.mVertexCount != 0)
        FUN_004f9658();
    if (DAT_008d2628.mVertexCount != 0)
        FUN_004f9569();
}

S32 EEEffect::FUN_004f9733()
{
    S32 result = keseOK;

    if (mUnitID == (U32)-1) {
        mUnit = NULL;
    } else {
        mUnit = dynamic_cast<EEUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(mUnitID));
        if (mUnit == NULL)
            result = 7;
        else
            mUnit->Reference();
    }
    EEEffect *self = this;
    EEEffectsTable *regions = EEWorld::DAT_00918300.GetMap()->mEffectRegions;
    regions->Add(self, mRegionX, mRegionY);
    return result;
}

S32 EEEffect::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    U32 unit = (U32)-1;
    S32 result = file->Write(mEffect->GetIndex());

    if (result != keseOK)
        return result;
    result = file->Write(mRegionX);
    if (result != keseOK)
        return result;
    result = file->Write(mRegionY);
    if (result != keseOK)
        return result;
    if (mUnit != NULL)
        unit = mUnit->GetUnitID();
    result = file->Write(unit);
    if (result != keseOK)
        return result;
    result = file->Write(mID);
    if (result != keseOK)
        return result;
    return file->Write(mKeepsUnit);
}

void EEEffect::FUN_004f984d(const GE3DPoint &location)
{
    EEEffectsTable *regions = EEWorld::DAT_00918300.GetMap()->mEffectRegions;
    S32 x = UMFloor(location.GetX());
    S32 y = UMFloor(location.GetY());

    x /= regions->mTilesPerRegion;
    y /= regions->mTilesPerRegion;
    if (x != mRegionX || y != mRegionY) {
        regions->Remove(this, mRegionX, mRegionY);
        mRegionX = x;
        mRegionY = y;
        regions->Add(this, mRegionX, mRegionY);
    }
}

void EEEffect::FUN_004f9927(const GETransformation &transformation)
{
    EEEffectsTable *regions = EEWorld::DAT_00918300.GetMap()->mEffectRegions;
    S32 x = UMFloor(transformation.GetX());
    S32 y = UMFloor(transformation.GetY());

    x /= regions->mTilesPerRegion;
    y /= regions->mTilesPerRegion;
    if (x != mRegionX || y != mRegionY) {
        regions->Remove(this, mRegionX, mRegionY);
        mRegionX = x;
        mRegionY = y;
        regions->Add(this, mRegionX, mRegionY);
    }
}

void EEEffect::FUN_004f9a02(EEUnit *unit, EEUnit *other)
{
    if (mUnit == unit && !mKeepsUnit) {
        mUnit->FUN_004fcad3();
        mUnit = other;
        mUnit->Reference();
    }
}

void EEEffect::FUN_004f9a27()
{
    FUN_004f8bfb();
    FUN_004f8c13();
}

void EEEffect::FUN_004f9a31()
{
    if (mEffect != NULL)
        mEffect->FUN_004d164b();
}

const U32 EEEffect::DAT_0082c15c = 0;

void FUN_0050fb71(const GE3DPoint &point, U32 fog, float &left)
{
    GERFogAttributes attributes;
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    if (fog == 1) {
        DAT_00919794->GetFogAttributes(attributes, screen);
        DAT_00919794->SetFog(0, screen);

        const GETransformation &camera = DAT_008d2768.GetCameraInverse();
        // the way in front of the camera
        KEPT distance = point.GetX() * camera.GetElement(1, 0) + point.GetY() * camera.GetElement(1, 1)
            + point.GetZ() * camera.GetElement(1, 2) + camera.GetElement(1, 3);

        if (distance <= attributes.mStart)
            left = 1.0f;
        else if (distance <= attributes.mEnd)
            left = 1.0f - (distance - attributes.mStart) * attributes.mInverseRange;
        else
            left = 0.0f;
    } else {
        left = 1.0f;
    }
}
