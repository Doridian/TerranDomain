// EEUnitAreaEffectList: the area effects that a unit has or stands in.
#ifndef EE_EEUNITAREAEFFECTLIST_H
#define EE_EEUNITAREAEFFECTLIST_H

#include "../common/StaticAssert.h"
#include "EEAreaEffect.h"
#include "UReferenceContainer.h"


class EEComplexUnit;

class EEUnitAreaEffectList : public UReferenceContainer<EEAreaEffect *> {
public:
    void FUN_00664def(EEAreaEffect *effect);                                      // adds one
    void FUN_00664f3d(const GE2DPoint &location, float height);                   // moves them along
    void FUN_00664edb();                                                          // tells them the unit is gone
    void FUN_00664f22();
    void FUN_00664ea1(S32 kind, S32 &before, S32 &value, EEComplexUnit *unit);    // applies those of a kind
};

ASSERT_SIZE(EEUnitAreaEffectList, 0x14);

#endif
