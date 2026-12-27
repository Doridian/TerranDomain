#include "EESEUICCommandUnits.h"

#include "../lle/ErrorSystem.h"
#include "EEMouse.h"
#include "EESEADeleteUnit.h"
#include "EESEARotateUnits.h"
#include "EEUnit.h"
#include "EEUnitPicker.h"
#include "EmpireEarth.h"

EESEUICCommandUnits::EESEUICCommandUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click)
    : EEUICCommandUnits(form, id, index, click)
{
    mRotate = new EESEARotateUnits;
}

EESEUICCommandUnits::~EESEUICCommandUnits()
{
    mRotate->Dereference();
}

S32 EESEUICCommandUnits::MouseMove(const GE2DPoint &location)
{
    EEUICCommandUnits::MouseMove(location);
    if (mShouldFace)
        mRotate->FUN_0059a6dc(mYaw);
    return keseOK;
}

S32 EESEUICCommandUnits::MouseRButtonUp()
{
    if (!mShouldFace) {
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, false);
        if (unit != NULL) {
            EEAction *action = new EESEADeleteUnit(unit->GetUnitID());
            action->Dereference();
            unit->FUN_004fcad3();
        }
    }
    SetDisplayMode(kDisplayHidden);
    ReleaseCapturedMouse();
    return keseOK;
}

void EESEUICCommandUnits::FUN_00641c7f(const GE2DPoint &mouse)
{
    EEUICCommandUnits::FUN_00641c7f(mouse);
    mCanFace = true;
}
