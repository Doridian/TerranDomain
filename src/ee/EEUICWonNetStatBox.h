// EEUICWonNetStatBox: the table of the players' scores in the lobby (from RTTI).
#ifndef EE_EEUICWONNETSTATBOX_H
#define EE_EEUICWONNETSTATBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"

class GEText;

// A player's (from the names of the list's members). The numbers are shown one beside the other as they are here;
// of three there's also what part of another they are
class EEUICWNSBStat {
public:
    UWideString mName;              // 0  (our name)
    U32 mUnknown14;                 // 14
    U32 mUnknown18;                 // 18
    U32 mUnknown1c;                 // 1c the whole of 20, 24 and 28
    U32 mUnknown20;                 // 20
    U32 mUnknown24;                 // 24
    U32 mUnknown28;                 // 28
    U32 mUnknown2c;                 // 2c
    U32 mUnknown30;                 // 30 seconds. By 1c, it's shown as hours and minutes
};

ASSERT_SIZE(EEUICWNSBStat, 0x34);

class EEUICWonNetStatBox : public UIListBox<EEUICWNSBStat> {
public:
    EEUICWonNetStatBox(U32 id, GEFont *font, const GE2DPoint &location, U32 width, U32 height, UIForm *form,
                       U32 index, U32 borderThickness);
    virtual ~EEUICWonNetStatBox();

    virtual S32 CopyData();
    virtual S32 DrawText();
    // fills it with a made-up player, for a test. The form calls it as it opens (EEUIEWNSOpen)
    virtual void FUN_006485c0();

private:
    GEText *mText;                              // 134 (our name)
    std::vector<EEUICWNSBStat> mUnknown138;     // 138 always empty
    U32 mTextHeight;                            // 148 (our name)
};

ASSERT_SIZE(EEUICWonNetStatBox, 0x14c);

#endif
