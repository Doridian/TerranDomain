#include "EEAIFOPAvailablePersonnelGatherer.h"

#include "EEComplexUnit.h"
#include "EEUnitClass.h"

void EEAIFOPAvailablePersonnelGatherer::FUN_0042d155(const std::pair<U32, EEComplexUnit *> &unit)
{
    std::map<U32, Units>::iterator at = mUnits.find(unit.first);

    if (at != mUnits.end()) {
        at->second.mCount++;
    } else {
        Units units;

        units.mCount = 1;
        units.mClass = unit.second->mClass;
        mUnits.insert(std::make_pair(unit.first, units));
    }
}

U32 EEAIFOPAvailablePersonnelGatherer::FUN_0042d1a8(U32 unitClass)
{
    U32 result = 0;
    std::map<U32, Units>::iterator at = mUnits.find(unitClass);

    if (at != mUnits.end()) {
        result = at->first;
        at->second.mCount--;
        if (at->second.mCount <= 0)
            mUnits.erase(at);
    }
    return result;
}

U32 EEAIFOPAvailablePersonnelGatherer::FUN_0042d1ed(S32 classType)
{
    std::map<U32, Units>::iterator at;
    U32 result = 0;

    for (at = mUnits.begin(); at != mUnits.end(); ++at)
        if (at->second.mClass != NULL && at->second.mClass->mClassType == classType) {
            result = at->first;
            at->second.mCount--;
            if (at->second.mCount <= 0)
                mUnits.erase(at);
            break;
        }
    return result;
}

U32 EEAIFOPAvailablePersonnelGatherer::FUN_0042d24d(S32 family)
{
    std::map<U32, Units>::iterator at;
    U32 result = 0;

    for (at = mUnits.begin(); at != mUnits.end(); ++at)
        if (at->second.mClass != NULL && at->second.mClass->mField_224 == family) {
            result = at->first;
            at->second.mCount--;
            if (at->second.mCount <= 0)
                mUnits.erase(at);
            break;
        }
    return result;
}
