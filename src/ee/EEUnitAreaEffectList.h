// EEUnitAreaEffectList: the area effects that a unit makes, or those it stands in.
#ifndef EE_EEUNITAREAEFFECTLIST_H
#define EE_EEUNITAREAEFFECTLIST_H

#include "../common/StaticAssert.h"
#include "EEAreaEffect.h"
#include "UReferenceContainer.h"

class EEComplexUnit;

class EEUnitAreaEffectList : public UReferenceContainer<EEAreaEffect *> {
public:
    void FUN_00664def(EEAreaEffect *effect);                                      // adds one
    void FUN_00664e0b(EEAreaEffect *effect);                                      // the same, if none like it is as strong
    void FUN_00664f3d(const GE2DPoint &location, float height);                   // moves them along: who makes them
    void FUN_00664edb();                                                          // keeps the strongest of each kind
    void FUN_00664f22();                                                          // the units around it have changed
    void FUN_00664ea1(S32 kind, S32 &before, S32 &value, EEComplexUnit *unit);    // changes a value of a kind
    void FUN_00664f83(EEComplexUnit *unit, float milliseconds);                   // a tick for who is in them
};

ASSERT_SIZE(EEUnitAreaEffectList, 0x14);

#endif
