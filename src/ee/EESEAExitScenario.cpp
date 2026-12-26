#include "EESEAExitScenario.h"

#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

EESEAExitScenario::EESEAExitScenario()
{
}

void EESEAExitScenario::FUN_0040164c()
{
    gUIManager->GetScenarioEditor()->FUN_0058f2b8(false);
}
