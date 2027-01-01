// EESaveLoad.cpp, in the original's directory Persistent: a game is saved and loaded
// (docs/GAMECODE.md has the file's order)
#include "SavedGames.h"

#include <algorithm>
#include <string.h>
#include <time.h>
#include <vector>

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSChunk.h"
#include "../lle/FSDebugFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SEConductor.h"
#include "../lle/SESoundManager.h"
#include "../lle/UResourceFile.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "Class_0053db01.h"
#include "EECameraControl.h"
#include "EEDataPreLoading.h"
#include "EEEffectManager.h"
#include "EEGameOptions.h"
#include "EEGameState.h"
#include "EEGraphics.h"
#include "EEMap.h"
#include "EEPCalamityHelper.h"
#include "EEPChecksum.h"
#include "EEPMultiplayerHelper.h"
#include "EEPPlayerHelper.h"
#include "EEPSaveGameHeader.h"
#include "EEPTRestorable.h"
#include "EEPWorldHelper.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EESelectedGroup.h"
#include "EETeam.h"
#include "EEUIFMainGame.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

static const UString DAT_00919b10("EEASaveGame-Checksum");      // nothing reads these two
static const UString DAT_00919b00("EEASaveGame-MapSeed");
UWideString DAT_00919ae8;

static float DAT_00919b20;                      // the music's volume, while a game is saved or loaded
static float DAT_00919b24;                      // and the sounds'

static void FUN_0054020b(std::vector<FSPersistent *> &parts);
static void FUN_005404a1(const UString &name, EEPSaveGameHeader &header, std::vector<FSPersistent *> &parts);
static S32 FUN_0054075f(std::vector<FSPersistent *> &parts, FSFile *file);
static UString FUN_00540939();
static S32 FUN_00540b4a(FSFileSpec &file, bool isLoading, const UString &name, const UString &directory);
static S32 FUN_00540bed(bool isLoading, bool isAlone);
static S32 FUN_00540cab(bool isLoading, bool isAlone);
static S32 FUN_00540d3b(FSFile &file, S32 startsGame, EEGameState &state);
static S32 FUN_00540da3(FSFile &file, U32 time);
static S32 FUN_00540f55(EEGameState *state, FSFile &file);
static S32 FUN_00540f79(FSFile &file);
static bool FUN_005414d4(const EEPSaveGameHeader &header, UWideString &error, FSFile &file);
static S32 FUN_005416ac(const std::vector<S32> &chunks, S32 tag);

// (three characters are cut off, without a look at them)
UString FUN_005401a5(const UString &name, bool isWhole)
{
    UString result;

    if (!isWhole) {
        result.Copy((const char *)name, 0, name.GetLength() - 3, 0, false);
        result += "txt";
    } else
        result += name;
    return result;
}

// The parts of the world as it is, in the order they are written
static void FUN_0054020b(std::vector<FSPersistent *> &parts)
{
    GE3DPoint camera;
    std::vector<EETeam> teams;

    EEPChecksum *checksum = new EEPChecksum(false);
    EEWorld::DAT_00918300.FUN_0053b7e9(*checksum);
    parts.push_back(checksum);

    parts.push_back(new EEPTGeneric<U32>(gUserInterfaceThread->mSeed, 2));

    EEPTPRestorable<EEMap> *map = new EEPTPRestorable<EEMap>(EEWorld::DAT_00918300.GetMap(), 4);
    map->SetOwnsObject(false);
    parts.push_back(map);

    EEWorld::DAT_00918300.mCamera.GetPlace(camera);
    parts.push_back(new EEPTRestorable<GE3DPoint>(camera, 3));

    EEPTPRestorable<EEScenarioManager> *scenario =
        new EEPTPRestorable<EEScenarioManager>(EEWorld::DAT_00918300.mScenarioManager, 6);
    scenario->SetOwnsObject(false);
    parts.push_back(scenario);

    EEPTPRestorable<EEEffectManager> *effects =
        new EEPTPRestorable<EEEffectManager>(EEWorld::DAT_00918300.mEffects, 10);
    effects->SetOwnsObject(false);
    parts.push_back(effects);

    SPEND(2, camera.GetX());
    EEPTPRestorable<EEEnvironmentManager> *environment =
        new EEPTPRestorable<EEEnvironmentManager>(EEWorld::DAT_00918300.mEnvironment, 12);
    environment->SetOwnsObject(false);
    parts.push_back(environment);

    parts.push_back(new EEPPlayerHelper(EEWorld::DAT_00918300));
    parts.push_back(new EEPWorldHelper(EEWorld::DAT_00918300));
    parts.push_back(new EEPMultiplayerHelper);
    parts.push_back(new EEPCalamityHelper);
}

static void FUN_005404a1(const UString &name, EEPSaveGameHeader &header, std::vector<FSPersistent *> &parts)
{
    std::vector<S32> chunks;
    S32 tag = 0;
    UString player;
    UString players;
    UString date;

    header.mName = name;
    {
        UString description("No game description provided.");
        header.mDescription = description;
    }
    header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
    header.mMinor = EEPSaveGameHeader::DAT_0082c910;
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        player = EEWorld::DAT_00918300.GetPlayer(i)->FUN_0055d817();
        players += player;
        if (i + 1 < EEWorld::DAT_00918300.mPlayerCount)
            players += " ";
    }
    header.mPlayers = players;
    date = FUN_00540939();
    header.mDate = date;
    for (std::vector<FSPersistent *>::iterator part = parts.begin(); part != parts.end(); ++part) {
        tag = (*part)->GetTagID();
        chunks.push_back(tag);
    }
    header.mChunks = chunks;
    if (EEWorld::DAT_00918300.mScenarioManager != NULL)
        header.mMedia = EEWorld::DAT_00918300.mScenarioManager->mMedia;
    header.mOptions = EEWorld::DAT_00918300.mOptions;
    header.mPlayerCount = EEWorld::DAT_00918300.mUnknownb8c;
}

// Deletes the first by name of a directory's files when there are more than count
S32 FUN_0054062b(const UString &pattern, const UString &directory, U32 count)
{
    std::vector<FSFileSpec> files;
    FSFileSpec found;
    FSFileSpec search;

    search.SetDirectory(directory);
    S32 result = search.GetFirstFile(pattern, found);
    while (result == keseOK) {
        U32 i;
        for (i = 0; i < files.size(); i++) {
            if (found < files[i])
                break;
        }
        files.insert(files.begin() + i, found);
        if (files.size() > count) {
            files[0].Delete();
            files.erase(files.begin());
        }
        result = search.GetNextFile(found);
    }
    return keseOK;
}

// Writes the parts, and deletes them if that worked
static S32 FUN_0054075f(std::vector<FSPersistent *> &parts, FSFile *file)
{
    std::vector<FSChunk> chunks;
    U32 i = 0;
    S32 result = keseOK;

    chunks.resize(parts.size());
    for (i = 0; i < parts.size() && result == keseOK; i++) {
        result = chunks[i].SavePersistentToChunk(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, parts[i]);
        if (result != keseOK)
            break;
        result = chunks[i].SaveChunkToFile(*file);
    }
    if (result == keseOK) {
        for (i = 0; i < parts.size(); i++)
            delete parts[i];
        parts.clear();
    }
    chunks.clear();
    return result;
}

S32 FUN_0054086a(const UString &name, U32 time, FSFile *headerFile, FSFile *partsFile)
{
    EEPSaveGameHeader header;
    std::vector<FSPersistent *> parts;

    FUN_0054020b(parts);
    FUN_005404a1(name, header, parts);
    header.mFileID = time;
    S32 result = header.Save(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, headerFile);
    if (result == keseOK)
        result = FUN_0054075f(parts, partsFile);
    return result;
}

S32 FUN_005408fc(const UString &name, const UString &directory, FSFileSpec *&file)
{
    UString path = directory + name;

    return DAT_0091978c->FindFile(path, file);
}

static UString FUN_00540939()
{
    UString date;
    time_t now;

    if (time(&now) != -1)
        date = asctime(localtime(&now));
    else
        date = "Date/time failed.";
    return date;
}

S32 FUN_00540997(FSFile &file, S32 startsGame, bool isAlone, bool startsGraphics)
{
    UString unused;
    S32 result;

    if (FUN_00540bed(true, isAlone) == keseOK && FUN_0054139e(&file, DAT_00919ae8) == true) {
        result = FUN_00540d3b(file, startsGame, DAT_00917588);
        if (result == keseOK)
            result = FUN_00540cab(true, isAlone);
    } else
        result = 9;
    if (startsGraphics)
        gGraphicsThread->FUN_005104e3();
    return result;
}

S32 FUN_00540a15(const UString &name, S32 startsGame, bool isAlone, UString directory, bool startsGraphics)
{
    FSFileSpec file;
    UString unused;

    S32 result = FUN_00540b4a(file, true, name, directory);
    if (result != keseOK)
        return result;
    if (FUN_00540bed(false, isAlone) == keseOK && FUN_0054139e(&file, DAT_00919ae8) == true) {
        result = FUN_00540d3b(file, startsGame, DAT_00917588);
        if (result == keseOK)
            result = FUN_00540cab(true, isAlone);
    } else
        result = 9;
    if (startsGraphics)
        gUserInterfaceThread->FUN_006622b2();
    return result;
}

S32 FUN_00540aca(const UString &name, U32 time, bool isAlone, UString directory)
{
    FSFileSpec file;
    UString unused;

    U32 ticks = DAT_0091984c->GetNumberOfCTsProcessedInPhysics();       // unused, too
    S32 result = FUN_00540b4a(file, false, name, directory);
    if (result == keseOK) {
        FUN_00540bed(false, isAlone);
        result = FUN_00540da3(file, time);
        FUN_00540cab(false, isAlone);
    }
    return result;
}

// Opens the file. One to write is a new one
static S32 FUN_00540b4a(FSFileSpec &file, bool isLoading, const UString &name, const UString &directory)
{
    S32 result = keseOK;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(gStartupDirectory + directory);
    file.SetFile(name);
    U32 access = isLoading ? kfsaRead : kfsaWrite;
#ifdef PORT
    if (!isLoading && IsFixed(kFixFailedSaveKeepsTheOldOne))
        return keseOK;                  // FUN_00540da3 makes it
#endif
    if (access == kfsaWrite) {
        file.Delete();
        result = file.Create();
        if (result != keseOK)
            gResource->GetString(0x2741, DAT_00919ae8);
    }
    if (result == keseOK) {
        result = file.Open(access);
        if (result != keseOK)
            gResource->GetString(0x1bf0, DAT_00919ae8);
    }
    return result;
}

// Before a game is saved or loaded: silence. The others who play get a form to look at
static S32 FUN_00540bed(bool isLoading, bool isAlone)
{
    if (!isLoading) {
#if defined(PORT) || defined(TD_FIXES)
        // not the original's: there is no map yet when update_saved_games loads (docs/BUGS.md)
        if (EEWorld::DAT_00918300.mMap != NULL)
#endif
        EEWorld::DAT_00918300.mMap->FUN_00518435();
    }
    DAT_00919b24 = gSoundManager->GetMasterVolume();
    DAT_00919b20 = DAT_00919844->GetVolume();
    gSoundManager->SetMasterVolume(0.0f);
    DAT_00919844->SetVolume(0.0f);
    Sleep(642);
    if (!isAlone && DAT_0091984c != NULL && DAT_0091984c->IsServer() && isLoading == true) {
        gUIManager->LockUIForCopyData();
        gUIManager->SwapForm(gUIManager->GetFormByID(0x17));
        gUIManager->UnlockUIForCopyData();
    }
    return keseOK;
}

// And after it
static S32 FUN_00540cab(bool isLoading, bool isAlone)
{
    if (!isLoading)
        EEWorld::DAT_00918300.GetOwnPlayer()->mSelection->FUN_005f969d();
    gSoundManager->SetMasterVolume(DAT_00919b24);
    DAT_00919844->SetVolume(DAT_00919b20);
    if (!isAlone && DAT_0091984c->IsServer() && isLoading == true) {
        gUserInterfaceThread->FUN_00661e5d(gUIManager->mUnknown12c);
        gGraphicsThread->mRenderNow->Wait(INFINITE);
    }
    return keseOK;
}

static S32 FUN_00540d3b(FSFile &file, S32 startsGame, EEGameState &state)
{
    S32 result;

    EEWorld::DAT_00918300.mUnknownb98 = true;
    if (startsGame == 0)
        result = FUN_00540f55(&state, file);
    else
        result = FUN_00540f79(file);
    if (result != keseOK) {
        if (::gResource->GetString(0x1bf1, DAT_00919ae8) != keseOK)
            ESVerify("C:\\sssi development\\Empire Earth\\Persistent\\EESaveLoad.cpp", 0x295,
                     "::gResource->GetString(keeslSaveGameInvalid, ::gLoadSaveErrorMessage) == keseOK");
    }
    EEWorld::DAT_00918300.mUnknownb98 = false;
    return result;
}

#ifdef PORT
// Writes a file beside this one, which only takes its place when it's whole
static S32 SaveInPlaceOf(const FSFile &file, FSMemoryFile &memory)
{
    FSFileSpec part;
    part.SetVolume(file.GetVolume());
    part.SetDirectory(file.GetDirectory());
    part.SetFile(file.GetFile() + ".new");
    UString place = file.GetVolume() + file.GetDirectory() + file.GetFile();
    part.Delete();                      // one that was left
    S32 result = part.Create();
    if (result == keseOK)
        result = part.Open(kfsaWrite);
    if (result != keseOK) {
        gResource->GetString(0x2741, DAT_00919ae8);
        return result;
    }
    result = memory.Save(part);
    S32 closed = part.Close();
    if (result == keseOK)
        result = closed;
    if (result == keseOK && !MoveFileEx(place + ".new", place, MOVEFILE_REPLACE_EXISTING))
        result = kErrorNative;
    if (result != keseOK) {
        part.Delete();
        gResource->GetString(0x2742, DAT_00919ae8);
    }
    return result;
}
#endif

static S32 FUN_00540da3(FSFile &file, U32 time)
{
    FSMemoryFile memory(1024, true, 1000);
    FSDebugFile debug(&memory);
    UString name;
    UString debugName;
    UString fileName(file.GetFile());

    name = FUN_005401a5(fileName, true);
    debugName = FUN_005401a5(fileName, false);
    debug.SetVolume(file.GetVolume());
    debug.SetDirectory(file.GetDirectory());
    debug.SetFile(debugName);
    debug.FSBasicFile::Delete();
    S32 result = FUN_0054086a(name, time, &memory, &memory);
    if (result == keseOK) {
#ifdef PORT
        if (IsFixed(kFixFailedSaveKeepsTheOldOne))
            result = SaveInPlaceOf(file, memory);
        else
#endif
        result = memory.Save(file);
        if (result == keseOK)
            result = file.Close();
    } else
        gResource->GetString(0x2742, DAT_00919ae8);
    if (result == keseOK)
        FUN_0053bb63("Game saved.  ", false, NULL);
    else
        FUN_0053bb63("Error saving game.  Please report this bug.", false, NULL);
    return result;
}

static S32 FUN_00540f55(EEGameState *state, FSFile &file)
{
    Class_0053db01 loader(state);

    return loader.FUN_0053dee3(file) == true ? keseOK : 9;
}

static S32 FUN_00540f79(FSFile &file)
{
    UWideString unused;

    DAT_00917588.FUN_00525793();
    S32 result = FUN_00540f55(&DAT_00917588, file);
    if (DAT_00917588.mIsLoaded && result == keseOK) {
        if (gUIManager->GetScenarioEditor() != NULL)
            gUIManager->GetScenarioEditor()->FUN_0058f623();
        gDataPreLoadingThread->FUN_004cef0f();
        EEWorld::DAT_00918300.FUN_0053b7ab();
        EEWorld::DAT_00918300.FUN_0052e7c8(&DAT_00917588, true);
        DAT_00917588.FUN_00526a78();
    }
    return result;
}

bool FUN_00541004(const EEGameOptions &saved, const EEGameOptions &next, bool isSame, std::vector<UWideString> &problems,
                  U32 playerCount)
{
    std::vector<UWideString> players;           // those who were in the saved game
    std::vector<UWideString> observers;
    std::vector<UWideString> nextPlayers;
    UWideString format;
    UWideString text;
    U32 computerCount = 0;
    U32 openCount = 1;

    problems.clear();
    for (U32 i = 0; i < kNumPlayerOptions; i++) {
        if (saved.mPlayers[i].mType == kPlayerTypeHuman)
            players.push_back(saved.mPlayers[i].mName);
        else if (saved.mPlayers[i].mType == kPlayerTypeObserver)
            observers.push_back(saved.mPlayers[i].mName);
        else if (saved.mPlayers[i].mType == kPlayerTypeComputer) {
            computerCount++;
            if (!saved.mPlayers[i].mField_36 && i < playerCount)
                openCount++;
        }
        if (next.mPlayers[i].mType == kPlayerTypeHuman || next.mPlayers[i].mType == kPlayerTypeObserver)
            nextPlayers.push_back(next.mPlayers[i].mName);
    }
    if (next.mGameType == kGameTypeScenario) {
        if (players.size() != 1 || computerCount != 15) {
            gResource->GetString(0x2738, text);
            problems.push_back(text);
        }
        if (nextPlayers.size() > openCount) {
            gResource->GetString(0x2737, format);
            sprintf(text, format, openCount);
            problems.push_back(text);
        }
    } else {
        if (nextPlayers.size() <= players.size() + observers.size()) {
            U32 foundCount = 0;
            for (U32 i = 0; i < nextPlayers.size(); i++) {
                if (std::find(players.begin(), players.end(), nextPlayers[i]) != players.end())
                    foundCount++;
                else if (std::find(observers.begin(), observers.end(), nextPlayers[i]) == observers.end()) {
                    gResource->GetString(0x2735, format);
                    sprintf(text, format, (const char *)nextPlayers[i]);
                    problems.push_back(text);
                    isSame = false;
                }
            }
            if (isSame == true && foundCount != players.size()) {
                gResource->GetString(0x2736, format);
                sprintf(text, format, players.size(), foundCount);
                problems.push_back(text);
            }
        } else {
            gResource->GetString(0x2732, text);
            problems.push_back(text);
        }
    }
    return problems.size() == 0;
}

bool FUN_0054139e(FSFile *file, UWideString &error)
{
    EEPSaveGameHeader header;
    std::vector<S32> unused;
    FSMemoryFile memory(1000, true, 1);
    bool isValid = false;

    error = "";
#ifdef PORT
    DAT_00919ae8 = "";
#endif
    file->Close();
    if (file->Open(kfsaRead) == keseOK) {
        if (memory.Load(*file) == keseOK &&
            header.Load(EEPSaveGameHeader::DAT_0082c90c, EEPSaveGameHeader::DAT_0082c910, &memory) == keseOK &&
            FUN_005414d4(header, error, memory)) {
            isValid = true;
            file->Close();
            file->Open(kfsaRead);
#ifdef PORT
        } else if (DAT_00919ae8.GetLength() > 0) {          // what exactly is wrong
            error = DAT_00919ae8;
#endif
        } else if (::gResource->GetString(0x1bf1, error) != keseOK)
            ESVerify("C:\\sssi development\\Empire Earth\\Persistent\\EESaveLoad.cpp", 0x3bf,
                     "::gResource->GetString(keeslSaveGameInvalid, outErrorMessage) == keseOK");
    } else
        gResource->GetString(0x1bf0, error);
    return isValid;
}

// Whether this game can read the version, and all the parts that must be there are. (error
// isn't used: the text goes to DAT_00919ae8, and whoever asked puts a general one there)
static bool FUN_005414d4(const EEPSaveGameHeader &header, UWideString &error, FSFile &file)
{
    std::vector<S32> chunks;
    U32 size;
    bool isValid = false;
    S32 result = keseOK;

    if (header.mMajor <= EEPSaveGameHeader::DAT_0082c90c && header.mMinor <= EEPSaveGameHeader::DAT_0082c910) {
        chunks = header.mChunks;
        if (FUN_005416ac(chunks, 0) == 0) {
            if (FUN_005416ac(chunks, 1) == 1 && FUN_005416ac(chunks, 2) == 1 && FUN_005416ac(chunks, 3) == 1 &&
                FUN_005416ac(chunks, 4) == 1 && FUN_005416ac(chunks, 5) == 1 && FUN_005416ac(chunks, 6) == 1 &&
                FUN_005416ac(chunks, 7) == 1 && FUN_005416ac(chunks, 10) == 1 && FUN_005416ac(chunks, 11) == 1) {
                for (U32 i = 0; i < chunks.size() && result == keseOK; i++) {
                    FSChunk chunk;

                    result = chunk.LoadChunkHeader(file);
                    if (result == keseOK) {
                        if (chunk.GetChunkSize(size)) {
                            if (size <= 0x80000000)
                                result = chunk.SkipChunk(file);
                            else
                                result = 14;
                        } else
                            result = 3;
                    }
                }
                if (result == keseOK)
                    isValid = true;
            } else
                gResource->GetString(0x1bf5, DAT_00919ae8);
        } else
            gResource->GetString(0x1bf4, DAT_00919ae8);
    } else
        gResource->GetString(0x1bf2, DAT_00919ae8);
    return isValid;
}

// How many parts have this tag
static S32 FUN_005416ac(const std::vector<S32> &chunks, S32 tag)
{
    S32 count = 0;

    for (std::vector<S32>::const_iterator chunk = chunks.begin(); chunk != chunks.end(); ++chunk) {
        if (*chunk == tag)
            count++;
    }
    return count;
}
