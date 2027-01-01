#include "UIForm.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "GEBitmap.h"
#include "GERasterizer.h"
#include "GERhombus.h"
#include "GEText.h"
#include "GETexture.h"
#include "GEWindow.h"
#include "InputSystem.h"
#include "ISKeyboard.h"
#include "ISMouse.h"
#include "TSScheduler.h"
#include "UIBackground.h"
#include "UIControlsTable.h"
#include "UIEMouseWheelScroll.h"
#include "UIFormManager.h"
#include "UIHotKey.h"
#include "UIManager.h"
#include "UIRadioButton.h"
#include "UIIMECandidate.h"
#include "UITextLabel.h"

#include <algorithm>
#include <mbstring.h>

#define THIS_FILE ES_SOURCE("User Interface\\UIForm.cpp")

ISEntity *UIForm::sTabKey;
ISEntity *UIForm::sShiftKey;

// The least first: the form asks them from the last to the first, so those that
// always fire come first, then those with the most modifiers. The name is the
// original's (RTTI).
class UIHotKeySorter {
public:
    virtual ~UIHotKeySorter() {}

    bool operator()(UIHotKey *const &a, UIHotKey *const &b)
    {
        bool result;

        if (a->GetAlwaysFire() && !b->GetAlwaysFire())
            result = false;
        else if (b->GetAlwaysFire() && !a->GetAlwaysFire())
            result = true;
        else
            result = a->GetKeyCount() < b->GetKeyCount();
        return result;
    }
};

UIForm::UIForm(U32 controlCount, U32 controlGroupCount, UIManager *manager, U32 formID, bool useGDIForText)
{
    mManager = manager;
    mControlCount = controlCount;
    mControlGroupCount = controlGroupCount;
    mFormID = formID;
    mIsTabbingOn = false;
    mUseToolTips = false;
    mHasToolTipShadow = false;
    mHelpTextTimeDelay = 0;
    mOpenTime = 0;
    mUseGDIForText = useGDIForText;
    mUseExclusiveCoords = false;
    Init();
}

UIForm::UIForm(UIManager *manager, const UIDbDataForms &data, bool useGDIForText)
{
    mManager = manager;
    mControlCount = data.mControlCount;
    mControlGroupCount = data.mControlGroupCount;
    mFormID = data.mID;
    mHasToolTipShadow = mUseToolTips = data.mUseToolTips;
    mHelpTextTimeDelay = data.mHelpTextTimeDelay;
    mMusicFileName = data.mMusicFileName;
    _mbslwr((unsigned char *)(const char *)mMusicFileName);
    Init();
    mLayout.SetLeft(data.mLeftType, data.mLeft);
    mLayout.SetTop(data.mTopType, data.mTop);
    mLayout.SetRight(data.mRightType, data.mRight);
    mLayout.SetBottom(data.mBottomType, data.mBottom);
    mDesignedHeight = data.mDesignedHeight;
    mDesignedWidth = data.mDesignedWidth;
    mUseGDIForText = useGDIForText;
    mUseExclusiveCoords = data.mUseExclusiveCoords;
    SetTabbing(data.mIsTabbingOn);
}

UIForm::~UIForm()
{
    S32 i;

    SetFormCloseEvent(0);
    SetFormOpenEvent(0);
    SetFormKeyboardCapturedEvent(0);
    SetFormUpdateEvent(0);
    SetMouseLeftButtonDoublePressedEvent(0);
    SetMouseLeftButtonPressedEvent(0);
    SetMouseLeftButtonUnpressedEvent(0);
    SetMouseMiddleButtonDoublePressedEvent(0);
    SetMouseMiddleButtonPressedEvent(0);
    SetMouseMiddleButtonUnpressedEvent(0);
    SetMouseMoveEvent(0);
    SetMouseRightButtonDoublePressedEvent(0);
    SetMouseRightButtonPressedEvent(0);
    SetMouseRightButtonUnpressedEvent(0);
    SetMouseWheelMoveEvent(0);
    SetFormActivateEvent(0);
    SetFormDeactivateEvent(0);
    SetFormOpenEvent(0);
    SetFormCloseEvent(0);
    mDefaultMouseWheelMoveEvent->Dereference();
    RemoveAllHotKeys();
    i = mControlGroupCount;
    while (--i >= 0) {
        delete mEntityGroups[i];
        mEntityGroups[i] = 0;
    }
    delete[] mEntityGroups;
    for (i = 0; i < (S32)mBackgrounds.size(); i++) {
        delete mBackgrounds[i];
        mBackgrounds[i] = 0;
    }
    for (i = mDatabaseControls.size() - 1; i >= 0; i--) {
        UIControlsTable *table = UIControlsTable::GetUIControlsTable(mDatabaseControls[i].mTableIndex);
        if (table != 0 && table->GetFormIndex() < (S32)mControlCount)
            delete mControls[table->GetFormIndex()];
    }
    delete mHelpTextTimer;
    delete[] mControls;
    delete[] mDrawControls;
    delete mFormManager;
    if (mText != 0) {
        delete mText;
        mText = 0;
    }
    TSScheduler::DestroyCriticalSection(mDrawBackgroundLock);
}

void UIForm::Activate()
{
    if (mMusicFileName.GetLength() > 0) {
        if (mMusicFileName == "none")
            mManager->StopMusic();
        else
            mManager->StartMusic(mMusicFileName);
    }
    SetTabStop(mTabStop);
    if (mFormActivateEvent != 0)
        mFormActivateEvent->ProcessEvent(this, 0);
}

void UIForm::AddBackground(UIBackground *background)
{
    U32 priority = background->GetDrawPriority();
    U32 i;
    for (i = 0; i < mBackgrounds.size(); i++)
        if (priority <= mBackgrounds[i]->GetDrawPriority())
            break;
    mBackgrounds.insert(mBackgrounds.begin() + i, background);
}

void UIForm::AddClipRectangle(const GERectangle &rectangle)
{
    mClipRectangles.push_back(rectangle);
}

void UIForm::AddControl(UIControl *control, U32 group)
{
    if (mControls[control->GetIndex()] == 0)
        mControls[control->GetIndex()] = control;
    mEntityGroups[group]->AddEntity(control);
}

// cut into pieces where another one covers it
void UIForm::AddCopyDirtyRectangle(const GERectangle &rectangle)
{
    bool isNew = true;
    for (U32 i = 0; i < mCopiedDirtyRectangles.size(); i++) {
        if (rectangle.Contains(mCopiedDirtyRectangles[i])) {
            mCopiedDirtyRectangles.erase(mCopiedDirtyRectangles.begin() + i);
            AddCopyDirtyRectangle(rectangle);
            isNew = false;
            break;
        } else if (mCopiedDirtyRectangles[i].Contains(rectangle)) {
            isNew = false;
            break;
        } else if (mCopiedDirtyRectangles[i].Intersects(rectangle)) {
            if (rectangle.GetRight() > mCopiedDirtyRectangles[i].GetRight() + 1.0f)
                AddCopyDirtyRectangle(GERectangle(mCopiedDirtyRectangles[i].GetRight() + 1.0f, rectangle.GetTop(),
                                                  rectangle.GetRight(), rectangle.GetBottom()));
            if (rectangle.GetLeft() < mCopiedDirtyRectangles[i].GetLeft() - 1.0f)
                AddCopyDirtyRectangle(GERectangle(rectangle.GetLeft(), rectangle.GetTop(),
                                                  mCopiedDirtyRectangles[i].GetLeft() - 1.0f, rectangle.GetBottom()));
            if (rectangle.GetTop() < mCopiedDirtyRectangles[i].GetTop() - 1.0f)
                AddCopyDirtyRectangle(GERectangle(rectangle.GetLeft(), rectangle.GetTop(), rectangle.GetRight(),
                                                  mCopiedDirtyRectangles[i].GetTop() - 1.0f));
            if (rectangle.GetBottom() > mCopiedDirtyRectangles[i].GetBottom() + 1.0f)
                AddCopyDirtyRectangle(GERectangle(rectangle.GetLeft(), mCopiedDirtyRectangles[i].GetBottom() + 1.0f,
                                                  rectangle.GetRight(), rectangle.GetBottom()));
            isNew = false;
            break;
        }
    }
    if (isNew)
        mCopiedDirtyRectangles.push_back(rectangle);
}

#ifdef PORT
U32 UIForm::AddControlPlace()
{
    UIControl **controls = new UIControl *[mControlCount + 1];
    UIControl **drawControls = new UIControl *[mControlCount + 1];
    std::copy(mControls, mControls + mControlCount, controls);
    std::copy(mDrawControls, mDrawControls + mControlCount, drawControls);
    controls[mControlCount] = drawControls[mControlCount] = 0;
    delete[] mControls;
    delete[] mDrawControls;
    mControls = controls;
    mDrawControls = drawControls;
    return mControlCount++;
}

UIControlsTable *UIForm::GetDatabaseControl(U32 index) const
{
    for (U32 i = 0; i < mDatabaseControls.size(); i++) {
        UIControlsTable *table = UIControlsTable::GetUIControlsTable(mDatabaseControls[i].mTableIndex);
        if (table != 0 && table->GetFormIndex() == (S32)index)
            return table;
    }
    return 0;
}
#endif

void UIForm::AddDrawControl(U32 index)
{
    mDrawControls[index] = mControls[index];
}

void UIForm::AddDirtyRectangle(const GERectangle &rectangle)
{
    bool isNew = true;
    DirtyRectangle dirty;
    DirtyRectangle old;
    U32 count;

    if (mPopup != 0 && rectangle.Intersects(mPopup->GetRectangle()))
        mPopup->SetDirty(true);
    dirty.mDrawCount = mManager->GetNumberOfSurfaces();
    dirty.mRectangle = rectangle;
    count = mDirtyRectangles.size();
    while (count-- != 0) {
        old = mDirtyRectangles.front();
        mDirtyRectangles.pop_front();
        if (old.mRectangle.Contains(dirty.mRectangle) && old.mDrawCount == dirty.mDrawCount) {
            mDirtyRectangles.push_back(old);
            isNew = false;
        } else if (!dirty.mRectangle.Contains(old.mRectangle)) {
            mDirtyRectangles.push_back(old);
        }
    }
    if (isNew)
        mDirtyRectangles.push_back(dirty);
}

void UIForm::AddHotKey(const UIHotKey &hotKey, U32 group)
{
    UIHotKey *added = new UIHotKey(this, hotKey);
    if (mGroupHotKeys.size() <= group)
        mGroupHotKeys.resize(group + 1);
    mGroupHotKeys[group].push_back(added);
    std::sort(mGroupHotKeys[group].begin(), mGroupHotKeys[group].end(), UIHotKeySorter());
    mHotKeys.push_back(added);
    std::sort(mHotKeys.begin(), mHotKeys.end(), UIHotKeySorter());
}

void UIForm::AddHotKey(U32 key, U32 modifier1, U32 modifier2, U32 modifier3, UIEvent *justPressed, UIEvent *pressed,
                       UIEvent *justUnpressed, UIEvent *doublePressed, U32 group, bool alwaysFire)
{
    UIHotKey hotKey;

    hotKey.SetForm(this);
    hotKey.SetKey(key);
    if (modifier1 < UIHotKey::kNoKey)
        hotKey.SetModifier(modifier1, 0);
    if (modifier2 < UIHotKey::kNoKey)
        hotKey.SetModifier(modifier2, 1);
    if (modifier3 < UIHotKey::kNoKey)
        hotKey.SetModifier(modifier3, 2);
    if (justPressed != 0) {
        hotKey.SetJustPressedEvent(justPressed);
        justPressed->Dereference();
    }
    if (pressed != 0) {
        hotKey.SetPressedEvent(pressed);
        pressed->Dereference();
    }
    if (justUnpressed != 0) {
        hotKey.SetJustUnpressedEvent(justUnpressed);
        justUnpressed->Dereference();
    }
    if (doublePressed != 0) {
        hotKey.SetDoublePressedEvent(doublePressed);
        doublePressed->Dereference();
    }
    hotKey.SetAlwaysFire(alwaysFire);
    AddHotKey(hotKey, group);
}

void UIForm::AddIMEResultString(const UWideString &text)
{
    if (mKeyboardCaptured != 0)
        mKeyboardCaptured->AddIMEResultString(text);
}

S32 UIForm::ChangeIMECompositionString(const UWideString &text, const UString &attributes, U32 cursor)
{
    S32 result = keseOK;
    if (mKeyboardCaptured != 0)
        result = mKeyboardCaptured->ChangeIMECompositionString(text, attributes, cursor);
    return result;
}

// from any of a group of radio buttons to the one that's checked
void UIForm::CheckedRadioButton(S32 &index)
{
    S32 i = index;
    if (mControls[i]->GetType() == kControlRadioButton && !((UIRadioButton *)mControls[i])->GetIsChecked()) {
        while (--i >= 0 && mControls[i] != 0 && mControls[i]->GetType() == kControlRadioButton) {
            if (((UIRadioButton *)mControls[i])->GetIsChecked()) {
                index = i;
                break;
            }
        }
        if (i != index) {
            for (i = index + 1; i < (S32)mControlCount && mControls[i] != 0
                 && mControls[i]->GetType() == kControlRadioButton; i++) {
                if (((UIRadioButton *)mControls[i])->GetIsChecked()) {
                    index = i;
                    break;
                }
            }
        }
    }
}

void UIForm::Close()
{
    U32 i;

    if (mFormCloseEvent != 0)
        mFormCloseEvent->ProcessEvent(this, 0);
    SetAllControlsDirty();
    for (i = 0; i < mControlCount; i++)
        mDrawControls[i] = 0;
    mCopiedPopup = 0;
    for (i = 0; i < mBackgrounds.size(); i++)
        mBackgrounds[i]->Close();
    mManager->ProcessAllEventsForForm(this);
    for (i = 0; i < mDatabaseControls.size(); i++) {
        UIControlsTable *table = UIControlsTable::GetUIControlsTable(mDatabaseControls[i].mTableIndex);
        if (table != 0 && mDatabaseControls[i].mControl != 0)
            RemoveControl(mDatabaseControls[i].mControl, table->GetGroup());
        if (mDatabaseControls[i].mControl != 0)
            delete mDatabaseControls[i].mControl;
        mDatabaseControls[i].mControl = 0;
    }
}

S32 UIForm::CloseIMECompositionString()
{
    S32 result = keseOK;
    if (mKeyboardCaptured != 0)
        result = mKeyboardCaptured->CloseIMECompositionString();
    return result;
}

S32 UIForm::Create(FSFileSpec &file, UIManager *manager)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            UIDbDataForms data;
            result = file.Read((unsigned char *)&data, sizeof(data), read);
            if (data.mID > 0) {
                UIForm *form = manager->CreateForm(data);
                manager->AddForm(form);
                form->GetEntityGroup(0)->Enable();
            }
        }
    }
    file.Close();
    return result;
}

void UIForm::Deactivate()
{
    if (mFormDeactivateEvent != 0)
        mFormDeactivateEvent->ProcessEvent(this, 0);
    SetPopup(0);
    if (mHelpTextLabel != 0)
        mHelpTextLabel->SetDisplayMode(kDisplayHidden);
    mHelpTextTimer->Stop();
    if (mMouseCaptured != 0) {
        mMouseCaptured->ReleaseCapturedMouse();
        mMouseCaptured = 0;
    }
    if (mKeyboardCaptured != 0) {
        mKeyboardCaptured->ReleaseCapturedKeyboard();
        mKeyboardCaptured = 0;
    }
    mMouseOverControl = 0;
}

S32 UIForm::CopyData()
{
    DirtyRectangle dirty;
    S32 result = keseOK;
    S32 i;
    S32 j;
    U32 count;

    if (mFormUpdateEvent != 0)
        result = mFormUpdateEvent->ProcessEvent(this, 0);
    if (GetShouldFadeIn()) {
        mFadeOpacity = GetHowLongHasFormBeenOpen() * 0.0014285714f;
        mFadeOpacity = max(min(mFadeOpacity, 1.0f), 0.0f);
        SetAllControlsDirty();
        mManager->AddDirtyRectangle(mRectangle, this);
    } else {
        mFadeOpacity = 1.0f;
    }
    i = mControlGroupCount;
    while (--i >= 0) {
        UIEntityGroup *group = mEntityGroups[i];
        if (group->GetIsEnabled()) {
            for (j = group->GetEntityCount() - 1; j >= 0; j--) {
                UIControl *control = (UIControl *)group->GetEntity(j);
                if (control->GetDisplayMode() == kDisplayShown) {
                    if (control->GetIsDirty()) {
                        mManager->AddDirtyRectangle(control->GetRectangle(), this);
                        if (mPopup != 0
                            && (control == mPopup || control->GetRectangle().Intersects(mPopup->GetRectangle()))) {
                            mCopiedPopupRectangle = mPopup->GetRectangle();
                            mPopupDrawCount = mManager->GetNumberOfSurfaces();
                        }
                        result = control->CopyData();
                    }
                    if (control->GetDrawCount() > 0 && control != mPopup)
                        AddDrawControl(control->GetIndex());
                }
            }
        }
    }
    if (mPopup != 0 && mPopupDrawCount > 0)
        mCopiedPopup = mPopup;
    count = mDirtyRectangles.size();
    while (count-- != 0) {
        dirty = mDirtyRectangles.front();
        mDirtyRectangles.pop_front();
        AddCopyDirtyRectangle(dirty.mRectangle);
        if (--dirty.mDrawCount != 0)
            mDirtyRectangles.push_back(dirty);
    }
    if (mHelpTextLabel != 0 && mMouseOverControl != 0)
        UpdateHelpText(false);
    return result;
}

S32 UIForm::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    for (U32 i = 0; i < mBackgrounds.size(); i++) {
        if (mBackgrounds[i]->GetIsVisible() && rectangle.Intersects(mBackgrounds[i]->GetRectangle()))
            result = mBackgrounds[i]->DrawBackground(rectangle);
    }
    return result;
}

S32 UIForm::DrawBackground(GEBitmap *bitmap, const GERectangle &rectangle, const GE2DPoint &location)
{
    GETextureCoordinate leftTop;
    GETextureCoordinate rightBottom;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    float width = (KEPT)bitmap->GetTexture(mManager->GetScreen())->GetSurface()->GetWidth();
    float height = (KEPT)bitmap->GetTexture(mManager->GetScreen())->GetSurface()->GetHeight();
    GERectangle part;

    part = rectangle;
    part.SetRight(part.GetRight() + 1.0f);
    part.SetBottom(part.GetBottom() + 1.0f);
    leftTop.SetU(part.GetLeft() / width);
    leftTop.SetV(part.GetTop() / height);
    rightBottom.SetU(part.GetRight() / width);
    rightBottom.SetV(part.GetBottom() / height);
    rightTop.SetU(rightBottom.GetU());
    rightTop.SetV(leftTop.GetV());
    leftBottom.SetU(leftTop.GetU());
    leftBottom.SetV(rightBottom.GetV());
    bitmap->SetLocation(location);
    bitmap->SetXYScale(part.GetWidth() / width, part.GetHeight() / height);
    bitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    return mManager->GetRasterizer()->Draw(bitmap, mManager->GetScreen());
}

S32 UIForm::DrawBackground(GEBitmap *bitmap, const GERectangle &rectangle, const GERectangle &textureRectangle,
                           const GERectangle &whole)
{
    GERectangle tile;
    GERectangle clipped;
    GE2DPoint location;

    if (rectangle.And(whole, clipped)) {
        U32 width = UMFloor(textureRectangle.GetWidth());
        U32 height = UMFloor(textureRectangle.GetHeight());
        U32 firstRow = UMFloor((clipped.GetTop() - whole.GetTop()) / height);
        U32 lastRow = UMFloor((clipped.GetBottom() - whole.GetTop()) / height);
        U32 firstColumn = UMFloor((clipped.GetLeft() - whole.GetLeft()) / width);
        U32 lastColumn = UMFloor((clipped.GetRight() - whole.GetLeft()) / width);
        for (U32 row = firstRow; row <= lastRow; row++) {
            for (U32 column = firstColumn; column <= lastColumn; column++) {
                float left = whole.GetLeft() + column * width;
                float top = whole.GetTop() + row * height;
                tile = GERectangle(GE2DPoint(left, top), GE2DPoint(left + width, top + height));
                if (tile.And(clipped) && tile.GetWidth() > 0.0f && tile.GetHeight() > 0.0f) {
                    location = tile.GetTopLeft();
                    GE2DPoint origin = textureRectangle.GetTopLeft();
                    tile.SetLeft(tile.GetLeft() + origin.GetX() - left);
                    tile.SetRight(tile.GetRight() + origin.GetX() - left);
                    tile.SetBottom(tile.GetBottom() + origin.GetY() - top);
                    tile.SetTop(tile.GetTop() + origin.GetY() - top);
                    DrawBackground(bitmap, tile, location);
                }
            }
        }
    }
    return keseOK;
}

// The text is drawn as GDI does, straight on the surface, so what's over the
// control has to be left out.
S32 UIForm::DrawClippedText(const GERectangle &rectangle, GEText *text, UIControl *control)
{
    std::vector<GERectangle> parts;
    std::vector<GERectangle> rest;
    S32 result = keseOK;
    U32 i;

    if (mClipRectangles.size() == 0) {
        if (mCopiedPopup == 0) {
            if (!mManager->GetDrawCandidateWindow()) {
                result = mManager->GetRasterizer()->Draw(text, rectangle, GetManager()->GetDrawingSurface());
            } else if (!rectangle.Intersects(mManager->GetCandidateWindow()->GetIMECopyCandidateRectangle())) {
                result = mManager->GetRasterizer()->Draw(text, rectangle, mManager->GetDrawingSurface());
            } else {
                rectangle.RemoveIntersectingRectangle(GetManager()->GetCandidateWindow()->GetIMECopyCandidateRectangle(), parts);
                for (i = 0; i < parts.size() && result == keseOK; i++)
                    result = mManager->GetRasterizer()->Draw(text, parts[i], mManager->GetDrawingSurface());
            }
        } else if ((control != 0 && mCopiedPopup == mControls[control->GetIndex()])
                   || !rectangle.Intersects(mCopiedPopup->GetRectangle())) {
            result = mManager->GetRasterizer()->Draw(text, rectangle, mManager->GetDrawingSurface());
        } else {
            rectangle.RemoveIntersectingRectangle(mCopiedPopup->GetCopiedDrawRectangle(), parts);
            for (i = 0; i < parts.size() && result == keseOK; i++)
                result = mManager->GetRasterizer()->Draw(text, parts[i], mManager->GetDrawingSurface());
        }
    } else {
        bool isClipped = false;
        for (i = 0; i < mClipRectangles.size(); i++) {
            if (rectangle.Intersects(mClipRectangles[i])) {
                if (!isClipped) {
                    parts.push_back(rectangle);
                    isClipped = true;
                }
                rest.clear();
                for (U32 j = 0; j < parts.size(); j++)
                    parts[j].RemoveIntersectingRectangle(mClipRectangles[i], rest);
                parts.clear();
                parts = rest;
            }
        }
        if (!isClipped) {
            result = mManager->GetRasterizer()->Draw(text, rectangle, mManager->GetDrawingSurface());
        } else {
            for (i = 0; i < parts.size() && result == keseOK; i++)
                result = mManager->GetRasterizer()->Draw(text, parts[i], mManager->GetDrawingSurface());
        }
    }
    return result;
}

S32 UIForm::DrawPolygons()
{
    GERectangle shadow;
    GERhombus rhombus;
    S32 result = keseOK;
    S32 i;
    S32 count;

    mDrawBackgroundLock->Enter();
    for (i = 0; i < (S32)mCopiedDirtyRectangles.size(); i++)
        DrawBackground(mCopiedDirtyRectangles[i]);
    mCopiedDirtyRectangles.clear();
    mDrawBackgroundLock->Leave();
    count = mControlCount;
    for (i = 0; i < count; i++)
        if (mDrawControls[i] != 0)
            result = mDrawControls[i]->DrawPolygons();
    if (mCopiedPopup != 0) {
        if (mHasToolTipShadow && mHelpTextLabel == mCopiedPopup) {
            GetToolTipShadowRectangle(mCopiedPopup->GetRectangle(), shadow);
            rhombus.SetColor(((UITextLabel *)mCopiedPopup)->GetGEText()->GetFgColor());
            rhombus.SetOpacity(0.4f);
            rhombus.SetRectangle(shadow);
            mManager->GetRasterizer()->Draw(&rhombus, mManager->GetScreen());
        }
        result = mCopiedPopup->DrawPolygons();
    }
    return result;
}

S32 UIForm::DrawText()
{
    S32 result = keseOK;
    S32 i = mControlCount;

    if (mCopiedPopup != 0) {
        while (--i >= 0) {
            if (mDrawControls[i] != 0) {
                result = mDrawControls[i]->DrawText();
                mDrawControls[i] = 0;
            }
        }
        if (mCopiedPopup != 0) {
            result = mCopiedPopup->DrawText();
            mPopupDrawCount--;
            mCopiedPopup = 0;
        }
    } else {
        while (--i >= 0) {
            if (mDrawControls[i] != 0) {
                result = mDrawControls[i]->DrawText();
                mDrawControls[i] = 0;
            }
        }
    }
    return result;
}

// The one after the last that's free: all after that are taken, so what it
// gives is taken, too.
bool UIForm::GetAvailableIndex(U32 &index) const
{
    bool isAvailable = false;
    for (S32 i = mControlCount - 1; i >= 0; i--) {
        if (mControls[i] == 0) {
            if (i + 1 != mControlCount) {
                isAvailable = true;
                index = i + 1;
            }
            break;
        }
    }
    return isAvailable;
}

UIBackground *UIForm::GetBackgroundByID(U32 id) const
{
    UIBackground *background = 0;
    for (U32 i = 0; i < mBackgrounds.size(); i++) {
        if (mBackgrounds[i]->GetBackgroundID() == id) {
            background = mBackgrounds[i];
            break;
        }
    }
    return background;
}

// If there's none, this reads what's before the array.
UIControl *UIForm::GetControlById(U32 id)
{
    S32 i;
    for (i = mControlCount - 1; i >= 0; i--)
        if (mControls[i] != 0 && mControls[i]->GetId() == id)
            break;
#ifdef PORT
    if (i < 0)
        return NULL;
#endif
    return mControls[i];
}

// If there's none, this gives the first group.
UIEntityGroup *UIForm::GetEntityGroupById(U32 id) const
{
    S32 result = kErrorFailed;
    UIEntityGroup *group = 0;
    S32 i = mControlGroupCount;
    while (--i >= 0 && result != keseOK) {
        group = mEntityGroups[i];
        for (S32 j = group->GetEntityCount() - 1; j >= 0; j--) {
            if (group->mEntities[j]->GetType() == kEntityControl
                && ((UIControl *)group->GetEntity(j))->GetId() == id) {
                result = keseOK;
                break;
            }
        }
        if (result == keseOK)
            break;
    }
    return group;
}

bool UIForm::GetShouldFadeIn()
{
    return false;
}

void UIForm::GetToolTipShadowRectangle(const GERectangle &rectangle, GERectangle &shadow)
{
    GE2DPoint topLeft = rectangle.GetTopLeft();
    GE2DPoint bottomRight = rectangle.GetBottomRight();
    GE2DPoint offset(3.0f, 3.0f);
    shadow = GERectangle(topLeft.GetX() + offset.GetX(), topLeft.GetY() + offset.GetY(),
                         bottomRight.GetX() + offset.GetX(), bottomRight.GetY() + offset.GetY());
}

void UIForm::LoadBackgrounds()
{
    for (U32 i = 0; i < mBackgrounds.size(); i++)
        mBackgrounds[i]->LoadBackground();
}

void UIForm::Init()
{
    S32 i;

    mMouseCaptured = 0;
    mKeyboardCaptured = 0;
    mTabStop = 0;
    mPopup = 0;
    mCopiedPopup = 0;
    mFieldAt19a = false;
    mFormCloseEvent = 0;
    mFormOpenEvent = 0;
    mFormUpdateEvent = 0;
    mFormManager = 0;
    mMouseLeftButtonPressedEvent = 0;
    mMouseLeftButtonUnpressedEvent = 0;
    mMouseLeftButtonDoublePressedEvent = 0;
    mMouseMiddleButtonPressedEvent = 0;
    mMouseMiddleButtonUnpressedEvent = 0;
    mMouseMiddleButtonDoublePressedEvent = 0;
    mMouseMoveEvent = 0;
    mMouseRightButtonPressedEvent = 0;
    mMouseRightButtonUnpressedEvent = 0;
    mMouseRightButtonDoublePressedEvent = 0;
    mMouseWheelMoveEvent = 0;
    mFormActivateEvent = 0;
    mFormDeactivateEvent = 0;
    mFormKeyboardCapturedEvent = 0;
    mDefaultMouseWheelMoveEvent = new UIEMouseWheelScroll;
    SetMouseWheelMoveEvent(mDefaultMouseWheelMoveEvent);
    mHelpTextLabel = 0;
    mMouseOverControl = 0;
    mDesignedHeight = 0;
    mDesignedWidth = 0;
    mPopupDrawCount = 0;
    if (sTabKey == 0) {
        gISKeyboard->GetEntity(0x0f, sTabKey);
        gISKeyboard->GetEntity(ISKeyboard::kShiftKey, sShiftKey);
    }
    if (mHelpTextTimeDelay == 0)
        mHelpTextTimeDelay = 1;
    mHelpTextTimer = new TMPoll(mHelpTextTimeDelay, kTimeMilliseconds, false);
    mControls = new UIControl *[mControlCount];
    mDrawControls = new UIControl *[mControlCount];
    i = mControlCount;
    while (--i >= 0) {
        mControls[i] = 0;
        mDrawControls[i] = 0;
    }
    mEntityGroups = new UIEntityGroup *[mControlGroupCount];
    i = mControlGroupCount;
    while (--i >= 0)
        mEntityGroups[i] = new UIEntityGroup;
    mText = 0;
    ES_VERIFY_AT(THIS_FILE, 0x6d5, TSScheduler::CreateCriticalSection(this->mDrawBackgroundLock) == keseOK);
}

void UIForm::Open()
{
    GERectangle screen;
    U32 i;
    GEWindow *window = mManager->GetRasterizer()->GetWindow(mManager->GetScreen());

    screen.SetLeft(0.0f);
    screen.SetTop(0.0f);
    screen.SetRight((KEPT)window->GetWidth() - 1.0f);
    screen.SetBottom((KEPT)window->GetHeight() - 1.0f);
    mLayout.CalculateRectangle(screen, mRectangle, false);
    for (i = 0; i < mBackgrounds.size(); i++)
        mBackgrounds[i]->Open();
    for (i = 0; i < mDatabaseControls.size(); i++) {
        UIControlsTable *table = UIControlsTable::GetUIControlsTable(mDatabaseControls[i].mTableIndex);
        if (table != 0) {
            mDatabaseControls[i].mControl = table->CreateControl(mManager);
            if (mDatabaseControls[i].mControl != 0) {
                AddControl(mDatabaseControls[i].mControl, table->GetGroup());
                mDatabaseControls[i].mControl->SetDisplayMode(table->GetIsVisible() == true);
                if ((table->GetControlType() == kDbHelpLabel || table->GetControlType() == kDbHelpLabelMultiLine)
                    && table->GetIsVisible() == true) {
                    mHelpTextLabel = (UITextLabel *)mDatabaseControls[i].mControl;
                    mDatabaseControls[i].mControl->SetDisplayMode(kDisplayHidden);
                }
                if (table->GetStringTableID() > 0)
                    mDatabaseControls[i].mControl->SetStringTableID(table->GetStringTableID());
            }
        }
        SetTabbing(mIsTabbingOn);
    }
    for (i = 0; i < mDatabaseControls.size(); i++) {
        UIControlsTable *table = UIControlsTable::GetUIControlsTable(mDatabaseControls[i].mTableIndex);
        if (table != 0)
            table->CreateControlEvent(this);
    }
    for (i = 0; i < mEvents.size(); i++) {
        UIEvent *event;
        if ((event = mManager->CreateFormEvent(mEvents[i].mEventID)) != 0) {
            SetFormEvent(mEvents[i].mTrigger, event);
            event->Dereference();
        }
    }
    if (mFormOpenEvent)
        mFormOpenEvent->ProcessEvent(this, 0);
    mOpenTime = TMGetTime();
    SetAllControlsDirty();
}

S32 UIForm::OpenIMECompositionString()
{
    S32 result = kErrorFailed;
    if (mKeyboardCaptured != 0)
        result = mKeyboardCaptured->OpenIMECompositionString();
    return result;
}

void UIForm::RemoveAllHotKeys()
{
    for (U32 i = 0; i < mGroupHotKeys.size(); i++) {
        for (U32 j = 0; j < mGroupHotKeys[i].size(); j++)
            delete mGroupHotKeys[i][j];
        mGroupHotKeys[i].clear();
    }
    mGroupHotKeys.clear();
    mHotKeys.clear();
}

void UIForm::RemoveAllHotKeysForAGroup(U32 group)
{
    if (group < mGroupHotKeys.size()) {
        std::vector<UIHotKey *>::iterator i = mGroupHotKeys[group].begin();
        while (i != mGroupHotKeys[group].end()) {
            std::vector<UIHotKey *>::iterator j = mHotKeys.begin();
            while (j != mHotKeys.end()) {
                if (*i == *j)
                    mHotKeys.erase(j);
                else
                    ++j;
            }
            delete *i;
            mGroupHotKeys[group].erase(i);
        }
        mGroupHotKeys[group].clear();
    }
}

// This never ends: the index of the loop has no sign. And the key isn't deleted.
void UIForm::RemoveHotKey(U32 index, U32 group)
{
    UIHotKey *hotKey = mGroupHotKeys[group][index];
    mGroupHotKeys[group].erase(mGroupHotKeys[group].begin() + index);
#ifdef PORT
    for (S32 i = mHotKeys.size() - 1; i >= 0; i--)
#else
    for (U32 i = mHotKeys.size() - 1; i >= 0; i--)
#endif
        if (hotKey == mHotKeys[i])
            mHotKeys.erase(mHotKeys.begin() + i);
}

void UIForm::RemoveBackground(UIBackground *background)
{
    U32 id = background->GetBackgroundID();
    for (U32 i = 0; i < mBackgrounds.size(); i++) {
        if (id == mBackgrounds[i]->GetBackgroundID()) {
            mBackgrounds.erase(mBackgrounds.begin() + i);
            delete background;
            break;
        }
    }
}

void UIForm::RedrawIntersectControls(const GERectangle &rectangle)
{
    for (S32 i = mControlGroupCount - 1; i >= 0; i--) {
        UIEntityGroup *group = mEntityGroups[i];
        if (group->GetIsEnabled()) {
            for (S32 j = group->GetEntityCount() - 1; j >= 0; j--) {
                UIControl *control = (UIControl *)group->GetEntity(j);
                if (control->UIEntity::GetType() == kEntityControl && control->GetDisplayMode() != kDisplayHidden
                    && control->GetRectangle().Intersects(rectangle))
                    control->SetDirty(true);
            }
        }
    }
}

void UIForm::RelayoutForm(const GERectangle &screen)
{
    U32 i;

    mLayout.CalculateRectangle(screen, mRectangle, false);
    for (i = 0; i < mBackgrounds.size(); i++)
        mBackgrounds[i]->RelayoutBackground();
    for (i = 0; i < mDatabaseControls.size(); i++) {
        UIControlsTable *table = UIControlsTable::GetUIControlsTable(mDatabaseControls[i].mTableIndex);
        if (table != 0)
            table->RelayoutControl(mDatabaseControls[i].mControl, mManager);
    }
    if (mText != 0) {
        delete mText;
        mText = 0;
    }
}

void UIForm::SetAllControlsDirty()
{
    S32 i = mControlCount;
    while (--i >= 0)
        if (mControls[i] != 0)
            mControls[i]->SetDirty(true);
}

void UIForm::SetFormActivateEvent(UIEvent *event)
{
    if (mFormActivateEvent != 0) {
        mFormActivateEvent->Uninitialize();
        mFormActivateEvent->Dereference();
    }
    mFormActivateEvent = event;
    if (mFormActivateEvent != 0) {
        mFormActivateEvent->Reference();
        mFormActivateEvent->Initialize();
    }
}

void UIForm::SetFormCloseEvent(UIEvent *event)
{
    if (mFormCloseEvent != 0) {
        mFormCloseEvent->Uninitialize();
        mFormCloseEvent->Dereference();
    }
    mFormCloseEvent = event;
    if (mFormCloseEvent != 0) {
        mFormCloseEvent->Reference();
        mFormCloseEvent->Initialize();
    }
}

void UIForm::SetFormDeactivateEvent(UIEvent *event)
{
    if (mFormDeactivateEvent != 0) {
        mFormDeactivateEvent->Uninitialize();
        mFormDeactivateEvent->Dereference();
    }
    mFormDeactivateEvent = event;
    if (mFormDeactivateEvent != 0) {
        mFormDeactivateEvent->Reference();
        mFormDeactivateEvent->Initialize();
    }
}

// the numbers are those of the database
void UIForm::SetFormEvent(U32 trigger, UIEvent *event)
{
    switch (trigger) {
    case 0:
        SetFormOpenEvent(event);
        break;
    case 1:
        SetFormCloseEvent(event);
        break;
    case 2:
        SetMouseLeftButtonPressedEvent(event);
        break;
    case 3:
        SetMouseLeftButtonUnpressedEvent(event);
        break;
    case 4:
        SetMouseLeftButtonDoublePressedEvent(event);
        break;
    case 5:
        SetMouseMiddleButtonPressedEvent(event);
        break;
    case 6:
        SetMouseMiddleButtonUnpressedEvent(event);
        break;
    case 7:
        SetMouseMiddleButtonDoublePressedEvent(event);
        break;
    case 8:
        SetMouseRightButtonPressedEvent(event);
        break;
    case 9:
        SetMouseRightButtonUnpressedEvent(event);
        break;
    case 10:
        SetMouseRightButtonDoublePressedEvent(event);
        break;
    case 11:
        SetMouseMoveEvent(event);
        break;
    case 12:
        SetMouseWheelMoveEvent(event);
        break;
    }
}

void UIForm::SetFormKeyboardCapturedEvent(UIEvent *event)
{
    if (mFormKeyboardCapturedEvent != 0) {
        mFormKeyboardCapturedEvent->Uninitialize();
        mFormKeyboardCapturedEvent->Dereference();
    }
    mFormKeyboardCapturedEvent = event;
    if (mFormKeyboardCapturedEvent != 0) {
        mFormKeyboardCapturedEvent->Reference();
        mFormKeyboardCapturedEvent->Initialize();
    }
}

void UIForm::SetFormOpenEvent(UIEvent *event)
{
    if (mFormOpenEvent != 0) {
        mFormOpenEvent->Uninitialize();
        mFormOpenEvent->Dereference();
    }
    mFormOpenEvent = event;
    if (mFormOpenEvent != 0) {
        mFormOpenEvent->Reference();
        mFormOpenEvent->Initialize();
    }
}

void UIForm::SetFormManager(UIFormManager *manager)
{
    delete mFormManager;
    mFormManager = manager;
}

void UIForm::SetFormUpdateEvent(UIEvent *event)
{
    if (mFormUpdateEvent != 0) {
        mFormUpdateEvent->Uninitialize();
        mFormUpdateEvent->Dereference();
    }
    mFormUpdateEvent = event;
    if (mFormUpdateEvent != 0) {
        mFormUpdateEvent->Reference();
        mFormUpdateEvent->Initialize();
    }
}

void UIForm::SetHotKeyGroupEnabled(U32 group, bool isEnabled)
{
    if (group < mGroupHotKeys.size())
        for (U32 i = 0; i < mGroupHotKeys[group].size(); i++)
            mGroupHotKeys[group][i]->SetEnabled(isEnabled);
}

void UIForm::SetKeyboardCaptured(UIControl *control)
{
    mKeyboardCaptured = control;
    if (mFormKeyboardCapturedEvent != 0)
        mFormKeyboardCapturedEvent->ProcessEvent(this, 0);
}

void UIForm::SetMouseLeftButtonPressedEvent(UIEvent *event)
{
    if (mMouseLeftButtonPressedEvent != 0) {
        mMouseLeftButtonPressedEvent->Uninitialize();
        mMouseLeftButtonPressedEvent->Dereference();
    }
    mMouseLeftButtonPressedEvent = event;
    if (mMouseLeftButtonPressedEvent != 0) {
        mMouseLeftButtonPressedEvent->Reference();
        mMouseLeftButtonPressedEvent->Initialize();
    }
}

void UIForm::SetMouseLeftButtonUnpressedEvent(UIEvent *event)
{
    if (mMouseLeftButtonUnpressedEvent != 0) {
        mMouseLeftButtonUnpressedEvent->Uninitialize();
        mMouseLeftButtonUnpressedEvent->Dereference();
    }
    mMouseLeftButtonUnpressedEvent = event;
    if (mMouseLeftButtonUnpressedEvent != 0) {
        mMouseLeftButtonUnpressedEvent->Reference();
        mMouseLeftButtonUnpressedEvent->Initialize();
    }
}

void UIForm::SetMouseLeftButtonDoublePressedEvent(UIEvent *event)
{
    if (mMouseLeftButtonDoublePressedEvent != 0) {
        mMouseLeftButtonDoublePressedEvent->Uninitialize();
        mMouseLeftButtonDoublePressedEvent->Dereference();
    }
    mMouseLeftButtonDoublePressedEvent = event;
    if (mMouseLeftButtonDoublePressedEvent != 0) {
        mMouseLeftButtonDoublePressedEvent->Reference();
        mMouseLeftButtonDoublePressedEvent->Initialize();
    }
}

void UIForm::SetMouseMiddleButtonPressedEvent(UIEvent *event)
{
    if (mMouseMiddleButtonPressedEvent != 0) {
        mMouseMiddleButtonPressedEvent->Uninitialize();
        mMouseMiddleButtonPressedEvent->Dereference();
    }
    mMouseMiddleButtonPressedEvent = event;
    if (mMouseMiddleButtonPressedEvent != 0) {
        mMouseMiddleButtonPressedEvent->Reference();
        mMouseMiddleButtonPressedEvent->Initialize();
    }
}

void UIForm::SetMouseMiddleButtonUnpressedEvent(UIEvent *event)
{
    if (mMouseMiddleButtonUnpressedEvent != 0) {
        mMouseMiddleButtonUnpressedEvent->Uninitialize();
        mMouseMiddleButtonUnpressedEvent->Dereference();
    }
    mMouseMiddleButtonUnpressedEvent = event;
    if (mMouseMiddleButtonUnpressedEvent != 0) {
        mMouseMiddleButtonUnpressedEvent->Reference();
        mMouseMiddleButtonUnpressedEvent->Initialize();
    }
}

void UIForm::SetMouseMiddleButtonDoublePressedEvent(UIEvent *event)
{
    if (mMouseMiddleButtonDoublePressedEvent != 0) {
        mMouseMiddleButtonDoublePressedEvent->Uninitialize();
        mMouseMiddleButtonDoublePressedEvent->Dereference();
    }
    mMouseMiddleButtonDoublePressedEvent = event;
    if (mMouseMiddleButtonDoublePressedEvent != 0) {
        mMouseMiddleButtonDoublePressedEvent->Reference();
        mMouseMiddleButtonDoublePressedEvent->Initialize();
    }
}

void UIForm::SetMouseMoveEvent(UIEvent *event)
{
    if (mMouseMoveEvent != 0) {
        mMouseMoveEvent->Uninitialize();
        mMouseMoveEvent->Dereference();
    }
    mMouseMoveEvent = event;
    if (mMouseMoveEvent != 0) {
        mMouseMoveEvent->Reference();
        mMouseMoveEvent->Initialize();
    }
}

void UIForm::SetMouseOverControl(UIControl *control)
{
    UWideString text;

    if (mMouseOverControl != 0)
        mMouseOverControl->FireTriggerEvent(kTriggerMouseOut);
    mMouseOverControl = control;
    if (mMouseOverControl != 0)
        mMouseOverControl->FireTriggerEvent(kTriggerMouseOver);
    if (mHelpTextLabel != 0) {
        mHelpTextTimer->Stop();
        if (mUseToolTips && mPopup == mHelpTextLabel)
            SetPopup(0);
        mHelpTextLabel->SetDisplayMode(kDisplayHidden);
        if (mMouseOverControl != 0 && mMouseOverControl->GetHelpString(text) == true) {
            mHelpTextTimer->Start();
            mHelpTextLabel->SetText(text, true);
        }
    }
}

void UIForm::SetMouseRightButtonPressedEvent(UIEvent *event)
{
    if (mMouseRightButtonPressedEvent != 0) {
        mMouseRightButtonPressedEvent->Uninitialize();
        mMouseRightButtonPressedEvent->Dereference();
    }
    mMouseRightButtonPressedEvent = event;
    if (mMouseRightButtonPressedEvent != 0) {
        mMouseRightButtonPressedEvent->Reference();
        mMouseRightButtonPressedEvent->Initialize();
    }
}

void UIForm::SetMouseRightButtonUnpressedEvent(UIEvent *event)
{
    if (mMouseRightButtonUnpressedEvent != 0) {
        mMouseRightButtonUnpressedEvent->Uninitialize();
        mMouseRightButtonUnpressedEvent->Dereference();
    }
    mMouseRightButtonUnpressedEvent = event;
    if (mMouseRightButtonUnpressedEvent != 0) {
        mMouseRightButtonUnpressedEvent->Reference();
        mMouseRightButtonUnpressedEvent->Initialize();
    }
}

void UIForm::SetMouseRightButtonDoublePressedEvent(UIEvent *event)
{
    if (mMouseRightButtonDoublePressedEvent != 0) {
        mMouseRightButtonDoublePressedEvent->Uninitialize();
        mMouseRightButtonDoublePressedEvent->Dereference();
    }
    mMouseRightButtonDoublePressedEvent = event;
    if (mMouseRightButtonDoublePressedEvent != 0) {
        mMouseRightButtonDoublePressedEvent->Reference();
        mMouseRightButtonDoublePressedEvent->Initialize();
    }
}

void UIForm::SetMouseWheelMoveEvent(UIEvent *event)
{
    if (mMouseWheelMoveEvent != 0) {
        mMouseWheelMoveEvent->Uninitialize();
        mMouseWheelMoveEvent->Dereference();
    }
    mMouseWheelMoveEvent = event;
    if (mMouseWheelMoveEvent != 0) {
        mMouseWheelMoveEvent->Reference();
        mMouseWheelMoveEvent->Initialize();
    }
}

void UIForm::SetPopup(UIControl *control)
{
    GERectangle rectangle;

    if (mPopup != 0) {
        rectangle = mPopup->GetRectangle();
        if (control == 0) {
            if (mHasToolTipShadow && mPopup == mHelpTextLabel) {
                GetToolTipShadowRectangle(mPopup->GetRectangle(), rectangle);
                mManager->AddDirtyRectangle(rectangle, this);
                rectangle.And(mPopup->GetRectangle());
            }
            RedrawIntersectControls(rectangle);
        } else if (mPopup != control && mPopup == mHelpTextLabel) {
            if (mHasToolTipShadow) {
                GetToolTipShadowRectangle(mPopup->GetRectangle(), rectangle);
                mManager->AddDirtyRectangle(rectangle, this);
                rectangle.And(mPopup->GetRectangle());
            }
            RedrawIntersectControls(rectangle);
            mHelpTextLabel->SetDisplayMode(kDisplayHidden);
        }
        mPopup->HideControl();
    }
    mPopup = control;
    if (mPopup != 0)
        mPopup->SetDirty(true);
}

void UIForm::SetTabbing(bool isOn)
{
    mIsTabbingOn = isOn;
    if (mControls[mTabStop] != 0)
        mControls[mTabStop]->TabbedFrom();
    if (isOn) {
        for (U32 i = 0; i < mControlCount; i++) {
            if (mControls[i] != 0 && mControls[i]->GetTabable()) {
                mTabStop = i;
                mControls[i]->TabbedTo();
                break;
            }
        }
    }
}

bool UIForm::SetTabStop(U32 index)
{
    bool isSet = false;
    if (mControls[mTabStop] != 0)
        mControls[mTabStop]->TabbedFrom();
    if (mControls[index] != 0 && mControls[index]->GetTabable()) {
        mControls[index]->TabbedTo();
        mTabStop = index;
        isSet = true;
    } else if (mControls[mTabStop] != 0) {
        mControls[mTabStop]->TabbedTo();
    }
    return isSet;
}

// a group of radio buttons is one stop: the checked one
void UIForm::ShiftTab()
{
    if (mIsTabbingOn) {
        S32 start = mTabStop;
        S32 i = start;
        if (mControls[i]->GetType() == kControlRadioButton) {
            while (--i > 0 && mControls[i] != 0 && mControls[i]->GetType() == kControlRadioButton)
                ;
        } else {
            i--;
        }
        while (true) {
            if (i < 0)
                i = mControlCount - 1;
            if (i == start)
                return;
            UIControl *control = mControls[i];
            if (control != 0) {
                if (control->GetDisplayMode() == kDisplayShown
                    && GetEntityGroupById(control->GetId())->GetIsEnabled()) {
                    CheckedRadioButton(i);
                    if (control->GetTabable())
                        break;
                }
                if (control->GetType() == kControlRadioButton) {
                    while (--i > 0 && mControls[i] != 0 && mControls[i]->GetType() == kControlRadioButton)
                        ;
                } else {
                    i--;
                }
            } else {
                i--;
            }
        }
        SetTabStop(i);
    }
}

void UIForm::Tab()
{
    if (mIsTabbingOn) {
        S32 start = mTabStop;
        S32 i = start;
        if (mControls[i]->GetType() == kControlRadioButton) {
            while (++i < (S32)mControlCount && mControls[i] != 0 && mControls[i]->GetType() == kControlRadioButton)
                ;
        } else {
            i++;
        }
        while (true) {
            if (i == mControlCount)
                i = 0;
            if (i == start)
                return;
            UIControl *control = mControls[i];
            if (control == 0) {
                i++;
                continue;
            }
            if (control->GetDisplayMode() == kDisplayShown && GetEntityGroupById(control->GetId())->GetIsEnabled()) {
                CheckedRadioButton(i);
                if (control->GetTabable())
                    break;
            }
            if (control->GetType() == kControlRadioButton) {
                while (++i) {
#ifdef PORT
                    UIControl *next = i < (S32)mControlCount ? mControls[i] : NULL;
#else
                    UIControl *next = mControls[i];
#endif
                    if (i == mControlCount) {
                        i = 0;
                        break;
                    }
                    if (next == 0 || next->GetType() != kControlRadioButton)
                        break;
                }
            } else {
                i++;
            }
        }
        SetTabStop(i);
    }
}

void UIForm::UnloadBackgrounds()
{
    for (U32 i = 0; i < mBackgrounds.size(); i++)
        mBackgrounds[i]->UnloadBackground();
}

void UIForm::UpdateHelpString()
{
    UWideString text;

    if (mHelpTextLabel != 0 && mMouseOverControl != 0) {
        mMouseOverControl->GetHelpString(text);
        if (mUseToolTips && mPopup == mHelpTextLabel && mHelpTextLabel->GetFitRectToText() == true) {
            mHelpTextLabel->SetDisplayMode(kDisplayHidden);
            SetPopup(0);
            mHelpTextLabel->SetText(text, true);
            UpdateHelpText(true);
        } else {
            mHelpTextLabel->SetText(text, true);
        }
    }
}

// below the mouse, or above it where there's no room, and within the form
void UIForm::SetHelpTextPopupLocation()
{
    GE2DPoint location;
    location = mMouseLocation;
    GERectangle rectangle = mHelpTextLabel->GetRectangle();
    float width = rectangle.GetWidth();
    float height;

    if (mMouseLocation.GetX() + width > mRectangle.GetRight())
        location.SetX((KEPT)UMFloor(location.GetX())
                      - ((KEPT)UMFloor(mMouseLocation.GetX()) + width - mRectangle.GetRight() + 1.0f));
    height = rectangle.GetHeight();
    if (height + 32.0f > mRectangle.GetBottom() - mMouseLocation.GetY())
        location.SetY((KEPT)UMFloor(location.GetY()) - height);
    else
        location.SetY((KEPT)UMFloor(location.GetY()) + 32.0f);
    location.SetX((KEPT)UMRoundToNearest(location.GetX()));
    location.SetY((KEPT)UMRoundToNearest(location.GetY()));
    mHelpTextLabel->SetLocation(location);
}

void UIForm::UpdateHelpText(bool isShownNow)
{
    if (isShownNow == true || (mHelpTextTimer->GetIsRunning() == true && mHelpTextTimer->Poll() > 0)) {
        if (mUseToolTips) {
            if (mPopup == 0) {
                SetHelpTextPopupLocation();
                mHelpTextTimer->Stop();
                mHelpTextLabel->SetDisplayMode(kDisplayShown);
                SetPopup(mHelpTextLabel);
            }
        } else {
            mHelpTextTimer->Stop();
            mHelpTextLabel->SetDisplayMode(kDisplayShown);
        }
    }
}

// A key of a group stops the groups before it, and one that doesn't always
// fire the others that don't. Then the tab key, then the control that has the
// keyboard, or else the focus.
S32 UIForm::UpdateKeyboard()
{
    S32 result = keseOK;
    std::vector<bool> hasFired;
    bool isDone = false;
    bool isBlocked = false;

    hasFired.resize(mGroupHotKeys.size(), false);
    if (mKeyboardCaptured == 0 || !mKeyboardCaptured->GetIMEEnabled()) {
        for (S32 i = mGroupHotKeys.size() - 1; i >= 0; i--) {
            hasFired[i] = false;
            if (i != mGroupHotKeys.size() - 1 && (isBlocked || hasFired[i + 1]))
                isBlocked = true;
            else
                isBlocked = false;
            for (S32 j = mGroupHotKeys[i].size() - 1; j >= 0 && !isBlocked; j--) {
                UIHotKey *hotKey = mGroupHotKeys[i][j];
                if ((!isDone || hotKey->GetAlwaysFire()) && hotKey->FireEvents()) {
                    hasFired[i] = true;
                    if (!hotKey->GetAlwaysFire())
                        isDone = true;
                }
            }
        }
        if (!isDone && mIsTabbingOn) {
            if (sTabKey->JustPressed() && sShiftKey->GetValue() != 0) {
                ShiftTab();
                isDone = true;
            } else if (sTabKey->JustPressed()) {
                Tab();
                isDone = true;
            }
        }
    }
    if (!isDone) {
        if (mKeyboardCaptured != 0)
            result = mKeyboardCaptured->UpdateKeyboard();
        else if (mIsTabbingOn)
            result = mControls[mTabStop]->UpdateKeyboard();
    }
    return result;
}

S32 UIForm::UpdateMouse()
{
    S32 result = keseOK;
    UIControl *control = 0;

    if (mMouseCaptured != 0) {
        result = mMouseCaptured->UpdateMouse(mMouseLocation);
    } else {
        control = mMouseOverControl;
        if (control != 0) {
            result = control->UpdateMouse(mMouseLocation);
            if (result == keseOK && UIManager::GetMouseWheel() != 0) {
                S32 amount = UIManager::GetMouseWheelScrollAmount();
                if (amount != 0) {
                    result = control->MouseWheelTurned(amount);
                    if (result != keseOK) {
                        result = keseOK;
                        control = 0;
                    }
                }
            }
        }
    }
    if (mMouseCaptured == 0 && result == keseOK) {
        ISEntity *x;
        ISEntity *y;
        ISEntity *wheel;
        ISEntity *left;
        ISEntity *right;
        ISEntity *middle;

        gISMouse->GetEntity(0, x);
        gISMouse->GetEntity(1, y);
        gISMouse->GetEntity(2, wheel);
        gISMouse->GetEntity(3, left);
        gISMouse->GetEntity(4, right);
        gISMouse->GetEntity(5, middle);
        if (mMouseMoveEvent != 0 && (x->GetValue() != 0 || y->GetValue() != 0))
            result = mMouseMoveEvent->ProcessEvent(this, 0);
        if (mMouseWheelMoveEvent != 0 && control == 0 && wheel != 0 && wheel->GetValue() != 0)
            result = mMouseWheelMoveEvent->ProcessEvent(this, 0);
        if (mMouseLeftButtonPressedEvent != 0 && left->JustPressed())
            result = mMouseLeftButtonPressedEvent->ProcessEvent(this, 0);
        if (mMouseLeftButtonUnpressedEvent != 0 && left->JustUnpressed())
            result = mMouseLeftButtonUnpressedEvent->ProcessEvent(this, 0);
        if (mMouseLeftButtonDoublePressedEvent != 0 && left->JustDoublePressed())
            result = mMouseLeftButtonDoublePressedEvent->ProcessEvent(this, 0);
        if (middle != 0) {
            if (mMouseMiddleButtonPressedEvent != 0 && middle->JustPressed())
                result = mMouseMiddleButtonPressedEvent->ProcessEvent(this, 0);
            if (mMouseMiddleButtonUnpressedEvent != 0 && middle->JustUnpressed())
                result = mMouseMiddleButtonUnpressedEvent->ProcessEvent(this, 0);
            if (mMouseMiddleButtonDoublePressedEvent != 0 && middle->JustDoublePressed())
                result = mMouseMiddleButtonDoublePressedEvent->ProcessEvent(this, 0);
        }
        if (mMouseRightButtonPressedEvent != 0 && right->JustPressed())
            result = mMouseRightButtonPressedEvent->ProcessEvent(this, 0);
        if (mMouseRightButtonUnpressedEvent != 0 && right->JustUnpressed())
            result = mMouseRightButtonUnpressedEvent->ProcessEvent(this, 0);
        if (mMouseRightButtonDoublePressedEvent != 0 && right->JustDoublePressed())
            result = mMouseRightButtonDoublePressedEvent->ProcessEvent(this, 0);
    }
    return result;
}

void UIForm::UpdateMouseLocation(const GE2DPoint &location)
{
    UIControl *control = 0;
    bool isFound = false;

    mMouseLocation = location;
    if (mMouseCaptured != 0 && mMouseCaptured->GetRectangle().Contains(location)) {
        control = mMouseCaptured;
    } else {
        S32 i = mControlGroupCount;
        while (--i >= 0 && !isFound) {
            UIEntityGroup *group = mEntityGroups[i];
            if (group->GetIsEnabled()) {
                for (U32 j = 0; j < group->GetEntityCount() && !isFound; j++) {
                    UIControl *entity = (UIControl *)group->GetEntity(j);
                    if (entity->GetDisplayMode() != kDisplayHidden && entity->GetRectangle().Contains(location)) {
                        control = entity;
                        isFound = true;
                    }
                }
            }
        }
        if (mUseToolTips && mHelpTextLabel != 0 && mPopup == mHelpTextLabel
            && mHelpTextLabel->GetRectangle().Contains(mMouseLocation)) {
            mHelpTextTimer->Stop();
            mHelpTextLabel->SetDisplayMode(kDisplayHidden);
            SetPopup(0);
        }
    }
    if (mMouseOverControl != control)
        SetMouseOverControl(control);
}

S32 UIForm::UpdateTranslatedKey(const char *character, short repeatCount)
{
    S32 result = keseOK;
    if (mKeyboardCaptured != 0)
        result = mKeyboardCaptured->UpdateTranslatedKey(character, repeatCount);
    return result;
}
