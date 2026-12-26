#include "EESEAQuickSaveScenario.h"

#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

void EESEAQuickSaveScenario::FUN_0040164c()
{
    gUIManager->GetScenarioEditor()->FUN_0058f866();
    EEAQuickSaveLoad *action = &mAction;
    action->mUnknown28 = false;
    action->mUnknown29 = true;
    gUserInterfaceThread->FUN_0066192f(action);
}

EESEAQuickSaveScenario::EESEAQuickSaveScenario(EEAQuickSaveLoad &action)
    : mAction(action)
{
    mAction.Reference();
}
