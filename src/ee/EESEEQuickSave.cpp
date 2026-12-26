#include "EESEEQuickSave.h"

#include "EESEAQuickSaveScenario.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EESEEQuickSave::EESEEQuickSave(EESEAQuickSaveLoad &action)
    : mAction(action)
{
    mAction.Reference();
}

S32 EESEEQuickSave::ProcessEvent(UIForm *, UIEntity *)
{
    EESEAQuickSaveScenario *action = new EESEAQuickSaveScenario(mAction);

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return 0;
}
