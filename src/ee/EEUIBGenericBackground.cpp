#define GE2DPOINT_COPY_IMPORTED     // the DLL's copy constructor of GE2DPoint
// EEUIBGenericBackground: draws a coloured area and its frame. The frame's scale is set for the window's size when
// it opens (docs/GAMECODE.md).
#include "EEUIBGenericBackground.h"
#include "EmpireEarth.h"

#include "../common/Spend.h"
#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERhombus.h"
#include "../lle/GEWindow.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#ifdef PORT
#include "../common/Look.h"
#endif

// where the frame's parts are in the texture
static GERectangle DAT_00942578(57.0f, 0.0f, 64.0f, 64.0f);     // a line
static GERectangle DAT_00942568(0.0f, 0.0f, 28.0f, 38.0f);      // a large corner
static GERectangle DAT_00942558(49.0f, 0.0f, 56.0f, 7.0f);      // a small corner
static GERectangle DAT_00942548(30.0f, 0.0f, 48.0f, 20.0f);     // a knob

EEUIBGenericBackground::EEUIBGenericBackground(U32 id, const UString &textureFileName,
                                               const GETextureDescription &description, const UILayoutUtility &layout,
                                               UIForm *form, U32 drawPriority, const GEColor &color, bool isVisible,
                                               float opacity, float frameWidthScale, float frameHeightScale, U32 parts)
    : UIBitmapBackground(id, textureFileName, description, GERectangle(), layout, form, drawPriority, isVisible)
{
    mOpacity = opacity;
    mParts = parts;
    mColor = color;
    mFrameWidthScale = frameWidthScale;
    mFrameHeightScale = frameHeightScale;
}

EEUIBGenericBackground::~EEUIBGenericBackground()
{
}

void EEUIBGenericBackground::FUN_0063e443(const GERectangle &rectangle)
{
    GERectangle part;
    GEBitmap *bitmap = mBitmap;
    float inset = mParts & kBackgroundHasSideKnobs ? mFrameWidthScale * 17.0f : 0.0f;
    GERectangle whole;

    whole.SetLeft(mRectangle.GetLeft() + inset);
    whole.SetRight(whole.GetLeft() + (mFrameWidthScale * 7.0f - 1.0f));
    whole.SetTop(mRectangle.GetTop());
    whole.SetBottom(whole.GetTop() + (mFrameHeightScale * 7.0f - 1.0f));
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942558, part, whole, 0);
    whole.SetTop(mRectangle.GetBottom() - mFrameHeightScale * 7.0f + 1.0f);
    whole.SetBottom(mRectangle.GetBottom());
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942558, part, whole, 1);
    whole.SetLeft(mRectangle.GetRight() - mFrameWidthScale * 7.0f - inset + 1.0f);
    whole.SetRight(mRectangle.GetRight() - inset);
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942558, part, whole, 2);
    whole.SetTop(mRectangle.GetTop());
    whole.SetBottom(mRectangle.GetTop() + (mFrameHeightScale * 7.0f - 1.0f));
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942558, part, whole, 3);
}

void EEUIBGenericBackground::FUN_0063e5d4(const GERectangle &rectangle)
{
    GERectangle part;
    float inset = mParts & kBackgroundHasSideKnobs ? mFrameWidthScale * 18.0f - 1.0f : 0.0f;
    GERectangle whole;

    whole.SetLeft(mRectangle.GetLeft() + inset);
    whole.SetRight(whole.GetLeft() + (mFrameWidthScale * 7.0f - 1.0f));
    whole.SetTop(mRectangle.GetTop() + mFrameHeightScale * 7.0f);
    whole.SetBottom(mRectangle.GetBottom() - mFrameHeightScale * 7.0f);
    if (whole.And(rectangle, part) == true)
        FUN_0063ec01(part, whole, false, false, false);
    whole.SetLeft(mRectangle.GetRight() - (mFrameWidthScale * 7.0f - 1.0f) - inset);
    whole.SetRight(mRectangle.GetRight() - inset);
    if (whole.And(rectangle, part) == true)
        FUN_0063ec01(part, whole, false, false, true);
    whole.SetLeft(mRectangle.GetLeft() + mFrameWidthScale * 7.0f + inset);
    whole.SetRight(mRectangle.GetRight() - inset - mFrameWidthScale * 7.0f);
    whole.SetTop(mRectangle.GetTop());
    whole.SetBottom(whole.GetTop() + (mFrameHeightScale * 7.0f - 1.0f));
    if (whole.And(rectangle, part) == true)
        FUN_0063ec01(part, whole, true, false, false);
    whole.SetTop(mRectangle.GetBottom() - (mFrameHeightScale * 7.0f - 1.0f));
    whole.SetBottom(mRectangle.GetBottom());
    if (whole.And(rectangle, part) == true)
        FUN_0063ec01(part, whole, true, true, false);
}

void EEUIBGenericBackground::FUN_0063e77c(const GERectangle &rectangle)
{
    GERectangle part;
    GEBitmap *bitmap = mBitmap;
    float inset = mParts & kBackgroundHasSideKnobs ? mFrameWidthScale * 18.0f - 1.0f : 0.0f;
    GERectangle whole;

    whole.SetLeft(mRectangle.GetLeft() + inset);
    whole.SetRight(whole.GetLeft() + (mFrameWidthScale * 28.0f - 1.0f));
    whole.SetTop(mRectangle.GetTop());
    whole.SetBottom(whole.GetTop() + (mFrameHeightScale * 38.0f - 1.0f));
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942568, part, whole, 0);
    whole.SetTop(mRectangle.GetBottom() - mFrameHeightScale * 38.0f + 1.0f);
    whole.SetBottom(mRectangle.GetBottom());
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942568, part, whole, 1);
    whole.SetLeft(mRectangle.GetRight() - mFrameWidthScale * 28.0f + 1.0f - inset);
    whole.SetRight(mRectangle.GetRight() - inset);
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942568, part, whole, 2);
    whole.SetTop(mRectangle.GetTop());
    whole.SetBottom(mRectangle.GetTop() + (mFrameHeightScale * 38.0f - 1.0f));
    if (whole.And(rectangle, part) == true)
        FUN_0063edda(bitmap, DAT_00942568, part, whole, 3);
}

void EEUIBGenericBackground::FUN_0063e90f(const GERectangle &rectangle)
{
    GERectangle whole;
    GERectangle part;
    GEBitmap *bitmap = mBitmap;
    U32 screen = mForm->GetManager()->GetScreen();

    whole.SetLeft(mRectangle.GetLeft());
    whole.SetRight(whole.GetLeft() + (mFrameWidthScale * 18.0f - 1.0f));
    whole.SetTop(mRectangle.GetTop() + mRectangle.GetHeight() * 0.5f
                 - mFrameHeightScale * 10.0f);
    whole.SetBottom(whole.GetTop() + (mFrameHeightScale * 20.0f - 1.0f));
    if (whole.And(rectangle, part) == true) {
        bitmap->ComputeStretchedCoordsAndScale(whole, part, DAT_00942548, screen);
        bitmap->SetLocation(part.GetTopLeft());
        mForm->GetManager()->GetRasterizer()->Draw(bitmap, screen);
    }
    whole.SetLeft(mRectangle.GetRight() - mFrameWidthScale * 18.0f + 1.0f);
    whole.SetRight(mRectangle.GetRight());
    if (whole.And(rectangle, part) == true) {
        bitmap->ComputeStretchedCoordsAndScale(whole, part, DAT_00942548, screen);
        bitmap->SetLocation(GE2DPoint(part.GetLeft(), part.GetTop()));
        mForm->GetManager()->GetRasterizer()->Draw(bitmap, screen);
    }
    SPEND(3, mForm->GetManager());
}

S32 EEUIBGenericBackground::DrawBackground(const GERectangle &rectangle)
{
    GERhombus rhombus;
    GERectangle area;
    GERectangle clipped(mRectangle);
    float inset = mParts & kBackgroundHasSideKnobs ? 18.0f : 0.0f;

    clipped.And(rectangle);
    rhombus.SetOpacity(mOpacity);
    rhombus.SetColor(mColor);
    area = mRectangle;
    area.SetLeft(area.GetLeft() + inset);
    area.SetRight(area.GetRight() - inset);
    area.And(rectangle);
    area.SetLeft(area.GetLeft());
    area.SetTop(area.GetTop());
    area.SetRight(area.GetRight() + 1.0f);
    area.SetBottom(area.GetBottom() + 1.0f);
    rhombus.SetRectangle(area);

    S32 result = mForm->GetManager()->GetRasterizer()->Draw(&rhombus, mForm->GetManager()->GetScreen());

    if (mParts & kBackgroundHasFrame) {
        FUN_0063e5d4(clipped);
        if (!(mParts & kBackgroundHasLargeCorners))
            FUN_0063e443(clipped);
    }
    if (mParts & kBackgroundHasLargeCorners)
        FUN_0063e77c(clipped);
    if (mParts & kBackgroundHasSideKnobs)
        FUN_0063e90f(clipped);
    return result;
}

void EEUIBGenericBackground::FUN_0063ec01(const GERectangle &part, const GERectangle &whole, bool isTurned,
                                          bool isFlippedVertically, bool isFlippedHorizontally)
{
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;
    GERectangle texturePart(part);
    GERectangle textureWhole(whole);
    GEBitmap *bitmap = mBitmap;
    U32 screen = mForm->GetManager()->GetScreen();

    if (isTurned == true) {
        texturePart.SetTop(whole.GetTop() + (whole.GetBottom() - part.GetBottom()));
        texturePart.SetBottom(whole.GetTop() + (whole.GetBottom() - part.GetTop()));
        texturePart.SetLeft(texturePart.GetTop());
        texturePart.SetRight(texturePart.GetBottom());
        texturePart.SetTop(part.GetLeft());
        texturePart.SetBottom(part.GetRight());
        textureWhole.SetTop(whole.GetLeft());
        textureWhole.SetBottom(whole.GetRight());
        textureWhole.SetLeft(whole.GetTop());
        textureWhole.SetRight(whole.GetBottom());
        bitmap->ComputeStretchedCoordsAndScale(textureWhole, texturePart, DAT_00942578, screen);
        bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetTextureCoordinates(rightTop, rightBottom, leftTop, leftBottom);
        bitmap->SetScale(bitmap->GetYScale(), bitmap->GetXScale());
    } else {
        bitmap->ComputeStretchedCoordsAndScale(whole, texturePart, DAT_00942578, screen);
    }
    if (isFlippedHorizontally) {
        bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetTextureCoordinates(rightTop, leftTop, rightBottom, leftBottom);
    }
    if (isFlippedVertically) {
        bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetTextureCoordinates(leftBottom, rightBottom, leftTop, rightTop);
    }
    bitmap->SetLocation(part.GetTopLeft());
    mForm->GetManager()->GetRasterizer()->Draw(bitmap, screen);
}

void EEUIBGenericBackground::FUN_0063edda(GEBitmap *bitmap, const GERectangle &textureRectangle,
                                          const GERectangle &part, const GERectangle &whole, U32 corner)
{
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;
    GERectangle texturePart(part);
    U32 screen = mForm->GetManager()->GetScreen();

    switch (corner) {
    case 0:                                     // left top
        bitmap->ComputeStretchedCoordsAndScale(whole, texturePart, textureRectangle, screen);
        break;
    case 1:                                     // left bottom
        texturePart.SetTop(whole.GetTop() + (whole.GetBottom() - part.GetBottom()));
        texturePart.SetBottom(whole.GetTop() + (whole.GetBottom() - part.GetTop()));
        bitmap->ComputeStretchedCoordsAndScale(whole, texturePart, textureRectangle, screen);
        bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetTextureCoordinates(leftBottom, rightBottom, leftTop, rightTop);
        break;
    case 2:                                     // right bottom
        texturePart.SetLeft(whole.GetLeft() + (whole.GetRight() - part.GetRight()));
        texturePart.SetRight(whole.GetLeft() + (whole.GetRight() - part.GetLeft()));
        texturePart.SetTop(whole.GetTop() + (whole.GetBottom() - part.GetBottom()));
        texturePart.SetBottom(whole.GetTop() + (whole.GetBottom() - part.GetTop()));
        bitmap->ComputeStretchedCoordsAndScale(whole, texturePart, textureRectangle, screen);
        bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetTextureCoordinates(rightBottom, leftBottom, rightTop, leftTop);
        break;
    case 3:                                     // right top
        texturePart.SetLeft(whole.GetLeft() + (whole.GetRight() - part.GetRight()));
        texturePart.SetRight(whole.GetLeft() + (whole.GetRight() - part.GetLeft()));
        bitmap->ComputeStretchedCoordsAndScale(whole, texturePart, textureRectangle, screen);
        bitmap->GetTextureCoordinatesPerVertex(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetTextureCoordinates(rightTop, leftTop, rightBottom, leftBottom);
        break;
    }
    bitmap->SetLocation(part.GetTopLeft());
    mForm->GetManager()->GetRasterizer()->Draw(bitmap, screen);
}

void EEUIBGenericBackground::Open()
{
    UIBackground::Open();
#ifdef PORT
    mFrameWidthScale = (KEPT)LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight()) / mForm->GetDesignedWidth();
#else
    mFrameWidthScale = (KEPT)DAT_009197a4->GetWidth() / mForm->GetDesignedWidth();
#endif
    mFrameHeightScale = (KEPT)DAT_009197a4->GetHeight() / mForm->GetDesignedHeight();
}
