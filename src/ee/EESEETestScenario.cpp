#include "EESEETestScenario.h"

#include "EESEATestScenario.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

S32 EESEETestScenario::ProcessEvent(UIForm *, UIEntity *)
{
    EESEATestScenario *action = new EESEATestScenario;

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return 0;
}
