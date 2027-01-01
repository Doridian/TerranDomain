// UIComboBox: a line with a list to choose it from, which opens below it, or above if there is more room
// (lle's exports). The line is a label, or an edit box that takes new ones as well.
#ifndef LLE_UICOMBOBOX_H
#define LLE_UICOMBOBOX_H

#include "GERhombus.h"
#include "UIControl.h"
#include "UIEditBox.h"
#include "UILBString.h"
#include "UITextLabel.h"
#include "UWideString.h"

class UIButton;

// what GetTextBoxType gives; the names are ours. The constructor takes any other number for an edit box
enum {
    kComboBoxEditBox = 0,
    kComboBoxLabel = 1
};

// what fires its events besides the list's; the names are ours
enum {
    kTriggerListOpened = 0x3ed,
    kTriggerListClosed = 0x3ee
};

class LLE_API UIComboBox : public UIControl {
public:
    virtual ~UIComboBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

protected:
    virtual void HideControl();
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual S32 MouseWheelTurned(S32 delta);
    virtual void SetBgColor(const GEColor &) {}
    virtual void SetBgOpacity(float) {}
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo();
    virtual void TabbedFrom();

public:
    virtual S32 UpdateKeyboard();
    virtual S32 UpdateTranslatedKey(const char *keys, short count);

protected:
    virtual S32 AddString();
    virtual void ChangeSelection();
    virtual void CloseListBox();
    virtual void OpenListBox();
    virtual void ProcessDown();
    virtual void ProcessUp();

public:
    // the edit box takes maxCharacters. The list isn't higher than maxListHeight
    UIComboBox(U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font, const GERectangle &rectangle,
               U32 maxListHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);

    void AppendLine(UNCHANGED UWideString &line);
    void AppendStringArray(std::vector<UWideString> &lines);
    void ChangeWidth(U32 width);
#ifdef PORT
    void FollowSize(const GERectangle &rectangle, U32 maxListHeight, GEFont *font); // as the constructor's
#endif
    void DeleteAllEntries();
    void DeleteLine(U32 index);
    S32 GetCurrentSelection(U32 &index) const       // 9 if there is none
    {
        index = mCurrentSelection;
        return mCurrentSelection != -1 ? 0 : 9;
    }
    const UIEditBox *GetEditBox() const { return mEditBox; }            // or 0
    GEText *GetGEText() const { return mTextLabel != 0 ? mTextLabel->GetGEText() : mEditBox->GetGEText(); }
    bool GetIsListBoxOpen() const { return mIsListBoxOpen; }
    const UILBString *GetListBox() const { return mListBox; }
    GERhombus *GetSelectedBackground() const { return mListBox->GetSelectedBackground(); }
    U32 GetSelection() const { return mCurrentSelection; }              // (our name)
    U32 GetTextBoxType() const { return mTextBoxType; }
    const UITextLabel *GetTextLabel() const { return mTextLabel; }      // or 0
    void InsertLine(const UWideString &line, U32 index);
    void SetCurrentSelection(U32 index);
    void SetListBoxAlwaysDirty(bool isAlwaysDirty) { mIsListBoxAlwaysDirty = isAlwaysDirty; }
    void SetListBoxBgColor(const GEColor &color) { mListBox->SetBgColor(color); }
    void SetListBoxFocusedRectColor(const GEColor &color) { mListBox->SetFocusedRectColor(color); }
    void SetListBoxSelectedBgColor(const GEColor &color)
    {
        mListBox->GetSelectedBackground()->SetColor(color);
        mSelectedBackground.SetColor(color);
    }
    void SetScrollBarBgColor(const GEColor &color) { mListBox->SetScrollBarBgColor(color); }
    void SetTextBoxBgColor(const GEColor &color) { mTextBox->SetBgColor(color); }
    void SetTextBoxBgOpacity(float opacity) { mTextBox->SetBgOpacity(opacity); }

protected:
    // the fields' names are ours
    UITextLabel *mTextLabel;                    // a0 one of these two, by mTextBoxType
    UIButton *mButton;                          // a4
    UILBString *mListBox;                       // a8
    UIEditBox *mEditBox;                        // ac
    GERhombus mSelectedBackground;              // b0 behind the line while it has the focus
    UIControl *mTextBox;                        // c8 the label or the edit box
    U32 mTextBoxType;                           // cc
    U32 mCurrentSelection;                      // d0 -1 for none
    U32 mMaxListHeight;                         // d4
    bool mIsListBoxOpen;                        // d8
    bool mHasButtonGoneUp;                      // d9 the mouse's, since the list opened
    bool mCopiedIsListBoxOpen;                  // da
    bool mIsListBoxAlwaysDirty;                 // db while it's open
    bool mCopiedHasFocus;                       // dc
};

ASSERT_SIZE(UIComboBox, 0xe0);

#endif
