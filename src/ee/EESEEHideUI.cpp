#include "EESEEHideUI.h"

#include "../lle/UICheckBox.h"
#include "EESEEChangeViewport.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EESEEHideUI::EESEEHideUI()
{
}

S32 EESEEHideUI::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;
    GERectangle world;

    if (box->GetIsChecked())
        world = mUnknown1c;
    else
        world = mUnknownc;

    EESEEChangeViewport *event = new EESEEChangeViewport(world, box->GetIsChecked());
    S32 result = gUserInterfaceThread->FUN_00661cf8(event, NULL);

    event->Dereference();
    return result;
}
