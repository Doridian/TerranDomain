// EEUICWonNetGamesBox: the list of the games of the lobby (from RTTI). It isn't
// decompiled yet: this is only what EEAWonNet needs of it.
#ifndef EE_EEUICWONNETGAMESBOX_H
#define EE_EEUICWONNETGAMESBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"

// a game of the lobby
class EEUICWNGBLine {
public:
    UWideString mName;
    S32 mUnknown14;             // 14 EEAWonNet::mUnknown84
    S32 mUnknown18;             // 18 and its mUnknown88, 90, 93 and 92
    bool mUnknown1c;            // 1c
    bool mUnknown1d;            // 1d
    bool mUnknown1e;            // 1e
};

ASSERT_SIZE(EEUICWNGBLine, 0x20);

class EEUICWonNetGamesBox : public UIListBox<EEUICWNGBLine> {
public:
    virtual ~EEUICWonNetGamesBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

    UWideString mUnknown134;                // 134
    UWideString mUnknown148;                // 148
    unsigned char mUnknown15c[0x40];
};

ASSERT_SIZE(EEUICWonNetGamesBox, 0x19c);

#endif
