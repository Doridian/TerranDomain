#include "EEAUserPauseGame.h"

#include "EEServer.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

void EEAUserPauseGame::FUN_0040164c()
{
    if (DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0 && DAT_0091984c->IsServer()) {
        EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);
        if (EEWorld::DAT_00918300.mUnknownba2 == true) {
            server->UnpauseGame();
            gUserInterfaceThread->FUN_00661c5e(false);
            EEWorld::DAT_00918300.mUnknownba2 = false;
        } else {
            server->PauseGame();
            gUserInterfaceThread->FUN_00661c5e(true);
            EEWorld::DAT_00918300.mUnknownba2 = true;
        }
    }
}
