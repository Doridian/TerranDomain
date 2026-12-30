#include "EESEEExitScenario.h"

#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EESEAExitScenario.h"
#include "EESEASaveScenario.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

const S32 kStringSaveScenario = 0x271e;         // (our name)

// the message box's buttons
void FUN_0059f520(UPTR)
{
    EESEAExitScenario *action = new EESEAExitScenario;

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
}

S32 EESEEExitScenario::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;

    gResource->GetString(kStringSaveScenario, text);
    gUIManager->FUN_0065c721(text, 1, 0, FUN_0059f5a0, FUN_0059f520);
    return 0;
}

void FUN_0059f5a0(UPTR)
{
    EESEASaveScenario *action = new EESEASaveScenario;

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    gUIManager->GetScenarioEditor()->mUnknown2b7 = true;
}
