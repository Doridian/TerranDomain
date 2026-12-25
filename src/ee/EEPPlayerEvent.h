// EEPPlayerEvent: something that happened to a player, and where. Its name is
// from RTTI, its members' are ours.
#ifndef EE_EEPPLAYEREVENT_H
#define EE_EEPPLAYEREVENT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEPlayer;
class FSFile;

class EEPPlayerEvent {
public:
    EEPPlayerEvent(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind, float time, S32 value);
    virtual ~EEPPlayerEvent();
    virtual S32 FUN_0055e9ee(U32 major, U32 minor, FSFile &file);       // loads it
    virtual S32 FUN_00628e89(U32 major, U32 minor);                     // after loading everything
    virtual S32 FUN_0055eb4f(U32 major, U32 minor, FSFile &file);       // saves it

    static float FUN_0055e9c5(S32 kind);                    // how long one of a kind lasts, in ms

    void FUN_0055e8e1();
    void FUN_0055e904(EEPlayer *player);                    // the player doesn't see where it's from any more
    void FUN_0055e9de(EEPlayer *player);
    void FUN_0055ea8b(EEPlayer *player);                    // and does
    void FUN_0055ec02(EEPlayer *player, float time);        // a tick

    const U2DPoint<S32> &GetWhere() const { return mWhere; }

    U2DPoint<S32> mWhere;                       // 4
    U2DPoint<S32> mFrom;                        // c  an attacker's tile
    S32 mKind;                                  // 14 1, an attack
    float mTime;                                // 18 until it's old
    S32 mValue;                                 // 1c with kind 2 a string's number
    bool mIsSeen;                               // 20 the player sees mFrom
};

ASSERT_SIZE(EEPPlayerEvent, 0x24);

#endif
