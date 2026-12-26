// EEUUUnitFunctor: something to do with each unit. Its name is from RTTI.
#ifndef EE_EEUUUNITFUNCTOR_H
#define EE_EEUUUNITFUNCTOR_H

#include "../common/Types.h"

class EEComplexUnit;
class EEPlayer;
class EEUnit;

class EEUUUnitFunctor {
public:
    virtual ~EEUUUnitFunctor() {}
    virtual void FUN_0055c02a(EEComplexUnit *unit) {}       // only for those that are complex
    virtual void Slot8(EEUnit *unit) {}                     // for each, before
};

// with those that a player has, and if withStored with those that aren't in the world, too
void FUN_00630944(EEPlayer *player, EEUUUnitFunctor *functor, bool withStored);
void FUN_00630913(EEUUUnitFunctor *functor);                // with those of all players

#endif
