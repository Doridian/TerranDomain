// EEPMHovercraft: how hovercraft move: as what goes on land.
#ifndef EE_EEPMHOVERCRAFT_H
#define EE_EEPMHOVERCRAFT_H

#include "EEPMLand.h"

class EEPMHovercraft : public EEPMLand {
public:
    virtual void FUN_005498c4(EEComplexUnit *unit) { EEPMLand::FUN_005498c4(unit); }
};

#endif
