// EECPPlayerInteractionManager: what a computer player says to a person. Each of
// its messages has ten variants, strings with the numbers after its own.
#ifndef EE_EECPPLAYERINTERACTIONMANAGER_H
#define EE_EECPPLAYERINTERACTIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <map>
#include <vector>

class EEComputerPlayer;
class UWideString;

class EECPPlayerInteractionManager {
public:
    // (our name) when it has said a message the last time
    struct Said {
        Said() { FUN_00484dcd(); }
        Said(const Said &other);
        Said &operator=(const Said &other);

        void FUN_00484dcd();            // clears it
        void FUN_00484dea(const Said &other);

        S32 mUnknown0;
        U32 mUntil;                     // 4    it isn't said again before then (our name)
        U32 mPlayer;                    // 8    to whom (our name)
        S32 mUnknownc;
        S32 mUnknown10;
        S32 mUnknown14;
        S32 mUnknown18;
        S32 mUnknown1c;
        S32 mUnknown20;
    };

    EECPPlayerInteractionManager(EEComputerPlayer *player);
    virtual ~EECPPlayerInteractionManager();

    // says one of its messages, but not the same one again before so many ms
    // are over (our names)
    bool FUN_00484eb3(S32 message, U32 pause);
    bool FUN_00484fd8(S32 message, U32 pause, UWideString &text);

    bool CanSay(const std::map<S32, Said>::iterator &said);     // whether it hasn't said it just now (our name)

    std::map<S32, Said> mSaid;          // 4    by the message (our name)
    std::vector<S32> mVariants;         // 10   the last one of each kind of message (our name)
    EEComputerPlayer *mPlayer;          // 20
    U32 mUnknown24;                     // 24   its player's mUnknownca0
    bool mUnknown28;                    // 28
};

ASSERT_SIZE(EECPPlayerInteractionManager, 0x2c);

#endif
