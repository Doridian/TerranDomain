#include "EEFormation.h"

#include "EEFCircle.h"
#include "EEFLine.h"
#include "EEFWedge.h"
#include "EEGroup.h"

EEFormation *EEFormation::FUN_004d7cfc(EEFormationKind kind)
{
    EEFormation *formation = NULL;

    switch (kind) {
    case kFormationShortLine:
        formation = new EEFShortLine;
        break;
    case kFormationLongLine:
        formation = new EEFLongLine;
        break;
    case kFormationLooseLine:
        formation = new EEFLooseLine;
        break;
    case kFormationStaggeredLine:
        formation = new EEFStaggeredLine;
        break;
    case kFormationDeepWedge:
        formation = new EEFDeepWedge;
        break;
    case kFormationShallowWedge:
        formation = new EEFShallowWedge;
        break;
    case kFormationInwardCircle:
        formation = new EEFInwardCircle;
        break;
    case kFormationOutwardCircle:
        formation = new EEFOutwardCircle;
        break;
    }
    return formation;
}

void EEFormation::FUN_004d7e0b(EEGroup *group, std::vector<EEFormationSlot> &slots)
{
    std::vector<EEComplexUnit *> units;

    units.resize(group->FUN_0055d82a());
    for (S32 i = group->FUN_0055d82a() - 1; i >= 0; i--)
    {
        std::vector<EEComplexUnit *>::iterator unit = units.begin() + i;
        *unit = group->FUN_0055d81b(i);
    }
    FUN_004d7235(units, slots);
}
