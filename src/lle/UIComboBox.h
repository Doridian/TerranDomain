// UIComboBox: a line with a list to choose it from, which opens below it (lle's exports). It isn't
// decompiled yet: this is what's inline, and what the constructor tells of the fields.
#ifndef LLE_UICOMBOBOX_H
#define LLE_UICOMBOBOX_H

#include "GERhombus.h"
#include "UIControl.h"
#include "UIEditBox.h"
#include "UIListBox.h"
#include "UITextLabel.h"
#include "UWideString.h"

class UIButton;

class LLE_API UIComboBox : public UIControl {
public:
    // with a label or an edit box (mTextBoxType), and the list as high as said, at most
    UIComboBox(U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font, const GERectangle &rectangle,
               U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);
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
    S32 GetCurrentSelection(U32 &index) const       // 9 if there is none
    {
        index = mCurrentSelection;
        return mCurrentSelection == -1 ? 9 : 0;
    }
    UIListBoxUWideString *GetListBox() const { return mListBox; }       // the original's gives a const one
    GEText *GetGEText() const
    {
        if (mTextLabel != 0)
            return mTextLabel->GetGEText();
        return mEditBox->GetGEText();
    }
    const UITextLabel *GetTextLabel() const { return mTextLabel; }
    bool GetIsListBoxOpen() const { return mIsListBoxOpen; }
    U32 GetSelection() const { return mCurrentSelection; }              // (our name)
    void AppendLine(UWideString &line);
    void ChangeWidth(U32 width);
    void DeleteAllEntries();
    void DeleteLine(U32 index);
    void InsertLine(const UWideString &line, U32 index);
    void SetCurrentSelection(U32 index);
    void SetListBoxAlwaysDirty(bool isAlwaysDirty) { mIsListBoxAlwaysDirty = isAlwaysDirty; }
    void SetListBoxSelectedBgColor(const GEColor &color)
    {
        mListBox->GetSelectedBackground()->SetColor(color);
        mBackground.SetColor(color);
    }
    void SetTextBoxBgOpacity(float opacity) { mTextBox->SetBgOpacity(opacity); }

private:
    // the fields' names are ours
    UITextLabel *mTextLabel;                    // a0 one of these two, by mTextBoxType
    UIButton *mButton;                          // a4
    UIListBoxUWideString *mListBox;             // a8 a UILBString
    UIEditBox *mEditBox;                        // ac
    GERhombus mBackground;                      // b0
    UIControl *mTextBox;                        // c8 the label or the edit box
    U32 mTextBoxType;                           // cc 1 with a label
    S32 mCurrentSelection;                      // d0 -1 for none
    U32 mListWidth;                             // d4
    bool mIsListBoxOpen;                        // d8
    bool mUnknownd9;                            // d9
    bool mCopiedIsListBoxOpen;                  // da
    bool mIsListBoxAlwaysDirty;                 // db
    bool mHasFocus;                             // dc
};

ASSERT_SIZE(UIComboBox, 0xe0);

#endif
