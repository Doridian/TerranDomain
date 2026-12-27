#include "Class_00594c3f.h"

#include "../lle/UITextLabel.h"
#include "EEUICPortrait.h"
#include "EEUIFMGAttribute.h"
#include "EEUIFMGStatusBar.h"

Class_00594c3f::~Class_00594c3f()
{
    delete mBox;
    delete mPortrait;
    delete mUnknown58;
    delete mHitPoints;
    delete mPower;
    delete mName;
    for (U32 i = 0; i < kMaxAttributes; i++) {
        delete mAttributes[i];
        delete mLabels[i];
    }
}

void Class_00594c3f::FUN_005952c4(EEUnit *unit)
{
    mBox->FUN_006549c1(unit);
}
