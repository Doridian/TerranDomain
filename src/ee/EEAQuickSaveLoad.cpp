#include "EEAQuickSaveLoad.h"

#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/SEConductor.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/UWideString.h"
#include "EEPhysics.h"
#include "EEServer.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "SavedGames.h"

EEAQuickSaveLoad::EEAQuickSaveLoad(const UString &extension)
    : mExtension(extension)
{
    mUnknown20 = NULL;
    mFile = NULL;
    mUnknown28 = false;
    mUnknown29 = false;
}

EEAQuickSaveLoad::~EEAQuickSaveLoad()
{
    delete mFile;
    if (mUnknown20 != NULL)
        delete mUnknown20;
}

void EEAQuickSaveLoad::FUN_0040164c()
{
    FSFileSpec file;
    UWideString unused;
    UString name;
    UString path;
    bool wasPaused = DAT_0091984c->GetIsGamePaused();
    float soundVolume;
    float musicVolume;

    gUserInterfaceThread->FUN_00661fd4();
    name = "EEQuickSave";
    name += mExtension;
    soundVolume = gSoundManager->GetMasterVolume();
    musicVolume = DAT_00919844->GetVolume();
    gSoundManager->SetMasterVolume(0.0f);
    DAT_00919844->SetVolume(0.0f);
    if (!wasPaused && DAT_0091984c->IsServer()) {
        ((EEServer *)DAT_0091984c)->PauseGame();
        gUserInterfaceThread->FUN_00661c5e(true);
    }
    if (mUnknown28) {
        file.SetVolume(gStartupVolume);
        file.SetDirectory(gStartupDirectory);
        file.SetFile(name);
        if (FUN_00540997(file, 1, true, true) != 0)
            gUIManager->FUN_0065c6a9(DAT_00919ae8, 1, 0, 0, true);
    } else {
        if (mFile != NULL) {
            delete mFile;
            mFile = NULL;
        }
        mFile = new FSMemoryFile(1024, true, 1000);
        path = FUN_005401a5(name, true);
        FUN_0054086a(path, TMGetTime(), mFile, mFile);
        if (mUnknown29 == true)
            FUN_0059554b(path);
    }
    if (!wasPaused && DAT_0091984c->IsServer()) {
        ((EEServer *)DAT_0091984c)->UnpauseGame();
        gUserInterfaceThread->FUN_00661c5e(false);
    }
    gSoundManager->SetMasterVolume(soundVolume);
    DAT_00919844->SetVolume(musicVolume);
    gPhysicsThread->mTicksToMake = 0;
}

void EEAQuickSaveLoad::FUN_0059554b(const UString &name)
{
    FSFileSpec file;

    file.SetVolume(gStartupVolume);
    file.SetDirectory(gStartupDirectory);
    file.SetFile(name);
    file.Create();
    if (file.Open(kfsaWrite) == 0) {
        mFile->Save(file);
        file.Close();
    }
}
