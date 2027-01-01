// The player's copy of the game: where it is, if nobody has said.
#ifndef TD_PICTURE_GAMEFOLDER_H
#define TD_PICTURE_GAMEFOLDER_H

#include <string>

// Whether this is the game's folder. Names don't care for case
bool IsGameFolder(const std::string &folder);

// Whether it is that of the expansion, The Art of Conquest
bool IsConquestFolder(const std::string &folder);

// The expansion's folder: beside the game's, as in the Gold Edition, or `unpacked`. Empty if there is none
std::string FindConquestFolder(const std::string &game, const std::string &unpacked);

// The game's folder: the current one, the program's, that of last time, `unpacked`, where GOG's installer puts it, or what the
// player chooses, if `mayAsk`: a folder, or GOG's installer, which is unpacked into `unpacked`. `memory` is the file that keeps
// the choice of a folder. Empty if there is none; the player has been told then.
std::string FindGameFolder(const std::string &memory, const std::string &unpacked, bool mayAsk);

// Unpacks GOG's installer, if that is what the file is, with a window that says how far it is, if `isShown`. Whether it did;
// `problem` has why not
bool UnpackGame(const std::string &installer, const std::string &folder, bool isShown, std::string &problem);
bool UnpackConquest(const std::string &installer, const std::string &folder, bool isShown, std::string &problem);

#endif
