#include "EESEACreateRandomMap.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GE3DPoint.h"
#include "../lle/TSLocks.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEGameOptions.h"
#include "EEGraphics.h"
#include "EEHumanPlayer.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EERandomMap.h"
#include "EEScenarioManager.h"
#include "EETechTree.h"
#include "EETerrainTable.h"
#include "EEUIManager.h"
#include "EEUIMiniMap.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RandomMapFiles.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Scenario Editor Actions\\EESEACreateRandomMap.cpp"

const S32 kLatestEpoch = 13;                    // (our name)

EESEACreateRandomMap::EESEACreateRandomMap(U32 mapSize, U32 script)
{
    mMapSize = mapSize;
    mScript = script;
    gUserInterfaceThread->FUN_0066192f(this);
}

void EESEACreateRandomMap::FUN_0040164c()
{
    EEGameOptions options;
    GE3DPoint location;
    std::vector<EEPlayer *> players;
    std::vector<EEPlayer *> playing;
    EEMap *theMap = NULL;
    S32 epoch = kLatestEpoch;
    U32 own = EEWorld::DAT_00918300.GetOwnPlayer()->GetPlayerNumber();
    U32 ownPlace = 0;
    S32 width;
    S32 height;
    U32 i;

    gGraphicsThread->FUN_005103fe();
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    gUIManager->UnlockUIForCopyData();
    while (!gGraphicsThread->IsPaused())
        Sleep(1);
    gUIManager->LockUIForCopyData();
    EEWorld::DAT_00918300.mLock->WriteLock();
    options.mMapSize = mMapSize;
    options.FUN_00524e1f(width, height);
    U32 playerCount = EEWorld::DAT_00918300.mPlayerCount;
    EEWorld::DAT_00918300.FUN_0053b90b();
    EEWorld::DAT_00918300.FUN_005334dc(new EEScenarioManager);
    EEWorld::DAT_00918300.FUN_00531191(new EEEnvironmentManager);
    theMap = new EEMap(width, height, playerCount, EETerrainTable::DAT_008d1fd0);
    if (theMap == NULL)
        ESVerify(EE_FILE, 0x6d, "theMap");
    EEWorld::DAT_00918300.FUN_0053229a(theMap);
    DAT_00917bc8.FUN_00426a47(EEWorld::DAT_00918300.GetMap());
    EEWorld::DAT_00918300.FUN_0052f26a(theMap);
    DAT_009428a8->FUN_00514536(EEWorld::DAT_00918300.GetMap());
    EEUIMiniMap::FUN_0065ec44(DAT_009428a8);
    EEWorld::DAT_00918300.FUN_0052e6b0(players);
    for (i = 0; i < players.size(); i++) {
        if (!players[i]->mUnknown467) {
            playing.push_back(players[i]);
            if (i == own)
                ownPlace = playing.size() - 1;
            if (i != 0 && dynamic_cast<EEHumanPlayer *>(players[i]) != NULL) {
                S32 start = players[i]->GetTechTree()->GetStartEpoch();
                if (start < epoch)
                    epoch = start;
            }
        }
    }
    options.mStartingEpoch = epoch;
    U32 seed = gUserInterfaceThread->mSeed;
    FUN_0066d402(options, playing, ownPlace, FUN_0066d650(mScript), seed, theMap, location);
    EEWorld::DAT_00918300.mCamera.FUN_0051ec85(location, true, true);
    for (U32 player = 0; player < players.size(); player++) {
        for (U32 j = 0; j < players[player]->GetWaitingCount(); j++) {
            EEUnit *unit = (EEUnit *)players[player]->FUN_0055fad7(j);
            unit->FUN_00616bf5(unit->FUN_005f3487());
            EEWorld::DAT_00918300.FUN_0053b8e7(players[player]->FUN_0055fad7(j), NULL);
            if (unit->GetClass()->Slot54() && unit->GetComplexUnit()->GetUnknown340() == true)
                players[player]->FUN_00558c93(unit->GetClass()->GetIndex());
        }
    }
    DAT_00917bc8.FUN_00426a47(EEWorld::DAT_00918300.GetMap());
    DAT_00917bc8.FUN_00427d42(EEWorld::DAT_00918300.GetMap());
    DAT_009428a8->FUN_00515a8e();
    DAT_009428a8->FUN_005150f2();
    DAT_009428a8->FUN_00515611();
    gGraphicsThread->FUN_004ffd92();
    gGraphicsThread->FUN_004ffd4f();
    gGraphicsThread->FUN_005104e3();
}
