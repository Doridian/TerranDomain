// EEUICWonNetRoomsBox: the list of the rooms of the lobby (from RTTI). EEAWonNet fills it.
#ifndef EE_EEUICWONNETROOMSBOX_H
#define EE_EEUICWONNETROOMSBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"

class GEText;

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
    EEUICWonNetRoomsBox(U32 id, GEFont *font, const GE2DPoint &location, U32 width, U32 height, UIForm *form,
                        U32 index, U32 borderThickness);
    virtual ~EEUICWonNetRoomsBox();

    virtual S32 CopyData();
    virtual S32 DrawText();

private:
    GEText *mCopiedText;                    // 134 (these are our names)
    GEText *mText;                          // 138
};

ASSERT_SIZE(EEUICWonNetRoomsBox, 0x13c);

#endif
