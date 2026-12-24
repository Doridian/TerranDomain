// ESProfile: how long parts of the program take, by name (from lle's
// exports). In the original's release build it measures nothing: only the
// history is left, and always empty.
#ifndef LLE_ESPROFILE_H
#define LLE_ESPROFILE_H

#include "../common/StaticAssert.h"
#include "UWideString.h"

#include <map>

#ifdef PORT
typedef long long S64;
#else
typedef __int64 S64;
#endif

// Only the shortest time is known by its start value; the names of the others
// are ours.
struct LLE_API ESProfileHistory {
    ESProfileHistory();

    void Clear();
    void ConvertMicrosecondsToMilliseconds();
    void ConvertMillisecondsToMicroseconds();

    UWideString mName;
    S64 mTime1;
    S64 mTime2;
    S64 mTime3;
    S64 mTime4;
    S64 mTime5;
    S64 mShortestTime;          // -1 until there is one
    S64 mTime6;
    S64 mCount1;                // these aren't converted
    S64 mCount2;
    S64 mCount3;
    bool mIsInMicroseconds;
};

class LLE_API ESProfile {
public:
    ESProfile(const UWideString &, bool = false, bool = false, S32 = 0) {}
    ESProfile(const char *, bool = false, bool = false, S32 = 0) {}
    ~ESProfile() {}

    void StartProfile() {}
    void EndProfile(bool = false) {}

    static void ClearAllRecords();
    // always true
    static bool GetProfileInformation(const UWideString &name, ESProfileHistory &history);
    static const std::map<UWideString, ESProfileHistory> &GetProfileHistory() { return sProfileHistory; }

private:
    static std::map<UWideString, ESProfileHistory> sProfileHistory;
};

ASSERT_SIZE(ESProfileHistory, 0x70);

#endif
