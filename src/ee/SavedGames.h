// Saving and loading games (EESaveLoad.cpp)
#ifndef EE_SAVEDGAMES_H
#define EE_SAVEDGAMES_H

#include "../common/Types.h"
#include "../lle/UString.h"

#include <vector>

class EEGameOptions;
class FSFile;
class FSFileSpec;
class UWideString;

// saves the game under this name. 0 if that worked, otherwise DAT_00919ae8 says why
S32 FUN_00540aca(const UString &name, U32 time, bool isAlone, UString directory);
// loads the game of this name, with the same result
S32 FUN_00540a15(const UString &name, S32 startsGame, bool isAlone, UString directory, bool startsGraphics);
// deletes the first by name of a directory's files when there are more than count
S32 FUN_0054062b(const UString &pattern, const UString &directory, U32 count);

// the name of a game's file: with its extension, or without for "txt" in its place
UString FUN_005401a5(const UString &name, bool isWhole);
// saves the game under this name, what the file says about itself and the parts
S32 FUN_0054086a(const UString &name, U32 time, FSFile *headerFile, FSFile *partsFile);
// loads the game from this file
S32 FUN_00540997(FSFile &file, S32 startsGame, bool isAlone, bool startsGraphics);
// finds a file of this directory in the game's path; the caller deletes it
S32 FUN_005408fc(const UString &name, const UString &directory, FSFileSpec *&file);
// whether the file is a saved game with all it needs, otherwise error says why not
bool FUN_0054139e(FSFile *file, UWideString &error);
// whether the players of the next game fit those of the saved game or scenario, which had so many; if not,
// problems gets a text for each reason
bool FUN_00541004(const EEGameOptions &saved, const EEGameOptions &next, bool isSame, std::vector<UWideString> &problems,
                  U32 playerCount);

#endif
