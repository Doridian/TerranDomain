#include "UIControl.h"

#include "ErrorSystem.h"
#include "GELine.h"
#include "GERasterizer.h"
#include "InputSystem.h"
#include "ISKeyboard.h"
#include "UIEntityGroup.h"
#include "UIEvent.h"
#include "UIForm.h"
#include "UIManager.h"
#include "UResourceFile.h"

GEColor UIControl::sDarkBorder(0.0f, 0.0f, 0.0f);
GEColor UIControl::sLightBorder(1.0f, 1.0f, 1.0f);
ISEntity *UIControl::sSpaceKey;
ISEntity *UIControl::sAltKey;
ISEntity *UIControl::sEnterKey;
ISEntity *UIControl::sControlKey;
ISEntity *UIControl::sEndKey;
ISEntity *UIControl::sHomeKey;
ISEntity *UIControl::sLeftKey;
ISEntity *UIControl::sRightKey;
ISEntity *UIControl::sUpKey;
ISEntity *UIControl::sDownKey;
ISEntity *UIControl::sDeleteKey;
ISEntity *UIControl::sBackSpaceKey;
ISEntity *UIControl::sNumEndKey;
ISEntity *UIControl::sNumEnterKey;
ISEntity *UIControl::sNumHomeKey;
ISEntity *UIControl::sNumLeftKey;
ISEntity *UIControl::sNumRightKey;
ISEntity *UIControl::sNumUpKey;
ISEntity *UIControl::sNumDownKey;
ISEntity *UIControl::sNumDeleteKey;
ISEntity *UIControl::sCutKey;
ISEntity *UIControl::sCopyKey;
ISEntity *UIControl::sPasteKey;
ISEntity *UIControl::sInsertKey;

UIControl::UIControl(U32 type, U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UIEntity(kEntityControl)
{
    mBorderOpacity = 1.0f;
    mCopiedBorderOpacity = 1.0f;
    mControlType = type;
    mID = id;
    mForm = form;
    mIndex = index;
    mDisplayMode = kDisplayShown;
    mBorderThickness = borderThickness;
    mIsLeftMouseButtonDown = false;
    mIsRightMouseButtonDown = false;
    mIsAlwaysDirty = false;
    mDrawCount = 0;
    mIsDirty = true;
    mBorderType = kBorderSunken;
    mCopiedBorderType = kBorderSunken;
    mCopiedHasBackground = false;
    mFieldAt9c = false;
    mStringTableID = 0;
    mHotKey = 0;
    mRectangle = rectangle;
    mHasBackground = false;
    mBackground.SetColor(GEColor(0.0f, 0.0f, 0.0f));
    mBackground.SetOpacity(0.0f);
    mBackground.SetRectangle(GERectangle(GE2DPoint(mRectangle.GetLeft() - 0.5f, mRectangle.GetTop() - 0.5f),
                                         GE2DPoint(mRectangle.GetRight() + 0.5f, mRectangle.GetBottom() + 0.5f)));
    if (sSpaceKey == 0) {
        gISKeyboard->GetEntity(0x39, sSpaceKey);
        gISKeyboard->GetEntity(0x1c, sEnterKey);
        gISKeyboard->GetEntity(ISKeyboard::kControlKey, sControlKey);
        gISKeyboard->GetEntity(ISKeyboard::kAltKey, sAltKey);
        gISKeyboard->GetEntity(0xcf, sEndKey);
        gISKeyboard->GetEntity(0xc7, sHomeKey);
        gISKeyboard->GetEntity(0xcb, sLeftKey);
        gISKeyboard->GetEntity(0xcd, sRightKey);
        gISKeyboard->GetEntity(0xc8, sUpKey);
        gISKeyboard->GetEntity(0xd0, sDownKey);
        gISKeyboard->GetEntity(0xd3, sDeleteKey);
        gISKeyboard->GetEntity(0x0e, sBackSpaceKey);
        gISKeyboard->GetEntity(0x4f, sNumEndKey);
        gISKeyboard->GetEntity(0x47, sNumHomeKey);
        gISKeyboard->GetEntity(0x4b, sNumLeftKey);
        gISKeyboard->GetEntity(0x4d, sNumRightKey);
        gISKeyboard->GetEntity(0x48, sNumUpKey);
        gISKeyboard->GetEntity(0x50, sNumDownKey);
        gISKeyboard->GetEntity(0x53, sNumDeleteKey);
        gISKeyboard->GetEntity(0x9c, sNumEnterKey);
        gISKeyboard->GetEntity(0x2d, sCutKey);
        gISKeyboard->GetEntity(0x2e, sCopyKey);
        gISKeyboard->GetEntity(0x2f, sPasteKey);
        gISKeyboard->GetEntity(0xd2, sInsertKey);
    }
}

UIControl::~UIControl()
{
    TriggerEventMap::iterator i;
    for (i = mTriggerEvents.begin(); i != mTriggerEvents.end(); ++i) {
        UIEvent *event = (*i).second;
        event->Uninitialize();
        event->Dereference();
    }
    mTriggerEvents.clear();
}

void UIControl::AddIMEResultString(const UWideString &)
{
}

void UIControl::CaptureKeyboard()
{
    mForm->SetKeyboardCaptured(this);
}

void UIControl::CaptureMouse()
{
    mForm->SetMouseCaptured(this);
}

S32 UIControl::CopyData()
{
    if (mHasBackground) {
        mCopiedHasBackground = true;
        mCopiedBackground = mBackground;
    } else {
        mCopiedHasBackground = false;
    }
    if (mIsAlwaysDirty)
        SetDirty(true);
    else
        UIControl::SetDirty(false);
    mCopiedBorderOpacity = mBorderOpacity;
    mCopiedBorderType = mBorderType;
    mCopiedDrawRectangle = mRectangle;
    mDrawCount = mForm->GetManager()->GetNumberOfSurfaces();
    return keseOK;
}

bool UIControl::DeleteKeyPressed()
{
    return sDeleteKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumDeleteKey->GetValue() != 0);
}

bool UIControl::DownKeyPressed()
{
    return sDownKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumDownKey->GetValue() != 0);
}

// lines one pixel wide, from the outside to the inside
S32 UIControl::DrawBorder(const GERectangle &rectangle, U32 thickness)
{
    S32 result = keseOK;
    GELine line;
    GEColor *leftTop;
    GEColor *rightBottom;
    U32 i;

    if (thickness > 0) {
        line.SetOpacity(mCopiedBorderOpacity);
        if (mCopiedBorderType == kBorderSunken) {
            leftTop = &sDarkBorder;
            rightBottom = &sLightBorder;
        } else {
            leftTop = &sLightBorder;
            rightBottom = &sDarkBorder;
        }
        for (i = 0; i < thickness; i++) {
            line.SetColor(*leftTop);
            line.SetStartPoint(GE2DPoint(rectangle.GetLeft(), rectangle.GetTop() + i));
            line.SetEndPoint(GE2DPoint(rectangle.GetRight() + 1.0f - i, rectangle.GetTop() + i));
            result = mForm->GetManager()->GetRasterizer()->Draw(&line, 1, mForm->GetManager()->GetScreen());
        }
        for (i = 0; i < thickness; i++) {
            line.SetColor(*rightBottom);
            line.SetStartPoint(GE2DPoint(rectangle.GetLeft() + i, rectangle.GetBottom() - i));
            line.SetEndPoint(GE2DPoint(rectangle.GetRight() + 1.0f, rectangle.GetBottom() - i));
            result = mForm->GetManager()->GetRasterizer()->Draw(&line, 1, mForm->GetManager()->GetScreen());
        }
        for (i = 0; i < thickness; i++) {
            line.SetColor(*leftTop);
            line.SetStartPoint(GE2DPoint(rectangle.GetLeft() + i, rectangle.GetTop()));
            line.SetEndPoint(GE2DPoint(rectangle.GetLeft() + i, rectangle.GetBottom() + 1.0f - i));
            result = mForm->GetManager()->GetRasterizer()->Draw(&line, 1, mForm->GetManager()->GetScreen());
        }
        for (i = 0; i < thickness; i++) {
            line.SetColor(*rightBottom);
            line.SetStartPoint(GE2DPoint(rectangle.GetRight() - i, rectangle.GetTop() + i));
            line.SetEndPoint(GE2DPoint(rectangle.GetRight() - i, rectangle.GetBottom() + 1.0f));
            result = mForm->GetManager()->GetRasterizer()->Draw(&line, 1, mForm->GetManager()->GetScreen());
        }
    }
    return result;
}

S32 UIControl::DrawPolygons()
{
    if (mCopiedHasBackground)
        mForm->GetManager()->GetRasterizer()->Draw(&mCopiedBackground, mForm->GetManager()->GetScreen());
    return DrawBorder(mCopiedDrawRectangle, mBorderThickness);
}

bool UIControl::EnterKeyPressed()
{
    return sEnterKey->JustUnpressed() || sNumEnterKey->JustUnpressed();
}

bool UIControl::EndKeyPressed()
{
    return sEndKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumEndKey->GetValue() != 0);
}

void UIControl::FireTriggerEvent(U32 trigger)
{
    UIEvent *event = GetTriggerEvent(trigger);
    if (event != 0)
        mForm->GetManager()->AddEventToTrigger(event, mForm, this);
}

GESurface *UIControl::GetDrawingSurface() const
{
    return mForm->GetManager()->GetDrawingSurface();
}

// The control its form has at its index is asked for: a part of another one,
// such as a scroll bar's button, has the index of that.
bool UIControl::GetHasKeyboardCapture() const
{
    return mForm->GetControl(mIndex) == mForm->GetKeyboardCaptured();
}

bool UIControl::GetHasMouseCapture() const
{
    return mForm->GetControl(mIndex) == mForm->GetMouseCaptured();
}

bool UIControl::GetHelpString(UWideString &text) const
{
    bool hasText = false;
    if (mStringTableID > 0) {
        mForm->GetManager()->GetStringTable()->GetString(mStringTableID, text);
        hasText = true;
    }
    return hasText;
}

bool UIControl::GetLeftMouseButtonDown() const
{
    return mForm->GetControl(mIndex)->mIsLeftMouseButtonDown;
}

const GE2DPoint &UIControl::GetMouseLocation() const
{
    return mForm->GetMouseLocation();
}

GERasterizer *UIControl::GetRasterizer() const
{
    return mForm->GetManager()->GetRasterizer();
}

bool UIControl::GetRightMouseButtonDown() const
{
    return mForm->GetControl(mIndex)->mIsRightMouseButtonDown;
}

U32 UIControl::GetScreenIndex() const
{
    return mForm->GetManager()->GetScreen();
}

SESoundManager *UIControl::GetSoundManager() const
{
    return mForm->GetManager()->GetSoundManager();
}

UIEvent *UIControl::GetTriggerEvent(U32 trigger)
{
    TriggerEventMap::iterator found = mTriggerEvents.find(trigger);
    if (found != mTriggerEvents.end())
        return (*found).second;
    return 0;
}

bool UIControl::HomeKeyPressed()
{
    return sHomeKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumHomeKey->GetValue() != 0);
}

bool UIControl::LeftKeyPressed()
{
    return sLeftKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumLeftKey->GetValue() != 0);
}

void UIControl::ReleaseCapturedKeyboard()
{
    if (mForm->GetKeyboardCaptured() == this)
        mForm->SetKeyboardCaptured(0);
}

void UIControl::ReleaseCapturedMouse()
{
    if (mForm->GetMouseCaptured() == this)
        mForm->SetMouseCaptured(0);
}

bool UIControl::RightKeyPressed()
{
    return sRightKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumRightKey->GetValue() != 0);
}

// half a pixel larger on each side
void UIControl::SetBgRectangle(const GERectangle &rectangle)
{
    mBackground.SetRectangle(GERectangle(GE2DPoint(rectangle.GetLeft() - 0.5f, rectangle.GetTop() - 0.5f),
                                         GE2DPoint(rectangle.GetRight() + 0.5f, rectangle.GetBottom() + 0.5f)));
}

void UIControl::SetDirty(bool isDirty)
{
    if (isDirty) {
        UIControl *control = mForm->GetControl(mIndex);
        if (control != 0 && this != control)
            control->SetDirty(true);
        else
            mIsDirty = true;
    } else {
        mIsDirty = false;
    }
}

void UIControl::SetDisplayMode(U32 mode)
{
    if (mDisplayMode != mode) {
        mDrawCount = 0;
        if (mode == kDisplayHidden && mForm->GetEntityGroupById(mID)->GetIsEnabled()
            && mForm == mForm->GetManager()->GetCurrentForm()) {
            HideControl();
            mForm->GetManager()->AddDirtyRectangle(mRectangle, mForm);
            if (mForm->GetTabbingOn() && mForm->GetTabStop() == mIndex)
                mForm->Tab();
        } else if (mForm->GetEntityGroupById(mID)->GetIsEnabled()) {
            SetDirty(true);
        }
    }
    mDisplayMode = mode;
}

void UIControl::SetLocation(const GE2DPoint &location)
{
    UIControl *control = mForm->GetControl(mIndex);
    float x = location.GetX() - mRectangle.GetLeft();
    float y = location.GetY() - mRectangle.GetTop();
    UIEntityGroup *group = mForm->GetEntityGroupById(mID);
    if (control != 0 && control == this && control->mDisplayMode == kDisplayShown && group->GetIsEnabled())
        mForm->GetManager()->AddDirtyRectangle(mRectangle, mForm);
    float left = mRectangle.GetLeft() + x;
    float top = mRectangle.GetTop() + y;
    float right = mRectangle.GetRight() + x;
    float bottom = mRectangle.GetBottom() + y;
    mRectangle = GERectangle(left, top, right, bottom);
    mBackground.SetRectangle(GERectangle(GE2DPoint(mRectangle.GetLeft() - 0.5f, mRectangle.GetTop() - 0.5f),
                                         GE2DPoint(mRectangle.GetRight() + 0.5f, mRectangle.GetBottom() + 0.5f)));
    SetDirty(true);
}

void UIControl::SetRectangle(const GERectangle &rectangle)
{
    UIControl *control = mForm->GetControl(mIndex);
    UIEntityGroup *group = mForm->GetEntityGroupById(mID);
    if (control != 0 && control == this && control->mDisplayMode == kDisplayShown && group->GetIsEnabled())
        mForm->GetManager()->AddDirtyRectangle(control->mRectangle, mForm);
    mRectangle = rectangle;
    SetLocation(rectangle.GetTopLeft());
    mBackground.SetRectangle(GERectangle(GE2DPoint(mRectangle.GetLeft() - 0.5f, mRectangle.GetTop() - 0.5f),
                                         GE2DPoint(mRectangle.GetRight() + 0.5f, mRectangle.GetBottom() + 0.5f)));
}

void UIControl::SetTriggerEvent(U32 trigger, UIEvent *event)
{
    TriggerEventMap::iterator found = mTriggerEvents.find(trigger);
    if (found != mTriggerEvents.end()) {
        UIEvent *old = (*found).second;
        old->Uninitialize();
        old->Dereference();
        mTriggerEvents.erase(found);
    }
    if (event != 0) {
        event->Reference();
        event->Initialize();
        mTriggerEvents.insert(TriggerEventMap::value_type(trigger, event));
    }
}

bool UIControl::ShiftKeyPressed()
{
    if (UIForm::sShiftKey->JustPressed() || UIForm::sShiftKey->GetValue() != 0)
        return true;
    return false;
}

S32 UIControl::UpdateMouse(const GE2DPoint &location)
{
    if (UIManager::GetLMouseButton()->JustDoublePressed()) {
        MouseLButtonDoublePressed();
    } else if (mIsLeftMouseButtonDown
               && (UIManager::GetLMouseButton()->JustUnpressed() || UIManager::GetLMouseButton()->GetValue() == 0)) {
        mIsLeftMouseButtonDown = false;
        MouseLButtonUp();
    } else if (UIManager::GetLMouseButton()->JustPressed()) {
        mIsLeftMouseButtonDown = true;
        MouseLButtonDown();
    }
    if (mIsRightMouseButtonDown
        && (UIManager::GetRMouseButton()->JustUnpressed() || UIManager::GetRMouseButton()->GetValue() == 0)) {
        mIsRightMouseButtonDown = false;
        MouseRButtonUp();
    } else if (UIManager::GetRMouseButton()->JustPressed()) {
        mIsRightMouseButtonDown = true;
        MouseRButtonDown();
    }
    return MouseMove(location);
}

bool UIControl::UpKeyPressed()
{
    return sUpKey->GetValue() != 0 || (UIForm::GetNumLockOff() && sNumUpKey->GetValue() != 0);
}
