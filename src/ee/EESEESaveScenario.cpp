#include "EESEESaveScenario.h"

#include "EESEASaveScenario.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

S32 EESEESaveScenario::ProcessEvent(UIForm *, UIEntity *)
{
    EESEASaveScenario *action = new EESEASaveScenario;

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return 0;
}
