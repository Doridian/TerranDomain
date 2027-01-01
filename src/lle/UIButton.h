// UIButton: a control that's pressed: a picture for each of its states, with a
// text over it (lle's exports).
#ifndef LLE_UIBUTTON_H
#define LLE_UIBUTTON_H

#include "GEBitmap.h"
#include "GEText.h"
#include "UIControl.h"

// the names are ours
enum {
    kButtonNormal = 0,
    kButtonFocused = 1,                     // by the keyboard
    kButtonPressed = 2                      // or the mouse over it
};

// what fires a button's events, the database's numbers; the names are ours
enum {
    kTriggerChecked = 0x3e9,                // of the check boxes and radio buttons
    kTriggerUnchecked = 0x3ea,
    kTriggerButtonDown = 0x3ef,
    kTriggerButtonUp = 0x3f0
};

class LLE_API UIButton : public UIControl {
public:
    // each takes a reference of its own; without pressed it's normal, without
    // focused 0
    UIButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GERectangle &rectangle,
             UIForm *form, U32 index, U32 borderThickness);
    virtual ~UIButton();

    virtual void ChangeFont(GEFont *font);
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

protected:
    friend class UIComboBox;

    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo();
    virtual void TabbedFrom();

public:
    virtual S32 UpdateKeyboard();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

protected:
    virtual void ButtonDown();
    virtual void ButtonUp();
    virtual void MouseOver();

public:
    U32 GetButtonDownSound() const { return mButtonDownSound; }
    U32 GetButtonUpSound() const { return mButtonUpSound; }
    GEBitmap *GetCurrentBitmap() const
    {
        GEBitmap *bitmap = 0;
        switch (mState) {
        case kButtonNormal:
            bitmap = mNormalBitmap;
            break;
        case kButtonFocused:
            bitmap = mFocusedBitmap;
            break;
        case kButtonPressed:
            bitmap = mPressedBitmap;
            break;
        }
        return bitmap;
    }
    GEBitmap *GetFocusedBitmap() const { return mFocusedBitmap; }
    GEText *GetGEText() { return mText; }
    bool GetIsButtonDown() const { return mIsMouseDown || mIsKeyDown; }
    GEBitmap *GetNormalBitmap() const { return mNormalBitmap; }
    GEBitmap *GetPressedBitmap() const { return mPressedBitmap; }
    void SetBitmapDrawOffset(const GE2DPoint &offset) { mBitmapDrawOffset = offset; }
    void SetButtonDownSound(const UString &name);
    void SetButtonUpSound(const UString &name);
    void SetFocusedBitmap(GEBitmap *bitmap)
    {
        if (mFocusedBitmap != 0)
            mFocusedBitmap->Dereference();
        mFocusedBitmap = bitmap;
        if (mFocusedBitmap != 0)
            mFocusedBitmap->Reference();
        SetDirty(true);
    }
    void SetFocusedTextColor(const GEColor &color) { mFocusedTextColor = color; }
    void SetNormalBitmap(GEBitmap *bitmap)
    {
        if (mNormalBitmap != 0)
            mNormalBitmap->Dereference();
        mNormalBitmap = bitmap;
        if (mNormalBitmap != 0)
            mNormalBitmap->Reference();
        SetDirty(true);
    }
    void SetPressedBitmap(GEBitmap *bitmap)
    {
        if (mPressedBitmap != 0)
            mPressedBitmap->Dereference();
        mPressedBitmap = bitmap;
        if (mPressedBitmap != 0)
            mPressedBitmap->Reference();
        SetDirty(true);
    }
    void SetText(const UWideString &text, GEFont *font);

protected:
    GERectangle mTextRectangle;             // within the border
    GE2DPoint mCopiedBitmapLocation;
    GEBitmap *mPressedBitmap;
    GEBitmap *mNormalBitmap;
    GEBitmap *mFocusedBitmap;               // or 0: the normal one
    GEBitmap *mCopiedBitmap;                // the state's
    U32 mState;
    GERectangle mCopiedTextRectangle;       // moved to have the text in the middle
    GE2DPoint mBitmapDrawOffset;
    GEColor mFocusedTextColor;              // and when it's pressed
    S32 mButtonDownSound;                   // -1 without
    S32 mButtonUpSound;
    GEText *mText;                          // or 0
    GEText *mCopiedText;
    bool mIsKeyDown;
    bool mIsMouseDown;
    bool mCopiedHasText;
};

ASSERT_SIZE(UIButton, 0x104);

#endif
