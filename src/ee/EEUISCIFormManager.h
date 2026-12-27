// EEUISCIFormManager: what the form that introduces a scenario shows: its texts, and the files of its picture, film,
// sound and the scenario itself. The form is open before a scenario starts, and again when the player wants to see it in
// the game. (From RTTI.)
#ifndef EE_EEUISCIFORMMANAGER_H
#define EE_EEUISCIFORMMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UIFormManager.h"
#include "EESMMediaStrings.h"

class EEUISCIFormManager : public UIFormManager {
public:
    EEUISCIFormManager() { FUN_005d6860(); }
    virtual ~EEUISCIFormManager() { FUN_005d6899(); }

    static EEUISCIFormManager *FUN_005d6904();              // the form's, made when it's first needed

    void FUN_005d6860();                                    // nothing yet
    void FUN_005d6899();                                    // deletes the files

    // they look for the file that the texts name; false if it isn't there
    bool FUN_005d6978();                                    // the picture, .jpg or .tga
    bool FUN_005d6a51();                                    // the film, .bik
    bool FUN_005d6ad8();                                    // the scenario
    bool FUN_005d6b70();                                    // the sound, .mp3
    // and give it to the caller
    bool FUN_005d6c21(FSFileSpec &file);                    // the picture
    bool FUN_005d6c49(FSFileSpec &file);                    // the film
    bool FUN_005d6c71(FSFileSpec &file);                    // the scenario
    bool FUN_005d6c99(FSFileSpec &file);                    // the sound

    UWideString FUN_005d6963();                             // the instructions
    UWideString FUN_005d6bf7();                             // the history
    UWideString FUN_005d6c0c();                             // the hints
    bool FUN_005d6cc1();                                    // whether there's anything to show
    void FUN_005d6cfe(bool isBlinking);                     // the main form's button for it
    void FUN_005c22a0(FSFileSpec *file);                    // the scenario, which is deleted later

    EESMMediaStrings mMedia;                                // 4
    FSFileSpec *mPicture;                                   // 90  these four: our names, NULL without
    FSFileSpec *mMovie;                                     // 94
    FSFileSpec *mScenario;                                  // 98
    FSFileSpec *mSound;                                     // 9c
    bool mUnknowna0;                                        // a0
    bool mIsInGame;                                         // a1 (these three: our names)
    bool mIsLoadedDirectly;                                 // a2 the scenario is loaded as a saved game is
    bool mIsCampaign;                                       // a3 the scenario is a campaign's
    bool mUnknowna4;                                        // a4 the instructions are shown from their end
};

ASSERT_SIZE(EEUISCIFormManager, 0xa8);

#endif
