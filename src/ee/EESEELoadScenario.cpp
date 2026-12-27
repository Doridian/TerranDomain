#include "EESEELoadScenario.h"

#include "EEUIESLLoadScreen.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

S32 EESEELoadScenario::ProcessEvent(UIForm *form, UIEntity *)
{
    EEUIESLLoadScreen *event;

    if (gUIManager->mUnknown13c == true)
        event = new EEUIESLLoadScreen(DAT_00919718, UString("data\\") + UString("Scenarios\\"));
    else
        event = new EEUIESLLoadScreen(DAT_00919728, UString("data\\") + UString("Saved Games\\"));
    ((EEUIFScenarioEditor *)form)->FUN_0058f34a(event);
    event->Dereference();
    return 0;
}
