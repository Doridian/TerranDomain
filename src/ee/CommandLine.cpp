// The switches on the command line: they start a game past the menus, or
// bring the saved games up to date. "-" or "/" starts one, and quotation marks
// hold its arguments.
#include "../common/StaticAssert.h"
#include "../lle/FSFileSpec.h"
#include "../lle/TMTimer.h"
#include "../lle/UIForm.h"
#include "../lle/UWideString.h"
#include "../lle/FileSystem.h"
#include "Class_0052aa81.h"
#include "EEAJoinOrHostAGame.h"
#include "EEClient.h"
#include "EEEffect.h"
#include "EEGameOptions.h"
#include "EEGameState.h"
#include "EEMessages.h"
#include "EEServer.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "SavedGames.h"
#ifdef PORT
#include "../../port/Replay.h"
#endif

#include <stdio.h>
#include <string.h>
#include <vector>
#ifdef PORT
#include <string>
#endif

const U32 kFormMainScreen = 12;

static UString DAT_00913328("-/");
static UString DAT_00913318("/t");
static UString DAT_00913308("\"");
static UString DAT_009132f8("Text-");

// Loads a saved game and starts it as one with others, or shows the menu
S32 FUN_00521f94(const UString &name)
{
    FSFileSpec *file = NULL;

    delete DAT_0091984c;
    S32 result = FUN_005408fc(name, "Saved Games\\", file);
    if (result == 0) {
        EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
        EEWorld::DAT_00918300.mUnknown51c.FUN_00524ed6();
        EEWorld::DAT_00918300.mUnknown51c.mGameType = 2;
        EEWorld::DAT_00918300.mUnknown51c.SetMapType(file->GetFile());
        EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
        delete file;
        DAT_00917588.mOptions.mField_408 = false;
        delete DAT_0091984c;
        DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
        ((EEServer *)DAT_0091984c)->StartThreads();
        ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
        DAT_00917588.mOptions.mGameType = 2;
        ((EEServer *)DAT_0091984c)->StopPing();
        ((EEServer *)DAT_0091984c)->mLoadingState = 1;
        gUIManager->mUnknown13c = false;
        DAT_0091984c->ProcessLocalUserInput(new EEMStartLoading(1, TMGetTime()), kNESlotAll);
    } else {
        DAT_0091984c = new EEClient();
        ((EEClient *)DAT_0091984c)->StartThreads();
    }
    gUIManager->Push(gUIManager->GetFormByID(kFormMainScreen));
    return 0;
}

// Loads a game and saves it again
S32 FUN_00522177(const UString &directory, const UString &name, const UString &newName)
{
    S32 result = FUN_00540a15(name, 1, false, directory, false);
    if (result == 0) {
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
        EEWorld::DAT_00918300.mCamera.FUN_0051ee75(1.0f);
        result = FUN_00540aca(newName, TMGetTime(), false, directory);
    }
    return result;
}

// Brings all saved games and scenarios up to date, and writes a log
void FUN_005221dc()
{
    FSFileSpec log, directory, found;
    std::vector<UString> names;

    EEWorld::DAT_00918300.mLock->WriteLock();
    EEEffect::FUN_004f8dbc();
    delete DAT_0091984c;
    DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
    ((EEServer *)DAT_0091984c)->StartThreads();

    TMTime now;
    TMGetTimeOfDay(now);
    log.SetVolume(gStartupVolume);
    log.SetDirectory(gStartupDirectory);
    log.SetFile("saved game conversion.log");
    log.Delete();
    log.Create();
    if (log.FOpen("w") == 0) {
        FILE *stream = log;
        S32 result;
        U32 i;
        fprintf(stream, "Saved game conversion started on %02d/%02d/%02d, %02d:%02d.%02d\n", now.mMonth + 1, now.mDay,
                now.mYear, now.mHour, now.mMinute, now.mSecond);
        fflush(stream);

        names.clear();
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory + "Data\\Saved Games\\");
        result = directory.GetFirstFile("*.ees", found);
        while (result == 0) {
            if (found.GetFile().Find("UPDATED ", 0))
                names.push_back(found.GetFile());
            result = directory.GetNextFile(found);
        }
        for (i = 0; i < names.size(); i++) {
            fprintf(stream, "Beginning conversion of file %s... ", (const char *)names[i]);
            fflush(stream);
            {
                UString prefix("UPDATED ");
                UString path("Data\\Saved Games\\");
                const UString &name = names[i];
                result = FUN_00522177(path, name, prefix + name);
            }
            if (result == 0)
                fprintf(stream, "success!\n");
            else
                fprintf(stream, "failed!\n");
            fflush(stream);
            found.SetVolume(gStartupVolume);
            found.SetDirectory(gStartupDirectory + "Data\\Saved Games\\");
            found.SetFile(names[i]);
#ifdef PORT
            if (result == 0)            // one that can't be converted stays
#endif
            found.Delete();
        }

        names.clear();
        directory.SetVolume(gStartupVolume);
        directory.SetDirectory(gStartupDirectory + "Data\\Scenarios\\");
        result = directory.GetFirstFile("*.scn", found);
        while (result == 0) {
            if (found.GetFile().Find("UPDATED ", 0))
                names.push_back(found.GetFile());
            result = directory.GetNextFile(found);
        }
        for (i = 0; i < names.size(); i++) {
            fprintf(stream, "Beginning conversion of file %s... ", (const char *)names[i]);
            fflush(stream);
            {
                UString prefix("UPDATED ");
                UString path("Data\\Scenarios\\");
                const UString &name = names[i];
                result = FUN_00522177(path, name, prefix + name);
            }
            if (result == 0)
                fprintf(stream, "success!\n");
            else
                fprintf(stream, "failed!\n");
            fflush(stream);
            found.SetVolume(gStartupVolume);
            found.SetDirectory(gStartupDirectory + "Data\\Scenarios\\");
            found.SetFile(names[i]);
#ifdef PORT
            if (result == 0)            // one that can't be converted stays
#endif
            found.Delete();
        }
        fprintf(stream, "Conversion completed!\n");
        fflush(stream);
        log.Close();
    }
    EEWorld::DAT_00918300.mLock->WriteUnlock();
}

// Whether the text starts with this, whatever its case
bool FUN_00522774(UString text, UString start)
{
    bool isIt = false;
    U32 length = start.GetLength();
    UString copy;

    text.ToLower();
    copy = text.GetSubstring(0, length);
    if (strncmp(copy, start, length) == 0)
        isIt = true;
    return isIt;
}

#ifdef PORT
// As Tokenize with "-/", but not inside quotes: a saved game's name may have both
static bool SplitSwitches(const UString &line, std::vector<UString> &switches)
{
    std::string text;
    bool isQuoted = false;

    switches.clear();
    for (const char *at = line;; at++) {
        if (*at == '"')
            isQuoted = !isQuoted;
        if (*at == '\0' || (!isQuoted && (*at == '-' || *at == '/'))) {
            if (!text.empty())
                switches.push_back(UString(text.c_str()));
            text.clear();
            if (*at == '\0')
                break;
        } else
            text += *at;
    }
    return !switches.empty();
}
#endif

// Hosts a game under these names
bool FUN_005227e4(const UString &playerName, const UString &game)
{
    if (DAT_0091984c != NULL) {
        delete DAT_0091984c;
        DAT_0091984c = NULL;
    }
    DAT_0091984c = new EEClient();
    ((EEClient *)DAT_0091984c)->StartThreads();
    gUIManager->Push(gUIManager->GetFormByID(kFormMainScreen));

    UIEvent *event = new EEUIEMSEMultiPlayer();
    event->ProcessEvent(gUIManager->GetFormByID(kFormMainScreen), NULL);
    event->Dereference();

    EEAJoinOrHostAGame *action = new EEAJoinOrHostAGame(EEAJoinOrHostAGame::kHost, UWideString(playerName), UWideString(game));
    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return true;
}

// Joins the game at this address
bool FUN_0052290d(const UString &playerName, const UString &address)
{
    if (DAT_0091984c != NULL) {
        delete DAT_0091984c;
        DAT_0091984c = NULL;
    }
    DAT_0091984c = new EEClient();
    ((EEClient *)DAT_0091984c)->StartThreads();
    gUIManager->Push(gUIManager->GetFormByID(kFormMainScreen));

    UIEvent *event = new EEUIEMSEMultiPlayer();
    event->ProcessEvent(gUIManager->GetFormByID(kFormMainScreen), NULL);
    event->Dereference();

    EEAJoinOrHostAGame *action = new EEAJoinOrHostAGame(EEAJoinOrHostAGame::kJoinAddress, UWideString(playerName), UWideString(address));
    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return true;
}

bool FUN_00522a36(const char *commandLine)
{
    std::vector<UString> switches;
    std::vector<UString> arguments;
    UString line(commandLine);
    UString text;
    bool goesOn = true;
    bool showsMenu = true;

#ifdef PORT
    if (gReplay != NULL) {
        gReplay->Start();
        return true;
    }
#endif
#ifdef PORT
    if (SplitSwitches(line, switches)) {
#else
    if (line.Tokenize(DAT_00913328, switches)) {
#endif
        for (std::vector<UString>::iterator i = switches.begin(); i != switches.end(); i++) {
            text = *i;
            if (FUN_00522774(text, "hostgame")) {
                text.Tokenize(DAT_00913308, arguments);
                if (arguments.size() == 4)
                    showsMenu = FUN_005227e4(arguments[1], arguments[3]);
            } else if (FUN_00522774(text, "joinbyip")) {
                text.Tokenize(DAT_00913308, arguments);
#ifdef PORT
                if (arguments.size() == 4 && arguments[1] == "*")           // the port's --join: one's own name
                    arguments[1] = UString(DAT_00918ea8.GetPlayerName());
#endif
                if (arguments.size() == 4)
                    showsMenu = FUN_0052290d(arguments[1], arguments[3]);
            } else if (FUN_00522774(text, "update_saved_games")) {
                FUN_005221dc();
                goesOn = false;
                showsMenu = false;
            } else if (FUN_00522774(text, "loadgame")) {
                text.Tokenize(DAT_00913308, arguments);
                if (arguments.size() == 2) {
                    FUN_00521f94(arguments[1]);
                    showsMenu = false;
                }
            }
        }
    }
    if (showsMenu == true) {
        delete DAT_0091984c;
        DAT_0091984c = new EEClient();
        ((EEClient *)DAT_0091984c)->StartThreads();
        gUIManager->Push(gUIManager->GetFormByID(kFormMainScreen));
    }
    return goesOn;
}

// Does nothing with what it finds
bool FUN_00522c91(const char *commandLine)
{
    std::vector<UString> switches;
    std::vector<UString> arguments;
    UString line(commandLine);
    UString text;

    if (line.Tokenize(DAT_00913328, switches)) {
        for (std::vector<UString>::iterator i = switches.begin(); i != switches.end(); i++) {
            text = *i;
            text.Tokenize(DAT_00913318, arguments);
        }
    }
    return true;
}
