#include "UIComboBox.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "GEWindow.h"
#include "ISEntity.h"
#include "UIButton.h"
#include "UIForm.h"
#include "UIManager.h"

enum {
    kButtonWidth = 20
};

UIComboBox::UIComboBox(U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font,
                       const GERectangle &rectangle, U32 maxListHeight, UIForm *form, U32 index, U32 maxCharacters,
                       U32 borderThickness)
    : UIControl(kControlComboBox, id, rectangle, form, index, 0)
{
    GERectangle place;
    UWideString empty("");
    GEColor color(1.0f, 1.0f, 1.0f);
    GEBitmap *normal;
    GEBitmap *pressed;

    mTextBoxType = textBoxType;
    mMaxListHeight = maxListHeight;
    mHasButtonGoneUp = false;
    // a square at the right
    place.SetTopLeft(GE2DPoint(mRectangle.GetRight() - rectangle.GetHeight(), rectangle.GetTop()));
    place.SetRight(rectangle.GetRight());
    place.SetBottom(rectangle.GetBottom());
    normal = form->GetManager()->CreateBitmapForScaledControl(form->GetManager()->GetSBBitmapDownNormal(), place);
    pressed = form->GetManager()->CreateBitmapForScaledControl(form->GetManager()->GetSBBitmapDownPressed(), place);
    mButton = new UIButton(GetId(), normal, 0, pressed, place, GetForm(), GetIndex(), 0);
    normal->Dereference();
    pressed->Dereference();

    GE2DPoint topLeft = rectangle.GetTopLeft();
    if (textBoxType == kComboBoxLabel) {
        mTextLabel = new UITextLabel(empty, font, GetId(),
                                     GERectangle(topLeft, mRectangle.GetWidth() - mButton->GetWidth() + 1.0f,
                                                 rectangle.GetHeight()),
                                     GetForm(), kLabelSingleLine, GetIndex(), borderThickness);
        mEditBox = 0;
        mTextBox = mTextLabel;
    } else {
        mEditBox = new UIEditBox(GetId(), font, maxCharacters, false,
                                 GERectangle(topLeft, mRectangle.GetWidth() - mButton->GetWidth() + 1.0f,
                                             rectangle.GetHeight()),
                                 GetForm(), GetIndex(), borderThickness, false, false);
        mTextLabel = 0;
        mTextBox = mEditBox;
    }
    mListBox = new UILBString(GetId(), lines, font, true,
                              GERectangle(mRectangle.GetLeft(), mTextBox->GetRectangle().GetBottom(),
                                          mRectangle.GetRight(),
                                          mTextBox->GetRectangle().GetBottom() + maxListHeight),
                              GetForm(), GetIndex(), borderThickness);
    mListBox->ChangeSelectionIndex(0, true, false);
    mIsListBoxOpen = false;
    mListBox->SetBgOpacity(1.0f);
    mListBox->SetBgColor(GEColor(0.0f, 0.0f, 0.0f));
    mListBox->SetScrollBarBgOpacity(1.0f);
    mListBox->SetScrollBarBgColor(GEColor(0.0f, 0.0f, 0.0f));
    mCurrentSelection = -1;
    mCopiedIsListBoxOpen = false;
    mIsListBoxAlwaysDirty = false;
    if (mListBox->GetLineCount() > 0) {
        if (mTextLabel != 0)
            mTextLabel->SetText(mListBox->GetData(0));
        else
            mEditBox->SetText(mListBox->GetData(0));
        mCurrentSelection = 0;
    }
    SetRectangle(GERectangle(mTextBox->GetRectangle().GetTopLeft(), mButton->GetRectangle().GetBottomRight()));
    mCopiedHasFocus = false;
    mListBox->GetSelectedBackground()->GetColorPerVertex(color, color, color, color);
    mSelectedBackground.SetColor(color);
}

UIComboBox::~UIComboBox()
{
    delete mTextBox;
    delete mListBox;
    delete mButton;
}

S32 UIComboBox::AddString()
{
    S32 result = 3;
    UWideString text((const char *)mEditBox->GetLines()[0]);
    S32 i = mListBox->GetLineCount();

    if (text.GetLength() > 0) {
        bool found = false;

        for (i--; i >= 0; i--) {
            if (mListBox->GetData(i) == text) {
                found = true;
                break;
            }
        }
        if (!found) {
            InsertLine(text, 0);
            mListBox->ChangeSelectionIndex(0, true, false);
            SetDirty(true);
        } else {
            result = keseOK;
            mListBox->ChangeSelectionIndex(i, true, false);
            SetDirty(true);
        }
    } else {
        result = 9;
    }
    return result;
}

void UIComboBox::AppendLine(UNCHANGED UWideString &line)
{
    SetDirty(true);
    mListBox->AppendLine(line);
    if (mIsListBoxOpen) {
        CloseListBox();
        OpenListBox();
    }
}

void UIComboBox::AppendStringArray(std::vector<UWideString> &lines)
{
    SetDirty(true);
    mListBox->AppendStringArray(lines);
    if (mIsListBoxOpen) {
        CloseListBox();
        OpenListBox();
    }
}

void UIComboBox::ChangeSelection()
{
    if (mTextLabel != 0)
        mTextLabel->SetText(mListBox->GetData(mCurrentSelection));
    else
        mEditBox->SetText(mListBox->GetData(mCurrentSelection));
    FireTriggerEvent(kTriggerSelectionChanged);
}

void UIComboBox::ChangeWidth(U32 width)
{
    GERectangle rectangle;

    rectangle = mTextBox->GetRectangle();
    rectangle.SetRight(rectangle.GetLeft() + width - kButtonWidth);
    mTextBox->SetRectangle(rectangle);
    mListBox->ChangeWidth(width);
    rectangle.SetRight(rectangle.GetLeft() + width);
    UIControl::SetRectangle(rectangle);
}

#ifdef PORT
void UIComboBox::FollowSize(const GERectangle &rectangle, U32 maxListHeight, GEFont *font)
{
    UIManager *manager = GetForm()->GetManager();
    GERectangle place(rectangle.GetRight() - rectangle.GetHeight(), rectangle.GetTop(), rectangle.GetRight(),
                      rectangle.GetBottom());
    GEBitmap *normal = manager->CreateBitmapForScaledControl(manager->GetSBBitmapDownNormal(), place);
    GEBitmap *pressed = manager->CreateBitmapForScaledControl(manager->GetSBBitmapDownPressed(), place);

    if (mIsListBoxOpen)
        CloseListBox();
    mMaxListHeight = maxListHeight;
    mButton->SetRectangle(place);
    mButton->SetNormalBitmap(normal);
    mButton->SetPressedBitmap(pressed);
    normal->Dereference();
    pressed->Dereference();
    mTextBox->SetRectangle(GERectangle(rectangle.GetTopLeft(), rectangle.GetWidth() - mButton->GetWidth() + 1.0f,
                                       rectangle.GetHeight()));
    mTextBox->ChangeFont(font);
    mListBox->SetRectangle(GERectangle(rectangle.GetLeft(), mTextBox->GetRectangle().GetBottom(), rectangle.GetRight(),
                                       mTextBox->GetRectangle().GetBottom() + maxListHeight));
    mListBox->ChangeFont(font);
    SetRectangle(GERectangle(mTextBox->GetRectangle().GetTopLeft(), mButton->GetRectangle().GetBottomRight()));
}
#endif

void UIComboBox::CloseListBox()
{
    GERectangle rectangle;

    if (mEditBox == 0)
        ReleaseCapturedKeyboard();
    mIsListBoxOpen = false;
    SetDirty(true);
    mForm->SetPopup(0);
    rectangle.SetTopLeft(mTextBox->GetRectangle().GetTopLeft());
    rectangle.SetRight(mButton->GetRectangle().GetRight());
    rectangle.SetBottom(mTextBox->GetRectangle().GetBottom());
    SetRectangle(rectangle);
    if (mIsListBoxAlwaysDirty)
        SetAlwaysDirty(false);
    FireTriggerEvent(kTriggerListClosed);
}

S32 UIComboBox::CopyData()
{
    GERectangle rectangle;

    mCopiedIsListBoxOpen = false;
    mTextBox->CopyData();
    mButton->CopyData();
    if (mIsListBoxOpen) {
        GEText *text;
        GEText *listText;

        mCopiedIsListBoxOpen = true;
        if (mTextLabel != 0)
            text = mTextLabel->GetGEText();
        else
            text = mEditBox->GetGEText();
        listText = mListBox->GetGEText();
        listText->SetFgColor(text->GetFgColor());
        listText->SetBgColor(text->GetBgColor());
        listText->SetIsTransparent(text->GetIsTransparent());
        mListBox->CopyData();
    } else {
        if (mForm->GetTabbingOn() && mForm->GetTabStop() == mIndex) {
            rectangle.SetLeft(mTextBox->GetRectangle().GetLeft() + mTextBox->GetBorderThickness());
            rectangle.SetTop(mTextBox->GetRectangle().GetTop() + mTextBox->GetBorderThickness());
            rectangle.SetRight(mTextBox->GetRectangle().GetRight() - mTextBox->GetBorderThickness());
            rectangle.SetBottom(mTextBox->GetRectangle().GetBottom() - mTextBox->GetBorderThickness());
            mSelectedBackground.SetRectangle(rectangle);
            mCopiedHasFocus = true;
        } else {
            mCopiedHasFocus = false;
        }
    }
    return UIControl::CopyData();
}

void UIComboBox::DeleteAllEntries()
{
    mListBox->DeleteAllEntries();
    if (mTextLabel != 0)
        mTextLabel->SetText("");
    else
        mEditBox->SetText("");
    SetDirty(true);
    if (mIsListBoxOpen) {
        CloseListBox();
        OpenListBox();
    }
    mCurrentSelection = -1;
}

void UIComboBox::DeleteLine(U32 index)
{
    mListBox->DeleteLine(index);
    if (mListBox->GetCurrentSelection(index) == keseOK) {
        if (mTextLabel != 0)
            mTextLabel->SetText(mListBox->GetData(index));
        else
            mEditBox->SetText(mListBox->GetData(index));
    } else {
        mCurrentSelection = -1;
        if (mTextLabel != 0)
            mTextLabel->SetText("");
        else
            mEditBox->SetText("");
    }
    SetDirty(true);
    if (mIsListBoxOpen) {
        CloseListBox();
        OpenListBox();
    }
}

S32 UIComboBox::DrawPolygons()
{
    UIControl::DrawPolygons();
    mTextBox->DrawPolygons();
    if (mCopiedHasFocus)
        GetRasterizer()->Draw(&mSelectedBackground, GetScreenIndex());

    S32 result = mButton->DrawPolygons();
    if (mCopiedIsListBoxOpen)
        result = mListBox->DrawPolygons();
    return result;
}

S32 UIComboBox::DrawText()
{
    mDrawCount--;
    mTextBox->DrawText();

    S32 result = mButton->DrawText();
    if (mCopiedIsListBoxOpen)
        result = mListBox->DrawText();
    return result;
}

void UIComboBox::HideControl()
{
    if (mIsListBoxOpen) {
        CloseListBox();
        ReleaseCapturedMouse();
        ReleaseCapturedKeyboard();
    }
}

void UIComboBox::InsertLine(const UWideString &line, U32 index)
{
    SetDirty(true);
    mListBox->InsertLine(line, index, UILBNoSort<UWideString>());
    if (mIsListBoxOpen) {
        CloseListBox();
        OpenListBox();
    }
}

S32 UIComboBox::MouseLButtonDown()
{
    S32 result = keseOK;

    if (!mIsListBoxOpen && !GetHasMouseCapture()) {
        if (mTextLabel != 0) {
            mButton->MouseLButtonDown();
            result = mTextLabel->MouseLButtonDown();
            mListBox->GetCurrentSelection(mCurrentSelection);
            OpenListBox();
        } else if (mTextBox->GetRectangle().Contains(GetMouseLocation())) {
            result = mEditBox->MouseLButtonDown();
            CaptureMouse();
        } else {
            result = mButton->MouseLButtonDown();
            mListBox->GetCurrentSelection(mCurrentSelection);
            OpenListBox();
        }
    } else {
        if (mListBox->GetRectangle().Contains(GetMouseLocation())) {
            result = mListBox->MouseLButtonDown();
            if (!mListBox->GetScrollBarCaptured())
                mListBox->GetCurrentSelection(mCurrentSelection);
        } else {
            CloseListBox();
        }
        CaptureMouse();
    }
    return result;
}

S32 UIComboBox::MouseLButtonUp()
{
    S32 result;
    GERectangle rectangle = mListBox->GetRectangle();

    if (mIsListBoxOpen) {
        if (!mListBox->GetScrollBarCaptured()) {
            if (mListBox->GetScrollBar() != 0)
                rectangle.SetRight(mListBox->GetScrollBar()->GetRectangle().GetLeft());
            if (rectangle.Contains(GetMouseLocation())) {
                if (mListBox->GetCurrentSelection(mCurrentSelection) == keseOK)
                    ChangeSelection();
                CloseListBox();
                ReleaseCapturedMouse();
            } else if (mHasButtonGoneUp && mCurrentSelection < mListBox->GetLineCount()) {
                if (mListBox->GetCurrentSelection(mCurrentSelection) == keseOK)
                    ChangeSelection();
                CloseListBox();
                ReleaseCapturedMouse();
            } else {
                mHasButtonGoneUp = true;
            }
        }
        mListBox->MouseLButtonUp();
    } else {
        if (mCurrentSelection < mListBox->GetLineCount())
            mListBox->ChangeSelectionIndex(mCurrentSelection, false, false);
        ReleaseCapturedMouse();
    }
    mTextBox->MouseLButtonUp();
    result = mButton->MouseLButtonUp();
    SetDirty(true);
    return result;
}

S32 UIComboBox::MouseMove(const GE2DPoint &location)
{
    mTextBox->MouseMove(location);

    S32 result = mButton->MouseMove(location);
    if (mIsListBoxOpen)
        result = mListBox->MouseMove(location);
    return result;
}

S32 UIComboBox::MouseWheelTurned(S32 delta)
{
    S32 result = 9;
    if (mIsListBoxOpen)
        result = mListBox->MouseWheelTurned(delta);
    return result;
}

void UIComboBox::OpenListBox()
{
    GERectangle listRectangle;
    GERectangle rectangle;
    GEWindow *window = GetRasterizer()->GetWindow(GetScreenIndex());
    S32 height = mListBox->GetDataArray().size() * mListBox->mLineHeight + mListBox->GetBorderThickness() * 2 + 1;
    S32 below;
    S32 above;

    if (height > (S32)mMaxListHeight)
        height = mMaxListHeight;
    listRectangle.SetLeft(mTextBox->GetRectangle().GetLeft());
    listRectangle.SetRight(mButton->GetRectangle().GetRight());
    rectangle.SetLeft(listRectangle.GetLeft());
    rectangle.SetRight(listRectangle.GetRight());
    below = window->GetHeight() - UMFloor(mTextBox->GetRectangle().GetBottom()) - 1;
    above = UMFloor(mTextBox->GetRectangle().GetTop()) - 1;
    if (height > below && below < above) {
        if (above < height)
            height = above;
        listRectangle.SetBottom(mTextBox->GetRectangle().GetTop() - 1.0f);
        listRectangle.SetTop(listRectangle.GetBottom() - height);
        rectangle.SetTop(listRectangle.GetTop());
        rectangle.SetBottom(mTextBox->GetRectangle().GetBottom());
    } else {
        if (below < height)
            height = below;
        listRectangle.SetTop(mTextBox->GetRectangle().GetBottom() + 1.0f);
        listRectangle.SetBottom(listRectangle.GetTop() + height);
        rectangle.SetTop(mTextBox->GetRectangle().GetTop());
        rectangle.SetBottom(listRectangle.GetBottom());
    }
    mHasButtonGoneUp = false;
    mIsListBoxOpen = true;
    mListBox->SetRectangle(listRectangle);
    SetRectangle(rectangle);
    mForm->SetPopup(this);
    CaptureMouse();
    CaptureKeyboard();
    SetDirty(true);
    if (mIsListBoxAlwaysDirty)
        SetAlwaysDirty(true);
    FireTriggerEvent(kTriggerListOpened);
}

void UIComboBox::ProcessDown()
{
    if (mListBox->GetCurrentSelection(mCurrentSelection) == keseOK) {
        if (mTextLabel != 0)
            mTextLabel->SetText(mListBox->GetData(mCurrentSelection));
        else
            mEditBox->SetText(mListBox->GetData(mCurrentSelection));
    } else {
        if (mTextLabel != 0)
            mTextLabel->DeleteLine(0);
        else
            mEditBox->DeleteText();
    }
}

void UIComboBox::ProcessUp()
{
    if (mListBox->GetCurrentSelection(mCurrentSelection) == keseOK) {
        if (mTextLabel != 0)
            mTextLabel->SetText(mListBox->GetData(mCurrentSelection));
        else
            mEditBox->SetText(mListBox->GetData(mCurrentSelection));
    } else {
        if (mTextLabel != 0)
            mTextLabel->DeleteLine(0);
        else
            mEditBox->DeleteText();
    }
}

void UIComboBox::SetCurrentSelection(U32 index)
{
    U32 selected;

    mListBox->GetCurrentSelection(selected);
    if (index < mListBox->GetLineCount()) {
        if (index != selected)
            mListBox->ChangeSelectionIndex(index, true, false);
        mCurrentSelection = index;
        UIComboBox::ChangeSelection();
    }
}

void UIComboBox::SetLocation(const GE2DPoint &location)
{
    if (mIsListBoxOpen && mListBox->GetRectangle().GetTop() < mTextBox->GetRectangle().GetTop()) {
        mListBox->SetLocation(location);
        mTextBox->SetLocation(GE2DPoint(location.GetX(), mListBox->GetRectangle().GetBottom() + 1.0f));
        mButton->SetLocation(GE2DPoint(mTextBox->GetRectangle().GetRight() + 1.0f, mTextBox->GetRectangle().GetTop()));
    } else {
        mTextBox->SetLocation(location);
        mButton->SetLocation(GE2DPoint(mTextBox->GetRectangle().GetRight() + 1.0f, location.GetY()));
        mListBox->SetLocation(GE2DPoint(mTextBox->GetRectangle().GetLeft(), mTextBox->GetRectangle().GetBottom() + 1.0f));
    }
    UIControl::SetLocation(location);
}

void UIComboBox::TabbedTo()
{
    SetDirty(true);
    if (mEditBox != 0) {
        mEditBox->TabbedTo();
        CaptureKeyboard();
    } else if (mForm->GetTabbingOn() == true) {
        CaptureKeyboard();
    }
}

void UIComboBox::TabbedFrom()
{
    if (mIsListBoxOpen)
        CloseListBox();
    else
        SetDirty(true);
    ReleaseCapturedMouse();
    if (mTextLabel == 0)
        mEditBox->TabbedFrom();
    ReleaseCapturedKeyboard();
}

S32 UIComboBox::UpdateKeyboard()
{
    S32 result = keseOK;

    if (!mIsListBoxOpen) {
        if (DownKeyPressed()) {
            OpenListBox();
        } else if (mEditBox != 0) {
            if (sEnterKey->GetValue() != 0)
                AddString();
            result = mEditBox->UpdateKeyboard();
        }
    } else {
        result = mListBox->UpdateKeyboard();
        if (sEnterKey->GetValue() != 0) {
            if (mEditBox != 0) {
                AddString();
            } else {
                if (mListBox->GetCurrentSelection(mCurrentSelection) == keseOK)
                    ChangeSelection();
                CloseListBox();
                ReleaseCapturedMouse();
            }
        }
        if (DownKeyPressed())
            ProcessDown();
        if (UpKeyPressed())
            ProcessUp();
        if (mEditBox != 0 && !DownKeyPressed() && !UpKeyPressed() && !HomeKeyPressed() && !EndKeyPressed())
            result = mEditBox->UpdateKeyboard();
    }
    return result;
}

S32 UIComboBox::UpdateTranslatedKey(const char *character, short repeatCount)
{
    if (mIsListBoxOpen)
        return mListBox->UpdateTranslatedKey(character, repeatCount);
    return mTextBox->UpdateTranslatedKey(character, repeatCount);
}
