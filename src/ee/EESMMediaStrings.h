// EESMMediaStrings: a scenario's texts beside the game, and its pictures, sounds and films
// ("Scenario Manager\EESMMediaStrings.cpp", an assertion's path: the class has no RTTI).
#ifndef EE_EESMMEDIASTRINGS_H
#define EE_EESMMEDIASTRINGS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class FSFile;
class FSFileSpec;
class UString;

class EESMMediaStrings {
public:
    // the files it needs, in lower case; false if some are missing, whose names go to missing
    bool FUN_005b4fd5(const UWideString &inScenarioName, std::vector<UWideString> &files, UWideString &missing,
                      bool inCampaign);
    // one of them: 0 the film, 1 the sound, 2 the picture. False if it's missing
    bool FUN_005b507a(const UWideString &inScenarioName, U32 kind, UWideString &file, UWideString &missing,
                      bool inCampaign);
    S32 FUN_005b5580(FSFileSpec &file);                         // writes the texts with their names
    S32 FUN_005b5650(const UString &name, U32, const UWideString &text);    // sets the text with a name
    S32 FUN_005b5772(const UString &name, U32);                 // whether there's one with it
    S32 FUN_005b56ca(U32 major, U32 minor, FSFile *file);       // loads them
    S32 FUN_005b571e(U32 major, U32 minor, FSFile *file);       // saves them

    UWideString mAfterMath;                     // 0 the labels are 005b5580's
    UWideString mHints;                         // 14
    UWideString mHistory;                       // 28
    UWideString mMovie;                         // 3c a file's name without its ending
    UWideString mUnknown50;                     // 50 a sound's
    UWideString mInstructions;                  // 64
    UWideString mPicture;                       // 78
};

ASSERT_SIZE(EESMMediaStrings, 0x8c);

#endif
