// EEUIFError: a message box, over the form that is shown (from RTTI). It isn't decompiled yet: this is only what
// EEUIManager needs of it.
#ifndef EE_EEUIFERROR_H
#define EE_EEUIFERROR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIForm.h"

class UWideString;

class EEUIFError : public UIForm {
public:
    EEUIFError(UIManager *manager);
    virtual ~EEUIFError();

    // Shows it with a text, with GEText's alignment. A button calls its function with the argument
    void FUN_0064afd6(const UWideString &text, S32 alignment, void (*callback)(const char *), bool isPassword);     // what is typed
    void FUN_0064b13b(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), U32 time);
    void FUN_0064b244(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), bool isShown);
    void FUN_0064b350(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), void (*other)(U32));
    void FUN_0064b4b5(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), void (*other)(U32));

    unsigned char mUnknown1a0[0x1c];
};

ASSERT_SIZE(EEUIFError, 0x1bc);

#endif
