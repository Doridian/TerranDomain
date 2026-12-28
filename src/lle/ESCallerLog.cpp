#include "ESCallerLog.h"
#include "../common/Spend.h"

ESCallerLog::ESCallerLog(const UString &name, bool reportsByItself, U32 interval)
{
    mName = name;
    mReportsByItself = reportsByItself;
    mCallsSinceReport = 0;
    mInterval = interval == 0 ? 1 : interval;
}

ESCallerLog::~ESCallerLog()
{
}

void ESCallerLog::RecordCaller(const UString &caller)
{
    if (mCallers.find(caller) == mCallers.end())
        mCallers[caller] = 1;
    else
        mCallers[caller] = mCallers[caller] + 1;
    if (mReportsByItself) {
        mCallsSinceReport++;
        if (mCallsSinceReport == mInterval) {
            Report();
            mCallsSinceReport = 0;
        }
    }
}

// The lines it wrote are missing from the original's release build: what it
// sorts and adds up goes nowhere.
void ESCallerLog::Report()
{
    std::map<U32, UString> byCalls;
    std::map<UString, U32>::iterator caller;
    std::map<U32, UString>::iterator line;
    float calls = 0.0f;

    SPEND(3, mCallers.size());
    for (caller = mCallers.begin(); caller != mCallers.end(); ++caller) {
        byCalls[caller->second] = caller->first;
        calls += caller->second;
    }
    for (line = byCalls.begin(); line != byCalls.end(); ++line)
        ;
}
