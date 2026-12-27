#include "EEUISCIFormManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSPath.h"
#include "../lle/UIBlinkingButton.h"
#include "../lle/UIForm.h"
#include "EEUIManager.h"
#include "EmpireEarth.h"
#include "SavedGames.h"

// The form, and the main game's button that opens it, with what is around it (our names)
const U32 kFormScenarioIntro = 19;
const U32 kIntroButton = 109;
const U32 kIntroFrame = 235;

void EEUISCIFormManager::FUN_005d6860()
{
    mPicture = NULL;
    mMovie = NULL;
    mScenario = NULL;
    mSound = NULL;
    mIsLoadedDirectly = false;
    mIsInGame = false;
    mUnknowna0 = false;
    mIsCampaign = false;
    mUnknowna4 = false;
}

void EEUISCIFormManager::FUN_005d6899()
{
    delete mPicture;
    mPicture = NULL;
    delete mMovie;
    mMovie = NULL;
    delete mScenario;
    mScenario = NULL;
    delete mSound;
    mSound = NULL;
}

EEUISCIFormManager *EEUISCIFormManager::FUN_005d6904()
{
    UIForm *form = gUIManager->GetFormByID(kFormScenarioIntro);
    EEUISCIFormManager *manager;

    if (form->GetFormManager() != NULL)
        manager = (EEUISCIFormManager *)form->GetFormManager();
    else {
        manager = new EEUISCIFormManager;
        form->SetFormManager(manager);
    }
    return manager;
}

UWideString EEUISCIFormManager::FUN_005d6963()
{
    return mMedia.mInstructions;
}

bool EEUISCIFormManager::FUN_005d6978()
{
    UString name;
    bool isFound = false;

    delete mPicture;
    mPicture = NULL;
    name = mMedia.mPicture;
    name += ".jpg";
    S32 result = FUN_005408fc(name, "Scenarios\\", mPicture);
    if (result != keseOK) {
        name = mMedia.mPicture;
        name += ".tga";
        result = FUN_005408fc(name, "Scenarios\\", mPicture);
    }
    if (result == keseOK)
        isFound = true;
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6a51()
{
    UString name;
    bool isFound = false;

    delete mMovie;
    mMovie = NULL;
    name = mMedia.mMovie;
    name += ".bik";
    S32 result = FUN_005408fc(name, "Movies\\", mMovie);
    if (result == keseOK)
        isFound = true;
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6ad8()
{
    UString name;
    bool isFound = false;

    name = mScenario->GetFile();
    delete mScenario;
    mScenario = NULL;
    S32 result = FUN_005408fc(name, "Scenarios\\", mScenario);
    if (result != keseOK)
        result = DAT_0091978c->FindFile(name, mScenario);
    if (result == keseOK)
        isFound = true;
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6b70()
{
    UString name;
    bool isFound = false;

    delete mSound;
    mSound = NULL;
    name = mMedia.mUnknown50;
    name += ".mp3";
    S32 result = FUN_005408fc(name, "Sounds\\", mSound);
    if (result == keseOK)
        isFound = true;
    return isFound;
}

UWideString EEUISCIFormManager::FUN_005d6bf7()
{
    return mMedia.mHistory;
}

UWideString EEUISCIFormManager::FUN_005d6c0c()
{
    return mMedia.mHints;
}

bool EEUISCIFormManager::FUN_005d6c21(FSFileSpec &file)
{
    bool isFound = false;

    if (FUN_005d6978()) {
        isFound = true;
        file = *mPicture;
    }
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6c49(FSFileSpec &file)
{
    bool isFound = false;

    if (FUN_005d6a51()) {
        isFound = true;
        file = *mMovie;
    }
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6c71(FSFileSpec &file)
{
    bool isFound = false;

    if (FUN_005d6ad8()) {
        isFound = true;
        file = *mScenario;
    }
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6c99(FSFileSpec &file)
{
    bool isFound = false;

    if (FUN_005d6b70()) {
        isFound = true;
        file = *mSound;
    }
    return isFound;
}

bool EEUISCIFormManager::FUN_005d6cc1()
{
    bool isThere = false;

    if (mMedia.mInstructions.GetLength() > 0 || mMedia.mHints.GetLength() > 0 || mMedia.mHistory.GetLength() > 0
        || FUN_005d6978() || FUN_005d6a51() || FUN_005d6b70())
        isThere = true;
    return isThere;
}

void EEUISCIFormManager::FUN_005d6cfe(bool isBlinking)
{
    EEUIFMainGame *form = gUIManager->mUnknown12c;
    UIBlinkingButton *button = (UIBlinkingButton *)form->GetControl(kIntroButton);
    UIBlinkingButton *frame = (UIBlinkingButton *)form->GetControl(kIntroFrame);

    form->mUnknown5e2 = isBlinking;
    if (button != NULL) {
        button->SetIsBlinking(isBlinking);
        if (frame != NULL) {
            if (isBlinking)
                frame->SetDisplayMode(kDisplayShown);
            else
                frame->SetDisplayMode(kDisplayHidden);
            frame->SetIsBlinking(isBlinking);
        }
    }
}

void EEUISCIFormManager::FUN_005c22a0(FSFileSpec *file)
{
    delete mScenario;
    mScenario = file;
}
