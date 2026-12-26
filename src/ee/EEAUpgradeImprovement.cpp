#include "EEAUpgradeImprovement.h"

#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EESEUnit.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EEAUpgradeImprovement::EEAUpgradeImprovement(EEUnit *unit, S32 improvement, bool isAdding, bool isOrder)
    : mUnit(unit)
{
    unit->Reference();
    mImprovement = improvement;
    mIsAdding = isAdding;
    mIsOrder = isOrder;
    gUserInterfaceThread->FUN_0066192f(this);
}

void EEAUpgradeImprovement::FUN_0040164c()
{
    EEUnitClassUpgrade *upgrade = mUnit->GetUpgrade();

    if (mIsOrder == true) {
        if (mIsAdding == true)
            DAT_0091984c->ProcessLocalUserInput(new EEMImproveUnit(mUnit->GetUnitID(), mImprovement), kNESlotAll);
        else
            DAT_0091984c->ProcessLocalUserInput(new EEMRemoveImprovement(mUnit->GetUnitID(), mImprovement), kNESlotAll);
    } else if (mIsAdding == true) {
        mUnit->GetPlayer()->FUN_0055c0e0(mUnit->GetClass()->GetIndex(), mImprovement, false);
        gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058be4b(mUnit);
        gUIManager->GetScenarioEditor()->UpdateHelpString();
    } else if (upgrade->GetLevel(mImprovement) > 1) {
        mUnit->GetPlayer()->FUN_0055c0e0(mUnit->GetClass()->GetIndex(), mImprovement, true);
        gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058be4b(mUnit);
        gUIManager->GetScenarioEditor()->UpdateHelpString();
        gSoundManager->Play(EESoundObject::FUN_00405a58(0x207)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    } else {
        gSoundManager->Play(EESoundObject::FUN_00405a58(0x208)->GetSound(), 1.0f, 0.0f, 1.0f, false, NULL);
    }
    gUserInterfaceThread->FUN_00661fd4();
}
