#include "EEAServerMigration.h"

#include <windows.h>

#include "../lle/NEMessages.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "EEClient.h"
#include "EEHumanPlayer.h"
#include "EEPhysics.h"
#include "EESelectedGroup.h"
#include "EEServer.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The slots of players that don't have one of the plug-in's
const unsigned char kHostsSlot = 0xfe;
const unsigned char kNoSlot = 0xff;

EEAServerMigration::EEAServerMigration() {}

EEAServerMigration::~EEAServerMigration() {}

// The first player who is left becomes the host, on all machines alike: one
// with mUnknownb43 only if there's no other
void EEAServerMigration::FUN_0040164c()
{
    UString address;
    UString service;
    UWideString name;
    UWideString text;
    UWideString format;
    UWideString oldHost;
    UWideString newHost;
    U32 numPlayers = 0;
    bool wasFound = false;
    bool isHere = false;
    bool isThereAnother = false;

    gPhysicsThread->FUN_00545cee();
    ((EEClient *)DAT_0091984c)->mField_f5 = true;
    if (!((EEClient *)DAT_0091984c)->mUnknowne0) {
        U32 i;

        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

            if (player->mUnknown464 != kHostsSlot && !player->mUnknownb43 && player->mHumanPlayer != NULL
                && player->mUnknown464 != kNoSlot) {
                isThereAnother = true;
                break;
            }
        }
        if (!EEWorld::DAT_00918300.mUnknownb98) {
            for (i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++)
                EEWorld::DAT_00918300.GetPlayer(i)->mSelection->FUN_005f6dfc();
            EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_005f92ff(
                EEWorld::DAT_00918300.GetOwnPlayer()->mSelection);
            ((EEClient *)DAT_0091984c)->FUN_004b0fe7();
        }
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

            if (player->mHumanPlayer == NULL)
                continue;
            if (player->mUnknown464 == kHostsSlot) {
                player->mUnknown464 = kNoSlot;
                oldHost = player->mName;
            } else if (EEWorld::DAT_00918300.GetOwnPlayer() == player) {
                if (!wasFound && (!player->mUnknownb43 || !isThereAnother)) {
                    isHere = true;
                    wasFound = true;
                    player->mUnknown464 = kHostsSlot;
                }
                numPlayers++;
            } else if (player->mUnknown464 != kNoSlot) {
                if (!wasFound && (!player->mUnknownb43 || !isThereAnother)) {
                    isHere = false;
                    wasFound = true;
                    address = ((EEHumanPlayer *)player)->FUN_004a0243();
                    player->mUnknown464 = kHostsSlot;
                    newHost = player->mName;
                } else
                    player->mUnknown464 = kNoSlot;
                numPlayers++;
            }
        }
        if (isHere) {
            gResource->GetString(0x7790, format);
            sprintf(text, format, (const char *)oldHost);
            gUserInterfaceThread->FUN_00661f79(text, 0);
            gResource->GetString(0x7792, text);
            gUserInterfaceThread->FUN_00661f79(text, 0);

            U32 currentCT = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
            U32 currentPhysicsTick = gPhysicsThread->mUnknown80;
            unsigned char serial = ((EEClient *)DAT_0091984c)->mOwnSelectionSerial;

            if (DAT_0091984c != NULL) {
                delete DAT_0091984c;
                DAT_0091984c = NULL;
            }
            DAT_0091984c = new EEServer(UWideString("Migrated Server"), DAT_00918ea8.GetNetworkAdapter(), currentCT,
                                        currentPhysicsTick, false, false);
            ((EEServer *)DAT_0091984c)->StartThreads();
            gPhysicsThread->FUN_00545c3d();
            DAT_0091984c->SetIsMultiplayerSession(true);
            ((EEServer *)DAT_0091984c)
                ->SetSendToSlotForPlayer((unsigned char)EEWorld::DAT_00918300.mOwnPlayer, kHostsSlot);
            EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown464 = kHostsSlot;
            ((EEServer *)DAT_0091984c)->mOwnSelectionSerial = serial;
            ((EEServer *)DAT_0091984c)->mField_34b = true;
            if (numPlayers == 1)
                ((EEServer *)DAT_0091984c)->OnReconnectTimeout();
            else
                ((EEServer *)DAT_0091984c)->StartWaitingForReconnects(numPlayers - 1);
        } else {
            Sleep(7000);
            gResource->GetString(0x7790, format);
            sprintf(text, format, (const char *)oldHost);
            gUserInterfaceThread->FUN_00661f79(text, 0);
            gResource->GetString(0x7793, format);
            sprintf(text, format, (const char *)newHost);
            gUserInterfaceThread->FUN_00661f79(text, 0);
            DAT_0091984c->SearchForGame(false);
            service = "EEService";
            name = "";
            if (((EEClient *)DAT_0091984c)->Connect(address, service, name) == 0) {
                DAT_0091984c->SetLastTickReceived(kNotConnected);
                ((EEClient *)DAT_0091984c)->SetMySendToSlot(kNoSlot);
                DAT_0091984c->ProcessLocalUserInput(
                    new NEMClientReconnectionRequest(DAT_0091984c->GetNumberOfCTsProcessedInPhysics(),
                                                     EEWorld::DAT_00918300.mOwnPlayer),
                    kNoSlot);
            }
        }
    }
    EEWorld::DAT_00918300.mField_b94 = 0;
}
