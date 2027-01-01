// UIForm: a page of the user interface, a menu or the bar at the bottom of the
// game, with its controls, hot keys and backgrounds (lle's exports).
//
// The game's thread changes it (UpdateMouse, UpdateKeyboard and what the
// events do), the graphics thread draws it (DrawPolygons, DrawText); CopyData
// is where one gets the other's changes.
#ifndef LLE_UIFORM_H
#define LLE_UIFORM_H

#include "../common/Platform.h"
#include "GERectangle.h"
#include "TMTimer.h"
#include "TSLocks.h"
#include "UIControl.h"
#include "UIEntityGroup.h"
#include "UIEvent.h"
#include "UILayoutUtility.h"
#include "UWideString.h"

#include <deque>
#include <vector>

class FSFileSpec;
class GEBitmap;
class GEText;
class ISEntity;
class UIBackground;
class UIControlsTable;
class UIEntity;
class UIFormManager;
class UIHotKey;
class UIManager;
class UITextLabel;

// a record of the database's table of forms; the fields' names are ours
struct UIDbDataForms {
    char mName[100];                    // the form's, for those who edit it
    char mMusicFileName[104];
    S32 mID;
    U32 mControlCount;
    U32 mControlGroupCount;
    float mLeft;                        // UILayoutUtility's
    float mRight;
    float mBottom;
    float mTop;
    U32 mDesignedWidth;
    U32 mDesignedHeight;
    U32 mHelpTextTimeDelay;             // in milliseconds
    U32 mFieldAtf4;
    U32 mLeftType;
    U32 mRightType;
    U32 mTopType;
    U32 mBottomType;
    bool mIsTabbingOn;
    bool mUseToolTips;
    bool mUseExclusiveCoords;
};

ASSERT_SIZE(UIDbDataForms, 0x10c);

// a control the form makes from the database; the fields' names are ours
struct UICDatabase {
    U32 mTableIndex;                    // UIControlsTable's
    UIControl *mControl;                // while the form is open
};

class LLE_API UIForm {
public:
    UIForm(U32 controlCount, U32 controlGroupCount, UIManager *manager, U32 formID, bool useGDIForText);
    UIForm(UIManager *manager, const UIDbDataForms &data, bool useGDIForText);
    virtual ~UIForm();

    // when it comes to the top of the manager's stack, or another one does
    virtual void Activate();
    // to the control that has the keyboard
    virtual void AddIMEResultString(const UWideString &text);
    virtual S32 ChangeIMECompositionString(const UWideString &text, const UString &attributes, U32 cursor);
    virtual S32 CloseIMECompositionString();
    virtual void Deactivate();

protected:
    // what of it isn't covered by controls, for those that have no backgrounds
    virtual S32 DrawBackground(const GERectangle &rectangle);

public:
    virtual S32 OpenIMECompositionString();
    virtual void RelayoutForm(const GERectangle &screen);   // the screen's size has changed
    virtual void SetHelpTextPopupLocation();
    virtual void UpdateInformation() {}                     // before it's drawn
    virtual S32 UpdateKeyboard();
    virtual S32 UpdateMouse();
    virtual S32 UpdateTranslatedKey(const char *character, short repeatCount);

protected:
    friend class UIManager;

    virtual void Close();
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual void Open();
    virtual void SetRectangle(const GERectangle &rectangle) { mRectangle = rectangle; }

public:
    static S32 Create(FSFileSpec &file, UIManager *manager);    // all of the database's

    void AddBackground(UIBackground *background);           // sorted by their priority
    void AddClipRectangle(const GERectangle &rectangle);
    void AddControl(UIControl *control, U32 group);
    void AddDatabaseControl(const UICDatabase &control) { mDatabaseControls.push_back(control); }
#ifdef PORT
    U32 AddControlPlace();                                  // an index for one more, before it opens
    UIControlsTable *GetDatabaseControl(U32 index) const;
#endif
    void AddDrawControl(U32 index);
    void AddEvent(const UIEventData &event) { mEvents.push_back(event); }
    void AddHotKey(const UIHotKey &hotKey, U32 group);      // a copy of it
    // the events are 0 or their references are the form's; no key is UIHotKey's kNoKey
    void AddHotKey(U32 key, U32 modifier1, U32 modifier2, U32 modifier3, UIEvent *justPressed, UIEvent *pressed,
                   UIEvent *justUnpressed, UIEvent *doublePressed, U32 group, bool alwaysFire);
    void ClearAllClipRectangles() { mClipRectangles.clear(); }

    // the part of a picture that belongs to a rectangle of the form
    S32 DrawBackground(GEBitmap *bitmap, const GERectangle &rectangle, const GE2DPoint &location);
    // tiles the whole with the part of the texture, and draws what's in the rectangle
    S32 DrawBackground(GEBitmap *bitmap, const GERectangle &rectangle, const GERectangle &textureRectangle,
                       const GERectangle &whole);
    S32 DrawClippedText(const GERectangle &rectangle, GEText *text, UIControl *control);

    bool GetAvailableIndex(U32 &index) const;               // for another control
    UIBackground *GetBackgroundByID(U32 id) const;
    const std::vector<GERectangle> &GetClipRectangles() { return mClipRectangles; }
    UIControl *GetControl(U32 index) const { return mControls[index]; }
    UIControl *GetControlById(U32 id);
    U32 GetControlCount() const { return mControlCount; }
    U32 GetControlGroupCount() const { return mControlGroupCount; }
    U32 GetDesignedHeight() const { return mDesignedHeight; }
    U32 GetDesignedWidth() const { return mDesignedWidth; }
    UIEntityGroup *GetEntityGroup(U32 index) const { return mEntityGroups[index]; }
    UIEntityGroup *GetEntityGroupById(U32 id) const;        // the one with the control
    float GetFadeOpacity() { return mFadeOpacity; }
    UIEvent *GetFormActivateEvent() const { return mFormActivateEvent; }
    UIEvent *GetFormDeactivateEvent() const { return mFormDeactivateEvent; }
    U32 GetFormID() const { return mFormID; }
    UIFormManager *GetFormManager() const { return mFormManager; }
    UIEvent *GetFormUpdateEvent() const { return mFormUpdateEvent; }
    UITextLabel *GetHelpTextLabel() const { return mHelpTextLabel; }
    UIHotKey *GetHotKey(U32 index, U32 group) const { return mGroupHotKeys[group][index]; }
    U32 GetHotKeyCount(U32 group) const { return mGroupHotKeys[group].size(); }
    U32 GetHowLongHasFormBeenOpen() { return TMGetTime() - mOpenTime; }
    bool GetIsKeyboardCaptured() const { return mKeyboardCaptured != 0; }
    bool GetIsMouseCaptured() const { return mMouseCaptured != 0; }
    UIManager *GetManager() const { return mManager; }
    UIEvent *GetMouseLeftButtonDoublePressedEvent() const { return mMouseLeftButtonDoublePressedEvent; }
    UIEvent *GetMouseLeftButtonPressedEvent() const { return mMouseLeftButtonPressedEvent; }
    UIEvent *GetMouseLeftButtonUnpressedEvent() const { return mMouseLeftButtonUnpressedEvent; }
    const GE2DPoint &GetMouseLocation() const { return mMouseLocation; }
    UIEvent *GetMouseMiddleButtonDoublePressedEvent() const { return mMouseMiddleButtonDoublePressedEvent; }
    UIEvent *GetMouseMiddleButtonPressedEvent() const { return mMouseMiddleButtonPressedEvent; }
    UIEvent *GetMouseMiddleButtonUnpressedEvent() const { return mMouseMiddleButtonUnpressedEvent; }
    UIEvent *GetMouseMoveEvent() const { return mMouseMoveEvent; }
    UIControl *GetMouseOverControl() const { return mMouseOverControl; }
    UIEvent *GetMouseRightButtonDoublePressedEvent() const { return mMouseRightButtonDoublePressedEvent; }
    UIEvent *GetMouseRightButtonPressedEvent() const { return mMouseRightButtonPressedEvent; }
    UIEvent *GetMouseRightButtonUnpressedEvent() const { return mMouseRightButtonUnpressedEvent; }
    UIEvent *GetMouseWheelMoveEvent() const { return mMouseWheelMoveEvent; }
    const UWideString &GetMusicFileName() const { return mMusicFileName; }
    static bool GetNumLockOff() { return (GetKeyState(VK_NUMLOCK) & 1) ? false : true; }
    const GERectangle &GetRectangle() const { return mRectangle; }
    bool GetShouldFadeIn();                                 // never
    bool GetTabbingOn() const { return mIsTabbingOn; }
    U32 GetTabStop() const { return mTabStop; }             // the control that has the focus
    void GetToolTipShadowRectangle(const GERectangle &rectangle, GERectangle &shadow);
    bool GetUseExclusiveCoords() const { return mUseExclusiveCoords; }
    bool GetUseGDIForText() const { return mUseGDIForText; }

    void LoadBackgrounds();
    void LockDrawBackground() { mDrawBackgroundLock->Enter(); }
    void RedrawIntersectControls(const GERectangle &rectangle);
    void RemoveAllHotKeys();
    void RemoveAllHotKeysForAGroup(U32 group);
    void RemoveBackground(UIBackground *background);
    void RemoveControl(UIControl *control, U32 group)
    {
        mControls[control->mIndex] = 0;
        mEntityGroups[group]->RemoveEntity(control);
    }
    void RemoveHotKey(U32 index, U32 group);
    void SetAllControlsDirty();
    void SetHelpTextLabel(UITextLabel *label) { mHelpTextLabel = label; }
    void SetHelpTextTimeDelay(U32 milliseconds) { mHelpTextTimer->SetTimeDelay(milliseconds); }
    void SetHotKeyGroupEnabled(U32 group, bool isEnabled);
    void SetLayout(UILayoutUtility &layout) { mLayout = layout; }
    void SetMusicFileName(const UWideString &name) { mMusicFileName = name; }
    void SetPopup(UIControl *control);                      // drawn over all others: an open list
    void SetTabbing(bool isOn);
    bool SetTabStop(U32 index);
    void SetUseToolTips(bool useToolTips) { mUseToolTips = useToolTips; }
    void SetHasToolTipShadow(bool hasToolTipShadow) { mHasToolTipShadow = hasToolTipShadow; }     // (our name)
    void ShiftTab();
    void Tab();
    void UnloadBackgrounds();
    void UnlockDrawBackground() { mDrawBackgroundLock->Leave(); }
    void UpdateHelpString();
    void UpdateMouseLocation(const GE2DPoint &location);

    // each takes a reference of its own, or 0
    void SetFormActivateEvent(UIEvent *event);
    void SetFormCloseEvent(UIEvent *event);
    void SetFormDeactivateEvent(UIEvent *event);
    void SetFormKeyboardCapturedEvent(UIEvent *event);
    void SetFormManager(UIFormManager *manager);            // deletes the one before
    void SetFormOpenEvent(UIEvent *event);
    void SetFormUpdateEvent(UIEvent *event);
    void SetMouseLeftButtonDoublePressedEvent(UIEvent *event);
    void SetMouseLeftButtonPressedEvent(UIEvent *event);
    void SetMouseLeftButtonUnpressedEvent(UIEvent *event);
    void SetMouseMiddleButtonDoublePressedEvent(UIEvent *event);
    void SetMouseMiddleButtonPressedEvent(UIEvent *event);
    void SetMouseMiddleButtonUnpressedEvent(UIEvent *event);
    void SetMouseMoveEvent(UIEvent *event);
    void SetMouseRightButtonDoublePressedEvent(UIEvent *event);
    void SetMouseRightButtonPressedEvent(UIEvent *event);
    void SetMouseRightButtonUnpressedEvent(UIEvent *event);
    void SetMouseWheelMoveEvent(UIEvent *event);

protected:
    UIControl *GetKeyboardCaptured() const { return mKeyboardCaptured; }
    UIControl *GetMouseCaptured() const { return mMouseCaptured; }

private:
    friend class UIControl;
    friend class UIControlsTable;

    void AddCopyDirtyRectangle(const GERectangle &rectangle);
    void AddDirtyRectangle(const GERectangle &rectangle);
    void CheckedRadioButton(S32 &index);
    void Init();
    void SetFormEvent(U32 trigger, UIEvent *event);
    void SetKeyboardCaptured(UIControl *control);
    void SetMouseCaptured(UIControl *control) { mMouseCaptured = control; }
    void SetMouseOverControl(UIControl *control);
    void UpdateHelpText(bool hasMoved);

public:         // for the library's instances (*Instances.cpp)
    // a rectangle to be drawn, once on each surface
    struct DirtyRectangle {
        DirtyRectangle() { mDrawCount = 0; }

        DirtyRectangle &operator=(const DirtyRectangle &other)
        {
            mRectangle = other.mRectangle;
            mDrawCount = other.mDrawCount;
            return *this;
        }

        GERectangle mRectangle;
        U32 mDrawCount;
    };

private:

    bool mHasToolTipShadow;
    std::vector<UIEventData> mEvents;                       // the database's, made when it opens
    std::vector<std::vector<UIHotKey *> > mGroupHotKeys;
    std::vector<UIHotKey *> mHotKeys;                       // of all groups, those with most keys first
    std::vector<UIBackground *> mBackgrounds;
    std::vector<UICDatabase> mDatabaseControls;
    std::deque<DirtyRectangle> mDirtyRectangles;
    std::vector<GERectangle> mCopiedDirtyRectangles;        // none of them covers another
    std::vector<GERectangle> mClipRectangles;               // where it shows beside those over it
    UIFormManager *mFormManager;
    UILayoutUtility mLayout;
    GERectangle mCopiedPopupRectangle;
    GERectangle mRectangle;
    UWideString mMusicFileName;                             // "none" for silence, or empty: goes on
    GE2DPoint mMouseLocation;
    GE2DPoint mFieldAtec;                                   // nothing in lle reads it
    UIEntityGroup **mEntityGroups;
    UIControl **mControls;                                  // by their index, or 0
    UIControl **mDrawControls;                              // those the graphics thread has to draw
    GEText *mText;
    UIManager *mManager;
    UIControl *mKeyboardCaptured;
    UIControl *mMouseCaptured;
    UIControl *mPopup;
    UIControl *mCopiedPopup;
    UIControl *mMouseOverControl;
    UITextLabel *mHelpTextLabel;
    UIEvent *mFormCloseEvent;
    UIEvent *mFormOpenEvent;
    UIEvent *mMouseLeftButtonPressedEvent;
    UIEvent *mMouseLeftButtonUnpressedEvent;
    UIEvent *mMouseLeftButtonDoublePressedEvent;
    UIEvent *mMouseMiddleButtonPressedEvent;
    UIEvent *mMouseMiddleButtonUnpressedEvent;
    UIEvent *mMouseMiddleButtonDoublePressedEvent;
    UIEvent *mMouseMoveEvent;
    UIEvent *mMouseRightButtonPressedEvent;
    UIEvent *mMouseRightButtonUnpressedEvent;
    UIEvent *mMouseRightButtonDoublePressedEvent;
    UIEvent *mMouseWheelMoveEvent;
    UIEvent *mDefaultMouseWheelMoveEvent;
    UIEvent *mFormUpdateEvent;
    UIEvent *mFormActivateEvent;
    UIEvent *mFormDeactivateEvent;
    UIEvent *mFormKeyboardCapturedEvent;
    TMPoll *mHelpTextTimer;
    TSCriticalSection *mDrawBackgroundLock;                 // the original's name
    U32 mControlCount;
    U32 mControlGroupCount;
    U32 mTabStop;
    U32 mPopupDrawCount;
    U32 mFormID;
    U32 mDesignedWidth;                                     // the screen's it was made for
    U32 mDesignedHeight;
    U32 mHelpTextTimeDelay;
    U32 mOpenTime;
    float mFadeOpacity;
    bool mUseToolTips;
    bool mIsTabbingOn;
    bool mFieldAt19a;
    bool mUseGDIForText;                                    // on the surface, or as polygons
    bool mUseExclusiveCoords;
#ifdef PORT
public:
    bool mIsAtSides = false;                                // UILayoutUtility: its parts keep to the picture's sides
private:
#endif

    static ISEntity *sTabKey;
    static ISEntity *sShiftKey;
};

ASSERT_SIZE(UIForm, 0x1a0);

#endif
