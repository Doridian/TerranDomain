// EEUIFError: a message box, over the form that is shown (the class from RTTI).
#ifndef EE_EEUIFERROR_H
#define EE_EEUIFERROR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIButton.h"
#include "../lle/UIForm.h"

class EEUIBGenericBackground;
class UIEditBox;
class UITextLabel;
class UWideString;

// The button that is always there but in a box to wait with: OK, or yes (the class from RTTI)
class EEUIFEBOK : public UIButton {
public:
    EEUIFEBOK(UIForm *form, U32 index);
    virtual ~EEUIFEBOK() {}

    virtual S32 DrawPolygons();                         // on a light area

protected:
    virtual void ButtonUp();                            // ends the box

public:
    // what the box calls when it's gone (our names)
    void SetCallback(void (*function)(void *argument), void *argument)
    {
        mFunction = function;
        mArgument = argument;
    }

    void (*mFunction)(void *argument);                  // 104
    void *mArgument;                                    // 108
    bool mWasPressed;                                   // 10c
};

ASSERT_SIZE(EEUIFEBOK, 0x110);

// No, or cancel (the class from RTTI)
class EEUIFEBCancel : public UIButton {
public:
    EEUIFEBCancel(UIForm *form, U32 index);
    virtual ~EEUIFEBCancel() {}

    virtual S32 DrawPolygons();

protected:
    virtual void ButtonUp();

public:
    // the names are ours
    void SetCallback(void (*function)(void *argument), void *argument)
    {
        mFunction = function;
        mArgument = argument;
    }

    void (*mFunction)(void *argument);                  // 104
    void *mArgument;                                    // 108
    UIForm *mClosedForm;                                // 10c what it closes, or 0 for the box
    bool mWasPressed;                                   // 110
};

ASSERT_SIZE(EEUIFEBCancel, 0x114);

class EEUIFError : public UIForm {
public:
    EEUIFError(UIManager *manager);
    virtual ~EEUIFError();

protected:
    virtual S32 DrawBackground(const GERectangle &rectangle);
    virtual void Close();                               // has the box deleted and the button's function called
    virtual void Open();                                // lays it out for the window

public:
    // Shows it with a text, with GEText's alignment. A button calls its function with the argument
    void FUN_0064afd6(const UWideString &text, S32 alignment, void (*callback)(const char *), bool isPassword);     // what is typed
    void FUN_0064b13b(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), UIForm *form);
    void FUN_0064b244(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), bool isShown);
    void FUN_0064b350(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), void (*other)(UPTR));
    void FUN_0064b4b5(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), void (*other)(UPTR));

private:
    // where everything is, for each kind of box
    void FUN_0064b796();
    void FUN_0064b8d4();
    void FUN_0064ba58();
    void FUN_0064bbdd();
    void FUN_0064bda9();

    // the names of the controls are in the asserts of the constructor
    EEUIFEBOK *mOk;                                     // 1a0
    EEUIFEBCancel *mNo;                                 // 1a4
    EEUIFEBCancel *mCancel;                             // 1a8
    UITextLabel *mError;                                // 1ac
    U32 mKind;                                          // 1b0 (our name)
    EEUIBGenericBackground *mFrame;                     // 1b4 (our name)
    UIEditBox *mEditBox;                                // 1b8
};

ASSERT_SIZE(EEUIFError, 0x1bc);

#endif
