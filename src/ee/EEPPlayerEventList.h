// EEPPlayerEventList: what has happened to a player lately, and where, for its
// messages and the key that goes there.
#ifndef EE_EEPPLAYEREVENTLIST_H
#define EE_EEPPLAYEREVENTLIST_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <deque>

class EEPPlayerEvent;
class EEPlayer;
class EESoundObject;

class EEPPlayerEventList {
public:
    EEPPlayerEventList();
    virtual ~EEPPlayerEventList();

    // adds an event: with -1 and false it finds out by itself whether it is news
    void FUN_0055eda6(const U2DPoint<S32> &where, S32 kind, EEPlayer *player, S32 value, bool isNew);
    void FUN_0055edd2(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind, EEPlayer *player, S32 value,
                      bool isNew);
    void FUN_0055eda6(const U2DPoint<S32> &where, S32 kind, EEPlayer *player, S32 value, bool isNew);  // from nowhere
    void FUN_0055ef60(EEPlayer *player);                    // empties it
    void FUN_0055f0ce();                                    // loads its sounds

    std::deque<EEPPlayerEvent *> mEvents;       // 4
    float mUnknown18;                           // 18
    EEPPlayerEvent *mUnknown1c;                 // 1c  the last
    U32 mUnknown20;                             // 20
    EESoundObject *mUnknown24;                  // 24
    EESoundObject *mUnknown28;                  // 28
    EESoundObject *mUnknown2c;                  // 2c
    EESoundObject *mUnknown30;                  // 30
    EESoundObject *mUnknown34;                  // 34
    U32 mUnknown38;                             // 38
};

ASSERT_SIZE(EEPPlayerEventList, 0x3c);

#endif
