#include "ESProfile.h"

std::map<UWideString, ESProfileHistory> ESProfile::sProfileHistory;

ESProfileHistory::ESProfileHistory()
{
    Clear();
}

void ESProfileHistory::Clear()
{
    mShortestTime = -1;
    mTime1 = 0;
    mTime2 = 0;
    mTime3 = 0;
    mTime5 = 0;
    mTime6 = 0;
    mTime4 = 0;
    mCount1 = 0;
    mCount2 = 0;
    mCount3 = 0;
    mIsInMicroseconds = false;
}

void ESProfileHistory::ConvertMicrosecondsToMilliseconds()
{
    if (mShortestTime != -1)
        mShortestTime /= 1000;
    mTime1 /= 1000;
    mTime2 /= 1000;
    mTime3 /= 1000;
    mTime5 /= 1000;
    mTime6 /= 1000;
    mTime4 /= 1000;
    mIsInMicroseconds = false;
}

void ESProfileHistory::ConvertMillisecondsToMicroseconds()
{
    if (mShortestTime != -1)
        mShortestTime *= 1000;
    mTime1 *= 1000;
    mTime2 *= 1000;
    mTime3 *= 1000;
    mTime5 *= 1000;
    mTime6 *= 1000;
    mTime4 *= 1000;
    mIsInMicroseconds = true;
}

void ESProfile::ClearAllRecords()
{
    sProfileHistory.clear();
}

bool ESProfile::GetProfileInformation(const UWideString &name, ESProfileHistory &history)
{
    std::map<UWideString, ESProfileHistory>::iterator record = sProfileHistory.find(name);
    if (record != sProfileHistory.end())
        history = record->second;
    return true;
}
