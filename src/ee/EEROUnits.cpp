#include "EEROUnits.h"

#include "../common/Edition.h"
#include "../lle/GELine.h"
#include "../lle/GEMaterial.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERhombus.h"
#include "../lle/GEText.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEWindow.h"
#include "Class_0052aa81.h"
#include "EEGraphicObject.h"
#include "EEROUserInterface.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"
#ifdef PORT
#include "../common/Look.h"
#endif

S32 DAT_00912d60;

#define EE_FILE "C:\\sssi development\\Empire Earth\\Graphics Thread\\EEROUnits.cpp"

// Those that are macros are immediates in the original's code or worked out by the compiler.
const U32 kUnitWaypoint = 260;                      // the index in dbobjects
#define kQuarterPi 0.7853982f
const float kFogDepth = 500.0f;                     // of a unit's tint, which is made with fog
#define kLeastAlphaTestingRefValue 0.03f
const float kSolidOpacity = 0.6f;                   // from there on it hides what's behind
const float kTransparentLight = 0.59f;              // of what's transparent without modulated alpha
const float kBarBright = 0.75f;                     // so far a bar goes from its color to bright
const float kCircleMargin = 0.3f;
const float kInterfaceSide = 0.1806640625f;          // shares of the window that the interface takes,
const float kInterfaceTop = 0.7135416865348816f;    // and where it begins
const float kPlacedTintShare = 0.6f;
const U32 kGridLineCount = 64;                      // that are drawn at once
#define kPi 3.1415927f
#define kTwoPi 6.2831855f
#define kBarWidth (1.0f / 1024.0f)                  // the bars' sizes, by the window's
#define kBarHeight (float)(1.0f / 768.0f)

UString DAT_00912d20("player color");
GEColor DAT_00912d10(0.537f, 0.678f, 1.0f);
GEColor DAT_00912d00(0.0f, 1.0f, 0.0f);
GEColor DAT_00912cf0(1.0f, 0.75f, 0.5f);
GEColor DAT_00912ce0(1.0f, 0.56f, 0.25f);
GEColor DAT_00912cd0(1.0f, 0.375f, 0.0f);
GEColor DAT_00912cb8(0.0f, 1.0f, 0.0f);
GEColor DAT_00912ca8(1.0f, 0.0f, 0.0f);
GEColor DAT_00912c98(1.0f, 1.0f, 0.0f);
GEColor DAT_00912c88(0.9f, 0.9f, 0.9f);
GEColor DAT_00912c78(0.0f, 0.0f, 0.7f);
GEColor DAT_00912c68(1.0f, 1.0f, 1.0f);

// up to which radius the first two circles are for
float DAT_008a8194[2] = { 0.75f, 1.5f };
float DAT_008a81a0[kCircleModelCount] = { 0.08f, 0.05f, 0.025f };   // how thick they are drawn, of their diameter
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
    U32 screen = DAT_00918ea8.mValues.mScreenID;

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
            DAT_00919794->Draw(DAT_00912d44[0], screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
        }
    }
}

void EEROUnits::FUN_00509e00()
{
    GETransformation transformation;
    RenderLists::UnitMap::iterator entry;
    U32 screen = DAT_00918ea8.mValues.mScreenID;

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
            DAT_00919794->Draw(DAT_00912d40, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
        }
    }
}

void EEROUnits::FUN_00509fdd(RenderUnit &unit, const GEColor &color, const GEColor &restColor, float share, S32 row)
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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

void EEROUnits::FUN_0050a4a1(RenderPlacedBuilding &building)
{
    GETextureCoordinate end;
    GETextureCoordinate start;
    GE3DPoint place;
    GE2DPoint corner;
    GERFogAttributes fogAttributes;
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    S32 size = building.mSize;
    S32 tileX = building.mTileX;
    U32 lineCount = 0;
    S32 tileY = building.mTileY;
    bool isEdgeAlongX[kPlacedTiles][kPlacedTiles];  // of what can't be built on
    bool isEdgeAlongY[kPlacedTiles][kPlacedTiles];
    S32 row;
    S32 column;
    float x;
    float y;

    memset(isEdgeAlongX, 0, sizeof(isEdgeAlongX));
    memset(isEdgeAlongY, 0, sizeof(isEdgeAlongY));
    building.mOpacity = 1.0f;
    if (building.mScale != 0.0f) {
        DAT_00919794->SetShadingColorSource(kShadingColorMaterial, DAT_00918ea8.mValues.mScreenID);
        FUN_00504ba4();
        if (building.mCanBeThere) {
            FUN_0050b4ac(building);
        } else {
            // red by fog, as a unit's tint is made
            GE3DPoint seen;
            GE3DPoint center;
            U32 fog = DAT_00919794->GetFog(screen);

            DAT_00919794->GetFogAttributes(fogAttributes, screen);
            building.mTransform.Apply(building.mGraphic->mModels[building.mAnimation]->GetCenterPoint(), center);
            DAT_008d2768.GetCameraInverse().Apply(center, seen);

            KEPT fogStart = seen.GetY() - kFogDepth * kPlacedTintShare;
            float fogEnd = fogStart + kFogDepth;

            DAT_00919794->SetFog(1, screen);
            DAT_00919794->SetFogColor(GEColor(1.0f, 0.0f, 0.0f), screen);
            DAT_00919794->SetFogRange(fogStart, fogEnd, screen);
            FUN_0050b4ac(building);
            DAT_00919794->SetFog(fog, screen);
            DAT_00919794->SetFogType(fogAttributes.mType, screen);
            DAT_00919794->SetFogColor(fogAttributes.mColor, screen);
            DAT_00919794->SetFogRange(fogAttributes.mStart, fogAttributes.mEnd, screen);
        }
    }
    if (building.mClass->Slot54()) {
        FUN_0050496b();
        FUN_0050486a();
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, DAT_00918ea8.mValues.mScreenID);
        DAT_008d2768.SetDepthRange(0.0f, 0.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLess, screen);

        KEPT half;

        if (size % 2 == 0)
            half = size * 0.5f;
        else
            half = (size - 1) * 0.5f;

        float left = tileX - half;
        float top = tileY - half;

        // the dots move with the waves
        start.SetU(DAT_008d2b90);
        end.SetU(DAT_008d2b90 + 3.0f);
        for (row = 0; row <= size; row++) {
            for (column = 0; column <= size; column++) {
                if ((row == 0 || row == size) && column != size) {
                    DAT_00912cc8[lineCount].SetTextureCoordinates(start, end);
                    DAT_00912cc8[lineCount].SetColor(DAT_00912cb8);
                    x = column + left;
                    place.SetX(x);
                    y = row + top;
                    place.SetY(y);
                    place.SetZ(building.mHeights[column][row]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetStartPoint(corner);
                    place.SetX(x + 1.0f);
                    place.SetY(y);
                    place.SetZ(building.mHeights[column + 1][row]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetEndPoint(corner);
                    lineCount++;
                    if (lineCount == kGridLineCount) {
                        DAT_00919794->Draw(DAT_00912cc8, lineCount, screen);
                        lineCount = 0;
                    }
                }
                if ((column == 0 || column == size) && row != size) {
                    DAT_00912cc8[lineCount].SetTextureCoordinates(start, end);
                    DAT_00912cc8[lineCount].SetColor(DAT_00912cb8);
                    x = column + left;
                    place.SetX(x);
                    y = row + top;
                    place.SetY(y);
                    place.SetZ(building.mHeights[column][row]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetStartPoint(corner);
                    place.SetX(x);
                    place.SetY(y + 1.0f);
                    place.SetZ(building.mHeights[column][row + 1]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetEndPoint(corner);
                    lineCount++;
                    if (lineCount == kGridLineCount) {
                        DAT_00919794->Draw(DAT_00912cc8, lineCount, screen);
                        lineCount = 0;
                    }
                }
            }
        }
        for (row = 0; row < size; row++) {
            for (column = 0; column < size; column++) {
                if (!building.mIsFree[column][row]) {
                    isEdgeAlongX[column][row] ^= 1;
                    isEdgeAlongX[column][row + 1] ^= 1;
                    isEdgeAlongY[column][row] ^= 1;
                    isEdgeAlongY[column + 1][row] ^= 1;
                }
            }
        }
        for (row = 0; row <= size; row++) {
            for (column = 0; column <= size; column++) {
                if (isEdgeAlongX[column][row] && column != size) {
                    DAT_00912cc8[lineCount].SetTextureCoordinates(start, end);
                    DAT_00912cc8[lineCount].SetColor(DAT_00912ca8);
                    x = column + left;
                    place.SetX(x);
                    y = row + top;
                    place.SetY(y);
                    place.SetZ(building.mHeights[column][row]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetStartPoint(corner);
                    place.SetX(x + 1.0f);
                    place.SetY(y);
                    place.SetZ(building.mHeights[column + 1][row]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetEndPoint(corner);
                    lineCount++;
                    if (lineCount == kGridLineCount) {
                        DAT_00919794->Draw(DAT_00912cc8, lineCount, screen);
                        lineCount = 0;
                    }
                }
                if (isEdgeAlongY[column][row] && row != size) {
                    DAT_00912cc8[lineCount].SetTextureCoordinates(start, end);
                    DAT_00912cc8[lineCount].SetColor(DAT_00912ca8);
                    x = column + left;
                    place.SetX(x);
                    y = row + top;
                    place.SetY(y);
                    place.SetZ(building.mHeights[column][row]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetStartPoint(corner);
                    place.SetX(x);
                    place.SetY(y + 1.0f);
                    place.SetZ(building.mHeights[column][row + 1]);
                    FUN_0050dd81(place, corner);
                    DAT_00912cc8[lineCount].SetEndPoint(corner);
                    lineCount++;
                    if (lineCount == kGridLineCount) {
                        DAT_00919794->Draw(DAT_00912cc8, lineCount, screen);
                        lineCount = 0;
                    }
                }
            }
        }
        if (lineCount > 0)
            DAT_00919794->Draw(DAT_00912cc8, lineCount, screen);
        DAT_008d2768.SetDepthRange(0.0f, 1.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    }
}

void EEROUnits::FUN_0050ac6d()
{
    RenderLists::UnitMap::iterator entry;
    U32 screen = DAT_00918ea8.mValues.mScreenID;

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
            KEPT margin = kCircleMargin * unit->mUnknownec;

            DAT_00912d44[circle]->SetGraphicsScale(margin + unit->mUnknownec);
            DAT_00912d44[circle]->PrepareTransforms();
            DAT_00919794->Draw(DAT_00912d44[circle], screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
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
                    DAT_00919794->Draw(DAT_00912d44[0], screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
                }
            }
        }
    }
}

void EEROUnits::FUN_0050ae59(GETransformation &transformation, RenderSimpleObject &object)
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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
        DAT_00919794->Draw(model, screen, object.mGraphic->mField_2b4, DAT_00918ea8.mValues.mUnknown5b5);
    }
}

void EEROUnits::FUN_0050af9b(RenderSimpleObject &object)
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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
#ifdef PORT
    point.SetX(point.GetX() + object.mPosition.GetX());
    point.SetY(point.GetY() + object.mPosition.GetY());
    point.SetZ(point.GetZ() + object.mPosition.GetZ());
#endif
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
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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
    U32 screen = DAT_00918ea8.mValues.mScreenID;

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
        DAT_00919794->Draw(DAT_00912d44[0], screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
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
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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
            KEPT opening;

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
        model->SetFractionalFramePosition(DAT_00918ea8.mValues.mAnimationSmoothing ? unit.mFrameFraction : 0.0f);
        model->PrepareTransforms();
        if (unit.mIndex == kUnitWaypoint)
            model->GetMaterial(0)->SetColor(unit.mTint);
        if (DAT_00918ea8.mValues.mModelDetail == 0)
            DAT_00919794->Draw(model, screen, unit.mGraphic->mField_2b4, DAT_00918ea8.mValues.mUnknown5b5);
        else if (DAT_00918ea8.mValues.mModelDetail == 1)
            DAT_00919794->Draw(model, screen, unit.mGraphic->mField_2b4 * 0.5f, DAT_00918ea8.mValues.mUnknown5b5);
        else
            DAT_00919794->Draw(model, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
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
#ifdef PORT
            if (IsConquest())
                site->SetOpacity(unit.mIndex == 826 && !unit.mIsBegun ? 1.0f : unit.mOpacity);
#endif
            DAT_00919794->Draw(site, screen, unit.mGraphic->mField_2b4, DAT_00918ea8.mValues.mUnknown5b5);
        }
    }
}

void EEROUnits::FUN_0050b9a4(RenderLists::UnitMap &units)
{
    U32 screen = DAT_00918ea8.mValues.mScreenID;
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

            KEPT start = seen.GetY() - kFogDepth * unit->mTintShare;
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
#ifdef PORT
    U32 width = LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight());
    U32 height = DAT_009197a4->GetHeight();
    KEPT barWidth;
#else
    U32 width = DAT_009197a4->GetWidth();
    U32 height = DAT_009197a4->GetHeight();
    KEPT barWidth;
#endif
    float scale;
    U32 count;
    U32 i;

    DAT_00919794->SetBlending(kBlendOne, kBlendZero, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetCulling(kCullNone);
    FUN_0050496b();
    barWidth = width * kBarWidth;
    DAT_008a81ac = EE_MAX(24, UMFloor(barWidth * 24.0f));
    scale = height * kBarHeight;
    DAT_008a81b0 = EE_MAX(2.0f, scale * 2.0f);
    DAT_008a81b4 = EE_MAX(5.0f, scale * 5.0f);
#ifdef PORT
    for (i = 0; i < DAT_008d2cb8.mOthersWithBars.size(); i++)
        FUN_0050b41f(*DAT_008d2cb8.mOthersWithBars[i]);
#endif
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

#ifdef PORT
static const float kShadowDistance = 90.0f;
static bool sHasShadows;                // in this frame

bool EEROUnits::HasShadows() { return sHasShadows; }

void EEROUnits::DrawShadows()
{
    float direction[3] = { DAT_008d2a70.GetX(), DAT_008d2a70.GetY(), DAT_008d2a70.GetZ() };
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    sHasShadows = gLook.mHasShadows && gLook.mBeginShadows != NULL && DAT_00918ea8.mValues.mDisplayShadows
                  && !DAT_00918ea8.mValues.mUnknown5b5 && !DAT_009128c9 && gLook.mBeginShadows(direction, kShadowDistance);
    if (!sHasShadows)
        return;

    U32 alphaTesting = DAT_00919794->GetAlphaTesting(screen);
    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(screen);
    EEROUnits units;

    DAT_00919794->SetAlphaTesting(1, screen);
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, screen);
    units.FUN_0050b235(DAT_008d2cb8.mSimpleObjects);
    units.FUN_0050b9a4(DAT_008d2cb8.mUnits);
    gLook.mEndShadows();
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, screen);
    DAT_00919794->SetAlphaTesting(alphaTesting, screen);
}

void EEROUnits::UseShadows(bool isOn)
{
    // what is lit already is left with the light that comes from everywhere
    KEPT ambient = DAT_00912540.mTerrainAmbientIntensity;
    KEPT sun = DAT_00912540.mTerrainSunIntensity * UMAbs(DAT_008d2a70.GetZ());

    if (sHasShadows)
        gLook.mUseShadows(isOn, ambient + sun > 0.0f ? ambient / (ambient + sun) : 1.0f);
}
#endif

void EEROUnits::FUN_00508390()
{
    RenderPlacedBuilding building;
    EEEffect::List::iterator list;
    std::deque<EEEffect *>::iterator effect;
    float alphaTestingRefValue = DAT_00919794->GetAlphaTestingRefValue(DAT_00918ea8.mValues.mScreenID);
    S32 buildingCount = DAT_008d2cb8.mPlacedBuildings.size();
    U32 screen = DAT_00918ea8.mValues.mScreenID;

    FUN_005047b2();
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        // the circles, before all that has a depth
        DAT_008d2768.SetDepthRange(0.0f, 0.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLess, screen);
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, DAT_00918ea8.mValues.mScreenID);
        FUN_0050b348();
        FUN_0050ac6d();
        FUN_00509e00();
        DAT_008d2768.SetDepthRange(0.0f, 1.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(kZBufferWrite | kZBufferTest, screen);
        DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    }
    DAT_00919794->SetShadingColorSource(kShadingColorMaterial, DAT_00918ea8.mValues.mScreenID);
    FUN_005047b2();
#ifdef PORT
    UseShadows(true);
#endif
    FUN_0050b235(DAT_008d2cb8.mSimpleObjects);
    FUN_0050b9a4(DAT_008d2cb8.mUnits);
    FUN_0050b9a4(DAT_008d2cb8.mTransparentUnits);
    FUN_0050b235(DAT_008d2cb8.mTransparentSimpleObjects);
#ifdef PORT
    UseShadows(false);
#endif
    DAT_00919794->SetBlending(kBlendSourceAlpha, kBlendInverseSourceAlpha, screen);
    for (S32 i = 0; i < buildingCount; i++) {
        building = DAT_008d2cb8.mPlacedBuildings[i];
        FUN_0050a4a1(building);
    }
    if (!EEWorld::DAT_00918300.mUnknownba0) {
        DAT_00919794->SetShadingColorSource(kShadingColorVertex, DAT_00918ea8.mValues.mScreenID);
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
    DAT_00919794->SetAlphaTestingRefValue(alphaTestingRefValue, DAT_00918ea8.mValues.mScreenID);
}

void EEROUnits::FUN_0050bd9d(RenderUnit *units, U32 count)
{
    GE2DPoint corner;
    GE3DPoint place;
    GERectangle view;                               // above the interface
    GERectangle between;                            // and between its left and right parts
    GEText text(gFontTahoma9);
    GE3DPoint point;
    UWideString name;
    U32 width = DAT_009197a4->GetWidth();
    U32 height = DAT_009197a4->GetHeight();
    float right = width;
    KEPT side = width * kInterfaceSide;
    float bottom = height * kInterfaceTop;

    view = DAT_008d2768.GetViewRectangle();
    if (!DAT_0091986c) {
        between = view;
        between.SetTop(bottom);
        if (EEROUserInterface::DAT_00912ff0)
            between.SetLeft(side);
        between.SetRight(right - side);
        view.SetBottom(bottom);
    }
    text.SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    text.SetIsTransparent(true);
    text.SetAlignment(kTextCentered);
    if (width >= 1600)
        text.SetFont(gFontTahoma16);
    else if (width >= 1280)
        text.SetFont(gFontTahoma12);
    for (U32 i = 0; i < count; i++) {
        if (units[i].mState != 0) {
            name = units[i].mName;
            if (name != "" && name[0] == ' ') {
                text.SetText(name);
                place.SetX(units[i].mTransform.GetX());
                place.SetY(units[i].mTransform.GetY());
                place.SetZ(units[i].mTransform.GetZ());
                FUN_0050dd81(place, corner);
                text.SetLocation(corner);
                if (!DAT_0091986c) {
                    KEPT height = text.GetTextExtent().GetHeight();

                    if (corner.GetY() + height < bottom) {
                        gUIManager->mUnknown12c->DrawClippedText(view, &text, NULL);
                    } else if (corner.GetY() - height > bottom) {
                        gUIManager->mUnknown12c->DrawClippedText(between, &text, NULL);
                    } else {
                        gUIManager->mUnknown12c->DrawClippedText(view, &text, NULL);
                        gUIManager->mUnknown12c->DrawClippedText(between, &text, NULL);
                    }
                } else {
                    gUIManager->mUnknown130->DrawClippedText(view, &text, NULL);
                }
            } else if (DAT_009128a4 == &units[i]) {
                sprintf(name, "%s", (const char *)DAT_00912890);
                text.SetText(name);
                place.SetX(units[i].mGraphic->mStatusBarPoint.GetX() * units[i].mScale);
                place.SetY(units[i].mGraphic->mStatusBarPoint.GetY() * units[i].mScale);
                place.SetZ(units[i].mGraphic->mStatusBarPoint.GetZ() * units[i].mScale);
                units[i].mTransform.Apply(place, point);
                FUN_0050dd81(point, corner);
                // over its bars
                corner.SetY(corner.GetY() - units[i].mHealth.size() * 5.0f - 10.0f);
                text.SetLocation(corner);
                text.SetFgColor(units[i].mPlayerColor);
                if (!DAT_0091986c) {
                    KEPT height = text.GetTextExtent().GetHeight();

                    if (corner.GetY() + height < bottom) {
                        gUIManager->mUnknown12c->DrawClippedText(view, &text, NULL);
                    } else if (corner.GetY() - height > bottom) {
                        gUIManager->mUnknown12c->DrawClippedText(between, &text, NULL);
                    } else {
                        gUIManager->mUnknown12c->DrawClippedText(view, &text, NULL);
                        gUIManager->mUnknown12c->DrawClippedText(between, &text, NULL);
                    }
                } else {
                    gUIManager->mUnknown130->DrawClippedText(view, &text, NULL);
                }
            }
        }
    }
}

void EEROUnits::FUN_0050c1a2()
{
    GETransformation transformation;
    GETextureDescription description;

    description.mMipLevelsToDrop = 0;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mPixelDepth = 16;
    description.mVolatility = 1;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    GE3DPoint point;
    GE3DPoint turned;
    GE3DPoint outer;
    GE3DPoint inner;
    GETextureCoordinate start;
    GETextureCoordinate end(3.0f, 0.0f);
    UString name;
    U32 sides;
    U32 vertex;
    S32 i;
    U32 j;

    sBGBar = new GERhombus;
    sFGBar = new GERhombus;
    ES_VERIFY_AT(EE_FILE, 1782, sBGBar != NULL);
    ES_VERIFY_AT(EE_FILE, 1783, sFGBar != NULL);
    description.mPixelDepth = 16;
    description.mHasAlpha = false;
    description.mCreateMIPMaps = false;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    name = "textures\\DottedLine";
    DAT_00912cc4 = gTextureManager->LoadTexture(name, description);
    DAT_00912cc4->Reference();
    DAT_00912cc4->SetStageAlphaMode(kStageModulate, kAllStages);
    DAT_00912cc4->SetStageColorMode(kStageModulate, kAllStages);
    DAT_00912cc4->SetStageMinFilterMode(kFilterPoint, kAllStages);
    DAT_00912cc4->SetStageMagFilterMode(kFilterPoint, kAllStages);
    DAT_00912cc4->SetStageMipFilterMode(kFilterPoint, kAllStages);
    DAT_00912cc4->SetStageMipMapBias(0.0f, kAllStages);
    DAT_00912cc4->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    description.mPixelDepth = 16;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    name = "textures\\UnitCommandConfirmation";
    DAT_00912d30 = gTextureManager->LoadTexture(name, description);
    DAT_00912d30->Reference();
    DAT_00912d30->SetStageAlphaMode(kStageModulate, kAllStages);
    DAT_00912d30->SetStageColorMode(kStageModulate, kAllStages);
    DAT_00912d30->SetStageMinFilterMode(kFilterLinear, kAllStages);
    DAT_00912d30->SetStageMagFilterMode(kFilterLinear, kAllStages);
    DAT_00912d30->SetStageMipFilterMode(kFilterLinear, kAllStages);
    DAT_00912d30->SetStageMipMapBias(-1.0f, kAllStages);
    DAT_00912d30->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    name = "textures\\PathCommandConfirmation";
    DAT_00912d34 = gTextureManager->LoadTexture(name, description);
    DAT_00912d34->Reference();
    DAT_00912d34->SetStageAlphaMode(kStageModulate, kAllStages);
    DAT_00912d34->SetStageColorMode(kStageModulate, kAllStages);
    DAT_00912d34->SetStageMinFilterMode(kFilterLinear, kAllStages);
    DAT_00912d34->SetStageMagFilterMode(kFilterLinear, kAllStages);
    DAT_00912d34->SetStageMipFilterMode(kFilterLinear, kAllStages);
    DAT_00912d34->SetStageMipMapBias(-1.0f, kAllStages);
    DAT_00912d34->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    name = "textures\\ClickCommandConfirmation";
    DAT_00912d38 = gTextureManager->LoadTexture(name, description);
    DAT_00912d38->Reference();
    DAT_00912d38->SetStageAlphaMode(kStageModulate, kAllStages);
    DAT_00912d38->SetStageColorMode(kStageModulate, kAllStages);
    DAT_00912d38->SetStageMinFilterMode(kFilterLinear, kAllStages);
    DAT_00912d38->SetStageMagFilterMode(kFilterLinear, kAllStages);
    DAT_00912d38->SetStageMipFilterMode(kFilterLinear, kAllStages);
    DAT_00912d38->SetStageMipMapBias(-1.0f, kAllStages);
    DAT_00912d38->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    DAT_00912cc8 = new GELine[kGridLineCount];
    for (i = 0; i < (S32)kGridLineCount; i++) {
        DAT_00912cc8[i].SetColor(DAT_00912cb8);
        DAT_00912cc8[i].SetTexture(DAT_00912cc4, DAT_00918ea8.mValues.mScreenID);
        DAT_00912cc8[i].SetTextureCoordinates(start, end);
    }
    name = "textures\\UnitSelection";
    DAT_00912d50 = gTextureManager->LoadTexture(name, description);
    DAT_00912d50->Reference();
    DAT_00912d50->SetStageAlphaMode(kStageModulate, kAllStages);
    DAT_00912d50->SetStageColorMode(kStageModulate, kAllStages);
    DAT_00912d50->SetStageMinFilterMode(kFilterLinear, kAllStages);
    DAT_00912d50->SetStageMagFilterMode(kFilterLinear, kAllStages);
    DAT_00912d50->SetStageMipFilterMode(kFilterLinear, kAllStages);
    DAT_00912d50->SetStageMipMapBias(-1.0f, kAllStages);
    DAT_00912d50->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    name = "textures\\UnitAreaEffectCircle";
    DAT_00912d54 = gTextureManager->LoadTexture(name, description);
    DAT_00912d54->Reference();
    DAT_00912d54->SetStageAlphaMode(kStageModulate, kAllStages);
    DAT_00912d54->SetStageColorMode(kStageModulate, kAllStages);
    DAT_00912d54->SetStageMinFilterMode(kFilterLinear, kAllStages);
    DAT_00912d54->SetStageMagFilterMode(kFilterLinear, kAllStages);
    DAT_00912d54->SetStageMipFilterMode(kFilterLinear, kAllStages);
    DAT_00912d54->SetStageMipMapBias(-1.0f, kAllStages);
    DAT_00912d54->SetStageTextureAddressingMode(kAddressingWrap, kAllStages);
    // the ring of morale: seven triangles around the middle, and one of three
    {
        UString modelName("area effect");

        DAT_00912d40 = gModelManager->CreateModel(10, 26, 1, 0, 1, 0, modelName, kVertexArrayColored);
    }
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 0);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 3);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 6);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 9);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 12);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 15);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 18);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 25);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 22);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.0f, 0.0f, 0.0f), 23);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.5f, 0.0f, 0.0f), 19);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(0.5f, 0.0f, 0.0f), 24);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(-0.5f, 0.0f, 0.0f), 17);
    DAT_00912d40->GetVertexArray(0)->SetPoint(GE3DPoint(-0.5f, 0.0f, 0.0f), 21);
    point.SetX(0.5f);
    point.SetY(0.0f);
    point.SetZ(0.0f);
    transformation.Revolve(-kPi / 7.0f, 0.0f, 0.0f);
    transformation.Apply(point, turned);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 13);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 20);
    transformation.Revolve(-kPi / 7.0f, 0.0f, 0.0f);
    transformation.Apply(point, turned);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 7);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 14);
    transformation.Revolve(-kPi / 7.0f, 0.0f, 0.0f);
    transformation.Apply(point, turned);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 1);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 8);
    transformation.Revolve(-kPi / 7.0f, 0.0f, 0.0f);
    transformation.Apply(point, turned);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 2);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 4);
    transformation.Revolve(-kPi / 7.0f, 0.0f, 0.0f);
    transformation.Apply(point, turned);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 5);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 10);
    transformation.Revolve(-kPi / 7.0f, 0.0f, 0.0f);
    transformation.Apply(point, turned);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 11);
    DAT_00912d40->GetVertexArray(0)->SetPoint(turned, 16);
    for (j = 0; j < 26; j++) {
        DAT_00912d40->GetVertexArray(0)->GetPoint(point, j);
        DAT_00912d40->GetVertexArray(0)->SetTextureCoordinate(
            GETextureCoordinate(point.GetX() + 0.5f, -(point.GetY() - 0.5f)), j);
    }
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(0, 2);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(1, 3);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(1, 4);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(1, 5);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(2, 6);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(2, 7);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(2, 8);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(3, 9);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(3, 10);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(3, 11);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(4, 12);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(4, 13);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(4, 14);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(5, 15);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(5, 16);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(5, 17);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(6, 18);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(6, 19);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(6, 20);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(7, 21);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(7, 22);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(7, 25);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(8, 25);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(8, 22);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(8, 23);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex1(9, 25);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex2(9, 23);
    DAT_00912d40->GetPolygonArray(0)->SetVertexIndex3(9, 24);
    for (j = 0; j < 26; j++) {
        DAT_00912d40->GetVertexArray(0)->SetColor(DAT_00912d10, j);
        DAT_00912d40->GetVertexArray(0)->SetOpacity(1.0f, j);
    }
    DAT_00912d40->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    DAT_00912d40->GetMaterial(0)->SetPolygonRangeLength(10, 0);
    DAT_00912d40->GetMaterial(0)->SetVertexStartingIndex(0);
    DAT_00912d40->GetMaterial(0)->SetVertexRangeLength(26);
    DAT_00912d40->GetMaterial(0)->SetTexture(DAT_00912d54, DAT_00918ea8.mValues.mScreenID);
    DAT_00912d40->ComputeModelNormals();
    DAT_00912d40->ComputeBoundingVolumes();
    if (DAT_00918ea8.mValues.mModelDetail == 0)
        sides = 6;
    else
        sides = DAT_00918ea8.mValues.mModelDetail == 1 ? 8 : 10;

    float angle = kTwoPi / sides;

    for (i = 0; i < (S32)kCircleModelCount; i++) {
        {
            UString modelName("unit selection");

            DAT_00912d44[i] = gModelManager->CreateModel(sides * 2, sides * 2, 1, 0, 1, 0, modelName,
                                                         kVertexArrayColored);
        }
        outer.SetX(0.0f);
        outer.SetY(0.5f);
        outer.SetZ(0.0f);
        inner = GE3DPoint(0.0f, 0.5f - DAT_008a81a0[i], 0.0f);
        DAT_00912d44[i]->GetVertexArray(0)->SetPoint(outer, 0);
        DAT_00912d44[i]->GetVertexArray(0)->SetPoint(inner, 1);
        DAT_00912d44[i]->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.5f, 0.0f), 0);
        DAT_00912d44[i]->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.5f, 1.0f), 1);
        transformation.MakeIdentity();

        U32 vertexCount = sides * 2;

        vertex = 2;
        for (j = 1; j < sides; j++) {
            transformation.Revolve(angle, 0.0f, 0.0f);
            transformation.Apply(outer, turned);
            DAT_00912d44[i]->GetVertexArray(0)->SetPoint(turned, vertex);
            DAT_00912d44[i]->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.5f, 0.0f), vertex);
            vertex++;
            transformation.Apply(inner, turned);
            DAT_00912d44[i]->GetVertexArray(0)->SetPoint(turned, vertex);
            DAT_00912d44[i]->GetVertexArray(0)->SetTextureCoordinate(GETextureCoordinate(0.5f, 1.0f), vertex);
            vertex++;
        }
        j = 0;
        vertex = 0;
        while (j < vertexCount - 2) {
            DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex1(j, vertex);
            DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex2(j, vertex + 2);
            DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex3(j, vertex + 1);
            j++;
            DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex1(j, vertex + 1);
            DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex2(j, vertex + 2);
            DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex3(j, vertex + 3);
            j++;
            vertex += 2;
        }
        DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex1(j, vertex);
        DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex2(j, 0);
        DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex3(j, vertex + 1);
        j++;
        DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex1(j, vertex + 1);
        DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex2(j, 0);
        DAT_00912d44[i]->GetPolygonArray(0)->SetVertexIndex3(j, 1);
        if (DAT_00918ea8.mValues.mModelDetail == 0) {
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 0);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 1);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 2);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 3);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 4);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 5);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 6);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 7);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 8);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 9);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 10);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 11);
            for (j = 0; j < 12; j++)
                DAT_00912d44[i]->GetVertexArray(0)->SetOpacity(1.0f, j);
        } else if (DAT_00918ea8.mValues.mModelDetail == 1) {
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 0);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 1);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 2);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 3);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 4);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 5);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 6);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 7);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 8);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 9);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 10);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 11);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 12);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 13);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 14);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 15);
            for (j = 0; j < 16; j++)
                DAT_00912d44[i]->GetVertexArray(0)->SetOpacity(1.0f, j);
        } else {
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 0);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 1);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 2);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 3);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 4);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 5);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 6);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 7);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 8);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 9);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 10);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cf0, 11);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 12);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 13);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 14);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 15);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 16);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912cd0, 17);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 18);
            DAT_00912d44[i]->GetVertexArray(0)->SetColor(DAT_00912ce0, 19);
            for (j = 0; j < 20; j++)
                DAT_00912d44[i]->GetVertexArray(0)->SetOpacity(1.0f, j);
        }
        DAT_00912d44[i]->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
        DAT_00912d44[i]->GetMaterial(0)->SetPolygonRangeLength(vertexCount, 0);
        DAT_00912d44[i]->GetMaterial(0)->SetVertexStartingIndex(0);
        DAT_00912d44[i]->GetMaterial(0)->SetVertexRangeLength(vertexCount);
        DAT_00912d44[i]->GetMaterial(0)->SetTexture(DAT_00912d50, DAT_00918ea8.mValues.mScreenID);
        DAT_00912d44[i]->ComputeModelNormals();
        DAT_00912d44[i]->ComputeBoundingVolumes();
    }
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
    float w;
    GE3DPoint normalized;

    DAT_008d2768.GetCameraInverse().Apply(point, seen);
    if (!DAT_00918ea8.mValues.mUnknown5b5)
        DAT_008d2768.NormalizePerspectiveCameraPoint(seen, normalized, w);
    else
        DAT_008d2768.NormalizeOrthographicCameraPoint(seen, normalized, w);
    if (w < 0.0f)
        w = -w;
    S32 value = 0;
    KEPT inverse;
    if (w != 0.0f)
        inverse = 1.0f / w;
    else
        inverse = 1.0f;
    result.SetX((DAT_008d2768.GetHalfWidth() * normalized.GetX()) * inverse
                + (DAT_008d2768.GetXCenter() - DAT_008d2768.GetViewRectangle().GetLeft()));
    result.SetY((DAT_008d2768.GetYCenter() - DAT_008d2768.GetViewRectangle().GetTop())
                - normalized.GetY() * DAT_008d2768.GetHalfWidth() * inverse);
}
