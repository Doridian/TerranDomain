// EECampaignFormManager. The original's file isn't known.
#include "../lle/ErrorSystem.h"
#include "../lle/FSPath.h"
#include "../lle/UIForm.h"

#include "EECampaignFormManager.h"
#include "Class_0052aa81.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#endif

const U32 kFormCampaignScenarios = 33;                      // (our name)

EECampaignFormManager::EECampaignFormManager() : mIsLearning(false)
{
    mDifficultyLevel = DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel;
    mCampaignName = "";
    mScenarioName = "";
    mRequiredCivilization = "";
    mChecksum = 0;
}

EECampaignFormManager::~EECampaignFormManager()
{
}

EECampaignFormManager *EECampaignFormManager::FUN_00675bb3()
{
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager;

    if (form->GetFormManager() != NULL)
        manager = (EECampaignFormManager *)form->GetFormManager();
    else {
        manager = new EECampaignFormManager;
        form->SetFormManager(manager);
    }
    return manager;
}

U32 EECampaignFormManager::FUN_00675bfd(const UWideString &campaign)
{
    U32 checksum = 0;

    if (campaign.EqualsIgnoreCase(DAT_00913b48))
        checksum = DAT_008aa06c;
    if (campaign.EqualsIgnoreCase(DAT_00913b30))
        checksum = DAT_008aa070;
    if (campaign.EqualsIgnoreCase(DAT_00913b18))
        checksum = DAT_008aa074;
#ifdef PORT
    if (!IsConquest() && campaign.EqualsIgnoreCase(DAT_00913b00))
#else
    if (campaign.EqualsIgnoreCase(DAT_00913b00))
#endif
        checksum = DAT_008aa078;
    if (campaign.EqualsIgnoreCase(DAT_00913ae8))
        checksum = DAT_008aa07c;
    if (campaign.EqualsIgnoreCase(DAT_00913ad0))
        checksum = DAT_008aa080;
    return checksum;
}

void EECampaignFormManager::FUN_00675ca2()
{
    UWideString path;
    UString name;
    FSFileSpec *file;

    name = mCampaignName + DAT_009196f8;
    path = "Campaigns\\" + name;

    S32 status = DAT_0091978c->FindFile(UString(path), file);
    if (status == keseOK) {
        file->SetFile(UString(""));
        mChecksum = FUN_00534814(*file, name, false);
        delete file;
    } else
        mChecksum = 0;
}
