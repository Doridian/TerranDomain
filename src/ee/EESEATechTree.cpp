#include "EESEATechTree.h"

#include "EESEUITechListBox.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

void EESEATechTree::FUN_0040164c()
{
    EESEUITechListBox *list;
    if (mIsAvailable)
        list = (EESEUITechListBox *)gUIManager->GetScenarioEditor()->GetControlById(kTechnologiesAvailable);
    else
        list = (EESEUITechListBox *)gUIManager->GetScenarioEditor()->GetControlById(kTechnologiesUnavailable);
    list->FUN_00587781(mFirst, mLast);
}
