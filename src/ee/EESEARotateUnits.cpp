#include "EESEARotateUnits.h"

#include "../lle/GETransformation.h"
#include "EEComplexUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

void EESEARotateUnits::FUN_0040164c()
{
    GETransformation location;
    EEUIFScenarioEditor *editor = gUIManager->GetScenarioEditor();
    U32 count = editor->FUN_005604a1();
    for (U32 i = 0; i < count; i++) {
        EEUnit *selected = editor->GetSelected(i);
        EEComplexUnit *unit = selected->GetComplexUnit();
        if (unit != NULL && selected->GetClass()->mAngularAcceleration > 0.0f) {
            location = unit->GetLocation();
            location.SetOrientationYPR(mYaw, 0.0f, 0.0f);
            unit->FUN_005f043b(location, true);
        }
    }
}

void EESEARotateUnits::FUN_0059a6dc(float yaw)
{
    mYaw = yaw;
    gUserInterfaceThread->FUN_0066192f(this);
}
