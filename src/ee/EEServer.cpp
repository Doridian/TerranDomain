#include "EEServer.h"

#include <mbstring.h>
#include <windows.h>

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEColor.h"
#include "../lle/NEMessages.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "Class_0052aa81.h"
#include "EEARemovePlayer.h"
#include "EEGameOptions.h"
#include "EEGraphics.h"
#include "EEHumanPlayer.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEPSaveGameHeader.h"
#include "EESoundObject.h"
#include "EEUIEMGPauseGame.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "SavedGames.h"
#ifdef PORT
#include "../../port/OrderChecks.h"
#endif

// a place's first colour in the lobby, as EEUIEGameSetupEvents.cpp's
static const U32 DAT_008a55f0[kNumPlayerOptions] = { 0, 1, 4, 9, 2, 15, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15 };
static U32 DAT_008a5630 = (U32)-1;              // the sample of the sound of a player who is out

#pragma intrinsic(memset)

EEServer::EEServer(UNCHANGED UWideString &name, U32 adapter, U32 currentCT, U32 currentPhysicsTick, bool publish, bool unused)
    : NESynchronousServer(kNumPlayerOptions, 350, 60, DAT_00918ea8.FUN_0049740f().mMaxPTsPerSecond,
                          DAT_00918ea8.FUN_0049740f().mMinPTsPerSecond,
                          (100.0f / DAT_00918ea8.FUN_0049740f().mPTRateTuningThreshold),
                          DAT_00918ea8.FUN_0049740f().mMaxCTSendInterval,
                          DAT_00918ea8.FUN_0049740f().mCTSendIntervalStepUp,
                          DAT_00918ea8.FUN_0049740f().mCTSendIntervalStepDown, currentCT, currentPhysicsTick, name,
                          publish, unused, adapter)
{
    mEdict = 0;
    memset(mHasVoted, 0, sizeof(mHasVoted));
    mVotesFor = 0;
    mVotesAgainst = 0;
    mVoteCount = 0;
    mNumStartLoadingResponses = 0;
    mLoadingState = kLoadingDone;
    mNumPlayersGone = 0;
    mUnknown34c = false;
    mLaggerBits = 0;
    mField_34b = false;
    FUN_004c459a();
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Communications\\EEServer.cpp", 107,
                 TSScheduler::CreateCriticalSection(this->mSearchForSlotLock) == keseOK);
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Communications\\EEServer.cpp", 110,
                 TSScheduler::CreateCriticalSection(this->mFastSelectionLock) == keseOK);
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Communications\\EEServer.cpp", 113,
                 TSScheduler::CreateCriticalSection(this->mAttemptToRemovePlayerLock) == keseOK);
}

EEServer::~EEServer()
{
    StopThreads();
    TSScheduler::DestroyCriticalSection(mSearchForSlotLock);
    TSScheduler::DestroyCriticalSection(mFastSelectionLock);
    TSScheduler::DestroyCriticalSection(mAttemptToRemovePlayerLock);
}

// The host asks for a place like everyone else, and it's his request that clears the list. In WON's lobby the list
// is there already.
void EEServer::FUN_004c26ff(unsigned char slot, EEPlayerOptions &options, const UWideString &version, U32 checksum)
{
    EEPlayerOptions player;
    EEPlayerOptions other;
    EEPSaveGameHeader header;
    Class_004c2fc1 game;
    NEMClientConnectionRequestResponse *response;
    bool isAccepted = true;
    U32 i;
    FSFileSpec *file;

    SPEND(100, EEWorld::DAT_00918300.mTeams.size());
    SPEND(60, EEWorld::DAT_00918300.mTeams.size());
    LockSendCommunicationsTick();
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    StopPing();
    mSearchForSlotLock->Enter();
    if (version != DAT_00913260) {
        response = new NEMClientConnectionRequestResponse(kJoinOtherVersion, DAT_00913260, slot,
                                                          GetCurrentCommunicationsTick(), 0xff);
        response->SetOriginatingSlot(kNESlotServer);
        SendMessageTo(slot, response, true);
        response->Dereference();
        UnregisterSlot(slot);
        isAccepted = false;
    } else if (checksum != DAT_00919868) {
        response = new NEMClientConnectionRequestResponse(kJoinOtherFiles, DAT_00913260, slot,
                                                          GetCurrentCommunicationsTick(), 0xff);
        response->SetOriginatingSlot(kNESlotServer);
        SendMessageTo(slot, response, true);
        response->Dereference();
        UnregisterSlot(slot);
        isAccepted = false;
    }
    if (slot == kNESlotServer) {
        U32 numPlaces;

        mSlotsByPlace.clear();
        EEMessage::DAT_008cfa04 = false;
        player.mType = kPlayerTypeOpen;
        numPlaces = EEWorld::DAT_00918300.GetGameOptions().mField_408 ? 16 : 2;
        if (!FUN_0067f2a5(true)) {
            for (i = 0; i < kNumPlayerOptions; i++) {
                player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                player.mPlayer = i;
                player.mColor = DAT_008a55f0[i];
                player.mField_34 = false;
                player.mCivilization = DAT_00917bb0.GetField_10(48);
                player.mIsReady = false;
                player.mPing = 0;
                player.mName = "";
                player.mTeam = 0;
                if (i + 1 <= numPlaces && i < 8) {
                    if (i == 1 && EEWorld::DAT_00918300.GetGameOptions().mField_408 != true)
                        player.mTeam = 0;
                    else
                        player.mType = kPlayerTypeOpen;
                } else
                    player.mType = kPlayerTypeClosed;
                EEWorld::DAT_00918300.GetGameOptions().mPlayers[i] = player;
            }
        }
    }
    if (isAccepted == true && GetGameState() == kGameClosed) {
        response = new NEMClientConnectionRequestResponse(kJoinHasStarted, DAT_00913260, slot,
                                                          GetCurrentCommunicationsTick(), 0xff);
        response->SetOriginatingSlot(kNESlotServer);
        SendMessageTo(slot, response, true);
        response->Dereference();
        UnregisterSlot(slot);
        isAccepted = false;
    }
    if (!FUN_0067f2a5(true) && isAccepted == true) {
        for (i = 0; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            if ((player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
                && _mbsicmp((const unsigned char *)(const char *)player.mName,
                            (const unsigned char *)(const char *)options.mName) == 0) {
                response = new NEMClientConnectionRequestResponse(kJoinNameTaken, DAT_00913260, slot,
                                                                  GetCurrentCommunicationsTick(), 0xff);
                response->SetOriginatingSlot(kNESlotServer);
                SendMessageTo(slot, response, true);
                response->Dereference();
                UnregisterSlot(slot);
                isAccepted = false;
                break;
            }
        }
        if (isAccepted && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame) {
            isAccepted = false;
            for (i = 0; i < kNumPlayerOptions; i++) {
                player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                if (player.mName == options.mName && player.mType == kPlayerTypeOpen) {
                    isAccepted = true;
                    break;
                }
            }
            if (!isAccepted) {
                response = new NEMClientConnectionRequestResponse(kJoinNoPlace, DAT_00913260, slot,
                                                                  GetCurrentCommunicationsTick(), 0xff);
                response->SetOriginatingSlot(kNESlotServer);
                SendMessageTo(slot, response, true);
                response->Dereference();
                UnregisterSlot(slot);
            }
        }
    }
    if (isAccepted == true) {
        bool isJoined = false;
        U32 place;

        for (place = slot != kNESlotServer; place < kNumPlayerOptions; place++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[place];
            if (FUN_0067f2a5(true) ? ((player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
                                      && player.mName == options.mName)
                                   : (player.mType == kPlayerTypeOpen
                                      && (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeSavedGame
                                          || player.mName == options.mName))) {
                S32 result;

                GetCurrentCommunicationsTick();
                response = new NEMClientConnectionRequestResponse(kJoinAccepted, DAT_00913260, slot,
                                                                  GetCurrentCommunicationsTick(), (unsigned char)place);
                response->SetOriginatingSlot(kNESlotServer);
                SendMessageTo(slot, response, true);
                response->Dereference();
                if (!FUN_0067f2a5(true)) {
                    if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap) {
                        player.mType = options.mType;
                        player.mColor = DAT_008a55f0[place];
                        player.mName = options.mName;
                        player.mTeam = options.mTeam;
                        player.mPing = options.mPing;
                        player.mIsReady = options.mIsReady;
                        player.mPlayer = place;
                        player.mField_34 = place == 0;
                    } else if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame
                               && (player.mField_4 == kPlayerTypeHuman || player.mField_4 == kPlayerTypeObserver))
                        player.mType = player.mField_4;
                    else {
                        player.mType = options.mType;
                        player.mName = options.mName;
                    }
                } else
                    player.mIsReady = true;
                mSlotsByPlace.insert(std::pair<const unsigned char, unsigned char>((unsigned char)place, slot));
                GetCurrentCommunicationsTick();
                DAT_0091984c->ProcessLocalUserInput(
                    new EEMFullGameOptions(EEWorld::DAT_00918300.GetGameOptions()), slot);
                for (i = 0; i < kNumPlayerOptions; i++) {
                    if (i != place)
                        other = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                    else
                        other = player;
                    GetCurrentCommunicationsTick();
                    ProcessLocalUserInput(new EEMFullPlayerInformation(other), slot);
                    gUserInterfaceThread->FUN_00661fe9(other.mPlayer, 7);
                }
                for (i = 0; i < kNumPlayerOptions; i++) {
                    unsigned char to = FUN_004c37c4((unsigned char)i);

                    if (to != 0xff) {
                        ProcessLocalUserInput(new EEMFullPlayerInformation(player), to);
                        gUserInterfaceThread->FUN_00661fe9(player.mPlayer, 7);
                    }
                }
                RegisterSlot(FUN_004c37c4((unsigned char)player.mPlayer));
                ProcessLocalUserInput(new NEMClientConnectionRequestResponse(kJoinReady, DAT_00913260, slot,
                                                                             GetCurrentCommunicationsTick(),
                                                                             (unsigned char)place),
                                      slot);
                if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame) {
                    {
                        UString directory("Saved Games\\");
                        UString name((const char *)EEWorld::DAT_00918300.GetGameOptions().mMapType);

                        result = FUN_005408fc(name, directory, file);
                    }
                    if (result == 0) {
                        header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
                        header.mMinor = EEPSaveGameHeader::DAT_0082c910;
                        if (header.FUN_0053f60a(file) == 0) {
                            U32 id = header.mFileID;

                            if (!FUN_0067f2a5(true))
                                XferFileToClient(*file, id, FUN_004c37c4((unsigned char)player.mPlayer),
                                                 player.mField_30, false);
                        }
                    }
                } else if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeScenario) {
                    {
                        UString directory("Scenarios\\");
                        UString name((const char *)EEWorld::DAT_00918300.GetGameOptions().mMapType);

                        result = FUN_005408fc(name, directory, file);
                    }
                    if (result == 0) {
                        header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
                        header.mMinor = EEPSaveGameHeader::DAT_0082c910;
                        if (header.FUN_0053f60a(file) == 0) {
                            U32 id = header.mFileID;

                            if (!FUN_0067f2a5(true))
                                XferFileToClient(*file, id, FUN_004c37c4((unsigned char)player.mPlayer),
                                                 player.mField_30, false);
                        }
                    }
                }
                EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
                if (DAT_00919850 != NULL) {
                    U32 places = 0;
                    U32 humans = 0;

                    DAT_00919850->FUN_004c9df8(game);
                    for (i = 0; i < kNumPlayerOptions; i++) {
                        player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                        if (player.mType == kPlayerTypeOpen || player.mType == kPlayerTypeHuman
                            || player.mType == kPlayerTypeObserver)
                            places++;
                        if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
                            humans++;
                    }
                    game.mPlaceCount = places;
                    game.mHumanCount = humans;
                    DAT_00919850->FUN_004cb163(game);
                }
                isJoined = true;
                break;
            }
        }
        if (!isJoined) {
            response = new NEMClientConnectionRequestResponse(kJoinNoPlace, DAT_00913260, slot,
                                                              GetCurrentCommunicationsTick(), 0xff);
            response->SetOriginatingSlot(kNESlotServer);
            SendMessageTo(slot, response, true);
            UnregisterSlot(slot);
            response->Dereference();
        }
    }
    mSearchForSlotLock->Leave();
    StartPing();
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    UnlockSendCommunicationsTick();
}

// Out of a running game a player goes by the engine's way. Before that he only leaves his place, and what is waited
// for comes from here instead; without the host there is no game.
void EEServer::BootPlayer(unsigned char slot, bool wasBooted, bool isExiting)
{
    EEPlayerOptions player;
    Class_004c2fc1 game;
    NEMClientConnectionRequestResponse *response;
    U32 i;

    SPEND(48, EEWorld::DAT_00918300.mTeams.size());
    if (GetGameState() == kGameStarting || (GetGameState() == kGameWaiting && !IsLoading())
        || GetGameState() == kGameClosed) {
        if (slot == kNESlotServer) {
            for (i = 1; i < kNumPlayerOptions; i++) {
                unsigned char other = FUN_004c37c4((unsigned char)i);

                if (other != 0xff) {
                    response = new NEMClientConnectionRequestResponse(kJoinGameClosed, DAT_00913260, other,
                                                                      GetCurrentCommunicationsTick(), 0xff);
                    response->SetOriginatingSlot(kNESlotServer);
                    SendMessageTo(other, response, true);
                    response->Dereference();
                    UnregisterSlot(other);
                }
            }
            if (isExiting == true)
                ProcessLocalUserInput(new NEMClientConnectionRequestResponse(kJoinLeft, DAT_00913260, kNESlotServer,
                                                                             GetCurrentCommunicationsTick(), 0xff),
                                      kNESlotServer);
            else
                ProcessLocalUserInput(new NEMClientConnectionRequestResponse(kJoinThrownOut, DAT_00913260,
                                                                             kNESlotServer,
                                                                             GetCurrentCommunicationsTick(), 0xff),
                                      kNESlotServer);
        } else {
            mAttemptToRemovePlayerLock->Enter();
            for (i = 0; i < kNumPlayerOptions; i++) {
                if (FUN_004c37c4((unsigned char)i) == slot) {
                    if (GetGameState() == kGameWaiting) {
                        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
                        player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                        AbortXfer(player.mField_30);
                        player.mIsReady = false;
                        player.mField_34 = false;
                        player.mField_30 = 0;
                        player.mType = kPlayerTypeOpen;
                        if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap) {
                            player.mField_4 = kPlayerTypeOpen;
                            player.mName = "";
                            player.mPing = 0;
                            player.mColor = DAT_008a55f0[i];
                            player.mTeam = 0;
                            player.mField_36 = false;
                            player.mCivilization = DAT_00917bb0.GetField_10(48);
                        }
                        EEMFullPlayerInformation *information = new EEMFullPlayerInformation(player);
                        information->SetOriginatingSlot(kNESlotServer);
                        ProcessLocalUserInput(information, kNESlotAll);
                        gUserInterfaceThread->FUN_00661fe9(player.mPlayer, 7);
                        EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
                        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
                    }
                    if (isExiting == true) {
                        response = new NEMClientConnectionRequestResponse(kJoinLeft, DAT_00913260, slot,
                                                                          GetCurrentCommunicationsTick(), 0xff);
                        response->SetOriginatingSlot(kNESlotServer);
                        SendMessageTo(slot, response, true);
                        response->Dereference();
                    } else if (wasBooted == true) {
                        response = new NEMClientConnectionRequestResponse(kJoinThrownOut, DAT_00913260, slot,
                                                                          GetCurrentCommunicationsTick(), 0xff);
                        response->SetOriginatingSlot(kNESlotServer);
                        SendMessageTo(slot, response, true);
                        response->Dereference();
                    }
                    if (GetGameState() == kGameClosed || GetGameState() == kGameStarting) {
                        switch (mLoadingState) {
                        case kLoadingMainScreen:
                            ProcessLocalUserInput(new EEMLoadMainScreenResponse(slot, 0xff), kNESlotServer);
                            mNumPlayersGone++;
                            break;
                        case kLoadingGame:
                            ProcessLocalUserInput(new EEMStartLoadingResponse(slot, 0xff, 0), kNESlotServer);
                            mNumPlayersGone++;
                            break;
                        }
                    }
                    UnregisterSlot(slot);
                    mSlotsByPlace.erase((unsigned char)i);
                    if (DAT_00919850 != NULL) {
                        DAT_00919850->FUN_004c9df8(game);
                        game.mHumanCount--;
                        DAT_00919850->FUN_004cb163(game);
                    }
                    break;
                }
            }
            mAttemptToRemovePlayerLock->Leave();
        }
    } else {
        RemovePlayerFromGameInProgress(slot, wasBooted, false, isExiting);
        if (DAT_00919850 != NULL) {
            DAT_00919850->FUN_004c9df8(game);
            game.mHumanCount--;
            DAT_00919850->FUN_004cb163(game);
        }
    }
}

void EEServer::FUN_004c3407(const EEPlayerOptions &player)
{
    NEMClientConnectionRequestResponse *response =
        new NEMClientConnectionRequestResponse(kJoinThrownOut, DAT_00913260, 0xff, GetCurrentCommunicationsTick(),
                                               0xff);

    response->SetOriginatingSlot(kNESlotServer);
    SendMessageTo(FUN_004c37c4((unsigned char)player.mPlayer), response, true);
    response->Dereference();
    UnregisterSlot(FUN_004c37c4((unsigned char)player.mPlayer));
    mSlotsByPlace.erase((unsigned char)player.mPlayer);
    FUN_004c4be4((unsigned char)player.mPlayer, player);
}

void EEServer::DrawDebugInfo(unsigned char slot, U32 wasRemoved, bool isOutOfSync, bool isExiting)
{
    GEColor color(1.0f, 1.0f, 1.0f);
    UWideString text;
    UWideString format;
    UWideString name;
    U32 nothing = 0;

    if (!mUnknown34c) {
        if (slot == kNESlotServer) {
            mUnknown34c = true;
            if (isExiting)
                FUN_004c36ce(nothing);
            else {
                if (isOutOfSync)
                    gResource->GetString(0x7bde, format);
                else
                    gResource->GetString(0x7bdf, format);
                sprintf(text, format);
                gUIManager->FUN_0065c6a9(text, 1, 0, (MessageBoxCallback)FUN_004c36ce, true);
            }
        } else {
            if (isOutOfSync)
                gResource->GetString(0x7bdc, format);
            else
                gResource->GetString(0x7794, format);
            sprintf(text, format, (const char *)EEWorld::DAT_00918300.GetPlayer(slot)->mName);
            gResource->GetString(0x7c45, name);
            gUserInterfaceThread->FUN_00661e91(color, name, text, DAT_00917bb0.GetField_10(25) * 2, 0);
            if (!(unsigned char)wasRemoved) {
                LockSendCommunicationsTick();
                UnregisterSlot(GetPlayerSlot(slot));
                UnlockSendCommunicationsTick();
            }
            EEWorld::DAT_00918300.FUN_00530bf8(slot);
        }
        if (!(unsigned char)wasRemoved)
            SetNumHumanPlayers(GetNumHumanPlayers() - 1);
        if (!isExiting) {
            if (isOutOfSync)
                DAT_008a5630 = gSoundManager->Load(UString("sounds\\OutOfSynch.wav"), 0x31, 1);
            else
                DAT_008a5630 = gSoundManager->Load(UString("sounds\\Booted.wav"), 0x31, 1);
            if (DAT_008a5630 != (U32)-1)
                gSoundManager->Play(DAT_008a5630, 1.0f, 0.0f, 1.0f, false, NULL);
        }
    }
}

void FUN_004c36ce(U32 &)
{
    gUserInterfaceThread->FUN_00661be9();
}

unsigned char EEServer::GetFirstFreePlayer()
{
    unsigned char player;

    for (player = 0; player < (unsigned char)GetMaxPlayers(); player++)
        if (EEWorld::DAT_00918300.GetPlayer(player) == NULL)
            break;
    return player < (unsigned char)GetMaxPlayers() ? player : (unsigned char)0xff;
}

bool EEServer::IsWaiting()
{
    return EEWorld::DAT_00918300.mTeams.size() > 0 ? false : true;
}

bool EEServer::IsLoading()
{
    return mField_34b;
}

UWideString *EEServer::GetPlayerName(unsigned char player)
{
    static UWideString DAT_008cfa08("");

    if (IsPlayerThere(player))
        DAT_008cfa08 = EEWorld::DAT_00918300.GetPlayer(player)->mName;
    return &DAT_008cfa08;
}

unsigned char EEServer::GetPlayerSlot(unsigned char player)
{
    unsigned char slot = 0xff;

    if (IsPlayerThere(player))
        slot = EEWorld::DAT_00918300.GetPlayer(player)->mUnknown464;
    return slot;
}

unsigned char EEServer::FUN_004c37c4(unsigned char place)
{
    unsigned char slot = 0xff;
    std::map<unsigned char, unsigned char>::iterator at = mSlotsByPlace.find(place);

    if (at != mSlotsByPlace.end())
        slot = (*at).second;
    return slot;
}

unsigned char EEServer::FUN_004c37f7(unsigned char slot)
{
    unsigned char place = 0;

    std::map<unsigned char, unsigned char>::iterator at;

    for (at = mSlotsByPlace.begin(); at != mSlotsByPlace.end(); ++at) {
        if ((*at).second == slot) {
            place = (*at).first;
            break;
        }
    }
    return place;
}

void EEServer::HandleMessage(NEMessage *message)
{
    EEPlayerOptions player;
    U32 numInputs = 0;
    SPEND(48, EEWorld::DAT_00918300.mTeams.size());
    U32 unusedTick;
    NEMessage *input;
    S32 type = message->GetType();

    switch (type) {
    case kNEMClientReconnectionRequest:
        EEWorld::DAT_00918300.GetPlayer(((NEMClientReconnectionRequest *)message)->GetPlayerNumber())->mUnknown464 =
            message->GetOriginatingSlot();
        break;
    case kEEMLoadOrSaveGame:
    case kEEMLagStatus:
        message->Execute();
        break;
    case kNEMPlayerConnectionCheckResponse: {
        U32 place;

        mSearchForSlotLock->Enter();
        for (place = 0; place < kNumPlayerOptions; place++)
            if (FUN_004c37c4((unsigned char)place) == message->GetOriginatingSlot())
                break;
        if (place < kNumPlayerOptions) {
            U32 time = (TMGetTime() - ((NEMPlayerConnectionCheckResponse *)message)->GetPingTimeStart()) / 2;
            KEPT ping;

            if (time > 750)
                ping = 0;
            else if (time > 500)
                ping = 0.2f;
            else if (time > 250)
                ping = 0.4f;
            else if (time > 150)
                ping = 0.6f;
            else if (time > 50)
                ping = 0.8f;
            else
                ping = 1.0f;
            FUN_004c4c7c((unsigned char)place, ping);
        }
        mSearchForSlotLock->Leave();
        break;
    }
    case kNEMCommunicationsTick: {
        NEMCommunicationsTick *tick = (NEMCommunicationsTick *)message;
        U32 count = tick->GetNumberOfPlayerInputs();
        unsigned char ticks = tick->GetPhysicsTicksToPerform();

        for (U32 i = 0; i < count; i++) {
            tick->GetPlayerInput(i, input);
            if (input->GetForSpecificSlot() == kNESlotAll || input->GetForSpecificSlot() == kNESlotServer)
                numInputs++;
        }
        if (ticks != 0xff) {
            unsigned char ticksPerSecond = tick->GetPhysicsTicksPerSecond();
            NEMPhysicsTick *physicsTick = new NEMPhysicsTick(ticks, numInputs, ticksPerSecond,
                                                             tick->GetGenerateChecksum(), tick->GetDumpTheWorld());

            gPhysicsThread->mServerMessageQueueLock->Enter();
            gPhysicsThread->FUN_00546b16(physicsTick);
            for (U32 j = 0; j < count; j++) {
                tick->GetPlayerInput(j, input);
                if (input->GetForSpecificSlot() == kNESlotAll || input->GetForSpecificSlot() == kNESlotServer) {
                    gPhysicsThread->FUN_00546b16(input);
                    input->Reference();
                }
            }
            gPhysicsThread->mServerMessageQueueLock->Leave();
        } else {
            gPhysicsThread->mServerMessageQueueLock->Enter();
            DAT_0091984c->IncrementNumberOfCTsProcessedInPhysics();
            gPhysicsThread->mServerMessageQueueLock->Leave();
            unusedTick = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();
            for (U32 j = 0; j < count; j++) {
                tick->GetPlayerInput(j, input);
                if (input->GetForSpecificSlot() == kNESlotAll || input->GetForSpecificSlot() == kNESlotServer)
                    FUN_004c3f1a(input);
            }
        }
        break;
    }
    case kEEMNewEdictEnacted:
        DAT_0091984c->GetNumHumanPlayers();     // as the client's
        break;
    case kNEMClientDisconnectionNotification: {
        EEARemovePlayer *action = new EEARemovePlayer(message->GetOriginatingSlot(), false,
                                                      ((NEMClientDisconnectionNotification *)message)->GetIsExiting());

        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
        message->Dereference();
        break;
    }
    case kNEMClientConnectionRequest: {
        NEMClientConnectionRequest *request = (NEMClientConnectionRequest *)message;

        player.mName = request->GetPlayerName();
        player.mTeam = 0;
        player.mType = kPlayerTypeHuman;
        player.mCivilization = DAT_00917bb0.mRows[48].field_10;
        player.mPing = 0;
        player.mIsReady = false;
        mAreBehindFirewall.insert(std::pair<unsigned char, bool>(message->GetOriginatingSlot(),
                                                                 request->GetIsBehindFirewall()));
        FUN_004c26ff(message->GetOriginatingSlot(), player, request->GetVersion(), request->GetBinaryChecksum());
        message->Dereference();
        break;
    }
    }
}

bool EEServer::AcceptInput(NEMessage *message)
{
    EEPlayerOptions player;
    bool isAccepted = true;

#ifdef PORT
    if (IsFixed(kFixOrdersAreChecked) && message->GetOriginatingSlot() != kNESlotServer
        && message->GetType() != kNEMClientConnectionRequest
        && !IsMessageAllowed(*message, message->GetOriginatingSlot())) {
        message->Dereference();
        return false;
    }
#endif
    switch (message->GetType()) {
    case kNEMClientConnectionRequest: {
        NEMClientConnectionRequest *request = (NEMClientConnectionRequest *)message;

        player.mName = request->GetPlayerName();
        player.mTeam = 0;
        player.mType = kPlayerTypeHuman;
        player.mCivilization = DAT_00917bb0.GetField_10(48);
        player.mPing = 0;
        player.mIsReady = false;
        mAreBehindFirewall.insert(std::pair<unsigned char, bool>(message->GetOriginatingSlot(),
                                                                 request->GetIsBehindFirewall()));
        FUN_004c26ff(message->GetOriginatingSlot(), player, request->GetVersion(), request->GetBinaryChecksum());
        message->Dereference();
        isAccepted = false;
        break;
    }
    case kNEMClientConnectionRequestResponse:
        if (message->GetForSpecificSlot() == kNESlotServer) {
            U32 error = ((NEMClientConnectionRequestResponse *)message)->GetError();

            if (error == kJoinThrownOut || error == kJoinLeft) {
                ((EEServer *)DAT_0091984c)->StopPing();
                ((EEServer *)DAT_0091984c)->ResetXfer();
                UnregisterSlot(kNESlotServer);
                RegisterSlot(kNESlotServer);
                if (DAT_0091984c != NULL) {
                    delete DAT_0091984c;
                    DAT_0091984c = new EEClient;
                    ((EEClient *)DAT_0091984c)->StartThreads();
                }
                isAccepted = false;
            } else if (error == kJoinReady) {
                if (!FUN_0067f2a5(true))
                    gUIManager->Push(gUIManager->GetFormByID(0x1a));
                isAccepted = true;
            } else
                isAccepted = false;
        } else
            isAccepted = true;
        break;
    case kNEMClientRequestPause: {
        EEUIEMGPauseGame *event = new EEUIEMGPauseGame;

        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
        message->Dereference();
        isAccepted = false;
        break;
    }
    case kEEMEdictProposal: {
        unsigned short edict = ((EEMEdictProposal *)message)->mEdict;

        isAccepted = FUN_004c4503(edict);
        break;
    }
    case kEEMEdictVote:
        FUN_004c4adb(message->GetOriginatingSlot(), ((EEMEdictVote *)message)->mField_12,
                     ((EEMEdictVote *)message)->mField_13);
        isAccepted = false;
        break;
    case 0x9a:
        LogResponse(message);
        message->Dereference();
        isAccepted = false;
        break;
    }
    return isAccepted;
}

// As EEClient::BeforeSending
void EEServer::BeforeInput(NEMessage *message)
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
        if (!mField_34b) {
            mFastSelectionLock->Enter();
            unsigned char serial = mOwnSelectionSerial;
            serial++;
            mOwnSelectionSerial = serial;
            ((EEMessage *)message)->mSelectionSerial = serial;
            mUnknown34a = true;
            EEWorld::DAT_00918300.GetOwnPlayer()->FUN_0055636c(message);
            mUnknown34a = false;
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

bool EEServer::IsPlayerThere(unsigned char player)
{
    bool isThere = false;

    if (player < EEWorld::DAT_00918300.mPlayerCount && EEWorld::DAT_00918300.GetPlayer(player) != NULL)
        isThere = true;
    return isThere;
}

void EEServer::Unknown17(U32 sound)
{
    U32 sample;

    switch (sound) {
    case 1:
        FUN_00534d85(UString("sounds\\OutOfSynch.wav"), 0x31, &sample, &sound, true);
        break;
    case 2:
        FUN_00534d85(UString("sounds\\Resending.wav"), 0x31, &sample, &sound, true);
        break;
    }
}

// The host's own inputs before the game runs: see EEClient::FUN_004b0cbe
void EEServer::FUN_004c3f1a(NEMessage *message)
{
    GEColor color(1.0f, 1.0f, 1.0f);
    EEPlayerOptions player;
    Class_004c2fc1 game;
    UWideString text;
    UWideString title;
    UWideString line;
    UWideString format;
    NEProtocol *protocol = NULL;
    S32 type = message->GetType();

    switch (type) {
    case kEEMFullPlayerInformation: {
        EEMFullPlayerInformation *information = (EEMFullPlayerInformation *)message;

        if (message->GetOriginatingSlot() != kNESlotServer) {
            EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
            player.mColor = information->mColor;
            player.mType = information->mType;
            player.mTeam = information->mTeam;
            player.mName = information->mName;
            player.mCivilization = information->mCivilization;
            player.mIsReady = information->mIsReady;
            player.mField_34 = information->mField_40;
            player.mPlayer = information->mPlayer;
            player.mField_4 = information->mField_28;
            player.mField_36 = information->mField_42;
            player.mPing = information->GetPing();
            player.mField_30 = EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer].mField_30;
            if ((player.mPlayer == 0 || FUN_004c37c4((unsigned char)player.mPlayer) == kNESlotServer) == true)
                player.mField_34 = true;
            else
                player.mField_34 = false;
            EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
            EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
            gUserInterfaceThread->FUN_00661fe9(player.mPlayer, 7);
        }
        if (DAT_00919850 != NULL) {
            U32 places = 0;
            U32 humans = 0;

            DAT_00919850->FUN_004c9df8(game);
            for (U32 i = 0; i < kNumPlayerOptions; i++) {
                player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                if (player.mType == kPlayerTypeOpen || player.mType == kPlayerTypeHuman
                    || player.mType == kPlayerTypeObserver)
                    places++;
                if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
                    humans++;
            }
            game.mPlaceCount = places;
            game.mHumanCount = humans;
            DAT_00919850->FUN_004cb163(game);
        }
        break;
    }
    case kNEMXferStatus: {
        NEMXferStatus *status = (NEMXferStatus *)message;
        U32 place = status->GetClientSlot();

        if (message->GetOriginatingSlot() != kNESlotServer && status->GetStatusID() == kXferWasAborted) {
            U32 id;

            EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[status->GetClientSlot()];
            id = status->GetXferID();
            if (id == 0xffff)
                id = player.mField_30;
            AbortXfer(id);
            player.mField_30 = 0;
            EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
            EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
        }
        if (status->GetStatusID() == kXferReadFailed) {
            gResource->GetString(0x2750, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
        gUserInterfaceThread->FUN_00662058(place, status->GetPercentDone());
        break;
    }
    case kNEMStartGame: {
        EEWorld::DAT_00918300.mUnknownb90 = ((NEMStartGame *)message)->GetOffsetStartTime();
        S32 sum = gPhysicsThread->FUN_005531c2(0, 0x7fffffff);
        sum += EEWorld::DAT_00918300.mPlayerCount;
        for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            text = EEWorld::DAT_00918300.GetPlayer(i)->mName;
            for (U32 j = 0; j < text.GetLength(); j++)
                sum += text[(int)j];
        }
        EEWorld::DAT_00918300.FUN_0044131b();
        NEProtocol::GetProtocol(0, protocol);
        protocol->GetStatus(UWideString(""), 0xffff0000);
        DAT_0091984c->SetIsMultiplayerSession(DAT_0091984c->GetNumHumanPlayers() != 1);
        gGraphicsThread->FUN_005104e3();
        while (gGraphicsThread->mIsPaused)
            Sleep(1);
        StartGame();
        if (!EEWorld::DAT_00918300.mUnknownb97)
            PauseGame();
        else {
            gPhysicsThread->mThread->Post(kPhysicsStart, NULL, NULL, true);
            while (!gPhysicsThread->mIsRunning)
                Sleep(1);
            gUIManager->mUnknown12c->FUN_0064fc01(0);
        }
        if (DAT_0091984c->GetIsMultiplayerSession() == true) {
            for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
                EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);

                if (other->Slot74() && other->mUnknown464 == kNESlotAll) {
                    gResource->GetString(0x7794, format);
                    sprintf(line, format, (const char *)other->mName);
                    gResource->GetString(0x7c45, title);
                    gUserInterfaceThread->FUN_00661e91(color, title, line, DAT_00917bb0.mRows[25].field_10 * 2, 0);
                    EEWorld::DAT_00918300.FUN_00530bf8(i);
                }
            }
        }
        break;
    }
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
        if (DAT_00919850 != NULL) {
            U32 places = 0;
            U32 humans = 0;

            DAT_00919850->FUN_004c9df8(game);
            for (U32 i = 0; i < kNumPlayerOptions; i++) {
                player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                if (player.mType == kPlayerTypeOpen || player.mType == kPlayerTypeHuman
                    || player.mType == kPlayerTypeObserver)
                    places++;
                if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
                    humans++;
            }
            game.mPlaceCount = places;
            game.mHumanCount = humans;
            DAT_00919850->FUN_004cb163(game);
        }
        // no break
    case kEEMGameOptions:
        if (message->GetOriginatingSlot() == kNESlotServer)
            break;
        // no break: an input as any other
    default:
        message->Execute();
        break;
    case kEEMPlayerSlotInfo: {
        EEMPlayerSlotInfo *information = (EEMPlayerSlotInfo *)message;

        EEWorld::DAT_00918300.mLock->WriteLock();
        EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(information->mPlayer);
        if (other != NULL) {
            other->mUnknown464 = information->mSlot;
            if (other->Slot74()) {
                ((EEHumanPlayer *)other)->FUN_004a024a(information->mName);
                other->mUnknownb43 = information->mIsBehindFirewall;
            }
        }
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        break;
    }
    }
}

bool EEServer::FUN_004c4503(unsigned short edict)
{
    unsigned char slot = 0;

    if (mEdict != 0) {
        unsigned char votes = mVoteCount;

        while (EEWorld::DAT_00918300.mPlayerCount - 1 > votes) {
            for (unsigned short i = (unsigned char)(slot + 1); i < 256; i++) {
                if (!mHasVoted[i]) {
                    slot = (unsigned char)i;
                    FUN_004c4adb((unsigned char)i, true, 0);
                    votes++;
                    break;
                }
            }
        }
    }
    mEdict = edict;
    mVoteCount = 0;
    mVotesAgainst = 0;
    mVotesFor = 0;
    for (U32 i = 0; i < 256; i++)
        mHasVoted[i] = false;
    return true;
}

void EEServer::FUN_004c459a()
{
    mUnknown34a = false;
    mUnknown348 = 0;
    mOwnSelectionSerial = 0;
    for (S32 i = 0; i < kNumSelectionSerials; i++)
        mSelectionSerials[i] = 0;
}

// The players of a game whose host has gone are here, or won't come any more
void EEServer::OnReconnectTimeout()
{
    UWideString text;
    UWideString unused;
    EEPlayerOptions unusedPlayer;

    ((EEServer *)DAT_0091984c)->SetMessageManagerLowestCTs(GetCurrentCommunicationsTick() - 1);
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

        if (player->mHumanPlayer != NULL)
            DAT_0091984c->ProcessLocalUserInput(
                new EEMMigrationSlotInfo((unsigned char)player->GetPlayerNumber(), player->mUnknown464), kNESlotAll);
    }
    DAT_0091984c->SetIsMultiplayerSession(DAT_0091984c->GetNumHumanPlayers() != 1);
    gResource->GetString(0x77aa, text);
    gUserInterfaceThread->FUN_00661f79(text, 0);
    gUserInterfaceThread->FUN_00661c79();
    DAT_0091984c->ProcessLocalUserInput(new EEMGameRestarting, kNESlotAll);
    StartGame();
}

// Tells who is waited for: before the game how many, in it who
void EEServer::OnLaggers(std::vector<unsigned char> &slots, bool isSerious)
{
    unsigned short laggers = 0;
    NEMessage *message;

    if (GetIsMultiplayerSession()) {
        UIForm *form = gUIManager->GetFormByID(0xb);

        if (gUIManager->GetCurrentForm() == form) {
            for (std::vector<unsigned char>::iterator at = slots.begin(); at != slots.end(); ++at) {
                EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(*at);

                if (player != NULL)
#ifdef PORT
                    laggers |= (unsigned short)(1 << (player->GetPlayerNumber() - 1));
#else
                    laggers |= (unsigned char)((unsigned char)1 << ((unsigned char)player->GetPlayerNumber() - 1));
#endif
            }
            if (laggers != mLaggerBits || isSerious) {
                mLaggerBits = laggers;
                message = new EEMLagStatus(laggers, isSerious);
                message->SetOriginatingSlot(kNESlotServer);
                SendMessageToAll(message, false);
                message->Dereference();
            }
        }
    } else if (GetGameState() == kGameWaiting || GetGameState() == kGameClosed) {
        message = new EEMLagStatus((unsigned short)slots.size(), isSerious);
        message->SetOriginatingSlot(kNESlotServer);
        SendMessageToAll(message, false);
        message->Dereference();
    }
}

// Where each player is, for the case that one of them has to go on without this host
void EEServer::FUN_004c483a()
{
    NEProtocol *protocol = NULL;
    UWideString address;
    EEPlayerOptions options;

    if (DAT_0091984c->GetNumHumanPlayers() - mNumPlayersGone > 1) {
        unsigned char number = 1;

        NEProtocol::GetProtocol(0, protocol);
        for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);

            if (player->mHumanPlayer != NULL) {
                for (unsigned char place = 0; place < kNumPlayerOptions; place++) {
                    options = EEWorld::DAT_00918300.GetGameOptions().mPlayers[place];
                    if (_mbsicmp((const unsigned char *)(const char *)options.mName,
                                 (const unsigned char *)(const char *)player->mName) == 0
                        && (options.mType == kPlayerTypeHuman || options.mType == kPlayerTypeObserver)) {
                        EEMPlayerSlotInfo *message;
                        unsigned char slot = FUN_004c37c4(place);

                        if (slot == kNESlotServer)
                            message = new EEMPlayerSlotInfo(kNESlotServer, number,
                                                            FUN_0067d702(protocol, DAT_00918ea8.GetNetworkAdapter()),
                                                            mAreBehindFirewall[slot]);
                        else if (slot == kNESlotAll) {
                            address = "";
                            message = new EEMPlayerSlotInfo(kNESlotAll, number, address,
                                                            mAreBehindFirewall[kNESlotAll]);
                        } else {
                            GetClientAddress(slot, address);
                            message = new EEMPlayerSlotInfo(slot, number, address, mAreBehindFirewall[slot]);
                        }
                        DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
                        break;
                    }
                }
            }
            number++;
        }
    }
}

void EEServer::OnXferStatus(unsigned char &slot, unsigned char &percentDone, U32 &xferID, unsigned char &status)
{
    unsigned char place = FUN_004c37f7(slot);

    ProcessLocalUserInput(new NEMXferStatus(place, percentDone, xferID, status), kNESlotAll);
}

void EEServer::FUN_004c4adb(unsigned char slot, unsigned char vote, unsigned char weight)
{
    if (!mHasVoted[slot]) {
        mVoteCount++;
        mHasVoted[slot] = true;
        if (weight > 0) {
            if (vote == 1)
                mVotesFor += weight;
            else
                mVotesAgainst += weight;
        }
        if (mVoteCount == GetNumberOfPlayers()) {
            EEMNewEdictEnacted *message;

            if ((mVotesAgainst == 0 && mVotesFor == 0) || mVotesFor == mVotesAgainst)
                message = new EEMNewEdictEnacted(mEdict, mVotesFor, mVotesAgainst, false);
            else if (mVotesFor > mVotesAgainst)
                message = new EEMNewEdictEnacted(mEdict, mVotesFor, mVotesAgainst, true);
            else
                message = new EEMNewEdictEnacted(mEdict, mVotesFor, mVotesAgainst, false);
            if (message != NULL) {
                message->SetOriginatingSlot(kNESlotServer);
                BroadcastMessage(message);
                HandleMessage(message);
                message->Dereference();
            }
            mVotesFor = 0;
            mEdict = 0;
            mVoteCount = 0;
            mVotesAgainst = 0;
        }
    }
}

void EEServer::FUN_004c4be4(unsigned char, const EEPlayerOptions &player)
{
    EEPlayerOptions options;

    options.mType = player.mType;
    options.mColor = player.mColor;
    options.mName = player.mName;
    options.mTeam = player.mTeam;
    options.mCivilization = player.mCivilization;
    options.mPing = player.mPing;
    options.mIsReady = player.mIsReady;
    options.mPlayer = player.mPlayer;
    options.mField_36 = player.mField_36;
#ifdef PORT
    options.mField_4 = player.mField_4;
#endif
    ProcessLocalUserInput(new EEMFullPlayerInformation(options), kNESlotAll);
    gUserInterfaceThread->FUN_00661fe9(options.mPlayer, 7);
}

void EEServer::FUN_004c4c7c(unsigned char place, float ping)
{
    EEPlayerOptions player;

    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[place];
    if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
        ProcessLocalUserInput(new EEMUpdatePingStat(place, ping), kNESlotAll);
    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadUnlock();
}

// Nothing calls it (lle's class doesn't); it would end the program
void EEServer::Unknown18()
{
    U32 first = 0;
    U32 second = 0;

    gUserInterfaceThread->mThread->Post(WM_QUIT, &first, &second, true);
}

bool EEServer::Unknown20()
{
    return DAT_00918ea8.FUN_0049740f().mDebugOOSHandling;
}
