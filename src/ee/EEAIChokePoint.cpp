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

void EEAIChokePoint::FUN_00420522(const std::vector<S32> &owners)
{
    mUnknown68.insert(mUnknown68.begin(), owners.begin(), owners.end());
}
