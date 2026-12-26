// EEAEMoraleFromMilitaryHeroes: a hero encourages by how good a leader he is.
#ifndef EE_EEAEMORALEFROMMILITARYHEROES_H
#define EE_EEAEMORALEFROMMILITARYHEROES_H

#include "EEAEMorale.h"

class EEAEMoraleFromMilitaryHeroes : public EEAEMorale {
public:
    EEAEMoraleFromMilitaryHeroes(EEAreaEffectTemplate *areaEffect);
    virtual S32 FUN_006640b3();
};

ASSERT_SIZE(EEAEMoraleFromMilitaryHeroes, 0x1c);

#endif
