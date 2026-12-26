// EEUIFSEMainButton: the button of a page of the scenario editor (from RTTI).
#ifndef EE_EEUIFSEMAINBUTTON_H
#define EE_EEUIFSEMAINBUTTON_H

#include "../common/StaticAssert.h"
#include "../lle/UIRadioButton.h"

class EEUIFScenarioEditor;

class EEUIFSEMainButton : public UIRadioButton {
public:
    virtual ~EEUIFSEMainButton();

    virtual void Check();                       // to its page, by the user interface's thread
    virtual void UnCheck();
    void FUN_0059162b();                        // to its page

private:

    GEBitmap *mUncheckedBitmap;                 // 114 while it isn't (our name)
    GEBitmap *mPressedBitmap;                   // 118 while its page is open (our name)
    EEUIFScenarioEditor *mEditor;               // 11c (our name)
    U32 mPage;                                  // 120 (our name)
    unsigned char mEntityGroup;                 // 124 (our name)
};

ASSERT_SIZE(EEUIFSEMainButton, 0x128);

#endif
