// The harness's stand-in for the lobby, for a network game that goes on from a file (docs/REPLAY.md, "Several copies").
// WON's lobby (config/ee/leftout.tsv) fills in the settings as 0067eb62 and 0067d925 do; the older one, whose forms
// nothing opens any more, leaves the places to the server, which then sends the file, too.

#include <stdio.h>

#include "../../src/ee/EEGameOptions.h"
#include "../../src/ee/EEPSaveGameHeader.h"
#include "../../src/ee/SavedGames.h"
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/TSLocks.h"
#include "../../src/lle/UString.h"
#include "../../src/lle/UWideString.h"

extern class EEGameOptions DAT_0091881c;        // the next game's
extern class EEGameOptions DAT_00918eac;        // the last one's here, from the registry

bool set_places(unsigned kind, const char *name, unsigned people)
{
    EEGameOptions &options = DAT_00918eac;       // these are what the game copies when it hosts
    EEPSaveGameHeader header;
    FSFileSpec *file = NULL;
    std::vector<UWideString> problems;
    char player[8];

    if (FUN_005408fc(UString(name), UString(kind == kGameTypeSavedGame ? "Saved Games\\" : "Scenarios\\"), file) != 0)
        return false;
    header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
    header.mMinor = EEPSaveGameHeader::DAT_0082c910;
    bool isRead = header.FUN_0053f60a(file) == 0;
    delete file;
    if (!isRead)
        return false;
    if (kind == kGameTypeSavedGame)
        options = header.mOptions;
    options.mGameType = kind;
    options.SetMapType(name);
    for (U32 i = 0; i < kNumPlayerOptions; i++) {
        EEPlayerOptions &place = options.mPlayers[i];
        if (kind != kGameTypeSavedGame) {
            place.mType = i < people ? kPlayerTypeHuman : kPlayerTypeClosed;
            sprintf(player, "P%lu", i + 1);
            place.mName = UWideString(i < people ? player : "");
            place.mPlayer = i;
        }
        place.mField_4 = place.mType;
        place.mField_34 = i == 0;
        place.mIsReady = false;
    }
    return FUN_00541004(header.mOptions, options, true, problems, header.mPlayerCount - 1);     // the lobby's own question
}

void open_places(unsigned people)
{
    EEGameOptions &options = DAT_0091881c;
    options.mLock->WriteLock();
    options.mField_408 = false;
    for (U32 i = 1; i < people; i++) {
        options.mPlayers[i].mType = kPlayerTypeOpen;
        if (options.mGameType != kGameTypeSavedGame)
            options.mPlayers[i].mName = UWideString("");
    }
    options.mLock->WriteUnlock();
}
