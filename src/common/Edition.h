// Which game it is: Empire Earth, or its expansion The Art of Conquest, a later version of the same source. The port is both,
// and is told at its start. Only there: `#ifdef PORT`.
#ifndef EE_COMMON_EDITION_H
#define EE_COMMON_EDITION_H

#ifdef PORT
#include "Types.h"

extern bool gIsConquest;
// What are constants in the original, hence their names, with what they are for the expansion
extern S32 kEpochCount;                 // 14    15
extern S32 kUnitClassCount;             // 768   871
extern S32 kClassTypeCount;             // 30    35
extern U32 kGraphicSetCount;            // 70    72
extern U32 kNumFamilies;                // 57    60
extern U32 kSaveVersion;                // 231   250: of scenarios and saved games (ee:5404a1)
extern S32 kAirTrafficKinds;            // 2     4: dbobjects.field_344, from 1

// The Art of Conquest: its data, and what its program does otherwise
inline bool IsConquest() { return gIsConquest; }

// Scenarios and saved games of The Art of Conquest have more in them, in all of its versions that there are
const U32 kConquestFiles = 248;
inline bool IsConquestFile(U32 major, U32 minor) { return major > 0 || minor >= kConquestFiles; }
inline S32 GetSavedEpochs(U32 major, U32 minor) { return IsConquestFile(major, minor) ? 15 : 14; }

// Before anything of the game runs: from now on it's the expansion, whose folder is the game's own (drive C:). It takes what it
// doesn't bring from the base game, which is where that says it was installed (EE-AOC.exe:5332fe)
void EditionSetConquest(const char *baseGame);
#endif

#endif
