// What renderers, screens and video modes there are: a list that the start makes and
// nobody reads. No name of it is left; these are ours.
#ifndef EE_EEVIDEOMODES_H
#define EE_EEVIDEOMODES_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEScreen.h"
#include "../lle/UWideString.h"

#include <vector>

struct VideoModeEntry {
    UWideString mName;
    GEVideoMode mMode;                         // 14
    U32 mIndex;                                 // 28
};

ASSERT_SIZE(VideoModeEntry, 0x2c);

// a class of its own, as its constructor is one
class VideoModeList : public std::vector<VideoModeEntry> {};

struct ScreenEntry {
    UWideString mName;
    VideoModeList mModes;                       // 14
    U32 mIndex;                                 // 24
};

ASSERT_SIZE(ScreenEntry, 0x28);

struct RasterizerEntry {
    UWideString mName;
    std::vector<ScreenEntry> mScreens;          // 14
    U32 mIndex;                                 // 24
};

ASSERT_SIZE(RasterizerEntry, 0x28);

extern std::vector<RasterizerEntry> DAT_00919880;

void FUN_0053bd15();                            // makes the list

#endif
