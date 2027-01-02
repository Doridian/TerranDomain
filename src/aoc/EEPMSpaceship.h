// EEPMSpaceship: how ships in space move: as those at sea, but at their own height, and without waves.
#ifndef AOC_EEPMSPACESHIP_H
#define AOC_EEPMSPACESHIP_H

#include "../ee/EEPMNaval.h"

class EEPMSpaceship : public EEPMNaval {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);                 // aoc:0055dd66
    virtual void FUN_0054c45c(EEComplexUnit *unit) {}
    virtual void FUN_0054da82(EEComplexUnit *unit);                 // aoc:0055e047
    virtual void FUN_005480a2(EEComplexUnit *unit, float pitch, float newPitch, float &velocity, float &result)
    {
        EEPhysicsModel::FUN_005480a2(unit, pitch, newPitch, velocity, result);
    }
    virtual void FUN_0054ddff(EEComplexUnit *unit) {}               // it has exploded
    virtual void FUN_0054d136(EEComplexUnit *unit);                 // aoc:0055ee8a
    virtual void FUN_0054de35(EEComplexUnit *unit);                 // aoc:0055ef1a
    virtual void FUN_0054e0f1(EEComplexUnit *unit);                 // aoc:0055f0fe
    virtual bool FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw);    // aoc:0055f21d

private:
    void Advance(EEComplexUnit *unit, float velocity, float yaw);   // along its way, as far as it may (our name)
};

class EEUnit;

// (our name) A hit makes a ship in space rock while it moves: aoc:006369b9
void RockShip(EEUnit *unit);

#endif
