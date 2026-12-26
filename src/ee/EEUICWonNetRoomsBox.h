// EEUICWonNetRoomsBox: the list of the rooms of the lobby (from RTTI). It isn't
// decompiled yet: this is only what EEAWonNet needs of it.
#ifndef EE_EEUICWONNETROOMSBOX_H
#define EE_EEUICWONNETROOMSBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"

// a room of the lobby
class EEUICWNRBLine {
public:
    UWideString mUnknown0;      // 0  EEAWonNet::mUnknown40
    UWideString mUnknown14;     // 14 and its mText, mUnknown84 and 8c
    S32 mUnknown28;             // 28
    S32 mUnknown2c;             // 2c
};

ASSERT_SIZE(EEUICWNRBLine, 0x30);

class EEUICWonNetRoomsBox : public UIListBox<EEUICWNRBLine> {
public:
    virtual ~EEUICWonNetRoomsBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

    unsigned char mUnknown134[8];
};

ASSERT_SIZE(EEUICWonNetRoomsBox, 0x13c);

#endif
