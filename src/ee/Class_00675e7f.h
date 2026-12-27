// The scenarios of a campaign that a player has completed, and what he had then:
// a file per campaign and checksum of difficulty, in his directory (docs/GAMECODE.md,
// "Campaigns"). The class's name isn't known.
#ifndef EE_CLASS_00675E7F_H
#define EE_CLASS_00675E7F_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

// A user's file for a campaign has the campaign's name and the checksum of its archive, so another campaign with the
// same name has a file of its own.
class Class_00675e7f {
public:
    Class_00675e7f();
    ~Class_00675e7f();

    void FUN_00675ef2(UWideString &result, const UWideString &campaign, const UWideString &scenario, U32 checksum);
    void FUN_00675f19(std::vector<UWideString> &scenarios);     // the completed ones
    // the own player gets the civilization and the points that he had after the scenario before this one
    S32 FUN_00675f8a(const UWideString &user, const UWideString &campaign, const UWideString &scenario, U32 checksum);
    // reads the file; with isExtracting, the civilizations become files of their own
    S32 FUN_0067650f(const UWideString &user, const UWideString &campaign, U32 checksum, bool isExtracting);
    // a scenario is completed: writes the file
    S32 FUN_006769f7(const UWideString &user, const UWideString &campaign, const UWideString &scenario, U32 checksum);

    // our names
    std::vector<UWideString> mScenarios;        // 0
    std::vector<UWideString> mCivilizations;    // 10 the name of each one's file, without its extension
    std::vector<S32> mPoints;                   // 20 what was left of the points for the civilization
    U32 mCount;                                 // 30
};

ASSERT_SIZE(Class_00675e7f, 0x34);

#endif
