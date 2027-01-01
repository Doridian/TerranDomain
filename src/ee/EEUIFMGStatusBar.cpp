#include "EEUIFMGStatusBar.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEBitmap.h"
#include "../lle/GEFont.h"
#include "../lle/GEFontBitmap.h"
#include "../lle/GEText.h"
#include "../lle/UIBitmap.h"
#include "../lle/UIFontTable.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UIStatusBar.h"
#include "../lle/UITextLabel.h"

// gives a font its characters, for text that is drawn as polygons
#define MAKE_FONT_BITMAP(font) \
    if ((font) != NULL && (font)->GetFontBitmap() == NULL && !form->GetUseGDIForText()) \
        (new GEFontBitmap(form->GetManager()->GetRasterizer(), font, form->GetManager()->GetScreen()))->Dereference()

EEUIFMGStatusBar::EEUIFMGStatusBar(U32 id, U32 index, const UILayoutUtility &, U32, U32, const GERectangle &rectangle, UIForm *form,
    bool isEditor, bool canImprove)
    : EEUIBUpgrade(id, rectangle.GetTopLeft(), rectangle.GetWidth(), rectangle.GetHeight(), form, index, isEditor,
        isEditor == true ? 1 : 0),
      mCanImprove(canImprove)
{
    GERectangle place;
    GEFont *font;
    GEText *text;
    KEPT height;
    float left;
    float pictureLeft;
    float inset;
    float size;

    mIsPressed = false;
    height = rectangle.GetHeight();
    if (isEditor) {
        inset = height * 0.43f;
        size = inset;
        left = rectangle.GetLeft() + GetBorderThickness();
    } else {
        inset = height * 0.46f;
        size = rectangle.GetWidth() < height ? rectangle.GetWidth() : height;
        size = size - (GetBorderThickness() * 2.0f + 0.125f);
        left = rectangle.GetLeft() + size;
    }
    pictureLeft = rectangle.GetLeft() + GetBorderThickness();
    place.SetLeft(pictureLeft);
    place.SetTop(rectangle.GetTop() + GetBorderThickness());
    place.SetRight(pictureLeft + size);
    place.SetBottom(place.GetTop() + size);
    mPicture = new UIBitmap(mID, NULL, place, form, mIndex);

    place.SetLeft(left);
    place.SetTop(rectangle.GetTop() + inset);
    place.SetRight(rectangle.GetRight() - (GetBorderThickness() + 2.0f));
    place.SetBottom(rectangle.GetBottom() - inset);
    mBar = new UIStatusBar(mID, place, form, mIndex, 0);
    if (!(mBar != NULL))
        ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGStatusBar.cpp", 114, "this->mBar");
    mBar->SetStatusBarColor(GEColor(0.0f, 1.0f, 0.0f));
    mBar->SetBgColor(GEColor(0.5f, 0.5f, 0.5f));
    mBar->SetBgOpacity(1.0f);

    place.SetLeft(rectangle.GetLeft() + GetBorderThickness());
    place.SetTop(mBar->GetRectangle().GetBottom() + 2.0f);
    place.SetRight(rectangle.GetRight() - GetBorderThickness());
    place.SetBottom(rectangle.GetBottom() - GetBorderThickness());
    font = UIFontTable::CreateClosestFont(1, place.GetHeight());
    MAKE_FONT_BITMAP(font);
    mValue = new UITextLabel(UWideString("888"), font, GetId(), place, form, 0, GetIndex(), 0);
    if (!(mValue != NULL))
        ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGStatusBar.cpp", 137, "this->mValue");
    mValue->SetAlignment(kTextRight);
    text = mValue->GetGEText();
    text->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    text->SetIsTransparent(true);

    place.SetLeft(rectangle.GetLeft() + GetBorderThickness());
    place.SetTop(rectangle.GetTop() + GetBorderThickness() + 2.0f);
    place.SetRight(rectangle.GetRight() - GetBorderThickness());
    place.SetBottom(mBar->GetRectangle().GetTop());
    font = UIFontTable::CreateClosestFont(1, place.GetHeight());
    MAKE_FONT_BITMAP(font);
    mUnknown138 = new UITextLabel(UWideString("888"), font, GetId(), place, form, 0, GetIndex(), 0);
    font->Dereference();
    mUnknown138->SetAlignment(kTextRight);
    text = mUnknown138->GetGEText();
    text->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    text->SetIsTransparent(true);

    mUnknown140 = new GEBitmap;
    mUnknown144 = new GEBitmap;
    mCountText = new GEText(font);
    mCountText->SetLocation(GetRectangle().GetLeft() + GetBorderThickness() * 2.0f,
        GetRectangle().GetTop() + GetBorderThickness() * 2.0f);
    mCountText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mCountText->SetIsTransparent(true);
    mHasCount = false;
    if (isEditor) {
        UIControl::SetBgColor(GEColor(0.0f, 0.0f, 0.0f));
        UIControl::SetBgOpacity(1.0f);
    }
}

EEUIFMGStatusBar::~EEUIFMGStatusBar()
{
    delete mBar;
    delete mPicture;
    delete mValue;
    delete mUnknown138;
    mUnknown140->Dereference();
    mUnknown144->Dereference();
    delete mCountText;
}

S32 EEUIFMGStatusBar::CopyData()
{
    S32 result = EEUIBUpgrade::CopyData();
    result = mBar->CopyData();
    result = mPicture->CopyData();
    result = mValue->CopyData();
    result = mUnknown138->CopyData();
    if (mCount > 0) {
        char digits[32];
        _itoa(mCount, digits, 10);
        mCountText->SetText(UWideString(digits));
        mHasCount = true;
    } else {
        mHasCount = false;
    }
    mCopiedCanImprove = mCanImprove;
    return result;
}

S32 EEUIFMGStatusBar::DrawPolygons()
{
    if (mCopiedCanImprove)
        UIButton::DrawPolygons();
    mPicture->DrawPolygons();
    mBar->DrawPolygons();
    mValue->DrawPolygons();
    return mUnknown138->DrawPolygons();
}

S32 EEUIFMGStatusBar::DrawText()
{
    float bottom = mCountText->GetLocation().GetY();
    float right = mCountText->GetLocation().GetX();
    bottom = GetHeight() + bottom;
    right = GetWidth() + right;
    GE2DPoint location;
    location = mCountText->GetLocation();
    GERectangle rectangle(location, GE2DPoint(right, bottom));
    S32 result;

    mDrawCount--;
    mBar->DrawText();
    mPicture->DrawText();
    result = mValue->DrawText();
    if (mUnknown138->GetText(0).GetLength() > 0)
        result = mUnknown138->DrawText();
    if (mHasCount)
        result = mForm->DrawClippedText(rectangle, mCountText, this);
    return result;
}

S32 EEUIFMGStatusBar::MouseLButtonDown()
{
    GE2DPoint distance(1.0f, 1.0f);
    S32 result = 0;

    if (mCanImprove) {
        if (mRectangle.Contains(mForm->GetMouseLocation()) && !mIsPressed) {
            FUN_00653151(distance);
            mIsPressed = true;
        }
        result = UIButton::MouseLButtonDown();
    }
    return result;
}

S32 EEUIFMGStatusBar::MouseLButtonUp()
{
    GE2DPoint distance(-1.0f, -1.0f);
    S32 result = 0;

    if (mCanImprove) {
        if (mRectangle.Contains(mForm->GetMouseLocation()) && mIsPressed) {
            FUN_00653151(distance);
            mIsPressed = false;
        }
        result = UIButton::MouseLButtonUp();
    }
    return result;
}

S32 EEUIFMGStatusBar::MouseMove(const GE2DPoint &location)
{
    if (GetHasMouseCapture()) {
        if (mRectangle.Contains(location) && !mIsPressed) {
            FUN_00653151(GE2DPoint(1.0f, 1.0f));
            mIsPressed = true;
        } else if (!mRectangle.Contains(location) && mIsPressed) {
            FUN_00653151(GE2DPoint(-1.0f, -1.0f));
            mIsPressed = false;
        }
    }
    return EEUIBUpgrade::MouseMove(location);
}

S32 EEUIFMGStatusBar::MouseRButtonDown()
{
    GE2DPoint distance(1.0f, 1.0f);
    S32 result = 0;

    if (mCanImprove) {
        if (mRectangle.Contains(mForm->GetMouseLocation()) && !mIsPressed) {
            FUN_00653151(distance);
            mIsPressed = true;
        }
        result = EEUIBUpgrade::MouseRButtonDown();
    }
    return result;
}

S32 EEUIFMGStatusBar::MouseRButtonUp()
{
    GE2DPoint distance(-1.0f, -1.0f);
    S32 result = 0;

    if (mCanImprove) {
        if (mRectangle.Contains(mForm->GetMouseLocation()) && mIsPressed) {
            FUN_00653151(distance);
            mIsPressed = false;
        }
        result = EEUIBUpgrade::MouseRButtonUp();
    }
    return result;
}

void EEUIFMGStatusBar::FUN_00653151(const GE2DPoint &distance)
{
    EEUnit *unit = NULL;
    GE2DPoint location;

    location = GE2DPoint(mRectangle.GetLeft(), mRectangle.GetTop());
    if (FUN_00640476(&unit, NULL)) {
        location = GE2DPoint(mPicture->GetRectangle().GetLeft(), mPicture->GetRectangle().GetTop());
        location += distance;
        mPicture->SetLocation(location);
    }
}

const UWideString &EEUIFMGStatusBar::FUN_00656f95() const
{
    return mValue->GetText(0);
}

const UWideString &EEUIFMGStatusBar::FUN_00656fa4() const
{
    return mUnknown138->GetText(0);
}

void EEUIFMGStatusBar::FUN_00656fb3(GEBitmap *picture, const GERectangle &rectangle)
{
    mPicture->SetBitmap(picture);
    picture->ComputeStretchedCoordsAndScale(mPicture->GetRectangle(), mPicture->GetRectangle(), rectangle, GetScreenIndex());
    SetDirty(true);
}

#ifdef PORT
// its parts, to where the constructor has them in the game
void EEUIFMGStatusBar::StretchPictures(float, float)
{
    const GERectangle &whole = mRectangle;
    UIForm *form = GetForm();
    float border = (float)GetBorderThickness();
    float size = (whole.GetWidth() < whole.GetHeight() ? whole.GetWidth() : whole.GetHeight()) - (border * 2.0f + 0.125f);
    float inset = whole.GetHeight() * 0.46f;
    GERectangle place(whole.GetLeft() + border, whole.GetTop() + border, whole.GetLeft() + border + size,
                      whole.GetTop() + border + size);
    GEFont *font;

    mPicture->SetRectangle(place);
    mBar->SetRectangle(GERectangle(whole.GetLeft() + size, whole.GetTop() + inset,
                                   whole.GetRight() - (border + 2.0f), whole.GetBottom() - inset));

    place = GERectangle(whole.GetLeft() + border, mBar->GetRectangle().GetBottom() + 2.0f, whole.GetRight() - border,
                        whole.GetBottom() - border);
    font = UIFontTable::CreateClosestFont(1, place.GetHeight());
    MAKE_FONT_BITMAP(font);
    mValue->SetRectangle(place);
    mValue->ChangeFont(font);
    font->Dereference();

    place = GERectangle(whole.GetLeft() + border, whole.GetTop() + border + 2.0f, whole.GetRight() - border,
                        mBar->GetRectangle().GetTop());
    font = UIFontTable::CreateClosestFont(1, place.GetHeight());
    MAKE_FONT_BITMAP(font);
    mUnknown138->SetRectangle(place);
    mUnknown138->ChangeFont(font);
    mCountText->SetFont(font);
    mCountText->SetLocation(whole.GetLeft() + border * 2.0f, whole.GetTop() + border * 2.0f);
    font->Dereference();
}
#endif
