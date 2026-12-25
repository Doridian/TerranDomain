// EEPPlayerEventList: what has happened to a player lately, and where, for its
// messages and the key that goes there.
#ifndef EE_EEPPLAYEREVENTLIST_H
#define EE_EEPPLAYEREVENTLIST_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <deque>

#include "EEPPlayerEvent.h"

class EEPlayer;
class EESoundObject;
class SESMInstanceNode;

class EEPPlayerEventList {
public:
    EEPPlayerEventList();
    virtual ~EEPPlayerEventList();

    EEPPlayerEvent *FUN_0055ed51(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind, EEPlayer *player,
                                 float time, S32 value);    // puts a new one first
    // adds an event, which is news if there's none like it nearby or it's said to be
    void FUN_0055edd2(const U2DPoint<S32> &where, const U2DPoint<S32> &from, S32 kind, EEPlayer *player, S32 value,
                      bool isNew);
    void FUN_0055eda6(const U2DPoint<S32> &where, S32 kind, EEPlayer *player, S32 value, bool isNew);  // from nowhere
    void FUN_0055ef00(EEPlayer *player);                    // drops the oldest beyond 15
    void FUN_0055ef60(EEPlayer *player);                    // empties it
    void FUN_0055efae(EEPlayer *player);                    // the player sees where they were from
    EEPPlayerEvent *FUN_0055eff2();                         // the next to go to, or NULL
    S32 FUN_0055f047(U32 major, U32 minor, FSFile &file);   // loads it
    void FUN_0055f0ce();                                    // loads its sounds
    void FUN_0055f14c(EEPlayer *player, EEPPlayerEvent *event);         // tells the player
    void FUN_0055f255(EEPPlayerEvent *event);               // shows it on the small map
    void FUN_0055f2a2(EEPPlayerEvent *event);               // shows its text
    void FUN_0055f2eb(std::deque<EEPPlayerEvent *>::iterator where, EEPlayer *player, bool);    // drops one
    void FUN_0055f342(EEPlayer *player);                    // and doesn't any more
    S32 FUN_0055f396(EEPlayer *player, U32 major, U32 minor);           // after loading everything
    S32 FUN_0055f42e(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_0055f495(EEPlayer *player);                    // shows none on the small map
    void FUN_0055f4b6();                                    // unloads its sounds
    void FUN_0055f4f7(EEPlayer *player, float time);        // a tick
    void FUN_0055f58d();                                    // lets go of the playing sound
    void FUN_0055f5b1(SESMInstanceNode *sound);             // and takes another

    std::deque<EEPPlayerEvent *> mEvents;       // 4  the last first
    float mUnknown18;                           // 18 how long the small map shows the last yet
    EEPPlayerEvent *mUnknown1c;                 // 1c the last
    SESMInstanceNode *mUnknown20;               // 20 the sound that's playing
    EESoundObject *mUnknown24;                  // 24
    EESoundObject *mUnknown28;                  // 28
    EESoundObject *mUnknown2c;                  // 2c
    EESoundObject *mUnknown30;                  // 30
    EESoundObject *mUnknown34;                  // 34
    U32 mUnknown38;                             // 38 the next to go to
};

ASSERT_SIZE(EEPPlayerEventList, 0x3c);

#endif
