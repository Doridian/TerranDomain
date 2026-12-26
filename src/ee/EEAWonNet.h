// EEAWonNet: shows what WON's lobby has told: its rooms, games, players and what
// they say (from RTTI). Its servers are gone, so nothing makes one any more.
#ifndef EE_EEAWONNET_H
#define EE_EEAWONNET_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"
#include "EEAction.h"

class UITextLabel;

class EEAWonNet : public EEAction {
public:
    // what it changes, by what each does (our names)
    enum Kind {
        kAddRoom = 2,                   // or empties the list, without mUnknown40
        kAddGame = 3,
        kAddLine = 4,                   // to a list of texts
        kAddText = 6,                   // to a label
        kAddRoomText = 7,               // to the one of the form of a game that is set up
        kShowCounts = 8
    };

    EEAWonNet(S32 kind, UIListBox<UWideString> *list, const UWideString &text, bool unknown90);
    EEAWonNet(S32 kind, const UWideString &text, S32 unknown84, S32 unknown88, bool unknown90, bool unknown93,
              bool unknown92);
    EEAWonNet(S32 kind, UITextLabel *label, const UWideString &prefix, const UWideString &text, bool shouldScroll);
    virtual ~EEAWonNet();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    UIListBox<UWideString> *mList;      // c
    UITextLabel *mLabel;                // 10
    S32 mKind;                          // 14
    UWideString mPrefix;                // 18  before the text
    UWideString mUnknown2c;             // 2c
    UWideString mUnknown40;             // 40
    UWideString mUnknown54;             // 54
    // 68  For the lists, four @ announce new lines: they are emptied, and where
    // they were is kept. Three @ end them
    UWideString mText;
    S32 mUnknown7c;                     // 7c  never set here
    S32 mUnknown80;                     // 80
    S32 mUnknown84;                     // 84
    S32 mUnknown88;                     // 88
    S32 mUnknown8c;                     // 8c
    bool mUnknown90;                    // 90
    bool mShouldScroll;                 // 91  to the end, even if the player has scrolled away from it
    bool mUnknown92;                    // 92
    bool mUnknown93;                    // 93
};

ASSERT_SIZE(EEAWonNet, 0x94);

#endif
