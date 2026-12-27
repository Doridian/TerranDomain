#include "Class_0053db01.h"

#include <string.h>

#include "../lle/ErrorSystem.h"
#include "../lle/FSChunk.h"
#include "../lle/FSDebugFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/FSPath.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/UString.h"
#include "EEEffectManager.h"
#include "EEGameState.h"
#include "EEMap.h"
#include "EEPCalamityHelper.h"
#include "EEPChecksum.h"
#include "EEPPlayerHelper.h"
#include "EEPSaveGameHeader.h"
#include "EEPTRestorable.h"
#include "EEPWorldHelper.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "SavedGames.h"

// Less is inline in the original than in ours (docs/GAMECODE.md)
#define LESS_INLINING_3 mState->mPlayers.size(); mState->mPlayers.size(); mState->mPlayers.size()

static bool DAT_009198c8;                       // it's a scenario that is loaded

Class_0053db01::Class_0053db01(EEGameState *state)
{
    mState = state;
}

bool FUN_0053db0c(const UString &file)
{
    UString name;
    UString extension;
    bool isScenario = false;

    name = file;
    name.ToLower();
    extension = name.GetSubstring(name.GetLength() - DAT_00919718.GetLength(), DAT_00919718.GetLength());
    extension.ToLower();
    if (strcmp(extension, DAT_00919718) == 0)
        isScenario = true;
    return isScenario;
}

bool FUN_0053db96()
{
    return DAT_009198c8;
}

S32 Class_0053db01::FUN_0053db9c(const std::vector<S32> &chunks, FSFile *file)
{
    FSPersistent *persistent = NULL;
    S32 result = keseOK;

    for (U32 i = 0; i < chunks.size() && result == keseOK; i++) {
        gUserInterfaceThread->FUN_006620a1((float)i / chunks.size() * 0.4f + 0.1f);
        result = FUN_0053e25d(file, persistent);
        if (result == keseOK) {
            switch (persistent->GetTagID()) {
            case 1: {
                EEPChecksum *checksum = dynamic_cast<EEPChecksum *>(persistent);
                if (checksum != NULL)
                    mState->SetChecksum(*checksum);
                else
                    result = 3;
                break;
            }
            case 2: {
                EEPTGeneric<U32> *seed = dynamic_cast<EEPTGeneric<U32> *>(persistent);
                if (seed != NULL)
                    mState->mSeed = seed->mValue;
                else
                    result = 3;
                break;
            }
            case 10: {
                EEPTPRestorable<EEEffectManager> *effects = dynamic_cast<EEPTPRestorable<EEEffectManager> *>(persistent);
                if (effects != NULL) {
                    EEEffectManager *manager = effects->mObject;
                    mState->FUN_0053e4e0(manager);
                    mState->AddToRepair(manager);
                    effects->SetOwnsObject(false);
                } else
                    result = 3;
                break;
            }
            case 3: {
                EEPTRestorable<GE3DPoint> *camera = dynamic_cast<EEPTRestorable<GE3DPoint> *>(persistent);
                if (camera != NULL) {
                    GE3DPoint place;
                    place.Copy(camera->mValue);
                    if (mState->mMinor > 66)
                        mState->mCamera = place;
                    else
                        mState->FUN_0053e4a4();
                } else
                    result = 3;
                break;
            }
            case 4: {
                EEPTPRestorable<EEMap> *map = dynamic_cast<EEPTPRestorable<EEMap> *>(persistent);
                if (map != NULL) {
                    mState->FUN_0053e4fe(map->mObject);
                    map->SetOwnsObject(false);
                } else
                    result = 3;
                break;
            }
            case 5: {
                EEPPlayerHelper *players = dynamic_cast<EEPPlayerHelper *>(persistent);
                if (players != NULL)
                    FUN_0053e2a3(players);
                else
                    result = 3;
                break;
            }
            case 7: {
                EEPWorldHelper *world = dynamic_cast<EEPWorldHelper *>(persistent);
                if (world != NULL)
                    world->FUN_0053fe1f(*mState);
                else
                    result = 3;
                break;
            }
            case 6: {
                EEPTPRestorable<EEScenarioManager> *scenario = dynamic_cast<EEPTPRestorable<EEScenarioManager> *>(persistent);
                if (scenario != NULL) {
                    mState->FUN_0053e51c(scenario->mObject);
                    scenario->SetOwnsObject(false);
                } else
                    result = 3;
                break;
            }
            case 8:
                break;
            case 11: {
                EEPCalamityHelper *calamities = dynamic_cast<EEPCalamityHelper *>(persistent);
                if (calamities != NULL) {
                    mState->FUN_00526aaa(calamities);
                    mState->AddToRepair(calamities);
                    persistent = NULL;
                } else
                    result = 3;
                break;
            }
            case 12: {
                EEPTPRestorable<EEEnvironmentManager> *environment = dynamic_cast<EEPTPRestorable<EEEnvironmentManager> *>(persistent);
                if (environment != NULL) {
                    EEEnvironmentManager *manager = environment->mObject;
                    mState->FUN_00526ae1(manager);
                    mState->AddToRepair(manager);
                    environment->SetOwnsObject(false);
                } else
                    result = 3;
                break;
            }
            default:
                result = 3;
                break;
            }
            delete persistent;
            persistent = NULL;
        }
    }
    return result;
}

bool Class_0053db01::FUN_0053dee3(FSFile &file)
{
    FSMemoryFile memory(1000, true, 1);
    FSDebugFile debug(&memory);
    UString name;
    bool isLoaded = false;

    name = FUN_005401a5(file.GetFile(), false);
    DAT_009198c8 = FUN_0053db0c(file.GetFile());
    if (file.GetIsOpen() || file.Open(kfsaRead) == keseOK) {
        if (memory.Load(file) == keseOK) {
            file.Close();
            isLoaded = FUN_0053dfe7(&memory, &memory);
            memory.Close();
        }
    }
    DAT_009198c8 = false;
    return isLoaded;
}

bool Class_0053db01::FUN_0053dfe7(FSFile *file, FSFile *chunksFile)
{
    std::vector<S32> chunks;
    EEPSaveGameHeader header;
    bool isLoaded = false;

    mState->WriteLock();
    mState->FUN_005258aa();
    if (((EEUIManager *)gUIManager)->mUnknown13c)
        mState->mUnknown4fd = true;
    S32 result = header.Load(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, file);
    if (result == keseOK) {
        mState->mMajor = header.mMajor;
        mState->mMinor = header.mMinor;
        mState->mOptions = header.mOptions;
        chunks = header.mChunks;
        result = FUN_0053db9c(chunks, chunksFile);
        if (result == keseOK)
            isLoaded = true;
        mState->FUN_00474e82(header.mMajor, header.mMinor);
    }
    if (!isLoaded) {
        FUN_0053bb63("Load game file is corrupt.", false, NULL);
        mState->FUN_00525793();
    }
    mState->mIsLoaded = isLoaded;
    mState->WriteUnlock();
    return isLoaded;
}

S32 FUN_0053e117(const UString &name, S32 tag, FSPersistent *&persistent)
{
    EEPSaveGameHeader header;
    FSMemoryFile memory(1000, true, 1);
    std::vector<S32> chunks;
    FSFileSpec *file = NULL;

    S32 result = DAT_0091978c->FindFile(name, file);
    if (result == keseOK) {
        result = file->Open(kfsaRead);
        if (result == keseOK) {
            memory.Load(*file);
            result = header.Load(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, &memory);
            chunks = header.mChunks;
            for (U32 i = 0; i < chunks.size(); i++) {
                FSChunk chunk;
                if (chunks[i] == tag) {
                    result = chunk.LoadChunkFromFile(memory);
                    if (result == keseOK)
                        result = chunk.LoadPersistentFromChunk(persistent);
                    break;
                }
                chunk.SkipChunk(memory);
            }
        }
        delete file;
    }
    return result;
}

S32 Class_0053db01::FUN_0053e25d(FSFile *file, FSPersistent *&persistent)
{
    FSChunk chunk;

    persistent = NULL;
    S32 result = chunk.LoadChunkFromFile(*file);
    if (result == keseOK)
        result = chunk.LoadPersistentFromChunk(persistent);
    return result;
}

// Without mUnknown4fd, a scenario's players beyond those who play go to mUnknown490, and
// their places in the options become free
S32 Class_0053db01::FUN_0053e2a3(EEPPlayerHelper *helper)
{
    S32 result;
    U32 ownPlayer;
    std::vector<EEPlayer *> players;
    EEPlayerOptions options;

    result = helper->FUN_0053ef87(ownPlayer);
    if (result == keseOK) {
        mState->mOwnPlayer = ownPlayer;
        result = helper->FUN_0053efa4(players);
        if (mState->mUnknown4fd == true) {
            mState->SetPlayerCount(players.size());
            mState->mUnknown4f0 = helper->mCount;
        } else
            mState->SetPlayerCount(helper->mCount);
        if (result == keseOK) {
            for (U32 i = 0; i < players.size(); i++) {
                EEPlayer *player = players[i];
                if (!mState->mUnknown4fd && i >= helper->mCount) {
                    mState->AddUnusedPlayer(player);
                    for (U32 j = 0; j < mState->FUN_005334fa(); j++)
                        mState->GetPlayer(j)->FUN_0055940d(player);
                    options = mState->mOptions.mPlayers[i - 1];
                    LESS_INLINING_3;
                    options.mType = 4;
                    mState->mOptions.mPlayers[i - 1] = options;
                } else
                    mState->SetPlayer(i, player);
            }
        }
    }
    if (DAT_0091984c != NULL && DAT_0091984c->IsServer()) {
        players[1]->mUnknown464 = 0xff;
        players[ownPlayer]->mUnknown464 = 0xfe;
    }
    helper->FUN_006048ab(*mState);
    return result;
}

void EEGameState::FUN_00474e82(U32 major, U32 minor)
{
}

void EEGameState::FUN_0053e4a4()
{
    if (mMap != NULL) {
        float middle = (mMap->mPlayableHeight + mMap->mPlayableWidth) * 0.5f;
        mCamera.SetXYZ(middle + 0.5f, middle + 0.5f, 0.0f);
    }
}

void EEGameState::FUN_0053e4e0(EEEffectManager *effects)
{
    delete mEffects;
    mEffects = effects;
}

void EEGameState::FUN_0053e4fe(EEMap *map)
{
    delete mMap;
    mMap = map;
}

void EEGameState::FUN_0053e51c(EEScenarioManager *scenarioManager)
{
    delete mScenarioManager;
    mScenarioManager = scenarioManager;
}
