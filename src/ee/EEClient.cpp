#include "EEClient.h"

#include <mbstring.h>
#include <windows.h>

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEColor.h"
#include "../lle/NEMessages.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "EEABootClientFromCanceledGame.h"
#include "EEAServerMigration.h"
#include "EEGameOptions.h"
#include "EEGraphics.h"
#include "EEHumanPlayer.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEPSaveGameHeader.h"
#include "EEServer.h"
#include "EESoundObject.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"

// WON's lobby gets back what it had for this game: this player isn't in it any more
#define LEAVE_LOBBY_GAME() \
    if (DAT_00919850 != NULL) { \
        DAT_00919850->FUN_004ca0f5(); \
        DAT_00919850->FUN_004c86a0(0); \
    }

#define TEXT_OF(string) ((const unsigned char *)(const char *)(string))

static UWideString DAT_008cf978;                // nothing uses it

EEClient::EEClient() : mUISlotNumber(0xff)
{
    mUnknowne0 = false;
    mField_f5 = false;
    mUnknownf6 = true;
    mUnknownf7 = false;
    mUnknownf8 = false;
    mHasLoaded = false;
    mUnknownfa = false;
    mUnknownfb = false;
    FUN_004b0fe7();
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Communications\\EEClient.cpp", 71,
                 TSScheduler::CreateCriticalSection(this->mFastSelectionLock) == keseOK);
}

EEClient::~EEClient()
{
    StopThreads();
    TSScheduler::DestroyCriticalSection(mFastSelectionLock);
}

// The host's place is free: he has closed the game
void EEClient::FUN_004afe78(U32 player, const EEPlayerOptions &options)
{
    if (options.mPlayer == 0 && options.mType == kPlayerTypeOpen) {
        EEABootClientFromCanceledGame *action = new EEABootClientFromCanceledGame(0, false);
        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
    } else
        gUserInterfaceThread->FUN_00661fe9((unsigned char)player, 7);
}

bool EEClient::IsSilenceExpected()
{
    return mUnknownf7;
}

void EEClient::OnConnect(U32 status)
{
    UWideString format;
    UWideString text;

    switch (status) {
    case kConnectFailed:
        if (FUN_0067f2a5(true))
            FUN_0067c6a0(false);
        else {
            gUserInterfaceThread->FUN_00661db4(NULL);
            if (DAT_00919850 != NULL && gUIManager->IsFormVisible(gUIManager->GetFormByID(0x20))) {
                DAT_00919850->FUN_004ca0f5();
                DAT_00919850->FUN_004c86a0(0);
            }
            gResource->GetString(0x271c, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
        break;
    case kConnectStarted:
        if (!FUN_0067f2a5(true)) {
            gResource->GetString(0x7c68, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, false);
        }
        break;
    case 4:
        gUserInterfaceThread->FUN_00661db4(NULL);
        gResource->GetString(0x7c68, format);
        sprintf(text, "%s Retry: %d times", (const char *)format,
                ((EEClient *)DAT_0091984c)->GetNumConnectionTrys());
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, false);
        break;
    }
}

#ifdef PORT
void EEClient::AnswerAgain(NEMessage *message)
{
    NESynchronousClient::AnswerAgain(message);
    if (message->GetType() == kEEMLoadOrSaveGame && ((EEMLoadOrSaveGame *)message)->mField_14 == mSaved) {
        EEMLoadOrSaveGameResponse *response = new EEMLoadOrSaveGameResponse(mSaved);

        ProcessLocalUserInput(response, kNESlotServer);      // as EEPhysics
    }
}
#endif

// The game that is to be played: a saved one, a scenario or a campaign. NULL if it's here already
FSFileSpec *EEClient::OpenIncomingFile(const UWideString &name, U32 fileID)
{
    EEPSaveGameHeader header;
    FSFileSpec *file = NULL;
    UWideString extension;

    if (name.GetLength() >= 5) {
        extension = name.GetIndexedSubstring(name.GetLength() - 4, name.GetLength());
        file = new FSFileSpec;
        file->SetVolume(gStartupVolume);
        if (_mbsicmp(TEXT_OF(extension), TEXT_OF(DAT_00919728)) == 0)
            file->SetDirectory(gStartupDirectory + "data\\" + "Saved Games\\");
        else if (_mbsicmp(TEXT_OF(extension), TEXT_OF(DAT_00919718)) == 0)
            file->SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
        else if (_mbsicmp(TEXT_OF(extension), TEXT_OF(DAT_009196f8)) == 0)
            file->SetDirectory(gStartupDirectory + "data\\" + "Campaigns\\");
        else {
            file->GetFile();
            delete file;
            file = NULL;
            return file;
        }
        {
            UString plain((const char *)name);
            file->SetFile(plain);
        }
        file->GetFile();
        if (file->Open(kfsaRead) == keseOK) {
            file->Close();
            header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
            header.mMinor = EEPSaveGameHeader::DAT_0082c910;
            header.FUN_0053f60a(file);
            U32 id = header.mFileID;
            file->GetFile();
            if (id == fileID) {
                file->GetFile();
                delete file;
                file = NULL;
            } else {
                file->GetFile();
                file->Delete();
                if (file->Create() == keseOK) {
                    if (file->Open(kfsaWrite) == keseOK)
                        file->GetFile();
                    else {
                        file->GetFile();
                        delete file;
                        file = NULL;
                    }
                } else {
                    file->GetFile();            // and gives back a file that isn't open
#ifdef PORT
                    delete file;
                    file = NULL;
#endif
                }
            }
        } else {
            file->GetFile();
            file->Delete();
            if (file->Create() == keseOK) {
                if (file->Open(kfsaWrite) == keseOK)
                    file->GetFile();
                else {
                    file->GetFile();
                    delete file;
                    file = NULL;
                }
            } else {
                file->GetFile();
                delete file;
                file = NULL;
            }
        }
    } else {
#ifndef PORT                                    // there is none
        file->GetFile();
#endif
        file = NULL;
    }
    return file;
}

void EEClient::DrawDebugInfo(unsigned char slot, U32, bool isOutOfSync, bool isExiting)
{
    GEColor color(1.0f, 1.0f, 1.0f);
    UWideString text;
    UWideString format;
    UWideString name;
    U32 nothing = 0;
    U32 sample;
    U32 instance;

    if (mUnknownfb || mUnknowne0)
        return;
    if (slot == kNESlotServer) {
        if (isOutOfSync) {
            SPEND(16, EEWorld::DAT_00918300.mTeams.size());  // the row below is read by a call then
            gResource->GetString(0x7bdd, format);
            gResource->GetString(0x7c45, name);
            sprintf(text, format, (const char *)EEWorld::DAT_00918300.FUN_0052e6ef(kNESlotServer)->mName);
            gUserInterfaceThread->FUN_00661e91(color, name, text, DAT_00917bb0.GetField_10(25) * 2, 0);
        }
        if (!mUnknownf6)
            mUnknownf8 = true;
        OnServerLost();
    } else if (slot == GetPlayerNumber()) {
        if (isExiting) {
            mUnknowne0 = true;
            FUN_004c36ce(nothing);
        } else {
            if (isOutOfSync)
                gResource->GetString(0x7bde, format);
            else
                gResource->GetString(0x7bdf, format);
            sprintf(text, format);
            mUnknownf7 = true;
            mUnknownfb = true;
            mUnknowne0 = true;
            gUIManager->FUN_0065c6a9(text, 1, 0, (MessageBoxCallback)FUN_004c36ce, true);
        }
    } else {
        if (isOutOfSync)
            gResource->GetString(0x7bdc, format);
        else
            gResource->GetString(0x7794, format);
        sprintf(text, format, (const char *)EEWorld::DAT_00918300.GetPlayer(slot)->mName);
        gResource->GetString(0x7c45, name);
        gUserInterfaceThread->FUN_00661e91(color, name, text, DAT_00917bb0.mRows[25].field_10 * 2, 0);
        EEWorld::DAT_00918300.FUN_00530bf8(slot);
    }
    if (!isExiting) {
        if (isOutOfSync)
            FUN_00534d85(UString("sounds\\OutOfSynch.wav"), 0x31, &sample, &instance, true);
        else
            FUN_00534d85(UString("sounds\\Booted.wav"), 0x31, &sample, &instance, true);
    }
}

bool EEClient::IsMigrating()
{
    return mField_f5;
}

U32 EEClient::GetConnectArgument()
{
    return DAT_00918ea8.GetNetworkAdapter();
}

unsigned char EEClient::GetUISlotNumber()
{
    return mUISlotNumber;
}

void EEClient::HandleMessage(NEMessage *message)
{
    UWideString text;
    UWideString format;
    EEPlayerOptions unused;
    U32 numInputs = 0;
    U32 unusedTick;
    NEMessage *input;
    S32 type = message->GetType();

    switch (type) {
    case kNEMCommunicationsTick: {
        NEMCommunicationsTick *tick = (NEMCommunicationsTick *)message;
        unsigned char ticks = tick->GetPhysicsTicksToPerform();
        U32 count = tick->GetNumberOfPlayerInputs();

        for (U32 i = 0; i < count; i++) {
            tick->GetPlayerInput(i, input);
            if (input->GetForSpecificSlot() == kNESlotAll || input->GetForSpecificSlot() == GetMySendToSlot())
                numInputs++;
        }
        if (ticks != 0xff) {
            mCurrentPhysicsTick += ticks;
            unsigned char ticksPerSecond = tick->GetPhysicsTicksPerSecond();
            NEMPhysicsTick *physicsTick = new NEMPhysicsTick(ticks, numInputs, ticksPerSecond,
                                                             tick->GetGenerateChecksum(), tick->GetDumpTheWorld());
            gPhysicsThread->mServerMessageQueueLock->Enter();
            gPhysicsThread->FUN_00546b16(physicsTick);
            for (U32 j = 0; j < count; j++) {
                tick->GetPlayerInput(j, input);
                if (input->GetForSpecificSlot() == kNESlotAll || input->GetForSpecificSlot() == GetMySendToSlot()) {
                    input->Reference();
                    gPhysicsThread->FUN_00546b16(input);
                }
            }
            gPhysicsThread->mServerMessageQueueLock->Leave();
        } else {
            gPhysicsThread->mServerMessageQueueLock->Enter();
            unusedTick = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
            DAT_0091984c->IncrementNumberOfCTsProcessedInPhysics();
            gPhysicsThread->mServerMessageQueueLock->Leave();
            for (U32 j = 0; j < count; j++) {
                tick->GetPlayerInput(j, input);
                if (input->GetForSpecificSlot() == kNESlotAll || input->GetForSpecificSlot() == GetMySendToSlot())
                    FUN_004b0cbe(input);
            }
        }
        break;
    }
    case kNEMClientConnectionRequestResponse: {
        NEMClientConnectionRequestResponse *response = (NEMClientConnectionRequestResponse *)message;
        EEABootClientFromCanceledGame *action;

        if (response->GetError() == kJoinAccepted) {
            mUISlotNumber = response->GetUISlotNumber();
            EEMessage::DAT_008cfa04 = false;
            if (FUN_0067f2a5(true))
                FUN_0067c6a0(true);
            else
                gUserInterfaceThread->FUN_00661e5d(gUIManager->GetFormByID(0x1a));
            DAT_0091984c->SetNumberOfCTsProcessedInPhysics(response->GetCurrentCT());
            DAT_0091984c->SetCurrentCommunicationsTick(response->GetCurrentCT());
            unusedTick = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
        } else if (mUISlotNumber == 0xff) {
            if (FUN_0067f2a5(true))
                FUN_0067c6a0(false);
            else if (response->GetError() == kJoinNameTaken) {
                LEAVE_LOBBY_GAME();
                gUserInterfaceThread->FUN_00661db4(NULL);
                gResource->GetString(0x2711, format);
                gUIManager->FUN_0065c6a9(format, 1, 0, NULL, true);
                Disconnect();
            } else if (response->GetError() == kJoinOtherFiles) {
                LEAVE_LOBBY_GAME();
                gUserInterfaceThread->FUN_00661db4(NULL);
                gResource->GetString(0x76ed, format);
                gUIManager->FUN_0065c6a9(format, 1, 0, NULL, true);
                Disconnect();
            } else if (response->GetError() == kJoinNoPlace) {
                LEAVE_LOBBY_GAME();
                gUserInterfaceThread->FUN_00661db4(NULL);
                gResource->GetString(0x2712, format);
                gUIManager->FUN_0065c6a9(format, 1, 0, NULL, true);
                Disconnect();
#ifdef PORT
            } else if (response->GetError() == kJoinHasStarted) {
                LEAVE_LOBBY_GAME();
                gUserInterfaceThread->FUN_00661db4(NULL);
                gResource->GetString(kJoinHasStarted, format);
                gUIManager->FUN_0065c6a9(format, 1, 0, NULL, true);
                Disconnect();
#endif
            } else if (response->GetError() == kJoinOtherVersion) {
                LEAVE_LOBBY_GAME();
                gUserInterfaceThread->FUN_00661db4(NULL);
                gResource->GetString(0x2718, format);
                sprintf(text, format, (const char *)response->GetVersion(), (const char *)DAT_00913260);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                Disconnect();
            }
        } else if (response->GetError() == kJoinThrownOut) {
            LEAVE_LOBBY_GAME();
            action = new EEABootClientFromCanceledGame(0x2717, false);
            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
            Disconnect();
        } else if (response->GetError() == kJoinGameClosed) {
            LEAVE_LOBBY_GAME();
            action = new EEABootClientFromCanceledGame(0x271b, false);
            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
            Disconnect();
        } else if (response->GetError() == kJoinUnknown9) {
            LEAVE_LOBBY_GAME();
            gUserInterfaceThread->FUN_00661db4(NULL);
            gResource->GetString(0x2751, format);
            sprintf(text, format, (const char *)response->GetVersion(), (const char *)DAT_00913260);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            Disconnect();
        } else if (response->GetError() == kJoinLeft) {
            LEAVE_LOBBY_GAME();
            Disconnect();
        }
        break;
    }
    case kNEMClientReconnectionRequestResponse: {
        NEMClientReconnectionRequestResponse *response = (NEMClientReconnectionRequestResponse *)message;

        DAT_0091984c->SetNumberOfCTsProcessedInPhysics(response->GetCurrentCT());
        DAT_0091984c->SetCurrentCommunicationsTick(response->GetCurrentCT());
        unusedTick = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
        DAT_0091984c->GetCurrentCommunicationsTick();
        break;
    }
    case kEEMNewEdictEnacted:
        DAT_0091984c->GetNumHumanPlayers();     // unused, but the original has the case, too
        break;
    case kEEMLoadOrSaveGame:
    case kEEMLagStatus:
        message->Execute();
        message->Dereference();
        break;
    case kEEMToggleDayNight:
    case kEEMSnapToDaylight:
        message->Execute();
        break;
    }
}

// An order gets the serial of the newest selection; what changes the selection makes a newer one, and does it here
// at once, for the predicted one
void EEClient::BeforeSending(NEMessage *message)
{
    switch (message->GetType()) {
    case kEEMSelectUnit:
    case kEEMAddUnitToSelectedGroup:
    case kEEMRemoveUnitFromSelectedGroup:
    case kEEMUnselectAllUnits:
    case kEEMSelectUnits:
    case kEEMAddUnitsToSelectedGroup:
    case kEEMAddAndRemoveUnitsFromSelectedGroup:
    case kEEMAlwaysAddUnitToSelectedGroup:
    case kEEMSavedGroupAddSelection:
    case kEEMSavedGroupSelect:
    case kEEMSelectTheseUnits:
        if (!mField_f5) {
            mFastSelectionLock->Enter();
            unsigned char serial = mOwnSelectionSerial;
            serial++;
            mOwnSelectionSerial = serial;
            ((EEMessage *)message)->mSelectionSerial = serial;
            mUnknownf4 = true;
            EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055636c(message);
            mUnknownf4 = false;
            mFastSelectionLock->Leave();
        }
        break;
    default: {
        EEMessage *order = dynamic_cast<EEMessage *>(message);
        if (order != NULL) {
            mFastSelectionLock->Enter();
            order->mSelectionSerial = mOwnSelectionSerial;
            mFastSelectionLock->Leave();
        }
    }
    }
}

void EEClient::OnServerLost()
{
    UWideString text;

    if (mCurrentPhysicsTick > 0) {
        if (mUnknownf6) {
            gResource->GetString(0x779d, text);
            gUserInterfaceThread->FUN_00661f79(text, 1);
            Sleep(500);
            EEAServerMigration *action = new EEAServerMigration;
            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
        }
    } else if (!mUnknowne0) {
        if (mHasLoaded) {
            mUnknownfa = true;
            mUnknowne0 = true;
            gUserInterfaceThread->FUN_00661be9();
        } else {
            UIForm *form = gUIManager->GetFormByID(0x1a);
            if (gUIManager->GetCurrentForm() == form) {
                LEAVE_LOBBY_GAME();
                EEABootClientFromCanceledGame *action = new EEABootClientFromCanceledGame(0x271b, false);
                gUserInterfaceThread->FUN_0066192f(action);
                action->Dereference();
                Disconnect();
            }
        }
    }
}

// The ticks before the game runs have no physics ticks: their inputs are for the lobby, or for loading
void EEClient::FUN_004b0cbe(NEMessage *message)
{
    UWideString text;
    EEPlayerOptions options;
    UWideString unused1;
    UWideString unused2;
    SPEND(80, EEWorld::DAT_00918300.mTeams.size());
    NEProtocol *protocol;
    S32 type = message->GetType();

    switch (type) {
    case kEEMFullPlayerInformation: {
        EEMFullPlayerInformation *information = (EEMFullPlayerInformation *)message;

        if (message->GetOriginatingSlot() == GetMySendToSlot())
            break;
        options.mColor = information->mColor;
        options.mType = information->mType;
        options.mTeam = information->mTeam;
        options.mName = information->mName;
        options.mCivilization = information->mCivilization;
        options.mIsReady = information->mIsReady;
        options.mPlayer = information->mPlayer;
        options.mPing = information->GetPing();
        options.mField_4 = information->mField_28;
        options.mField_36 = information->mField_42;
        options.mField_34 = options.mPlayer == mUISlotNumber;
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        EEWorld::DAT_00918300.GetGameOptions().mPlayers[options.mPlayer] = options;
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
        FUN_004afe78(information->mPlayer, options);
        break;
    }
    case kNEMXferStatus:
        gUserInterfaceThread->FUN_00662058(((NEMXferStatus *)message)->GetClientSlot(),
                                           ((NEMXferStatus *)message)->GetPercentDone());
        if (((NEMXferStatus *)message)->GetStatusID() == kXferReadFailed) {
            gResource->GetString(0x2750, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
        break;
    case kNEMStartGame: {
        EEWorld::DAT_00918300.mUnknownb90 = ((NEMStartGame *)message)->GetOffsetStartTime();
        // a sum that nothing uses any more: a key for the plug-in, by where it goes
        S32 sum = gPhysicsThread->FUN_005531c2(0, 0x7fffffff);
        sum += EEWorld::DAT_00918300.mPlayerCount;
        for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            text = EEWorld::DAT_00918300.mPlayers[i]->mName;
            for (U32 j = 0; j < text.GetLength(); j++)
                sum += text[(int)j];
        }
        EEWorld::DAT_00918300.FUN_0044131b();
        NEProtocol::GetProtocol(0, protocol);
        protocol->GetStatus(UWideString(""), 0xffff0000);
        DAT_0091984c->SetIsMultiplayerSession(true);
        OnStartGame(0);
        break;
    }
    case kNEMPlayerConnectionCheck:
        ProcessLocalUserInput(
            new NEMPlayerConnectionCheckResponse(((NEMPlayerConnectionCheck *)message)->GetPingTimeStart()),
            kNESlotAll);
        break;
    case kNEMClientConnectionRequestResponse:
        if (((NEMClientConnectionRequestResponse *)message)->GetError() == kJoinReady) {
            gUserInterfaceThread->FUN_00662073();
            if (DAT_00919850 != NULL)
                DAT_00919850->FUN_005248d4();
        }
        break;
    case kEEMStartLoading:
    case kEEMUpdatePingStat:
        message->Execute();
        break;
    case kEEMPlayerInformation:
        if (message->GetOriginatingSlot() == GetMySendToSlot())
            break;
        message->Execute();
        break;
    case kEEMGameOptions:
        if (message->GetOriginatingSlot() == GetMySendToSlot())
            break;
        message->Execute();
        break;
    default:
        message->Execute();
        break;
    case kEEMPlayerSlotInfo: {
        EEMPlayerSlotInfo *information = (EEMPlayerSlotInfo *)message;

        EEWorld::DAT_00918300.mLock->WriteLock();
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(information->mPlayer);
        if (player != NULL) {
            player->mUnknown464 = information->mSlot;
            if (player->Slot74()) {
                ((EEHumanPlayer *)player)->FUN_004a024a(information->mName);
                player->mUnknownb43 = information->mIsBehindFirewall;
            }
        }
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        break;
    }
    }
}

void EEClient::FUN_004b0fe7()
{
    mUnknownf4 = false;
    mUnknownf2 = 0;
    mOwnSelectionSerial = 0;
    for (S32 i = 0; i < kNumSelectionSerials; i++)
        mSelectionSerials[i] = 0;
}

// Everyone has loaded: the graphics go on, and the physics begin
U32 EEClient::OnStartGame(U32)
{
    GEColor color(1.0f, 1.0f, 1.0f);
    UWideString name;
    UWideString text;
    UWideString format;

    gGraphicsThread->FUN_005104e3();
    while (gGraphicsThread->IsPaused())
        Sleep(1);
    gPhysicsThread->mThread->Post(kPhysicsStart, NULL, NULL, true);
    while (!gPhysicsThread->mIsRunning)
        Sleep(1);
    gUIManager->mUnknown12c->FUN_0064fc01(0);
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

        if (player->Slot74() && player->mUnknown464 == kNESlotAll) {
            gResource->GetString(0x7794, format);
            sprintf(text, format, (const char *)player->mName);
            gResource->GetString(0x7c45, name);
            gUserInterfaceThread->FUN_00661e91(color, name, text, DAT_00917bb0.mRows[25].field_10 * 2, 0);
            EEWorld::DAT_00918300.FUN_00530bf8(i);
        }
    }
    return 0;
}

// Nothing has come from the host for 10 s or more
void EEClient::OnSilence(U32 millisecondsLeft)
{
    UWideString text;
    UWideString unit;
    UWideString format;

    gResource->GetString(0x779d, text);
    gResource->GetString(0x76ab, unit);
    format = text + UWideString("  (%d ") + unit + UWideString(")");
    sprintf(text, format, millisecondsLeft / 1000);
    gUserInterfaceThread->FUN_00661f79(text, 1);
}
