#include "EEAIPathArea.h"

#include <algorithm>

EEAIPathArea::EEAIPathArea()
{
    mUnitID = -1;
    mContinent = 0;
    mID = 0;
    mKind = 0;
    mShipArea = 0;
    mLandArea = 0;
}

void EEAIPathArea::FUN_0042e3e6(U16 sector)
{
    if (!std::binary_search(mSectors.begin(), mSectors.end(), sector)) {
        mSectors.push_back(sector);
        std::sort(mSectors.begin(), mSectors.end());
    }
}
