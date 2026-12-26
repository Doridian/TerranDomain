#include "EEROUnits.h"

#include "../lle/GELine.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERhombus.h"
#include "../lle/GETexture.h"
#include "../lle/GEWindow.h"
#include "EEGraphicObject.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"

// Those that are macros are immediates in the original's code or worked out by the compiler.
const U32 kUnitWaypoint = 260;                      // the index in dbobjects
#define kQuarterPi 0.7853982f
const float kDarkestBar = 0.9f;
const float kFogDepth = 500.0f;                     // of a unit's tint, which is made with fog
#define kLeastAlphaTestingRefValue 0.03f
const float kSolidOpacity = 0.6f;                   // from there on it hides what's behind
const float kTransparentLight = 0.59f;              // of what's transparent without modulated alpha
const float kBarBright = 0.75f;                     // so far a bar goes from its color to bright
const float kCircleMargin = 0.3f;
#define kBarWidth (1.0f / 1024.0f)                  // the bars' sizes, by the window's
#define kBarHeight (1.0f / 768.0f)

UString DAT_00912d20("player color");
GEColor DAT_00912d10(0.537f, 0.678f, 1.0f);
GEColor DAT_00912d00(0.0f, 1.0f, 0.0f);
GEColor DAT_00912cf0(1.0f, 0.75f, 0.5f);
GEColor DAT_00912ce0(1.0f, 0.56f, 0.25f);
GEColor DAT_00912cd0(1.0f, 0.375f, 0.0f);
GEColor DAT_00912cb8(0.0f, 1.0f, 0.0f);
GEColor DAT_00912ca8(1.0f, 0.0f, 0.0f);
GEColor DAT_00912c98(1.0f, 1.0f, 0.0f);
GEColor DAT_00912c88(kDarkestBar, kDarkestBar, kDarkestBar);
GEColor DAT_00912c78(0.0f, 0.0f, 0.7f);
GEColor DAT_00912c68(1.0f, 1.0f, 1.0f);

// up to which radius the first two circles are for
float DAT_008a8194[2] = { 0.75f, 1.5f };
U32 DAT_008a81ac = 24;                              // the bars' width in pixels,
float DAT_008a81b0 = 2.0f;                          // height
float DAT_008a81b4 = 5.0f;                          // and distance

GELine *EEROUnits::DAT_00912cc8;
GETexture *EEROUnits::DAT_00912cc4;
GETexture *EEROUnits::DAT_00912d30;
GETexture *EEROUnits::DAT_00912d34;
GETexture *EEROUnits::DAT_00912d38;
GEModel *EEROUnits::DAT_00912d3c;
GEModel *EEROUnits::DAT_00912d40;
GEModel *EEROUnits::DAT_00912d44[kCircleModelCount];
GETexture *EEROUnits::DAT_00912d50;
GETexture *EEROUnits::DAT_00912d54;
static GERhombus *sFGBar;
static GERhombus *sBGBar;

EEROUnits::EEROUnits()
{
}

EEROUnits::~EEROUnits()
{
}

void EEROUnits::FUN_00506fb9()
{
    FUN_00503b83();
}

void EEROUnits::FUN_005067d4()
{
}

void EEROUnits::FUN_00509d0b()
{
    U32 screen = DAT_00919428;

    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetZBuffer(kZBufferTest, screen);
    DAT_00919794->SetCulling(kCullNone);
    FUN_0050496b();
    DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    for (U32 i = 0; i < DAT_008d2cb8.mSelectedUnits.size(); i++) {
        RenderUnit *unit = DAT_008d2cb8.mSelectedUnits[i];

        if (unit->mUnknownec > 0.0f && (unit->mClass->mTerrain & kUnitInAir) != 0) {
            DAT_00912d44[0]->SetGraphicsPostModelTransform(unit->mTransform);
            DAT_00912d44[0]->SetGraphicsScale(unit->mUnknownec);
            DAT_00912d44[0]->PrepareTransforms();
            DAT_00919794->Draw(DAT_00912d44[0], screen, 1.0f, DAT_00919461);
        }
    }
}

void EEROUnits::FUN_00509e00()
{
    GETransformation transformation;
    RenderLists::UnitMap::iterator entry;
    U32 screen = DAT_00919428;

    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetCulling(kCullNone);
    FUN_0050496b();
    transformation.SetOrientationYPR(DAT_00912540.mCameraYaw, 0.0f, 0.0f);
    for (entry = DAT_008d2cb8.mUnits.begin(); entry != DAT_008d2cb8.mUnits.end(); ++entry) {
        RenderUnit *unit = (*entry).second;
        U32 vertex = 0;

        if (unit->mMorale > 0 && unit->mUnknownec > 0.0f) {
            U32 i;

            transformation.SetX(unit->mTransform.GetX());
            transformation.SetY(unit->mTransform.GetY());
            transformation.SetZ(unit->mTransform.GetZ());
            for (i = 1; i <= unit->mMorale; i++) {
                DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d00, vertex);
                vertex++;
                DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d00, vertex);
                vertex++;
                DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d00, vertex);
                vertex++;
            }
            for (; i < 8; i++) {
                DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d10, vertex);
                vertex++;
                DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d10, vertex);
                vertex++;
                DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d10, vertex);
                vertex++;
            }
            DAT_00912d40->SetGraphicsPostModelTransform(transformation);
            DAT_00912d40->SetGraphicsScale(unit->mUnknownec);
            DAT_00912d40->PrepareTransforms();
            DAT_00919794->Draw(DAT_00912d40, screen, 1.0f, DAT_00919461);
        }
    }
}

void EEROUnits::FUN_00509fdd(RenderUnit &unit, const GEColor &color, const GEColor &restColor, float share, S32 row)
{
    U32 screen = DAT_00919428;
    GERectangle rectangle;
    GERectangle otherRectangle;
    GE3DPoint point;
    GE3DPoint place;
    GE2DPoint corner;

    point.SetX(unit.mGraphic->mStatusBarPoint.GetX() * unit.mScale);
    point.SetY(unit.mGraphic->mStatusBarPoint.GetY() * unit.mScale);
    point.SetZ(unit.mGraphic->mStatusBarPoint.GetZ() * unit.mScale);
    unit.mTransform.Apply(point, place);
    FUN_0050dd81(place, corner);
    corner.SetX(corner.GetX() - (DAT_008a81ac >> 1));
    corner.SetY(corner.GetY() - row * DAT_008a81b4);
    corner.SetX(UMFloor(corner.GetX()));
    corner.SetY(UMFloor(corner.GetY()));
    if (share >= 1.0f) {
        rectangle.SetLeft(corner.GetX());
        rectangle.SetRight(corner.GetX() + DAT_008a81ac * kBarBright);
        rectangle.SetTop(corner.GetY());
        rectangle.SetBottom(corner.GetY() + DAT_008a81b0);
        sFGBar->SetRectangle(rectangle);
        sFGBar->SetColorPerVertex(color, DAT_00912c88, color, color);
        DAT_00919794->Draw(sFGBar, screen);
        otherRectangle.SetLeft(rectangle.GetRight());
        otherRectangle.SetRight(corner.GetX() + DAT_008a81ac);
        otherRectangle.SetBottom(rectangle.GetBottom());
        otherRectangle.SetTop(rectangle.GetTop());
        sBGBar->SetRectangle(otherRectangle);
        sBGBar->SetColorPerVertex(DAT_00912c88, color, color, color);
        DAT_00919794->Draw(sBGBar, screen);
    } else if (share != 0.0f) {
        rectangle.SetLeft(corner.GetX());
        rectangle.SetRight(corner.GetX() + DAT_008a81ac * kBarBright * share);
        rectangle.SetTop(corner.GetY());
        rectangle.SetBottom(corner.GetY() + DAT_008a81b0);
        if (rectangle.GetWidth() < 1.0f)
            rectangle.SetRight(rectangle.GetLeft() + 1.0f);
        sFGBar->SetRectangle(rectangle);
        sFGBar->SetColorPerVertex(color, DAT_00912c88, color, color);
        otherRectangle.SetLeft(rectangle.GetRight());
        otherRectangle.SetRight(corner.GetX() + DAT_008a81ac * share);
        otherRectangle.SetBottom(rectangle.GetBottom());
        otherRectangle.SetTop(rectangle.GetTop());
        if (otherRectangle.GetWidth() < 1.0f)
            otherRectangle.SetRight(otherRectangle.GetLeft() + 1.0f);
        sBGBar->SetRectangle(otherRectangle);
        sBGBar->SetColorPerVertex(DAT_00912c88, color, color, color);
        DAT_00919794->Draw(sBGBar, screen);
        DAT_00919794->Draw(sFGBar, screen);
        rectangle.SetLeft(otherRectangle.GetRight());
        rectangle.SetRight(rectangle.GetLeft() + (DAT_008a81ac - DAT_008a81ac * share) * kBarBright);
        rectangle.SetBottom(otherRectangle.GetBottom());
        rectangle.SetTop(otherRectangle.GetTop());
        if (rectangle.GetWidth() < 1.0f)
            rectangle.SetRight(rectangle.GetLeft() + 1.0f);
        sFGBar->SetRectangle(rectangle);
        sFGBar->SetColorPerVertex(restColor, DAT_00912c88, restColor, restColor);
        otherRectangle.SetLeft(rectangle.GetRight());
        otherRectangle.SetRight(corner.GetX() + DAT_008a81ac);
        otherRectangle.SetBottom(rectangle.GetBottom());
        otherRectangle.SetTop(rectangle.GetTop());
        sBGBar->SetRectangle(otherRectangle);
        sBGBar->SetColorPerVertex(DAT_00912c88, restColor, restColor, restColor);
        DAT_00919794->Draw(sBGBar, screen);
        DAT_00919794->Draw(sFGBar, screen);
    } else {
        rectangle.SetLeft(corner.GetX());
        rectangle.SetRight(corner.GetX() + DAT_008a81ac * kBarBright);
        rectangle.SetTop(corner.GetY());
        rectangle.SetBottom(corner.GetY() + DAT_008a81b0);
        sFGBar->SetRectangle(rectangle);
        sFGBar->SetColorPerVertex(restColor, DAT_00912c88, restColor, restColor);
        DAT_00919794->Draw(sFGBar, screen);
        otherRectangle.SetLeft(rectangle.GetRight());
        otherRectangle.SetRight(corner.GetX() + DAT_008a81ac);
        otherRectangle.SetBottom(rectangle.GetBottom());
        otherRectangle.SetTop(rectangle.GetTop());
        sBGBar->SetRectangle(otherRectangle);
        sBGBar->SetColorPerVertex(DAT_00912c88, restColor, restColor, restColor);
        DAT_00919794->Draw(sBGBar, screen);
    }
}

void EEROUnits::FUN_0050ac6d()
{
    RenderLists::UnitMap::iterator entry;
    U32 screen = DAT_00919428;

    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetCulling(kCullNone);
    FUN_0050496b();
    DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    for (U32 i = 0; i < DAT_008d2cb8.mSelectedUnits.size(); i++) {
        RenderUnit *unit = DAT_008d2cb8.mSelectedUnits[i];

        if (unit->mUnknownec > 0.0f && (unit->mClass->mTerrain & kUnitInAir) == 0) {
            S32 circle;

            for (circle = 0; circle < 2; circle++) {
                if (unit->mUnknownec <= DAT_008a8194[circle])
                    break;
            }
            DAT_00912d44[circle]->SetGraphicsPostModelTransform(unit->mTransform);
            float margin = kCircleMargin * unit->mUnknownec;

            DAT_00912d44[circle]->SetGraphicsScale(margin + unit->mUnknownec);
            DAT_00912d44[circle]->PrepareTransforms();
            DAT_00919794->Draw(DAT_00912d44[circle], screen, 1.0f, DAT_00919461);
        }
    }
    if (EEWorld::DAT_00918300.mUnknownb9c) {
        for (entry = DAT_008d2cb8.mUnits.begin(); entry != DAT_008d2cb8.mUnits.end(); ++entry) {
            RenderUnit *unit = (*entry).second;

            if (unit->mType != kClassAmbient && unit->mType != kClassResource && unit->mAnimation != 5
                && unit->mAnimation != 4) {
                float radius = unit->mClass->mInnerCollisionSphere;

                if (radius > 0.0f) {
                    DAT_00912d44[0]->SetGraphicsPostModelTransform(unit->mTransform);
                    DAT_00912d44[0]->SetGraphicsScale(radius);
                    DAT_00912d44[0]->PrepareTransforms();
                    DAT_00919794->Draw(DAT_00912d44[0], screen, 1.0f, DAT_00919461);
                }
            }
        }
    }
}

void EEROUnits::FUN_0050ae59(GETransformation &transformation, RenderSimpleObject &object)
{
    U32 screen = DAT_00919428;
    GEModel *model = object.mGraphic->mModels[object.mAnimation];
    GETexture *texture = object.mGraphic->mTextures[object.mAnimation];

    if (object.mScale > 0.0f) {
        if (object.mGraphic->mField_2a0 <= object.mOpacity)
            DAT_00919794->SetAlphaTestingRefValue(object.mGraphic->mField_2a0, screen);
        else
            DAT_00919794->SetAlphaTestingRefValue(kLeastAlphaTestingRefValue, screen);
        if (object.mOpacity > kSolidOpacity)
            DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        else
            DAT_00919794->SetZBuffer(kZBufferTest, screen);
        model->SetOpacity(object.mOpacity);
        model->SetTexture(texture, screen);
        model->SetGraphicsCurrentFrame(object.mFrame);
        model->SetGraphicsNextFrame(object.mNextFrame);
        model->SetFractionalFramePosition(object.mFrameFraction);
        model->SetGraphicsScale(object.mScale);
        transformation.SetPosition(object.mPosition);
        model->SetGraphicsPostModelTransform(transformation);
        model->PrepareTransforms();
        DAT_00919794->Draw(model, screen, object.mGraphic->mField_2b4, DAT_00919461);
    }
}

void EEROUnits::FUN_0050af9b(RenderSimpleObject &object)
{
    U32 screen = DAT_00919428;
    GERectangle rectangle;
    GERectangle otherRectangle;
    GE3DPoint point;
    GE2DPoint corner;
    U32 sourceBlend;
    U32 destinationBlend;

    DAT_00919794->GetBlending(sourceBlend, destinationBlend, screen);
    DAT_00919794->SetBlending(kBlendOne, kBlendZero, screen);
    sFGBar->SetColor(DAT_00912cb8);
    sBGBar->SetColor(DAT_00912ca8);
    point.SetX(object.mGraphic->mStatusBarPoint.GetX() * object.mScale);
    point.SetY(object.mGraphic->mStatusBarPoint.GetY() * object.mScale);
    point.SetZ(object.mGraphic->mStatusBarPoint.GetZ() * object.mScale);
    // its position isn't added: the bar of all of them is at the same place
    FUN_0050dd81(point, corner);
    corner.SetX(corner.GetX() - (DAT_008a81ac >> 1));
    corner.SetY(corner.GetY() - DAT_008a81b4);
    if (object.mHealth >= 1.0f) {
        rectangle.SetLeft(corner.GetX());
        rectangle.SetRight(corner.GetX() + DAT_008a81ac);
        rectangle.SetTop(corner.GetY());
        rectangle.SetBottom(corner.GetY() + DAT_008a81b0);
        sFGBar->SetRectangle(rectangle);
        DAT_00919794->Draw(sFGBar, screen);
    } else if (object.mHealth != 0.0f) {
        rectangle.SetLeft(corner.GetX());
        rectangle.SetRight(corner.GetX() + DAT_008a81ac * object.mHealth);
        rectangle.SetTop(corner.GetY());
        rectangle.SetBottom(corner.GetY() + DAT_008a81b0);
        sFGBar->SetRectangle(rectangle);
        DAT_00919794->Draw(sFGBar, screen);
        otherRectangle.SetLeft(rectangle.GetRight());
        otherRectangle.SetRight(rectangle.GetLeft() + DAT_008a81ac - (U32)URound(DAT_008a81ac * object.mHealth));
        otherRectangle.SetBottom(rectangle.GetBottom());
        otherRectangle.SetTop(rectangle.GetTop());
        sBGBar->SetRectangle(otherRectangle);
        DAT_00919794->Draw(sBGBar, screen);
    } else {
        otherRectangle.SetLeft(corner.GetX());
        otherRectangle.SetRight(corner.GetX() + DAT_008a81ac);
        otherRectangle.SetTop(corner.GetY());
        otherRectangle.SetBottom(corner.GetY() + DAT_008a81b0);
        sBGBar->SetRectangle(otherRectangle);
        DAT_00919794->Draw(sBGBar, screen);
    }
    DAT_00919794->SetBlending(sourceBlend, destinationBlend, screen);
}

void EEROUnits::FUN_0050b235(RenderLists::SimpleMap &objects)
{
    GETransformation transformation;
    RenderLists::SimpleMap::iterator entry;
    U32 screen = DAT_00919428;
    bool canModulateAlpha = DAT_00919794->GetCanModulateTextureAlpha(screen);

    FUN_00504a81();
    transformation.SetOrientationYPR(DAT_00912540.mCameraYaw - kQuarterPi, 0.0f, 0.0f);
    for (entry = objects.begin(); entry != objects.end(); ++entry) {
        RenderSimpleObject *object = (*entry).second;

        if (!object->mUnknown38)
            FUN_00504c8b();
        else
            FUN_00504d17();
        if (canModulateAlpha) {
            DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        } else if (object->mOpacity < 1.0f) {
            DAT_00919794->SetAmbientIntensity(kTransparentLight * object->mOpacity, screen);
            DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
        }
        FUN_0050ae59(transformation, *object);
    }
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
}

void EEROUnits::FUN_0050b348()
{
    GETransformation transformation;
    U32 screen = DAT_00919428;

    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    DAT_00919794->SetCulling(kCullNone);
    FUN_0050496b();
    for (U32 i = 0; i < DAT_008d2cb8.mSelectedSimpleObjects.size(); i++) {
        RenderSimpleObject *object = DAT_008d2cb8.mSelectedSimpleObjects[i];

        transformation.SetPosition(object->mPosition.GetX(), object->mPosition.GetY(), object->mPosition.GetZ());
        if (object->mUnknown14 > 0.0f) {
            DAT_00912d44[0]->SetGraphicsPostModelTransform(transformation);
            DAT_00912d44[0]->SetGraphicsScale(object->mUnknown14);
            DAT_00912d44[0]->PrepareTransforms();
        }
        DAT_00919794->Draw(DAT_00912d44[0], screen, 1.0f, DAT_00919461);
    }
}

S32 EEROUnits::FUN_0050b41f(RenderUnit &unit)
{
    U32 i = 0;
    U32 rows = 0;

    if (unit.mPower >= 0.0f) {
        rows = 1;
        FUN_00509fdd(unit, DAT_00912c78, DAT_00912c68, unit.mPower, 0);
    }
    for (; i < unit.mHealth.size(); i++) {
        FUN_00509fdd(unit, DAT_00912cb8, DAT_00912ca8, unit.mHealth[i], rows);
        rows++;
    }
    return (S32)(rows * 5.0f);
}

void EEROUnits::FUN_0050b4ac(RenderUnit &unit)
{
    GETransformation turn;
    GETransformation place;
    U32 screen = DAT_00919428;
    GEModel *model = unit.mGraphic->mModels[unit.mAnimation];
    GETexture *texture = unit.mGraphic->mTextures[unit.mAnimation];
    U32 turretCount = unit.mTurretAngles.size();
    U32 orbitalCount = unit.mOrbitalAngles.size();
    U32 wheelCount = unit.mWheelAngles.size();
    U32 i;

    if (unit.mGraphic->mField_6c && unit.mScale > 0.0f) {
        if (unit.mGraphic->mField_2a0 <= unit.mOpacity)
            DAT_00919794->SetAlphaTestingRefValue(unit.mGraphic->mField_2a0, screen);
        else
            DAT_00919794->SetAlphaTestingRefValue(kLeastAlphaTestingRefValue, screen);
        if (unit.mOpacity > kSolidOpacity)
            DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        else
            DAT_00919794->SetZBuffer(kZBufferTest, screen);
        unit.mGraphic->FUN_004d33c5(unit.mPlayerColor, unit.mAnimation);
        model->SetOpacity(unit.mOpacity);
        model->SetTexture(texture, screen);
        for (i = 1; i < model->GetMaterialCount(); i++) {
            if (texture != NULL) {
                GEMaterial *material = model->GetMaterial(i);

                if (material->GetTextureIndex() < texture->GetFrameCount())
                    material->SetTexture(texture->GetFrameTexture(material->GetTextureIndex()), screen);
                else
                    material->SetTexture(texture->GetFrameTexture(0), screen);
            }
        }
        for (i = 0; i < turretCount; i++) {
            turn.SetOrientationYPR(unit.mTurretAngles[i], 0.0f, 0.0f);
            unit.mTurretModels[i]->SetGraphicsPreModelTransform(turn);
        }
        for (i = 0; i < orbitalCount; i++) {
            turn.SetOrientationYPR(unit.mOrbitalAngles[i], 0.0f, 0.0f);
            unit.mOrbitalModels[i]->SetGraphicsPreModelTransform(turn);
        }
        for (i = 0; i < wheelCount; i++) {
            turn.SetOrientationYPR(0.0f, unit.mWheelAngles[i], 0.0f);
            unit.mWheelModels[i]->SetGraphicsPreModelTransform(turn);
        }
        if (unit.mIsGate) {
            GEModel *gate = model->GetSubModel(0);
            float opening;

            place = gate->GetGraphicsPostModelTransform();
            opening = -1.0f;
            place.SetPosition(GE3DPoint(gate->GetInternalTransform(0).GetX() * unit.mGateOpening * opening,
                                        gate->GetInternalTransform(0).GetY() * unit.mGateOpening * opening,
                                        gate->GetInternalTransform(0).GetZ() * unit.mGateOpening * opening));
            gate->SetGraphicsPostModelTransform(place);
        }
        model->SetGraphicsCurrentFrame(unit.mFrame);
        model->SetGraphicsNextFrame(unit.mNextFrame);
        model->SetGraphicsScale(unit.mScale);
        model->SetGraphicsPostModelTransform(unit.mTransform);
        model->SetFractionalFramePosition(DAT_0091944f ? unit.mFrameFraction : 0.0f);
        model->PrepareTransforms();
        if (unit.mIndex == kUnitWaypoint)
            model->GetMaterial(0)->SetColor(unit.mTint);
        if (DAT_00919418 == 0)
            DAT_00919794->Draw(model, screen, unit.mGraphic->mField_2b4, DAT_00919461);
        else if (DAT_00919418 == 1)
            DAT_00919794->Draw(model, screen, unit.mGraphic->mField_2b4 * 0.5f, DAT_00919461);
        else
            DAT_00919794->Draw(model, screen, 1.0f, DAT_00919461);
        if (unit.mBuildingSite != NULL && unit.mBuildingSite->mField_6c && unit.mBuildingSite->mModel != NULL) {
            GEModel *site = unit.mBuildingSite->mModel;

            site->GetMaterial(0)->SetTexture(unit.mBuildingSite->mTexture, screen);
            unit.mBuildingSite->FUN_004d33c5(unit.mPlayerColor, 0);
            place.SetX(unit.mTransform.GetX());
            place.SetY(unit.mTransform.GetY());
            place.SetZ(unit.mTransform.GetZ());
            site->SetGraphicsPostModelTransform(place);
            site->SetGraphicsScale(unit.mScale);
            site->PrepareTransforms();
            DAT_00919794->Draw(site, screen, unit.mGraphic->mField_2b4, DAT_00919461);
        }
    }
}

void EEROUnits::FUN_0050b9a4(RenderLists::UnitMap &units)
{
    U32 screen = DAT_00919428;
    RenderLists::UnitMap::iterator entry;
    GERFogAttributes fogAttributes;
    U32 fog = 0;
    bool canModulateAlpha = DAT_00919794->GetCanModulateTextureAlpha(screen);

    FUN_00504ba4();
    DAT_00919794->SetCulling(kCullClockwise);
    DAT_00919794->GetLighting(screen);
    for (entry = units.begin(); entry != units.end(); ++entry) {
        RenderUnit *unit = (*entry).second;

        // the tint is fog of its color, and how much is by where it starts
        if (unit->mHasTint) {
            GE3DPoint center;
            GE3DPoint seen;

            fog = DAT_00919794->GetFog(screen);
            DAT_00919794->GetFogAttributes(fogAttributes, screen);
            unit->mTransform.Apply(unit->mGraphic->mModels[unit->mAnimation]->GetCenterPoint(), center);
            DAT_008d2768.GetCameraInverse().Apply(center, seen);

            float start = seen.GetY() - kFogDepth * unit->mTintShare;
            float end = start + kFogDepth;

            DAT_00919794->SetFog(1, screen);
            DAT_00919794->SetFogColor(unit->mTint, screen);
            DAT_00919794->SetFogRange(start, end, screen);
        }
        if (!unit->mIsRemembered)
            FUN_00504c8b();
        else
            FUN_00504d17();
        if (canModulateAlpha) {
            DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        } else if (unit->mOpacity == 1.0f) {
            DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
        } else {
            DAT_00919794->SetAmbientIntensity(kTransparentLight * unit->mOpacity, screen);
            DAT_00919794->SetBlending(kBlendOne, kBlendOne, screen);
        }
        FUN_0050b4ac(*unit);
        if (unit->mHasTint) {
            DAT_00919794->SetFog(fog, screen);
            DAT_00919794->SetFogType(fogAttributes.mType, screen);
            DAT_00919794->SetFogColor(fogAttributes.mColor, screen);
            DAT_00919794->SetFogRange(fogAttributes.mStart, fogAttributes.mEnd, screen);
        }
    }
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
}

void EEROUnits::FUN_0050bc0b()
{
    U32 width = DAT_009197a4->GetWidth();
    U32 height = DAT_009197a4->GetHeight();
    float barWidth;
    float scale;
    U32 count;
    U32 i;

    DAT_00919794->SetBlending(kBlendOne, kBlendZero, DAT_00919428);
    DAT_00919794->SetCulling(kCullNone);
    FUN_0050496b();
    barWidth = width * kBarWidth;
    DAT_008a81ac = EE_MAX(24, UMFloor(barWidth * 24.0f));
    scale = height * kBarHeight;
    DAT_008a81b0 = EE_MAX(2.0f, scale * 2.0f);
    DAT_008a81b4 = EE_MAX(5.0f, scale * 5.0f);
    count = DAT_008d2cb8.mSelectedUnits.size();
    for (i = 0; i < count; i++)
        FUN_0050b41f(*DAT_008d2cb8.mSelectedUnits[i]);
    count = DAT_008d2cb8.mSelectedSimpleObjects.size();
    for (i = 0; i < count; i++)
        FUN_0050af9b(*DAT_008d2cb8.mSelectedSimpleObjects[i]);
    if (DAT_008d2cb8.mUnitUnderMouse != NULL)
        FUN_0050b41f(*DAT_008d2cb8.mUnitUnderMouse);
    if (DAT_008d2cb8.mSimpleUnderMouse != NULL)
        FUN_0050af9b(*DAT_008d2cb8.mSimpleUnderMouse);
}

void EEROUnits::FUN_00508390()
{
    RenderPlacedBuilding building;
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(DAT_00919428);
    S32 buildingCount = DAT_008d2cb8.mPlacedBuildings.size();
    U32 screen = DAT_00919428;

    FUN_005047b2();
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        // the circles, before all that has a depth
        DAT_008d2768.SetDepthRange(0.0f, 0.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLess, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, DAT_00919428);
        FUN_0050b348();
        FUN_0050ac6d();
        FUN_00509e00();
        DAT_008d2768.SetDepthRange(0.0f, 1.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    }
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, DAT_00919428);
    FUN_005047b2();
    FUN_0050b235(DAT_008d2cb8.mSimpleObjects);
    FUN_0050b9a4(DAT_008d2cb8.mUnits);
    FUN_0050b9a4(DAT_008d2cb8.mTransparentUnits);
    FUN_0050b235(DAT_008d2cb8.mTransparentSimpleObjects);
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    for (S32 i = 0; i < buildingCount; i++) {
        building = DAT_008d2cb8.mPlacedBuildings[i];
        FUN_0050a4a1(building);
    }
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, DAT_00919428);
        FUN_00509d0b();
        DAT_008d2768.SetDepthRange(0.0f, 0.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLess, screen);
        FUN_0050bc0b();
        DAT_008d2768.SetDepthRange(0.0f, 1.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    }
    DAT_00919794->SetCulling(kCullNone);
    for (list = DAT_008d2c78[kEffectsWithUnits].begin(); list != DAT_008d2c78[kEffectsWithUnits].end(); ++list) {
        EEEffect::FUN_004f842f((*list).first);
        for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
            (*effect)->Slot14();
        EEEffect::FUN_004f9716();
        EEEffect::FUN_004f8c2b();
    }
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, DAT_00919428);
}

void EEROUnits::FUN_0050dc3a()
{
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;

    if (!EEWorld::DAT_00918300.mUnknownba0)
        FUN_0050bd9d(DAT_008d2cb8.mUnitEntries, DAT_008d2cb8.mUnitCount);
    for (list = DAT_008d2c78[kEffectsAfterUnits].begin(); list != DAT_008d2c78[kEffectsAfterUnits].end(); ++list) {
        for (effect = (*list).second.begin(); effect != (*list).second.end(); ++effect)
            (*effect)->Slot0c();
    }
}

void EEROUnits::FUN_0050dcc0()
{
    delete sBGBar;
    delete sFGBar;
    delete[] DAT_00912cc8;
    DAT_00912d50->Dereference();
    DAT_00912cc4->Dereference();
    DAT_00912d54->Dereference();
    DAT_00912d30->Dereference();
    DAT_00912d30 = NULL;
    DAT_00912d34->Dereference();
    DAT_00912d34 = NULL;
    DAT_00912d38->Dereference();
    DAT_00912d38 = NULL;
    DAT_00912d40->Dereference();
    for (S32 i = 0; i < (S32)kCircleModelCount; i++)
        DAT_00912d44[i]->Dereference();
    if (DAT_00912d3c != NULL)
        DAT_00912d3c->Dereference();
}

void EEROUnits::FUN_0050dd81(const GE3DPoint &point, GE2DPoint &result)
{
    GE3DPoint seen;
    GE3DPoint normalized;
    float w;

    DAT_008d2768.GetCameraInverse().Apply(point, seen);
    if (!DAT_00919461)
        DAT_008d2768.NormalizePerspectiveCameraPoint(seen, normalized, w);
    else
        DAT_008d2768.NormalizeOrthographicCameraPoint(seen, normalized, w);
    if (w < 0.0f)
        w = -w;
    if (w != 0.0f)
        w = 1.0f / w;
    else
        w = 1.0f;
    result.SetX((DAT_008d2768.GetHalfWidth() * normalized.GetX()) * w
                + (DAT_008d2768.GetXCenter() - DAT_008d2768.GetViewRectangle().GetLeft()));
    result.SetY((DAT_008d2768.GetYCenter() - DAT_008d2768.GetViewRectangle().GetTop())
                - normalized.GetY() * DAT_008d2768.GetHalfWidth() * w);
}
