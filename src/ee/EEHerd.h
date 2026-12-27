// EEHerd: animals of a kind that stay together, with the part of the map they
// stay in: they wander, have young, hunt others or fly away together.
// docs/GAMECODE.md.
#ifndef EE_EEHERD_H
#define EE_EEHERD_H

#include "../lle/U2DRectangle.h"
#include "EEAIArea.h"

#include <map>
#include <vector>

class EEAnimal;
class EEAutoPathRequest;
class EEComplexUnit;
class EEGraphicObject;
class EEPlayer;
class EEUnit;
class EEUnitGoal;

const U32 kNoAnimal = 1000;

// what a herd does, its mState (our names)
enum {
    kHerdWanders = 0,
    kHerdStalks = 2,                    // goes to where its prey is
    kHerdHunts = 3,                     // attacks it
    kHerdUnknown4 = 4,                  // nothing
    kHerdFollowsShips = 7,              // birds that sit down around a unit on the water
    kHerdCirclesShips = 9,              // these fly around it
    kHerdLeaves = 10,                   // on its way off the map
    kHerdIsGone = 11
};

class EEHerd : public EEAIArea {
public:
    EEHerd(EEPlayer *player, S32 animal, U16 number);
    EEHerd();
    virtual ~EEHerd();
    virtual void FUN_00411242(const std::vector<U2DPoint<S32> > &tiles);
    virtual U2DPoint<S32> FUN_004115b4();                       // any tile in its hull: EETown's is the same code

    static bool FUN_0049e237(EEUnit *unit);                     // whether a unit is one that lives in herds
    bool FUN_0049c882(EEComplexUnit *unit);                     // adds one
    void FUN_0049ca4a(EEComplexUnit *unit);                     // one is attacked: it hits back or flees
    void FUN_0049dee8(EEComplexUnit *unit, bool all);           // it hits back, or all of them do
    void FUN_0049e158(U32 time);                                // a tick
    S32 FUN_0049e277(U32 major, U32 minor, FSFile &file);       // loads it
    S32 FUN_0049e6df(U32 major, U32 minor);                     // after loading everything
    S32 FUN_0049ebf2(U32 major, U32 minor, FSFile &file);       // saves it
    bool FUN_0049e57f(EEComplexUnit *unit);                     // one leaves it: whether it was in it
    bool FUN_0049efdb(EEComplexUnit *unit);                     // whether one is near enough to join
    bool FUN_004a00b0(EEComplexUnit *unit);                     // whether it has it

private:
    void FUN_0049cb32(EEUnit *target, const std::vector<EEComplexUnit *> &units);     // these attack the target
    bool FUN_0049cbb1(EEComplexUnit *unit, const U2DPoint<S32> &tile);          // whether one can stand there
    bool FUN_0049cc37();                                        // birds sit down around a unit on the water
    bool FUN_0049cfbb(const U2DPoint<S32> &tile, U32 distance); // all go around a tile
    bool FUN_0049d216();                                        // finds a unit on the water to fly around
    void FUN_0049d31b();                                        // clears it
    void FUN_0049d43e();                                        // chooses a leader
    void FUN_0049d5f7(EEComplexUnit *unit, U32 time);           // one goes somewhere else, its young with it
    EEComplexUnit *FUN_0049da90();                              // whose young the next is, or NULL
    void FUN_0049ddb9(std::vector<EEComplexUnit *> &units);     // adds those that grow
    void FUN_0049de02(U16 continent, std::vector<EEComplexUnit *> &units);      // adds groups of fishing boats
    U2DPoint<S32> FUN_0049de43();                               // any tile of mRange
    bool FUN_0049de9d(EEComplexUnit *unit, EEUnitGoal *goal, bool isLast, S32 state);   // an order; false if it can't
    void FUN_0049df8a(EEComplexUnit *unit);                     // a young one grows
    bool FUN_0049e022();                                        // finds prey, and goes there
    void FUN_0049e4e4();                                        // lets all go
    void FUN_0049e542(U32 unitID);                              // forgets a unit's graphic
    bool FUN_0049eb14(U32 time);                                // one is born
    void FUN_0049eea6(S32 count, bool isShuffled);              // some may go at once
    void FUN_0049ef73(EEGraphicObject *graphic, U32 unitID);    // a unit's graphic
    void FUN_0049f0c3(EEComplexUnit *prey);                     // surrounds it
    // a tick in each of the states: the time to the next
    U32 FUN_0049f333(U32 time);
    U32 FUN_0049f405(U32 time);
    U32 FUN_0049f4f3(U32 time);
    U32 FUN_0049f4fb(U32 time);
    U32 FUN_0049f5ef(U32 time);
    U32 FUN_0049f83d(U32 time);
    U32 FUN_0049fc11(U32 time);

public:
    std::map<U32, EEGraphicObject *> mGraphics;                 // 68  by the units' ids (our name)
    std::vector<EEComplexUnit *> mUnits;                        // 74
    U2DRectangle<S32> mRange;                                   // 84  where they wander (our name)
    U2DPoint<S32> mUnknown94;                                   // 94  only saved
    U2DPoint<S32> mTargetTile;                                  // 9c  mTarget's when they set out (our name)
    EEAnimal *mUnknowna4;                                       // a4  their row of dbanimals; its index while loading
    EEAutoPathRequest *mPathRequest;                            // a8  never set (our name)
    EEPlayer *mPlayer;                                          // ac  its number while loading
    EEComplexUnit *mLeader;                                     // b0  these two their ids (our names)
    EEComplexUnit *mTarget;                                     // b4
    float mUnknownb8;                                           // b8  only saved
    U32 mAnimal;                                                // bc  kNoAnimal for none
    U32 mAreaID;                                                // c0  where they go instead of mRange, if there is one (our name)
    U32 mUnknownc4;                                             // c4  kHerdWanders and so on
    U32 mUnknownc8;                                             // c8  only saved
    // times of the game
    U32 mNextBirth;                                             // cc  (our names)
    U32 mNextHunt;                                              // d0
    U32 mUnknownd4;                                             // d4  the next tick
    U32 mUnknownd8;                                             // d8  only saved
    U32 mLandingEnd;                                            // dc  of kHerdFollowsShips, or when the next may be (our names)
    U32 mCirclingEnd;                                           // e0  the same of kHerdCirclesShips
    U32 mUnknowne4;                                             // e4  only saved
    S32 mReach;                                                 // e8  squared: how far one that joins may be (our names)
    U32 mYoungCount;                                            // ec
    S32 mMostUnits;                                             // f0
    U16 mContinent;                                             // f4  where the last one that joined was
    U16 mUnknownf6;                                             // f6  its number
    bool mHasYoung;                                             // f8  whether they breed
    bool mUnknownf9;                                            // f9  whether they move about

    static const UString DAT_008cf750;            // the names of what it saves
};

ASSERT_SIZE(EEHerd, 0xfc);

#endif
