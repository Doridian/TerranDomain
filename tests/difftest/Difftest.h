// The tester of equivalents (docs/DECOMPILING.md, "Testing equivalents"): calls
// a function of the original module and ours with the same inputs, and compares
// what they leave behind. A test is written once and runs twice, for the
// original's side and for ours; what it Puts has to be the same, bit for bit.
//
//     DIFFTEST(ArcCos, "UMArcCos")                     // its name in config/
//     {
//         double (*arcCos)(float);                     // double: see Put
//         t.Function(arcCos);
//         while (t.Case(10000)) {
//             float cosine = t.RandomFloat();
//             t.Put(cosine);
//             t.Put(arcCos(cosine));
//         }
//     }
#ifndef DIFFTEST_DIFFTEST_H
#define DIFFTEST_DIFFTEST_H

// the containers before the tests make everything public: their members' names
// say what's private
#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <vector>

#include <windows.h>

#include "../../src/common/Types.h"

class Test {
public:
    // The address of a function (or variable) on this side: by its name in
    // config/, or by its mangled one where that says too little. The first: of
    // the function under test. A pointer to a member function is fine if its
    // class has no more than one base; the arguments' types aren't checked.
    template <class F>
    void Function(F &function) { Bind(function, Address(mName)); }
    template <class F>
    void Find(const char *name, F &function) { Bind(function, Address(name)); }
    void *Address(const char *name) const;

    // the next case, until there have been that many. Each is run with what the
    // earlier ones left behind
    bool Case(U32 count);
    U32 GetCase() const { return mCase; }
    bool IsOriginal() const { return mIsOriginal; }

    // the same numbers on both sides
    U32 Random();
    S32 Random(S32 low, S32 high);      // both included
    bool OneIn(S32 count) { return Random(1, count) == 1; }
    float RandomFloat();                // any bits at all, often a special one
    float RandomFloat(float low, float high);
    // up to that long, of the characters given (or of any but 0)
    void RandomText(char *text, S32 maximumLength, const char *characters = 0);

    // What has to be the same. A function's float is a double's worth in the
    // FPU's register when it returns: declare it as returning double.
    void Put(const void *data, U32 size);
    void Put(S32 value) { Put(&value, sizeof(value)); }
    void Put(U32 value) { Put(&value, sizeof(value)); }
    void Put(int value) { Put(&value, sizeof(value)); }
    void Put(unsigned value) { Put(&value, sizeof(value)); }
    void Put(bool value) { S32 number = value; Put(&number, sizeof(number)); }
    void Put(float value) { Put(&value, sizeof(value)); }
    void Put(double value) { Put(&value, sizeof(value)); }
    void Put(const char *text);

    // an empty directory, the same for both sides: its path ends with a backslash
    const char *EmptyDirectory();

private:
    friend class Runner;

    template <class F>
    static void Bind(F &function, void *address)
    {
        union {
            F mFunction;
            void *mAddress;
        } both;
        typedef char IsPlainPointer[sizeof(F) == sizeof(void *) ? 1 : -1];
        both.mAddress = address;
        function = both.mFunction;
    }

    const char *mName;
    bool mIsOriginal;
    U32 mCase;
    U32 mSeed;
    char *mData;
    U32 mSize;
    U32 mRoom;
    U32 *mCases;                // where each case begins in mData
};

struct TestEntry {
    TestEntry(const char *name, void (*run)(Test &));

    const char *mName;
    void (*mRun)(Test &);
    TestEntry *mNext;
};

#define DIFFTEST(id, name) \
    static void Test##id(Test &t); \
    static TestEntry sEntry##id(name, Test##id); \
    static void Test##id(Test &t)

// What the system tells both modules, instead of the truth.
struct System {
    U32 mTime;                  // timeGetTime's
    __int64 mCounter;           // QueryPerformanceCounter's
    __int64 mFrequency;         // 0: there is no counter
    U32 mVersion;               // GetVersion's
    U32 mPeriods;               // the sum of timeBeginPeriod's less timeEndPeriod's
    // instead of WaitForMultipleObjects, when it's set
    DWORD (*mWait)(DWORD count, const HANDLE *handles, BOOL all, DWORD milliseconds);
    U32 mFailingNew;            // which of the next calls of new gets nothing; 0: none
};
extern System gSystem;

// The module's part (tests/<module>/): called once before the tests, for what
// our side has to get from the original.
void SetUp();
void *Original(const char *name);       // an address on the original's side

#endif
