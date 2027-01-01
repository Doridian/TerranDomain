// UIControl: what a form consists of, the base of the buttons, labels, lists
// and others (lle's exports).
//
// The game's thread changes it, the graphics thread draws it: CopyData, when
// neither does, copies what drawing needs. A control is drawn as often after a
// change as there are surfaces to flip between, and then left alone.
#ifndef LLE_UICONTROL_H
#define LLE_UICONTROL_H

#include "../common/Platform.h"
#include "GERhombus.h"
#include "ISEntity.h"
#include "UIEntity.h"

#include <map>

class GEFont;
class GERasterizer;
class GESurface;
class SESoundManager;
class UIEvent;
class UIForm;
class UIHotKey;
class UString;
class UWideString;

// what GetType gives, from the constructors of the classes; the names are ours
enum {
    kControlButton = 1,             // UIBlinkingButton, UIDualButton and the others from it, too
    kControlCheckBox = 2,           // UICheckBox's own, over UIButton's
    kControlComboBox = 3,
    kControlEditBox = 4,
    kControlListBox = 5,
    kControlRadioButton = 6,
    kControlScrollBar = 7,
    kControlSlider = 8,
    kControlStatusBar = 9,
    kControlBitmap = 10,            // and UIMovie
    kControlTextLabel = 11,
    kControlTriStateCheckBox = 12,
    kControlGraph = 13
};

// the names are ours
enum {
    kDisplayHidden = 0,
    kDisplayShown = 1
};
enum {
    kBorderSunken = 0,              // dark at the left and the top
    kBorderRaised = 1
};

// what fires a control's events, the database's numbers; the names are ours
enum {
    kTriggerEnter = 0x3f1,          // the key, in a list or an edit box
    kTriggerMouseOver = 0x3f2,
    kTriggerMouseOut = 0x3f3
};

class LLE_API UIControl : public UIEntity {
public:
    virtual ~UIControl();

    // from the input method, while it has the keyboard
    virtual void AddIMEResultString(const UWideString &text);
    virtual S32 ChangeIMECompositionString(const UWideString &, const UString &, U32) { return 9; }
    virtual void ChangeFont(GEFont *) {}
    virtual S32 CloseIMECompositionString() { return 9; }

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText()
    {
        mDrawCount--;
        return 0;
    }
    // false if it has none
    virtual bool GetHelpString(UWideString &text) const;
    virtual bool GetIMEEnabled() const { return false; }
    virtual bool GetTabable() const { return true; }
    virtual U32 GetType() const { return mControlType; }
    virtual void HideControl() {}       // before it's hidden, or its form closes

protected:
    virtual S32 MouseLButtonDown() = 0;
    virtual S32 MouseLButtonUp() = 0;

public:
    virtual S32 MouseLButtonDoublePressed()
    {
        mIsLeftMouseButtonDown = true;
        return MouseLButtonDown();
    }

protected:
    virtual S32 MouseMove(const GE2DPoint &location) = 0;
    virtual S32 MouseRButtonDown() = 0;
    virtual S32 MouseRButtonUp() = 0;

public:
    virtual S32 MouseWheelTurned(S32) { return 9; }
    virtual S32 OpenIMECompositionString() { return 9; }
    virtual void ReleaseCapturedKeyboard();
    virtual void ReleaseCapturedMouse();
    virtual void SetBgColor(const GEColor &color)
    {
        mBackground.SetColor(color);
        SetDirty(true);
    }
    virtual void SetBgOpacity(float opacity)
    {
        mHasBackground = opacity != 0.0f;
        mBackground.SetOpacity(opacity);
    }
    // to be drawn again. A part of another control has that one drawn
    virtual void SetDirty(bool isDirty);
    virtual void SetDisplayMode(U32 mode);
    virtual void SetLocation(const GE2DPoint &location);
    virtual void SetRectangle(const GERectangle &rectangle);
#ifdef PORT
    // the rectangle and the font have just changed with the picture's size: what was made for the old one, that
    // many times as large
    virtual void StretchPictures(float, float) {}
#endif

protected:
    virtual void TabbedTo() = 0;
    virtual void TabbedFrom() = 0;

public:
    virtual S32 UpdateKeyboard() = 0;                   // for the one that has it
    virtual S32 UpdateTranslatedKey(const char *, short) { return 0; }

protected:
    virtual S32 DrawBorder(const GERectangle &rectangle, U32 thickness);

public:
    // these ask the devices as they are at the last refresh. The number pad's
    // count when NumLock is off
    static bool AltKeyPressed() { return sAltKey->GetValue() > 0; }
    static bool ControlKeyPressed() { return sControlKey->GetValue() > 0; }
    static bool CopyKeyPressed() { return sControlKey->GetValue() != 0 && sCopyKey->GetValue() != 0; }
    static bool CutKeyPressed()
    {
        return (sControlKey->GetValue() != 0 && sCutKey->GetValue() != 0)
            || (ShiftKeyPressed() && sDeleteKey->GetValue() != 0);
    }
    static bool DeleteKeyPressed();
    static bool DownKeyPressed();
    static bool EndKeyPressed();
    static bool EnterKeyPressed();                      // when it's released
    static bool HomeKeyPressed();
    static bool LeftKeyPressed();
    static bool PasteKeyPressed()
    {
        return (sControlKey->GetValue() != 0 && sPasteKey->GetValue() != 0)
            || (ShiftKeyPressed() && sInsertKey->GetValue() != 0);
    }
    static bool RightKeyPressed();
    static bool ShiftKeyPressed();
    static bool UpKeyPressed();

    static void GetBorderColors(GEColor &dark, GEColor &light)
    {
        dark = sDarkBorder;
        light = sLightBorder;
    }
    static void SetBorderColors(const GEColor &dark, const GEColor &light)
    {
        sDarkBorder = dark;
        sLightBorder = light;
    }

    // puts the trigger's event, if it has one, into the manager's queue
    void FireTriggerEvent(U32 trigger);

    bool GetAlwaysDirty() { return mIsAlwaysDirty; }
    void GetBgColor(GEColor &color) const { mBackground.GetColorPerVertex(color, color, color, color); }
    KEPT GetBgOpacity() const
    {
        float opacity;
        mBackground.GetOpacityPerVertex(opacity, opacity, opacity, opacity);
        return opacity;
    }
    const GERectangle &GetBgRectangle() const { return mBackground.GetRectangle(); }
    float GetBorderOpacity() const { return mBorderOpacity; }
    U32 GetBorderThickness() { return mBorderThickness; }
    const GERectangle &GetCopiedDrawRectangle() const { return mCopiedDrawRectangle; }
    U32 GetDisplayMode() const { return mDisplayMode; }
    U32 GetDrawCount() const { return mDrawCount; }
    GESurface *GetDrawingSurface() const;
    UIForm *GetForm() const { return mForm; }
    bool GetHasKeyboardCapture() const;
    bool GetHasMouseCapture() const;
    U32 GetHeight() const { return UMFloor(mRectangle.GetBottom() - mRectangle.GetTop() + 1.0f); }
    UIHotKey *GetHotKey() const { return mHotKey; }
    U32 GetId() const { return mID; }                   // the group's in its form
    U32 GetIndex() const { return mIndex; }             // in its form
    bool GetIsDirty() const { return mIsDirty; }
    bool GetLeftMouseButtonDown() const;                // pressed on it, and not yet let go
    GERasterizer *GetRasterizer() const;
    const GERectangle &GetRectangle() const { return mRectangle; }
    bool GetRightMouseButtonDown() const;
    U32 GetScreenIndex() const;
    SESoundManager *GetSoundManager() const;
    U32 GetID() const { return mID; }                   // (our name)
    U32 GetStringTableID() const { return mStringTableID; }
    UIEvent *GetTriggerEvent(U32 trigger);              // or 0
    U32 GetWidth() const { return UMFloor(mRectangle.GetWidth() + 1.0f); }

    void SetAlwaysDirty(bool isAlwaysDirty) { mIsAlwaysDirty = isAlwaysDirty; }
    void SetBorderOpacity(float opacity) { mBorderOpacity = opacity; }
    void SetBorderThickness(U32 thickness)
    {
        mBorderThickness = thickness;
        SetDirty(true);
    }
    void SetBorderType(U32 type) { mBorderType = type; }
    void SetHotKey(UIHotKey *hotKey) { mHotKey = hotKey; }
    void SetStringTableID(U32 id) { mStringTableID = id; }  // the help text's; 0 for none
    void SetTriggerEvent(U32 trigger, UIEvent *event);      // or 0

    S32 UpdateMouse(const GE2DPoint &location);

protected:
    UIControl(U32 type, U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness);

    void CaptureKeyboard();
    void CaptureMouse();
    const GE2DPoint &GetMouseLocation() const;
    void SetBgRectangle(const GERectangle &rectangle);

    // looked up by the first control made
    static ISEntity *sSpaceKey;
    static ISEntity *sAltKey;
    static ISEntity *sEnterKey;
    static ISEntity *sControlKey;
    static ISEntity *sEndKey;
    static ISEntity *sHomeKey;
    static ISEntity *sLeftKey;
    static ISEntity *sRightKey;
    static ISEntity *sUpKey;
    static ISEntity *sDownKey;
    static ISEntity *sDeleteKey;
    static ISEntity *sBackSpaceKey;
    static ISEntity *sNumEndKey;
    static ISEntity *sNumEnterKey;
    static ISEntity *sNumHomeKey;
    static ISEntity *sNumLeftKey;
    static ISEntity *sNumRightKey;
    static ISEntity *sNumUpKey;
    static ISEntity *sNumDownKey;
    static ISEntity *sNumDeleteKey;
    static ISEntity *sCutKey;                           // X, C and V
    static ISEntity *sCopyKey;
    static ISEntity *sPasteKey;
    static ISEntity *sInsertKey;

private:
    friend class EEUIECEOpenChat;               // ee's: its text has the keyboard at once
    friend class UIComboBox;
    friend class UIForm;

    typedef std::map<U32, UIEvent *> TriggerEventMap;

protected:
    U32 mDisplayMode;
    TriggerEventMap mTriggerEvents;
    GERectangle mRectangle;                             // on the screen, in pixels
    GERectangle mCopiedDrawRectangle;
    GERhombus mBackground;                              // of one colour, half a pixel larger on each side
    GERhombus mCopiedBackground;
    UIForm *mForm;
    UIHotKey *mHotKey;
    U32 mControlType;
    U32 mBorderType;
    U32 mCopiedBorderType;
    U32 mIndex;
    U32 mID;
    U32 mDrawCount;                                     // how often it has to be drawn yet
    U32 mBorderThickness;
    U32 mStringTableID;
    float mBorderOpacity;
    float mCopiedBorderOpacity;
    bool mIsDirty;
    bool mIsLeftMouseButtonDown;
    bool mIsRightMouseButtonDown;
    bool mCopiedHasBackground;
    bool mFieldAt9c;                                    // nothing reads it
    bool mHasBackground;
    bool mIsAlwaysDirty;

private:
    static GEColor sLightBorder;
    static GEColor sDarkBorder;
};

ASSERT_SIZE(UIControl, 0xa0);

#endif
