#include "EEAResetAllPlayerInfo.h"

#include "CivilizationBuilder.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EESELoadThread.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

EEAResetAllPlayerInfo::~EEAResetAllPlayerInfo()
{
}

void EEAResetAllPlayerInfo::FUN_0040164c()
{
    U32 i;

    for (i = 0; i < mPlayers.size(); i++) {
        FUN_00668465(EEWorld::DAT_00918300.GetPlayer(mPlayers[i])->mUnknown7ac,
                     EEWorld::DAT_00918300.GetPlayer(mPlayers[i]));
        gUIManager->GetScenarioEditor()->GetUnknown200()->FUN_00563102(
            mPlayers[i], EEWorld::DAT_00918300.GetPlayer(mPlayers[i])->GetTechTree()->GetStartEpoch());
    }
    for (i = 0; i < mPlayers.size(); i++)
        gUIManager->GetScenarioEditor()->GetUnknown200()->FUN_0056311d(mPlayers[i], false);
    for (i = 0; i < mPlayers.size(); i++)
        gUIManager->GetScenarioEditor()->GetUnknown200()->FUN_005104ad(
            mPlayers[i], EEWorld::DAT_00918300.GetPlayer(mPlayers[i])->GetTechTree()->GetStartEpoch());
}
