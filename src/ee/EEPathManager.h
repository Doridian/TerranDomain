// EEPathManager: the searches for ways, a few steps of them each tick.
// docs/PATHFINDING.md. It isn't decompiled yet: this is only what groups need of it.
#ifndef EE_EEPATHMANAGER_H
#define EE_EEPATHMANAGER_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

#include <map>
#include <vector>


class EEAutoPathRequest;
class EEComplexUnit;
struct Passable_0061e60c;

class EEPathManager {
public:
    // searches the graph alone: the result has a reference for the caller
    EEAutoPathRequest *FUN_004a15e7(U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                    const Passable_0061e60c &passable, bool isUrgent, S32, S32, S32);
    void FUN_004a0f98(EEAutoPathRequest *request);              // gives up the ways a group's search is for
    void FUN_004a35aa(EEComplexUnit *unit, bool);
    bool FUN_004a14ce(EEComplexUnit *unit);                     // whether a way of the unit's is searched for
    bool FUN_004a151c(EEComplexUnit *unit);                     // whether none waits
    void FUN_004a1015(EEComplexUnit *unit);                     // gives up a unit's
    void FUN_004a351e(EEAutoPathRequest *request);              // gives up a search
    bool FUN_004a156e(EEComplexUnit *unit, U2DPoint<S32> &to);  // false with where to, if a way of the unit's waits
    void FUN_005e7c26(const std::pair<U32, U2DPoint<S32> > &destination) { mUnknownac.push_back(destination); }

    unsigned char mUnknown0[0xac];
    std::vector<std::pair<U32, U2DPoint<S32> > > mUnknownac;    // ac  units' ids and where to, of a saved game
    unsigned char mUnknownbc[0xc];
    S32 mUnknownc8;                                             // c8
};

extern EEPathManager DAT_00917d00;

#endif
