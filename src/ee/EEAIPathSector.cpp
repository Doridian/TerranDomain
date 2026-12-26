#include "EEAIPathSector.h"

#include "EEAIContinentManager.h"
#include "EEAIPathSubSector.h"

#include <algorithm>

EEAIPathSector::EEAIPathSector()
{
    mNumber = 0;
}

EEAIPathSector::~EEAIPathSector()
{
    FUN_0042e696();
}

void EEAIPathSector::FUN_0042e564(EEAIContinent *continent)
{
    std::vector<EEAIContinent *>::iterator found = std::find(mContinents.begin(), mContinents.end(), continent);
    if (found == mContinents.end())
        mContinents.push_back(continent);
}

void EEAIPathSector::FUN_0042e5c1(U16 area)
{
    if (!std::binary_search(mAreas.begin(), mAreas.end(), area)) {
        mAreas.push_back(area);
        std::sort(mAreas.begin(), mAreas.end());
    }
}

EEAIPathArea *EEAIPathSector::FUN_0042e63f(const U2DPoint<S32> &tile)
{
    EEAIPathArea *result = NULL;
    for (S32 i = mAreas.size() - 1; i >= 0; i--) {
        EEAIPathArea *&at = DAT_00917bc8.mAreas[mAreas[i]];
        EEAIPathArea *area = at;
        if (at != NULL && area->FUN_0040dd2e(tile)) {
            result = area;
            break;
        }
    }
    return result;
}

void EEAIPathSector::FUN_0042e696()
{
    std::map<U16, EEAIPathSubSector *>::iterator at;
    for (at = mSubSectors.begin(); at != mSubSectors.end(); ++at)
        delete (*at).second;
    mSubSectors.clear();
}

void EEAIPathSector::FUN_0042e6d8(U16 area)
{
    std::vector<U16>::iterator found = std::lower_bound(mAreas.begin(), mAreas.end(), area);
    if (found != mAreas.end() && *found == area)
        mAreas.erase(found);
}
