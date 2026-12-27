#include "UnitsInArea.h"

#include <algorithm>

// Two instances of the templates 006038ce and 00603883 (UnitFunctions.h), for the units by their number
static std::vector<EEComplexUnit *>::iterator FUN_00411c1c(std::vector<EEComplexUnit *> &units, UnitIDLess less, UnitIDEqual equal)
{
    std::sort(units.begin(), units.end(), less);

    std::vector<EEComplexUnit *>::iterator end;
    end = std::unique(units.begin(), units.end(), equal);
    return end;
}

void FUN_00411bd1(std::vector<EEComplexUnit *> &units, UnitIDLess less, UnitIDEqual equal)
{
    std::vector<EEComplexUnit *>::iterator end = FUN_00411c1c(units, less, equal);
    units.erase(end, units.end());
}
