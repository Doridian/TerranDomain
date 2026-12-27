#include "EEWonNetAvailableGameFormManager.h"

#include "../lle/UIForm.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"

const U32 kFormWonNetGames = 32;                // (our name)

EEWonNetAvailableGameFormManager::EEWonNetAvailableGameFormManager()
{
    mTimer = new TMPoll(3000, kTimeMilliseconds, false);
}

EEWonNetAvailableGameFormManager::~EEWonNetAvailableGameFormManager()
{
    delete mTimer;
}

EEWonNetAvailableGameFormManager *EEWonNetAvailableGameFormManager::FUN_00662edf()
{
    UIForm *form = gUIManager->GetFormByID(kFormWonNetGames);
    EEWonNetAvailableGameFormManager *manager;

    if (form->GetFormManager() != NULL)
        manager = (EEWonNetAvailableGameFormManager *)form->GetFormManager();
    else {
        manager = new EEWonNetAvailableGameFormManager;
        form->SetFormManager(manager);
    }
    return manager;
}
