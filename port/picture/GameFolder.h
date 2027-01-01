// The player's copy of the game: where it is, if nobody has said.
#ifndef TD_PICTURE_GAMEFOLDER_H
#define TD_PICTURE_GAMEFOLDER_H

#include <string>

// Whether this is the game's folder. Names don't care for case
bool IsGameFolder(const std::string &folder);

// The game's folder: the current one, the program's, that of last time, where GOG's installer puts it, or what the player
// chooses, if `mayAsk`. `memory` is the file that keeps the choice. Empty if there is none; the player has been told then.
std::string FindGameFolder(const std::string &memory, bool mayAsk);

#endif
