#include "EEE3DEarthquake.h"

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
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEOrbital.h"
#include "EEPhysics.h"
#include "EERenderObject.h"
#include "EESoundObject.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"

UString EEE3DEarthquake::DAT_008d23f8("EEE3DEarthquake-Data");

EEE3DEarthquake::EEE3DEarthquake(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect)
    : EEEffect3D(NULL, effect, kEffectEarthquake, false)
{
    GETransformation transformation(false);
    GEVector direction(to.GetX() - from.GetX(), to.GetY() - from.GetY(), 0.0f);

    mGraphic = NULL;
    mOpen = 0.0f;

#ifdef PORT
    KEPT length = direction.GetMagnitude();
    mLength = length;
    mSpeed = length / (U32)mEffect->GetField_8c();
#else
    mLength = direction.GetMagnitude();
    mSpeed = mLength / (U32)mEffect->GetField_8c();
#endif
    mRowCount = (U32)URoundUp(mLength);
    mCloses = false;
    mOpens = true;
    direction.Normalize();

    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());

    transformation.SetX(from.GetX());
    transformation.SetY(from.GetY());
    transformation.SetZ(0.0f);
    transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    transformation.SetElement(3, 0, 0.0f);
    transformation.SetElement(3, 1, 0.0f);
    transformation.SetElement(3, 2, 0.0f);
    transformation.SetElement(3, 3, 1.0f);
    SetTransformation(transformation);
    SetRadius(mLength);
}

EEE3DEarthquake::EEE3DEarthquake() : EEEffect3D(kEffectEarthquake)
{
}

EEE3DEarthquake::~EEE3DEarthquake()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
#ifdef PORT                                     // a saved game that breaks off
    if (mModel != NULL)
#endif
    mModel->Dereference();
}

S32 EEE3DEarthquake::FUN_004e4089()
{
    GETransformation transformation(mTransformation);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint point;
    U32 vertexCount = (mRowCount + 1) * 5;
    GE3DPoint ground;
    float along = 0.0f;

    {
        UString name("earthquake model");

        mModel = gModelManager->CreateModel(mRowCount * 8, vertexCount, 1, 0, 1, 0, name, kVertexArrayColored);
    }
    mModel->Reference();
    mModel->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    mModel->GetMaterial(0)->SetPolygonRangeLength(mRowCount * 8, 0);
    mModel->GetMaterial(0)->SetVertexStartingIndex(0);
    mModel->GetMaterial(0)->SetVertexRangeLength(vertexCount);
    point.SetX(-2.0f);
    transformation.Apply(point, ground);
    map->FUN_004c0201(ground, ground);
    point.SetZ(ground.GetZ());
    mModel->GetVertexArray(0)->SetPoint(point, 0);
    point.SetX(-1.0f);
    transformation.Apply(point, ground);
    map->FUN_004c0201(ground, ground);
    point.SetZ(ground.GetZ());
    mModel->GetVertexArray(0)->SetPoint(point, 1);
    point.SetX(0.0f);
    transformation.Apply(point, ground);
    map->FUN_004c0201(ground, ground);
    point.SetZ(ground.GetZ());
    mModel->GetVertexArray(0)->SetPoint(point, 2);
    point.SetX(1.0f);
    transformation.Apply(point, ground);
    map->FUN_004c0201(ground, ground);
    point.SetZ(ground.GetZ());
    mModel->GetVertexArray(0)->SetPoint(point, 3);
    point.SetX(2.0f);
    transformation.Apply(point, ground);
    map->FUN_004c0201(ground, ground);
    point.SetZ(ground.GetZ());
    mModel->GetVertexArray(0)->SetPoint(point, 4);

    {
        GETextureCoordinate coordinate;

        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate, 0);
        coordinate.SetU(0.25f);
        coordinate.SetV(0.0f);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate, 1);
        coordinate.SetU(0.5f);
        coordinate.SetV(0.0f);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate, 2);
        coordinate.SetU(0.75f);
        coordinate.SetV(0.0f);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate, 3);
        coordinate.SetU(1.0f);
        coordinate.SetV(0.0f);
        mModel->GetVertexArray(0)->SetTextureCoordinate(coordinate, 4);
    }
    point.SetX(0.0f);
    point.SetY(0.0f);
    point.SetZ(0.0f);
    for (U32 i = 5; i < vertexCount; i++)
        mModel->GetVertexArray(0)->SetPoint(point, i);


    for (U32 j = 0, row = 5; j < mRowCount; j++, row += 5) {
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8, row);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8, row - 5);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8, row + 1);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 1, row + 1);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 1, row - 5);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 1, row - 4);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 2, row + 1);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 2, row - 4);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 2, row + 2);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 3, row + 2);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 3, row - 4);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 3, row - 3);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 4, row + 2);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 4, row - 3);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 4, row + 3);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 5, row + 3);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 5, row - 3);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 5, row - 2);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 6, row + 3);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 6, row - 2);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 6, row + 4);
        mModel->GetPolygonArray(0)->SetVertexIndex1(j * 8 + 7, row + 4);
        mModel->GetPolygonArray(0)->SetVertexIndex2(j * 8 + 7, row - 2);
        mModel->GetPolygonArray(0)->SetVertexIndex3(j * 8 + 7, row - 1);
        mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.0f, along), row);
        mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.25f, along), row + 1);
        mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.5f, along), row + 2);
        mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.75f, along), row + 3);
        mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(1.0f, along), row + 4);
        along += 0.25f;
    }
    mModel->ComputeModelNormals();
    mModel->ComputeBoundingVolumes();
    mModel->SetGraphicsPostModelTransform(mTransformation);
    mModel->PrepareTransforms();
    mModel->GetMaterial(0)->SetTexture(mGraphic->mTextures[0], DAT_00918ea8.mValues.mScreenID);
    return keseOK;
}

S32 EEE3DEarthquake::FUN_004f8512(List *lists)
{
    GETransformation transformation(mTransformation);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint point;
    float along = 0.25f;
    GE3DPoint ground;
    float distance = 1.0f;
    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {

        for (U32 i = 0; i < mRowCount; i++) {
        U32 row = (i + 1) * 5;
            KEPT y;
            float v;

            if (mOpen < distance) {
                y = mOpen;
                v = (1.0f - (distance - mOpen)) * 0.25f + along - 0.25f;
            } else {
                y = distance;
                v = along;
            }
            point.SetY(y);
            point.SetX(-2.0f);
            point.SetZ(0.0f);
            transformation.Apply(point, ground);
            map->FUN_004c0201(ground, ground);
            point.SetZ(ground.GetZ() + 0.01f);
            mModel->GetVertexArray(0)->SetPoint(point, row);
            point.SetX(-1.0f);
            point.SetZ(0.0f);
            transformation.Apply(point, ground);
            map->FUN_004c0201(ground, ground);
            point.SetZ(ground.GetZ() + 0.01f);
            mModel->GetVertexArray(0)->SetPoint(point, row + 1);
            point.SetX(0.0f);
            point.SetZ(0.0f);
            transformation.Apply(point, ground);
            map->FUN_004c0201(ground, ground);
            point.SetZ(ground.GetZ() + 0.01f);
            mModel->GetVertexArray(0)->SetPoint(point, row + 2);
            point.SetX(1.0f);
            point.SetZ(0.0f);
            transformation.Apply(point, ground);
            map->FUN_004c0201(ground, ground);
            point.SetZ(ground.GetZ() + 0.01f);
            mModel->GetVertexArray(0)->SetPoint(point, row + 3);
            point.SetX(2.0f);
            point.SetZ(0.0f);
            transformation.Apply(point, ground);
            map->FUN_004c0201(ground, ground);
            point.SetZ(ground.GetZ() + 0.01f);
            mModel->GetVertexArray(0)->SetPoint(point, row + 4);
            mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.0f, v), row);
            mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.25f, v), row + 1);
            mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.5f, v), row + 2);
            mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.75f, v), row + 3);
            mModel->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(1.0f, v), row + 4);
            distance += 1.0f;
            along += 0.25f;
        }
        mModel->ComputeModelNormals();
        mModel->ComputeBoundingVolumes();

        GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

        lists[kEffectsWithShadows][texture].push_back(this);
    }
    return result;
}

S32 EEE3DEarthquake::Slot30()
{
    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (result == keseOK)
        result = FUN_004e4089();
    return result;
}

S32 EEE3DEarthquake::Slot08()
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    if (mEffect->mGraphic != NULL)
        DAT_00919794->SetAlphaTestingRefValue(mEffect->mGraphic->mField_2a0, screen);
    else
        DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    EERenderObject::FUN_005049d6();

    bool isOrthographic = DAT_00918ea8.mValues.mUnknown5b5;

    return DAT_00919794->Draw(mModel, screen, 1.0f, isOrthographic);
}

S32 EEE3DEarthquake::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    mGraphic->FUN_004d29bc();

    S32 result = file->Read(mOpen);

    if (result == keseOK) {
        result = file->Read(mLength);
        if (result == keseOK) {
            result = file->Read(mRowCount);
            if (result == keseOK) {
                result = file->Read(mTimeLeft);
                if (result == keseOK) {
                    result = file->Read(mOpens);
                    if (result == keseOK)
                        result = file->Read(mCloses);
                }
            }
        }
    }
    mSpeed = mLength / (U32)mEffect->GetField_8c();
    return result;
}

S32 EEE3DEarthquake::FUN_004f9733()
{
    S32 result = EEEffect::FUN_004f9733();

    if (result == keseOK)
        result = FUN_004e4089();
    return result;
}

S32 EEE3DEarthquake::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect3D::FUN_004f97bc(major, minor, file);

    S32 result = file->Write(mOpen);

    if (result == keseOK) {
        result = file->Write(mLength);
        if (result == keseOK) {
            result = file->Write(mRowCount);
            if (result == keseOK) {
                result = file->Write(mTimeLeft);
                if (result == keseOK) {
                    result = file->Write(mOpens);
                    if (result == keseOK)
                        result = file->Write(mCloses);
                }
            }
        }
    }
    return result;
}

S32 EEE3DEarthquake::Slot4c()
{
    S32 result = keseOK;

    if (mOpens) {
        KEPT open = gPhysicsThread->GetTickTime() * mSpeed + mOpen;
        mOpen = open;
        if (open > mLength) {
            mOpens = false;
            mTimeLeft = 15000.0f;
        }
    } else if (mCloses) {
        KEPT open = mOpen - gPhysicsThread->GetTickTime() * mSpeed;
        mOpen = open;
        if (open < 0.0f)
            result = kEffectIsOver;
    } else {
        KEPT left = mTimeLeft - gPhysicsThread->GetTickTime();
        mTimeLeft = left;
        if (left < 0.0f)
            mCloses = true;
    }
    return result;
}
