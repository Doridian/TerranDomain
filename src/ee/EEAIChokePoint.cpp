#include "EEAIChokePoint.h"

EEAIChokePoint::EEAIChokePoint()
{
    mNumber = 0;
    mContinent = 0;
    mID = 0;
}

EEAIChokePoint::~EEAIChokePoint()
{
}

void EEAIChokePoint::FUN_00420522(const std::vector<U32> &owners)
{
    mUnknown68.insert(mUnknown68.end(), owners.begin(), owners.end());
}
