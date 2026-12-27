#include "EESEEQuickLoad.h"

#include "EEUIFScenarioEditor.h"

EESEEQuickLoad::EESEEQuickLoad(EESEAQuickSaveLoad &action)
    : mAction(action)
{
    mAction.Reference();
}

S32 EESEEQuickLoad::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EEUIFScenarioEditor *)form)->FUN_0058f60a(&mAction);
    return 0;
}
