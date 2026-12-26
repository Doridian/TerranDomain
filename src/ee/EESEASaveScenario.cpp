#include "EESEASaveScenario.h"

#include "EEMap.h"
#include "EEUIESLSaveScreen.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

EESEASaveScenario::EESEASaveScenario()
{
}

void EESEASaveScenario::FUN_0040164c()
{
    // this one is lost: it is made anew below
    EEUIESLSaveScreen *event = new EEUIESLSaveScreen(DAT_00919718, UString("data\\") + UString("Scenarios\\"));

    gUIManager->GetScenarioEditor()->FUN_0058f866();
    if (gUIManager->mUnknown13c == true) {
        EEWorld::DAT_00918300.GetMap()->FUN_00517e3a();
        event = new EEUIESLSaveScreen(DAT_00919718, UString("data\\") + UString("Scenarios\\"));
    } else
        event = new EEUIESLSaveScreen(DAT_00919728, UString("data\\") + UString("Saved Games\\"));
    gUserInterfaceThread->FUN_00661cf8(event, NULL);
    event->Dereference();
}
