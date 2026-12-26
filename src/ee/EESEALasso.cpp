#include "EESEALasso.h"

#include "../lle/GERectangle.h"
#include "EEMessages.h"
#include "EESEUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <vector>

void EESEALasso::FUN_005971b6(const GERectangle &rectangle, U32 family, bool unselects, bool onlyUnselects)
{
    std::vector<U32> unitIDs;
    EEUnitPicker::DAT_009125d8.FUN_0050f45a(rectangle, family, unitIDs);
    for (U32 i = 0; i < unitIDs.size(); i++) {
        EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.GetUnit(unitIDs.begin()[i]);
        if (unit != NULL) {
            if (!unit->mUnknown29 && !onlyUnselects)
                gUIManager->GetScenarioEditor()->FUN_0058e1e7(unit);
            else if (unselects)
                gUIManager->GetScenarioEditor()->FUN_0058f753(unit);
        }
    }
}

void EESEALasso::FUN_0040164c()
{
    if (mMessage != NULL) {
        switch (mMessage->GetType()) {
        case kEEMSelectUnits:
            gUIManager->GetScenarioEditor()->FUN_0058f623();
            FUN_005971b6(((EEMSelectUnits *)mMessage)->mRectangle, ((EEMSelectUnits *)mMessage)->mKinds, false, false);
            break;
        case kEEMAddUnitsToSelectedGroup:
            FUN_005971b6(((EEMSelectUnits *)mMessage)->mRectangle, ((EEMSelectUnits *)mMessage)->mKinds, false, false);
            break;
        case kEEMAddAndRemoveUnitsFromSelectedGroup:
            FUN_005971b6(((EEMSelectUnits *)mMessage)->mRectangle, ((EEMSelectUnits *)mMessage)->mKinds, true, false);
            break;
        }
        gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058c1df();
        mMessage->Dereference();
        mMessage = NULL;
    }
}

void EESEALasso::FUN_005972b9(const GERectangle &rectangle, U32)
{
    FUN_005971b6(rectangle, 0, true, true);
    gUserInterfaceThread->FUN_0066192f(this);
}
