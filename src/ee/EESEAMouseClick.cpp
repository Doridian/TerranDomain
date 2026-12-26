#include "EESEAMouseClick.h"

#include "EEMessages.h"
#include "EEMouse.h"
#include "EESEUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnit.h"
#include "EEUnitPicker.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

void EESEAMouseClick::FUN_0040164c()
{
    if (mMessage != NULL) {
        EEUnit *unit;
        switch (mMessage->GetType()) {
        case kEEMSelectUnit:
            gUIManager->GetScenarioEditor()->FUN_0058f623();
            unit = (EEUnit *)EEWorld::DAT_00918300.GetUnit(((EEMAddUnitToSelectedGroup *)mMessage)->mUnitID);
            if (unit != NULL)
                gUIManager->GetScenarioEditor()->FUN_0058e1e7(unit);
            break;
        case kEEMAddUnitToSelectedGroup:
            unit = (EEUnit *)EEWorld::DAT_00918300.GetUnit(((EEMAddUnitToSelectedGroup *)mMessage)->mUnitID);
            if (unit != NULL && !unit->mUnknown29)
                gUIManager->GetScenarioEditor()->FUN_0058e1e7(unit);
            else
                gUIManager->GetScenarioEditor()->FUN_0058f753(unit);
            break;
        case kEEMUnselectAllUnits:
            gUIManager->GetScenarioEditor()->FUN_0058f623();
            break;
        case kEEMAlwaysAddUnitToSelectedGroup:
            unit = (EEUnit *)EEWorld::DAT_00918300.GetUnit(((EEMAddUnitToSelectedGroup *)mMessage)->mUnitID);
            if (unit != NULL && !unit->mUnknown29)
                gUIManager->GetScenarioEditor()->FUN_0058e1e7(unit);
            break;
        }
        gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058c1df();
        mMessage->Dereference();
        mMessage = NULL;
    }
}

void EESEAMouseClick::FUN_00403cf1(float, float, bool, U32, bool shouldFace, float, bool)
{
    NEMessage *message = NULL;
    if (!shouldFace) {
        EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->GetLocation(), false);
        if (unit != NULL) {
            if (unit->GetComplexUnit() != NULL && unit->mUnknown29)
                message = new EEMAddUnitToSelectedGroup(unit->GetUnitID());
            unit->FUN_004fcad3();
        } else {
            message = new EEMUnselectAllUnits;
        }
        if (message != NULL) {
            mMessage = message;
            gUserInterfaceThread->FUN_0066192f(this);
        }
    }
}
