#include "EESEEChangeViewport.h"

#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

S32 EESEEChangeViewport::ProcessEvent(UIForm *, UIEntity *)
{
    if (gUIManager->GetScenarioEditor() != NULL) {
        gUIManager->GetScenarioEditor()->FUN_0058f883(mWorld, !mIsHidden);
        gUIManager->RedrawAll();
    }
    return 0;
}
