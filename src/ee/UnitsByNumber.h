// Units put in order by their numbers, each once: the one place that does it for a
// vector of them is a template, and these are its parts.
#ifndef EE_UNITSBYNUMBER_H
#define EE_UNITSBYNUMBER_H

#include "EEComplexUnit.h"
#include "UnitsInArea.h"

#include <algorithm>
#include <vector>

// By their number, the last first (our name)
struct UnitIDMore {
    bool operator()(EEComplexUnit *a, EEComplexUnit *b) const
    {
        if (a->mUnitID > b->mUnitID)
            return true;
        return false;
    }
};

// FUN_00603883 once more; the names are of this instance
template <class T, class Less, class Equal>
typename std::vector<T>::iterator FUN_0063aad2(std::vector<T> &all, Less less, Equal equal)
{
    std::sort(all.begin(), all.end(), less);
    return std::unique(all.begin(), all.end(), equal);
}

template <class T, class Less, class Equal>
void FUN_0063964f(std::vector<T> &all, Less less, Equal equal)
{
    typename std::vector<T>::iterator end = FUN_0063aad2(all, less, equal);
    all.erase(end, all.end());
}

#endif
