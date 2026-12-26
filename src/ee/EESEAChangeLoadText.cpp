#include "EESEAChangeLoadText.h"

#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"

EESEAChangeLoadText::EESEAChangeLoadText()
{
}

void EESEAChangeLoadText::FUN_0040164c()
{
    gUIManager->GetScenarioEditor()->FUN_0058f8d8(mText);
}
