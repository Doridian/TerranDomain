// EEHumanPlayer: a player that a person plays, here or elsewhere.
#ifndef EE_EEHUMANPLAYER_H
#define EE_EEHUMANPLAYER_H

#include "../common/StaticAssert.h"
#include "../lle/UWideString.h"
#include "EEPlayer.h"

class EEHumanPlayer : public EEPlayer {
public:
    EEHumanPlayer();
    EEHumanPlayer(const UWideString &name, U32 number);
    virtual ~EEHumanPlayer() {}
    virtual S32 FUN_0055fc01(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0055fd9b(U32 major, U32 minor);
    virtual S32 FUN_0055fdc0(U32 major, U32 minor, FSFile &file);
    virtual bool Slot74() { return true; }
    virtual UWideString &FUN_004a0243() { return mUnknownb4c; }
    virtual void FUN_004a024a(const UWideString &text) { mUnknownb4c = text; }

    UWideString mUnknownb4c;                    // b4c
};

ASSERT_SIZE(EEHumanPlayer, 0xb60);

#endif
