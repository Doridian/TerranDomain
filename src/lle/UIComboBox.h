// UIComboBox: a control of which one line shows, with a button that opens the list of the others (lle's
// exports). It isn't decompiled yet: this is only what ee needs of it.
#ifndef LLE_UICOMBOBOX_H
#define LLE_UICOMBOBOX_H

#include "UIControl.h"
#include "UIListBox.h"
#include "UWideString.h"

class UIButton;

class LLE_API UIComboBox : public UIControl {
public:
    virtual ~UIComboBox();

    S32 GetCurrentSelection(U32 &index) const       // 9 if there is none
    {
        index = mSelectedIndex;
        return mSelectedIndex == -1 ? 9 : 0;
    }
    UIListBoxUWideString *GetListBox() const { return mListBox; }       // the original's gives a const one
    void AppendLine(UWideString &line);
    void DeleteAllEntries();
    void SetCurrentSelection(U32 index);

private:
    unsigned char mUnknowna0[4];
    UIButton *mButton;                              // a4 (these three: our names)
    UIListBoxUWideString *mListBox;                 // a8
    unsigned char mUnknownac[0x24];
    S32 mSelectedIndex;                             // d0 -1 without
    unsigned char mUnknownd4[0xc];
};

ASSERT_SIZE(UIComboBox, 0xe0);

#endif
