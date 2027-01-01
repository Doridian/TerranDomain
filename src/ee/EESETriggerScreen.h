// EESETriggerScreen: the scenario editor's page of the triggers (from RTTI), with a tab each for
// the triggers and what they are made of: conditions, effects, objects and areas.
#ifndef EE_EESETRIGGERSCREEN_H
#define EE_EESETRIGGERSCREEN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIRadioButton.h"
#include "EESETriggerControls.h"
#include "EESETSBaseObject.h"
#include "EEUIFSEMainGroup.h"

class GEFont;
class UIButton;
class UICheckBox;
class UIForm;
class UILBString;
class UITextLabel;

class EESETriggerScreen : public EEUIFSEMainGroup {
public:
    // index counts the controls on
    EESETriggerScreen(U32 &index, UIForm *form, GEFont *font);
    virtual ~EESETriggerScreen();
    virtual void FUN_0058b9f4();
    virtual void FUN_0058bd25();
    virtual void FUN_0058be5d(const GERectangle &rectangle);
    virtual void FUN_0056cc5a();
    virtual void FUN_005662ca();
    virtual void FUN_0058bf37();
    virtual void FUN_0056643d();
    virtual void FUN_0056d0d7();
    virtual void FUN_0058c4f1(const GE2DPoint &mouse);
    virtual void FUN_0058c780();
    virtual void FUN_0056cc80();                // hides the description,
    virtual void FUN_0056cc99();                // and the button that sorts
    virtual void FUN_0057316a();                // shows it,
    virtual void FUN_0056d0fd();                // and this
    virtual void FUN_0056d139();                // the tabs' lists of each other have changed

    void FUN_0056c6fe();                        // sorts the list
    void FUN_0056c754();                        // another line was chosen
    void FUN_0056c955();                        // it changes places with the next,
    void FUN_0056c9c2();                        // is deleted,
    void FUN_0056cab8();                        // copied,
    void FUN_0056cb0e(U32 id);                  // to another tab: the control's number
    void FUN_0056cd87();                        // changes places with the one before
    void FUN_0056ce37();                        // a new one
    void FUN_0056cfd5();                        // its name was written
#ifdef PORT
    void ShowAnew(bool isOpen);                 // the scenario has others now
#endif

    // for the tabs (our names)
    EESETSBaseObject *GetTab(U32 tab) const { return mTabs[tab]; }
    UIEditBox *GetName() const { return mName; }
    UIEditBox *GetDescription() const { return mDescription; }
    __forceinline void PressTab(U32 tab)                      // its button, without the event of that
    {
        UIEvent *event = mTabButtons[tab]->GetTriggerEvent(kTriggerChecked);

        if (event != NULL)
            event->Reference();
        mTabButtons[tab]->SetTriggerEvent(kTriggerChecked, NULL);
        mTabButtons[tab]->Check();
        mTabButtons[tab]->SetTriggerEvent(kTriggerChecked, event);
    }
    const char *FUN_0056f4af() const;           // what is written there

private:
    EESETSBaseObject *FUN_0056c88c(U32 tab, GEFont *font, UIForm *form, U32 &index);        // makes one
    void FUN_0056cc40();                        // what was written goes into the scenario
    void FUN_0056cca4();                        // what is chosen now is shown
    void FUN_0056cdea();                        // hides all tabs
    void FUN_0056d046();                        // makes the list anew

public:
    // these are our names
    EESETSBaseObject *mTabs[kTriggersTabCount]; // 4  kTriggersTabTriggers and so on
    GERectangle mRectangle;                     // 18 where it is, below the world
    UIEditBox *mName;                           // 28
    UITextLabel *mNameLabel;                    // 2c
    UITextLabel *mDescriptionLabel;             // 30
    UIEditBox *mDescription;                    // 34
    UIRadioButton *mTabButtons[kTriggersTabCount];      // 38
    UICheckBox *mShowIDs;                       // 4c
    UILBString *mList;                          // 50
    UIButton *mNew;                             // 54
    UIButton *mDuplicate;                       // 58
    UIButton *mDelete;                          // 5c
    UIButton *mSort;                            // 60
    UIButton *mUp;                              // 64
    UIButton *mDown;                            // 68
    U32 mGroup;                                 // 6c the tab's controls: kTriggersGroupTriggers and so on
    U32 mTab;                                   // 70

    static bool DAT_008acb18;                   // whether anything was written since it was last shown
};

ASSERT_SIZE(EESETriggerScreen, 0x74);

#endif
