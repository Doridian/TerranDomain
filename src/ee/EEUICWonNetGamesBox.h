// EEUICWonNetGamesBox: the list of the games of the lobby (from RTTI). EEAWonNet fills it.
#ifndef EE_EEUICWONNETGAMESBOX_H
#define EE_EEUICWONNETGAMESBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"

class GEText;

// a game of the lobby
class EEUICWNGBLine {
public:
    UWideString mName;
    // shown as "[14/18]". If they are equal, the line is grey
    S32 mUnknown14;             // 14 EEAWonNet::mUnknown84
    S32 mUnknown18;             // 18 and its mUnknown88, 90, 93 and 92
    // each has a mark
    bool mUnknown1c;            // 1c
    bool mUnknown1d;            // 1d
    bool mUnknown1e;            // 1e with it, the game is grey
};

ASSERT_SIZE(EEUICWNGBLine, 0x20);

class EEUICWonNetGamesBox : public UIListBox<EEUICWNGBLine> {
public:
    EEUICWonNetGamesBox(U32 id, GEFont *font, const GE2DPoint &location, U32 width, U32 height, UIForm *form,
                        U32 index, U32 borderThickness);
    virtual ~EEUICWonNetGamesBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

    UWideString FUN_005d9a5a(U32 index)         // a game's name, or an empty text
    {
        return index < mLines.size() ? mLines[index].mName : UWideString("");
    }
    bool FUN_005d9abe(U32 index)                // its mUnknown1c: it has a password
    {
        return index < mLines.size() ? mLines[index].mUnknown1c : false;
    }
    bool FUN_005d9aef(U32 index)                // its mUnknown1e: nobody can join it
    {
        return index < mLines.size() ? mLines[index].mUnknown1e : false;
    }

private:
    // the marks for the line's three, and how wide each is (the names are ours)
    UWideString mMark1c;                    // 134
    UWideString mMark1d;                    // 148
    UWideString mMark1e;                    // 15c
    float mMark1cWidth;                     // 170
    float mMark1dWidth;                     // 174
    float mMark1eWidth;                     // 178
    GEText *mCopiedText;                    // 17c
    GEText *mText;                          // 180
    unsigned char mUnknown184[0x18];        // never set
};

ASSERT_SIZE(EEUICWonNetGamesBox, 0x19c);

#endif
