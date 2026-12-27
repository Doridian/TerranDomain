// Class_0056e14f: the controls that all kinds of condition share, on the conditions' tab of the scenario
// editor's page of the triggers (EESETSCondition). Each kind shows some of them, where it wants them. (No
// RTTI; named by its constructor. The classes of the controls are from RTTI.)
#ifndef EE_CLASS_0056E14F_H
#define EE_CLASS_0056E14F_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIComboBox.h"

#include <vector>

class EESETSCComboBox;
class EESETSEScenarioComboBox;
class EESETSUICBPlayer;
class GEFont;
class UICheckBox;
class UIEditBox;
class UIForm;
class UIRadioButton;
class UISlider;
class UITextLabel;

class Class_0056e14f {
public:
    // index counts the controls on
    Class_0056e14f(GEFont *font, UIForm *form, U32 &index);
    ~Class_0056e14f();

    // these are our names
    UITextLabel *mLabels[5];                    // 0
    UIEditBox *mNumbers[2];                     // 14
    UIEditBox *mText;                           // 1c
    EESETSCComboBox *mLists[3];                 // 20
    EESETSEScenarioComboBox *mReferences[4];    // 2c to other entries of the scenario
    UICheckBox *mChecks[3];                     // 3c
    EESETSUICBPlayer *mPlayers[2];              // 48
    UIRadioButton *mRadios[2];                  // 50
    UISlider *mSlider;                          // 58
};

ASSERT_SIZE(Class_0056e14f, 0x5c);

#endif
