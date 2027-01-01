#include "EEAJoinOrHostAGame.h"

#include <mbctype.h>
#include <mbstring.h>

#include "../lle/NEMessages.h"
#include "../lle/TSLocks.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "EEWonNet.h"
#include "Class_0052aa81.h"
#include "EEClient.h"
#include "EEGameOptions.h"
#include "EEServer.h"
#include "EEUIELEActivateMultiPlayerClient.h"
#include "EEUIELEActivateMultiPlayerServer.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../../port/network/Network.h"

#include <stdio.h>
#endif

const U32 kFormLobby = 26;
const unsigned char kHostsSlot = 0xff;

EEAJoinOrHostAGame::EEAJoinOrHostAGame(S32 kind, const UWideString &playerName, const UWideString &game)
{
    mKind = kind;
    mPlayerName = playerName;
    mGame = game;
}

EEAJoinOrHostAGame::~EEAJoinOrHostAGame() {}

// Whether it can be a player's or a game's name: it has only the characters that
// are allowed, no space at an end and no two in a row
bool FUN_004031e8(const UWideString &name)
{
    bool isValid = true;
    U32 length = name.GetLength();

    if (length > 0) {
        for (U32 i = 0; i < length; i++) {
            unsigned char character = name[(int)i];

            if (character < ' ' || character == 0x7f || character == '\'' || character == '"' || character == '\\'
                || character == '@')
                isValid = false;
        }
    } else
        isValid = false;
    if (isValid) {
        if (_ismbcspace(name[(int)(length - 1)]) || _ismbcspace(name[(int)0]))
            isValid = false;
        if (isValid) {
            bool wasSpace = false;

            for (U32 i = 0; i < length; i++) {
                if (_ismbcspace(name[(int)i])) {
                    if (wasSpace) {
                        isValid = false;
                        break;
                    }
                    wasSpace = true;
                } else
                    wasSpace = false;
            }
        }
    }
    return isValid;
}

// After a message about a game that couldn't be hosted: looks for games again
static void FUN_004031ab(UPTR)
{
    if (DAT_0091984c != NULL) {
        delete DAT_0091984c;
        DAT_0091984c = NULL;
    }
    DAT_0091984c = new EEClient;
    ((EEClient *)DAT_0091984c)->StartThreads();
}

void EEAJoinOrHostAGame::FUN_0040164c()
{
    UWideString text;
    UString address;
    UString service;
    UWideString name;
    EEPlayerOptions options;
    bool isBehindFirewall = DAT_00919850 != NULL ? DAT_00919850->mUnknown186 == true : false;

    if (FUN_004031e8(mPlayerName)) {
        if (mKind != kHost && mKind != kHostFromLobby) {
            if (DAT_0091984c == NULL) {
                DAT_0091984c = new EEClient;
                ((EEClient *)DAT_0091984c)->StartThreads();
            } else if (DAT_0091984c->IsServer() == true) {
                delete DAT_0091984c;
                DAT_0091984c = NULL;
                DAT_0091984c = new EEClient;
                dynamic_cast<EEClient *>(DAT_0091984c)->StartThreads();
            }
        } else {
            delete DAT_0091984c;
            DAT_0091984c = NULL;
            if (FUN_004031e8(mGame)) {
                if (mKind == kHostFromLobby)
                    DAT_0091984c = new EEServer(mGame, DAT_00918ea8.GetNetworkAdapter(), 0, 0, false, false);
                else
                    DAT_0091984c = new EEServer(mGame, DAT_00918ea8.GetNetworkAdapter(), 0, 0, false, true);
                ((EEServer *)DAT_0091984c)->StartThreads();
                if (!((EEServer *)DAT_0091984c)->GetGameWasPublished()) {
                    gResource->GetString(10010, text);
#ifdef PORT
                    unsigned port;
                    if (NetworkIsPortTaken(port)) {             // the original says that the name is taken
                        char own[128];
                        snprintf(own, sizeof(own), "The network port %u (UDP) is in use. Is the game running twice?", port);
                        text = UWideString(own);
                    }
#endif
                    gUIManager->FUN_0065c6a9(text, 1, 0, FUN_004031ab, true);
                    delete DAT_0091984c;
                    DAT_0091984c = NULL;
                    if (DAT_00919850 != NULL) {
                        DAT_00919850->FUN_004ca0f5();
                        DAT_00919850->FUN_004c86a0(0);
                    }
                } else if (mKind != kHostFromLobby) {
                    DAT_00918ea8.mValues.mPlayerName = mPlayerName;
                    DAT_00918ea8.mValues.mHostGameName = mGame;
                }
            } else {
                gResource->GetString(10005, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, FUN_004031ab, true);
            }
        }

        if (DAT_0091984c != NULL) {
            EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
            EEWorld::DAT_00918300.mUnknown51c = DAT_00918ea8.mValues;
            EEWorld::DAT_00918300.mUnknown51c.mField_408 = true;
            EEWorld::DAT_00918300.mUnknown51c.mCheatCodes = false;
            EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
            switch (mKind) {
            case kJoinAddress:
            case kJoinAddressFromLobby:
                service = "EEService";
                name = "";
                address = mGame;
                ((EEClient *)DAT_0091984c)->SearchForGame(false);
                if (((EEClient *)DAT_0091984c)->Connect(address, service, name) == 0) {
                    NEMessage *message = new NEMClientConnectionRequest(mPlayerName, DAT_00913260,
                                                                         DAT_00919868, isBehindFirewall);
                    UIEvent *event;

                    ((EEClient *)DAT_0091984c)->SendStartConnectMessage(message);
                    DAT_0091984c->ProcessLocalUserInput(message, kHostsSlot);
                    event = new EEUIELEActivateMultiPlayerClient;
                    gUIManager->GetFormByID(kFormLobby)->SetFormOpenEvent(event);
                    event->Dereference();
                    (mKind == kJoinAddressFromLobby ? DAT_00918ea8.mValues.mSierraUserID : DAT_00918ea8.mValues.mPlayerName) = mPlayerName;
                }
                break;
            case kJoinDetected: {
                U32 count = ((EEClient *)DAT_0091984c)->GetDetectedGameCount();

                for (U32 i = 0; i < count; i++) {
                    if (((EEClient *)DAT_0091984c)->GetDetectedGame(i, address, service, name) != 0)
                        break;
                    if (service == "EEService" && name == mGame) {
                        if (((EEClient *)DAT_0091984c)->Connect(address, service, name) == 0) {
                            NEMessage *message = new NEMClientConnectionRequest(mPlayerName, DAT_00913260,
                                                                                 DAT_00919868, isBehindFirewall);
                            UIEvent *event;

                            ((EEClient *)DAT_0091984c)->SendStartConnectMessage(message);
                            DAT_0091984c->ProcessLocalUserInput(message, kHostsSlot);
                            DAT_00918ea8.mValues.mPlayerName = mPlayerName;
                            event = new EEUIELEActivateMultiPlayerClient;
                            gUIManager->GetFormByID(kFormLobby)->SetFormOpenEvent(event);
                            event->Dereference();
                        }
                        break;
                    }
                }
                break;
            }
            case kHost:
            case kHostFromLobby: {
                UIEvent *event = new EEUIELEActivateMultiPlayerServer;

                gUIManager->GetFormByID(kFormLobby)->SetFormOpenEvent(event);
                event->Dereference();
                options.mPlayer = 0;
                options.mType = kPlayerTypeHuman;
                options.mName = mPlayerName;
                options.mPing = 0;
                options.mColor = 0;
                options.mTeam = 0;
                options.mCivilization = DAT_00917bb0.GetField_10(48);
                options.mField_34 = false;
                options.mIsReady = false;
                DAT_0091984c->ProcessLocalUserInput(
                    new NEMClientConnectionRequest(mPlayerName, DAT_00913260, DAT_00919868, isBehindFirewall),
                kHostsSlot);
                break;
            }
            }
        }
    } else {
        gResource->GetString(10004, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
    }
}
