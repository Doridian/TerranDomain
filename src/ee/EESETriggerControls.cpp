#include "EESETriggerControls.h"

#include "../lle/UIComboBox.h"
#include "EEACenterCamera.h"
#include "EEScenarioManager.h"
#include "EESETriggerScreen.h"
#include "EESETSArea.h"
#include "EEUIFScenarioEditor.h"
#include "EEWorld.h"

#define SCREEN(form) ((EEUIFScenarioEditor *)(form))->FUN_005604ba()

S32 EESEEShowTab::ProcessEvent(UIForm *form, UIEntity *entity)
{
    SCREEN(form)->FUN_0056cb0e(((UIControl *)entity)->GetID());
    return 0;
}

S32 EESEESelectEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c754();
    return 0;
}

S32 EESEENewEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056ce37();
    return 0;
}

S32 EESEEDuplicateEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056cab8();
    return 0;
}

S32 EESEEDeleteEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c9c2();
    return 0;
}

S32 EESEEIncPriority::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056cd87();
    return 0;
}

S32 EESEEDecPriority::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c955();
    return 0;
}

S32 EESEEAlphaSort::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c6fe();
    return 0;
}

S32 EESEEShowDebugIDs::ProcessEvent(UIForm *form, UIEntity *)
{
    bool &showsIDs = EEWorld::DAT_00918300.GetScenarioManager()->mShowsIDs;

    showsIDs = !showsIDs;
    SCREEN(form)->FUN_0056c754();
    return 0;
}

S32 EESEESelectName::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056cfd5();
    return 0;
}

S32 EESEEAreaCheck::ProcessEvent(UIForm *form, UIEntity *entity)
{
    ((EESETSArea *)SCREEN(form)->GetTab(kTriggersTabAreas))->FUN_0056dbeb(((UIComboBox *)entity)->GetSelection() == 0);
    return 0;
}

S32 EESEECenterCameraOnArea::ProcessEvent(UIForm *form, UIEntity *)
{
    GE2DPoint middle;

    if (((EESETSArea *)SCREEN(form)->GetTab(kTriggersTabAreas))->FUN_0056d9f3(middle)) {
        EEACenterCamera *center = new EEACenterCamera;

        center->FUN_00401f3e((U32)middle.GetX(), (U32)middle.GetY());
        center->Dereference();
    }
    return 0;
}
