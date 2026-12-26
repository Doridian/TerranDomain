#include "UnitsInArea.h"

#include <algorithm>

template <>
S32 RTSRegion<EEComplexUnit *>::FUN_004a670a() const
{
    return mUnits.size();
}

template <>
EEComplexUnit *&RTSRegion<EEComplexUnit *>::FUN_00492969(S32 index)
{
    return mUnits[index];
}
