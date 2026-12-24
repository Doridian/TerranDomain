// ESCallerLog: counts who calls something (from lle's exports).
#ifndef LLE_ESCALLERLOG_H
#define LLE_ESCALLERLOG_H

#include "../common/StaticAssert.h"
#include "UString.h"

#include <map>

class LLE_API ESCallerLog {
public:
    // reports by itself after each interval calls, if asked to
    ESCallerLog(const UString &name, bool reportsByItself, U32 interval);
    virtual ~ESCallerLog();

    void RecordCaller(const UString &caller);
    void Report();

private:
    std::map<UString, U32> mCallers;    // how often each has called
    UString mName;
    U32 mInterval;
    U32 mCallsSinceReport;
    bool mReportsByItself;
};

ASSERT_SIZE(ESCallerLog, 0x2c);

#endif
