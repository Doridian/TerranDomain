// Class_00571b93: the controls that all kinds of effect share, on the effects' tab of the scenario
// editor's page of the triggers (EESETSEffect), like the conditions' Class_0056e14f. (No RTTI; named by
// its constructor. The classes of the controls are from RTTI.)
#ifndef EE_CLASS_00571B93_H
#define EE_CLASS_00571B93_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIComboBox.h"

#include <vector>

class EESETSEComboBox;
class EESETSEScenarioComboBox;
class EESETSUICBPlayer;
class GEFont;
class UICheckBox;
class UIEditBox;
class UIForm;
class UILBString;
class UIRadioButton;
class UISlider;
class UITextLabel;

class Class_00571b93 {
public:
    // index counts the controls on
    Class_00571b93(GEFont *font, UIForm *form, U32 &index);
    ~Class_00571b93();

    // these are our names
    UITextLabel *mLabels[13];                   // 0
    UIEditBox *mNumbers[2];                     // 34
    UIEditBox *mTexts[2];                       // 3c of several lines
    UIEditBox *mLine;                           // 44
    UIEditBox *mName;                           // 48
    UIComboBox *mActions[4];                    // 4c the first has what the kind can do
    EESETSEComboBox *mLists[2];                 // 5c
    EESETSEScenarioComboBox *mReferences[4];    // 64 to a trigger, two objects and an area
    EESETSUICBPlayer *mPlayers[3];              // 74
    UIRadioButton *mRadios[6];                  // 80
    UISlider *mSliders[4];                      // 98
    UICheckBox *mChecks[2];                     // a8
    UILBString *mStrings[2];                    // b0
};

ASSERT_SIZE(Class_00571b93, 0xb8);

#endif
