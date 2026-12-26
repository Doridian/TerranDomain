// UIEditBox: a control to write text in. It isn't decompiled yet: this is only
// what ee needs of it.
#ifndef LLE_UIEDITBOX_H
#define LLE_UIEDITBOX_H

#include "UIControl.h"
#include "UWideString.h"

class LLE_API UIEditBox : public UIControl {
public:
    virtual ~UIEditBox();

    const char *GetText(U32 line) const;
    S32 GetTextAsInt(U32 line) const;
    const UWideString *GetLines() const { return mLines; }      // (our name)

private:
    unsigned char mUnknowna0[0x8c];
    UWideString *mLines;                        // 12c
    unsigned char mUnknown130[0xb0];
};

ASSERT_SIZE(UIEditBox, 0x1e0);

#endif
