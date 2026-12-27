// What is known of the selected unit on the scenario editor's page of the units, as in the game
// itself. The class has no name of its own: Class_00594c3f is its constructor's address.
#ifndef EE_CLASS_00594C3F_H
#define EE_CLASS_00594C3F_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUIFMGStatusBox.h"

class Class_00594c3f {
public:
    Class_00594c3f(U32 &id, U32 &index, UIForm *form);  // both are counted on, for each control
    ~Class_00594c3f();

    void FUN_005952c4(EEUnit *unit);            // shows it, NULL for none

private:
    // these are our names
    EEUIFMGAttribute *mAttributes[kMaxAttributes];  // 0
    UITextLabel *mLabels[kMaxAttributes];       // 24
    EEUICPortrait *mPortrait;                   // 48
    EEUIFMGStatusBar *mHitPoints;               // 4c
    EEUIFMGStatusBar *mPower;                   // 50
    UITextLabel *mName;                         // 54
    UITextLabel *mUnknown58;                    // 58
    EEUIFMGStatusBox *mBox;                     // 5c shows it in all these
};

ASSERT_SIZE(Class_00594c3f, 0x60);

#endif
