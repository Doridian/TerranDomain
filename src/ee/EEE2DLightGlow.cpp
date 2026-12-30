#include <stdio.h>

#include "EEE2DLightGlow.h"

#include "../lle/FSFile.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEPolygonArray.h"
#include "../lle/GEVertexArray.h"
#include "../lle/UShutdown.h"
#include "../lle/GERasterizer.h"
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

UString EEE2DLightGlow::DAT_008d2168("EEE2DLightGlow-Data");
GEModel *EEE2DLightGlow::DAT_008d2178;

EEE2DLightGlow::EEE2DLightGlow(EEUnit *unit, EEGraphicEffect *effect, bool keepsUnit)
    : EEEffect2D(unit, effect, DAT_008d2668, kEffectLightGlow, keepsUnit)
{
    mTime = 0.0f;
    mGraphic = NULL;
    mLights = NULL;
    mLightCount = 0;
    mIsOutOfView = false;
}

EEE2DLightGlow::EEE2DLightGlow() : EEEffect2D(DAT_008d2668, kEffectLightGlow, false)
{
    mGraphic = NULL;
    mLights = NULL;
    if (DAT_008d2178 == NULL)
        FUN_004dadad();
}

EEE2DLightGlow::~EEE2DLightGlow()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    delete[] mLights;
    mLights = NULL;
}

void EEE2DLightGlow::FUN_004dadad()
{
    GEColor white(1.0f, 1.0f, 1.0f);
    GETextureCoordinate coordinate0(0.0f, 0.0f);
    GETextureCoordinate coordinate1(1.0f, 0.0f);
    GETextureCoordinate coordinate2(0.0f, 1.0f);
    GETextureCoordinate coordinate3(1.0f, 1.0f);
    GEVector normal(0.0f, -1.0f, 0.0f);

    DAT_008d2178 = gModelManager->CreateModel(4, 8, 1, 0, 1, 0, "light glow", kVertexArrayColored);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(-0.5f, 0.0f, 0.5f), 0);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(0.5f, 0.0f, 0.5f), 1);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(-0.5f, 0.0f, -0.5f), 2);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(0.5f, 0.0f, -0.5f), 3);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(-0.25f, 0.0f, 0.25f), 4);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(0.25f, 0.0f, 0.25f), 5);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(-0.25f, 0.0f, -0.25f), 6);
    DAT_008d2178->GetVertexArray(0)->SetPoint(GE3DPoint(0.25f, 0.0f, -0.25f), 7);
    for (U32 i = 0; i < 8; i++) {
        DAT_008d2178->GetVertexArray(0)->SetNormal(normal, i);
        DAT_008d2178->GetVertexArray(0)->SetColor(white, i);
        DAT_008d2178->GetVertexArray(0)->SetOpacity(1.0f, i);
    }
    DAT_008d2178->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    DAT_008d2178->GetMaterial(0)->SetPolygonRangeLength(4, 0);
    DAT_008d2178->GetMaterial(0)->SetVertexStartingIndex(0);
    DAT_008d2178->GetMaterial(0)->SetVertexRangeLength(8);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex3(0, 2);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex1(1, 2);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex2(1, 1);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex3(1, 3);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex1(2, 4);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex2(2, 5);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex3(2, 6);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex1(3, 6);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex2(3, 5);
    DAT_008d2178->GetPolygonArray(0)->SetVertexIndex3(3, 7);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 0);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 1);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 2);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate3, 3);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 4);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 5);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 6);
    DAT_008d2178->GetVertexArray(0)->SetTextureCoordinate(coordinate3, 7);
    DAT_008d2178->ComputeBoundingVolumes();
    URegisterShutdown(FUN_004db772);
}

S32 EEE2DLightGlow::FUN_004b8b21()
{
    return 9;
}

S32 EEE2DLightGlow::FUN_004f8512(List *lists)
{
    S32 result = EEEffect2D::FUN_004f8512(lists);

    if (result == keseOK) {
        if (mIsOutOfView)
            result = FUN_004b8b21();
        if (result == keseOK) {
            mAge = mTime / mEffect->GetField_84();
            if (mAge > 1.0f)
                mAge = 1.0f;
            for (U32 i = 0; i < mLightCount; i++) {
                if (mLights[i].mIsOn) {
                    mLights[i].mIsDrawnOn = true;
                    mLights[i].mDrawnLocation = mLights[i].mLocation;
                } else {
                    mLights[i].mIsDrawnOn = false;
                }
            }

            GETexture *texture = mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID);

            lists[kEffectsWithWater][texture].push_back(this);
        }
    }
    return result;
}

S32 EEE2DLightGlow::Slot30()
{
    UString name;
    UString part;
    EEUnit *unit = mUnit;
    GE3DPoint location;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    ModelPoints_00570597 *points;

    mGraphic = FUN_004f8ca7();

    S32 result = mGraphic->FUN_004d29bc();

    if (DAT_008d2178 == NULL)
        FUN_004dadad();
    if (complexUnit != NULL) {
        points = unit->FUN_006178fb()->FUN_004d291f(complexUnit->GetAnimation(), kEffectLightGlow);

        const GEPhysicalModel &model = complexUnit->mModel;

        location.SetX(model.GetLocation().GetX());
        location.SetY(model.GetLocation().GetY());
        location.SetZ(model.GetLocation().GetZ());
    } else {
        points = unit->FUN_006178fb()->FUN_004d291f(0, kEffectLightGlow);
        location.SetX(unit->mClass->mField_194 * 0.5f + unit->GetTileX());
        location.SetY(unit->mClass->mField_194 * 0.5f + unit->GetTileY());
        location.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(location.GetX(), location.GetY()));
    }
    if (points != NULL && points->GetCount() != 0) {
        mLightCount = points->GetCount();
        mLights = new Light_004db743[mLightCount];
        for (U32 i = 0; i < points->GetCount(); i++) {
            float red;
            float green;
            float blue;
            U32 point = points->GetPoint(i)->mPoint;

            name = points->GetPoint(i)->mModel->GetTagPointName(point);

            U32 start = name.Find("_") + 1;
            U32 end = name.Find("_", start);

            if (start > 0 && end < name.GetLength()) {
                part.Copy(name, start, end - start + 1);
                sscanf(part, "%f", &red);
            } else {
                red = 1.0f;
            }

            start = end + 1;
            end = name.Find("_", start);
            if (end < name.GetLength()) {
                part.Copy(name, start, end - start + 1);
                sscanf(part, "%f", &green);
            } else {
                green = 1.0f;
            }

            start = end + 1;
            end = name.Find("_", start);
            if (end < name.GetLength()) {
                part.Copy(name, start, end - start + 1);
                sscanf(part, "%f", &blue);
            } else {
                blue = 1.0f;
            }

            start = end + 1;
            end = name.Find("_", start);
            if (end < name.GetLength()) {
                part.Copy(name, start, end - start + 1);
                sscanf(part, "%d", &mLights[i].mTimeOn);
            } else {
                mLights[i].mTimeOn = 500;
            }

            start = end + 1;
            end = name.Find("_", start);
            if (end < name.GetLength()) {
                part.Copy(name, start, end - start + 1);
                sscanf(part, "%d", &mLights[i].mPeriod);
            } else {
                mLights[i].mPeriod = mLights[i].mTimeOn;
            }

            start = end + 1;
            if (start < name.GetLength()) {
                part.Copy(name, start, name.GetLength() - start);
                sscanf(part, "%d", &mLights[i].mDelay);
            } else {
                mLights[i].mDelay = 0;
            }
            mLights[i].mColor.SetRed(red * (float)(1.0f / 255.0f));
            mLights[i].mColor.SetGreen(green * (float)(1.0f / 255.0f));
            mLights[i].mColor.SetBlue(blue * (float)(1.0f / 255.0f));
        }
    } else {
        mLightCount = 1;
        mLights = new Light_004db743[1];
        mLights[0].mTimeOn = 500;
        mLights[0].mPeriod = 500;
        mLights[0].mDelay = 0;
    }
    FUN_004d8e4f(location);
    SetRadius(mEffect->GetField_7c());
    return result;
}

void EEE2DLightGlow::FUN_004db772(bool)
{
    if (DAT_008d2178 != NULL) {
        DAT_008d2178->Dereference();
        DAT_008d2178 = NULL;
    }
}

S32 EEE2DLightGlow::Slot18()
{
    for (U32 i = 0; i < mLightCount; i++) {
        if (mLights[i].mIsDrawnOn)
            FUN_004f8e65(mLights[i].mDrawnLocation, mLights[i].mColor, 0.0f, mEffect->GetField_7c(), 1.0f, 1.0f,
                         mEffect->GetAlphaReference());
    }
    return keseOK;
}

S32 EEE2DLightGlow::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f8d38(major, minor, file);
    return file->Read(mTime);
}

S32 EEE2DLightGlow::FUN_004f9733()
{
    S32 result = EEEffect::FUN_004f9733();

    if (result == keseOK)
        result = Slot30();
    return result;
}

S32 EEE2DLightGlow::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    EEEffect2D::FUN_004f97bc(major, minor, file);
    return file->Write(mTime);
}

S32 EEE2DLightGlow::Slot4c()
{
    S32 result = keseOK;
    GETerrainMesh &mesh = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh();
    U32 left;
    U32 bottom;
    U32 width;
    U32 height;

    mesh.GetTerrainVisibleBottomLeftIndices(left, bottom);
    mesh.GetTerrainVisibleTileDimensions(width, height);

    S32 firstY = bottom - 2;
    S32 lastX = width + left + 2;
    S32 firstX = left - 2;
    S32 lastY = height + bottom + 2;

    if (mUnit->mHitPoints == 0) {
        result = kEffectIsOver;
    } else {
        bool isVisible = false;

        if (mesh.GetNumVisibleTileRows() != 0) {
            S32 y = mUnit->GetTileY();
            S32 x = mUnit->GetTileX();

            if (x >= firstX && x <= lastX && y >= firstY && y <= lastY)
                isVisible = true;
        }
        if (isVisible) {
            mIsOutOfView = false;
            FUN_004db8e7();
        } else {
            mIsOutOfView = true;
        }
    }
    return result;
}

S32 EEE2DLightGlow::FUN_004db8e7()
{
    S32 result = keseOK;
    EEUnit *unit = mUnit;
    GE3DPoint location;
    GETransformation transformation(false);
    bool isLit = true;
    ModelPoints_00570597 *points;
    float scale;
    U32 frame;

    if (unit->mHitPoints == 0) {
        result = kEffectIsOver;
    } else {
        EEComplexUnit *complexUnit = unit->GetComplexUnit();

        if (complexUnit != NULL) {
            if (complexUnit->IsHidden() && EEWorld::DAT_00918300.GetOwnPlayer() != complexUnit->GetPlayer())
                isLit = false;
            if (complexUnit->mClass->Slot54() && !complexUnit->GetUnknown340())
                isLit = false;
            points = unit->FUN_006178fb()->FUN_004d291f(complexUnit->GetAnimation(), kEffectLightGlow);
            scale = complexUnit->mModel.GetScale();
            frame = complexUnit->mModel.GetFrame();
            transformation = complexUnit->mModel.GetLocation();
            location.SetX(transformation.GetX());
            location.SetY(transformation.GetY());
            location.SetZ(transformation.GetZ());
        } else {
            EEUnitClassUpgrade *upgrade = unit->mUpgrade;

            points = unit->FUN_006178fb()->FUN_004d291f(0, kEffectLightGlow);
            scale = upgrade->mField_e8;
            frame = 0;
            location.SetX(unit->mClass->mField_194 * 0.5f + unit->GetTileX());
            location.SetY(unit->mClass->mField_194 * 0.5f + unit->GetTileY());
            location.SetZ(EEWorld::DAT_00918300.GetMap()->GetMeshZ(location.GetX(), location.GetY()));
            transformation.MakeIdentity();
        }
        transformation.SetPosition(location);
        FUN_004d8e4f(location);
        mTime += gPhysicsThread->GetTickTime();
        if (points != NULL)
            points->FUN_004daa16(transformation, scale);
        for (U32 i = 0; i < mLightCount; i++) {
            if (isLit && mLights[i].mDelay <= mTime) {
                if (((U32)mTime - mLights[i].mDelay) % mLights[i].mPeriod > mLights[i].mTimeOn) {
                    mLights[i].mIsOn = false;
                } else {
                    mLights[i].mIsOn = true;
                    if (points != NULL)
                        points->GetConstPoint(i)->FUN_004d4ec4(frame, transformation, mLights[i].mLocation);
                    else
                        mLights[i].mLocation = location;
                }
            } else {
                mLights[i].mIsOn = false;
            }
        }
    }
    return result;
}
