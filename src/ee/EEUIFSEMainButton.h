// EEUIFSEMainButton: the button of a page of the scenario editor (from RTTI).
#ifndef EE_EEUIFSEMAINBUTTON_H
#define EE_EEUIFSEMAINBUTTON_H

#include "../common/StaticAssert.h"
#include "../lle/UIRadioButton.h"

class EEUIFScenarioEditor;
class GETexture;

class EEUIFSEMainButton : public UIRadioButton {
public:
    // the pictures' places in the texture, in pixels
    EEUIFSEMainButton(U32 id, unsigned char entityGroup, GETexture *texture, const GE2DPoint &picture,
                      const GE2DPoint &pressedPicture, const GE2DPoint &location, UIForm *form, U32 page, U32 index,
                      bool isChecked);
    virtual ~EEUIFSEMainButton();

    virtual void Check();                       // to its page, by the user interface's thread
    virtual void UnCheck();
    void FUN_0059162b();                        // to its page
    U32 GetPage() const { return mPage; }       // (our name)

private:
    GEBitmap *mUncheckedBitmap;                 // 114 while it isn't (our name)
    GEBitmap *mPressedBitmap;                   // 118 while its page is open (our name)
    EEUIFScenarioEditor *mEditor;               // 11c (our name)
    U32 mPage;                                  // 120 (our name)
    unsigned char mEntityGroup;                 // 124 (our name)
};

ASSERT_SIZE(EEUIFSEMainButton, 0x128);

#endif
