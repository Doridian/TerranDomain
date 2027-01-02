// EEPhysics: the thread that plays the game's ticks (docs/SIMULATION.md), and its
// random numbers. "Empire Earth\Physics Thread\EEPhysics.cpp".
#ifndef EE_EEPHYSICS_H
#define EE_EEPHYSICS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEComplexUnit.h"
#include "RTSPhysics.h"

#include <map>
#include <vector>

class EEMLoadOrSaveGame;
class TSCriticalSection;
class UWideString;

// What the thread is told, beside RTSPhysics'. The names are ours.
enum {
    kPhysicsToggleDayNight = 0x502,
    kPhysicsSnapToDaylight = 0x503,
    kPhysicsEndCinematic = 0x508,
    kPhysicsClear = 0x509,
    kPhysicsAutoSave = 0x50a,
    kPhysicsLoadOrSave = 0x50b,
    kPhysicsUnknown50c = 0x50c
};

class EEPhysics : public RTSPhysics {
public:
    EEPhysics(RTSGraphics *graphics, TMTimer *timer);
    virtual S32 FUN_0054664b(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00546b16(NEMessage *message);
    virtual S32 FUN_0054744b(U32 major, U32 minor, FSFile &file);
    virtual void FUN_005476c1();
    virtual ~EEPhysics();
    virtual void FUN_00546b0a();
    virtual void FUN_00546b26(U32 message, void *first, void *second);
    virtual void FUN_00546c3b();
    virtual void FUN_00546c63();
    virtual void FUN_00547446();
    virtual void FUN_00547736();

    void FUN_00545c3d();                            // drops the messages
    void FUN_00545cee();                            // plays all the ticks there are
    void FUN_0054650e();                            // clears all
    U32 FUN_00545ebf(bool isDumping, U32 parts);    // the world's checksum
    UWideString FUN_005462e4();                     // the speed and the time, as text
    void FUN_00546433(U32 &minutes, U32 &seconds, U32 time);    // of a time, or of the game's
    // 0 if a unit isn't about to become another, 1 if it is and 3 if it's the
    // new one; one more when the other is of another player
    S32 FUN_00546478(EEComplexUnit *unit);
#ifdef PORT
    S32 GetReplacing(EEComplexUnit *unit);          // (our name)
#endif
    void FUN_00546f57(EEMLoadOrSaveGame *message);  // loads or saves a game, in its own time
    void FUN_00545c8f();                            // the end of a tick: units that come, change and go
    void FUN_005470b0();                            // takes the next communications tick and its orders
    S32 FUN_00547676();                            // these three have the thread do it: save the game
    S32 FUN_0054768f();                            // end the cinematic
    S32 FUN_005476a8();                            // clear all
    void FUN_0054770c(EEComplexUnit *unit, EEComplexUnit *other);   // other takes a unit's place after the tick

    U32 GetTime() const { return mTime; }
    KEPT GetTickTime() const { return mTickTime; }     // (our name)
    KEPT GetUnknown88() const { return mUnknown88; }
    KEPT GetUnknown8c() const { return mUnknown8c; }
    KEPT GetUnknown94() const { return mUnknown94; }

    void FUN_00545d2a(bool isWon);                  // the game is over
#ifdef PORT
    void PlayTick();                                // the tick, for who gives the orders (port/Replay.h)
    void SaveOrLoad() { FUN_005478bb(); }
#endif

private:
    void FUN_00545b79();                            // saves the game by itself
    void FUN_00546f84(EEComplexUnit *unit, EEComplexUnit *other);   // tells who looks at the unit
    void FUN_00547025();                            // puts the new units in the places of the others
    void FUN_00547365();                            // tells the others the own losses
    void FUN_00547742();                            // the area effects
    void FUN_0054778a();                            // the time to choose a civilization
    void FUN_005478bb();                            // loads or saves
    void FUN_00547a03();                            // that the shift key isn't held any more
    U32 FUN_00547aad();                             // the units' ticks
    void FUN_00547b6b();                            // the time of day and the wind

public:
    std::vector<EEMLoadOrSaveGame *> mUnknown6c;    // 6c
    TSCriticalSection *mSaveGameLock;               // 7c the original's name, in a condition that ESVerify gets
    U32 mUnknown80;                                 // 80 how many ticks the server has granted
    float mField_84;                                // 84 time of the vote
    float mUnknown88;                               // 88 how many ticks a second of the game has
    float mUnknown8c;                               // 8c how much time a tick is, for what moves
    float mUnknown90;                               // 90 what the time of day hasn't yet
    float mUnknown94;                               // 94 of the game, in ms
    float mTickTime;                                // 98 and of a tick
    float mUnknown9c;                               // 9c since the last area effects, in ms
    float mUnknowna0;                               // a0 since the last look at the shift key, in ms
    U32 mTickMilliseconds;                          // a4 as 98
    S32 mUnknowna8;                                 // a8 when the last tick began
    S32 mUnknownac;                                 // ac and the one before
    S32 mUnknownb0;                                 // b0 a random number each tick
    U32 mUnknownb4;                                 // b4 how many ticks were played
    U32 mTicksLeft;                                 // b8 (the name is ours) of those that are granted
    U32 mUnknownbc;                                 // bc the time between ticks, added up for a second
    U32 mUnknownc0;                                 // c0 of how many
    U32 mUnknownc4;                                 // c4 the same of the time in them
    U32 mUnknownc8;                                 // c8
    U32 mUnknowncc;                                 // cc since the game was saved by itself
    U32 mTime;                                      // d0 of the game, in ms
    void *mUnknownd4;                               // d4
    volatile U32 mUnknownd8;                        // d8 how long a tick took on average
    volatile U32 mUnknowndc;                        // dc and how long it was to the next
    bool mUnknowne0;                                // e0 the time of day goes on
    bool mUnknowne1;                                // e1 the civilization's button is to blink
    bool mUnknowne2;                                // e2
    bool mUnknowne3;                                // e3 the player may choose a civilization
    bool mUnknowne4;                                // e4 he has been told once,
    bool mUnknowne5;                                // e5 and twice, that the time runs out
    bool mUnknowne6;                                // e6 the game is over
    bool mUnknowne7;                                // e7
#ifdef PORT
    bool mConqueste8;                               // The Art of Conquest's (saved only so far)
#endif
    U32 FUN_00473b85() const { return mUnknowne8.size(); }

    std::vector<EEReplacedUnit> mUnknowne8;   // e8 units, and what takes their places
};

ASSERT_SIZE(EEPhysics, 0xf8);

#endif
