// The tester of equivalents (docs/DECOMPILING.md, "Testing equivalents"): calls
// a function of the original module and ours with the same inputs, and compares
// what they leave behind. A test is written once and runs twice, for the
// original's side and for ours; what it Puts has to be the same, bit for bit.
//
//     DIFFTEST(ArcCos, "UMArcCos")                     // its name in config/
//     {
//         FloatResult (*arcCos)(float);
//         t.Function(arcCos);
//         while (t.Case(10000)) {
//             float cosine = t.RandomFloat();
//             t.Put(cosine);
//             t.PutFloat(arcCos(cosine));
//         }
//     }
//
// The same tests run in the native build, against what the original Put here
// (docs/DECOMPILING.md, "The same tests natively"). So no test may depend on
// the order in which a call's arguments are worked out, on a pointer's size or
// on what is in memory that nobody has set.
#ifndef DIFFTEST_DIFFTEST_H
#define DIFFTEST_DIFFTEST_H

// the containers before the tests make everything public: their members' names
// say what's private
#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <vector>

#include <string.h>
#include <windows.h>

#include "../../src/common/Types.h"

// What a function that returns a float is declared with. VC6's leaves it in the
// FPU's register, unrounded, and there the two sides have to agree in that; the
// port's returns KEPT.
typedef double FloatResult;

// The first parameter of a function of ours that stands in for a member
// function: VC6's gets `this` in ecx, as __fastcall does, and that has edx, too.
#ifdef PORT
#define OF_THIS(parameter) parameter
#else
#define OF_THIS(parameter) parameter, int
#endif

// The code of a member function that isn't virtual
template <class F>
void *MemberAddress(F function)
{
    void *address;
    memcpy(&address, &function, sizeof(address));
    return address;
}

// The bytes of a class's fields from one to another, which has to be the last one or be followed by nothing
// that pads it: natively pointers are larger and the class ends elsewhere
#define BYTES_TO(object, first, last) ((U32)((char *)(&(object)->last + 1) - (char *)&(object)->first))

// A virtual function's place in a table that a test makes: VC6's, and natively
// what the function's own pointer has.
#ifdef PORT
template <class F>
U32 PlaceOf(F function) { return (U32)(((UPTR)MemberAddress(function) - 1) / sizeof(void *)); }
#define SLOT(place, function) PlaceOf(function)
#else
#define SLOT(place, function) (place)
#endif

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
    // Any bits at all, often a special one. A case that gets a NaN or an infinity isn't compared
    // natively: VC6 takes a NaN for less than any number, as nobody else does
    float RandomFloat();
    float RandomFloat(float low, float high);
    // up to that long, of the characters given (or of any but 0)
    void RandomText(char *text, S32 maximumLength, const char *characters = 0);

    // What has to be the same. Bytes: nothing with pointers in it, and floats
    // by PutFloats, as not every NaN is the same natively.
    void Put(const void *data, U32 size);
    void PutFloats(const void *data, U32 size);
    // what a function with FloatResult returned
    void PutFloat(double value);
#ifndef PORT
    void Put(S32 value) { PutNumber(value); }
    void Put(U32 value) { PutNumber(value); }
#endif
    void Put(int value) { PutNumber(value); }
    void Put(unsigned value) { PutNumber(value); }
    void Put(bool value) { PutNumber(value); }
    void Put(float value);
    void Put(double value);
    void Put(const char *text);
#ifdef PORT
    void Put(unsigned long value) { Put((U32)value); }      // sizes and distances
    void Put(long value) { Put((S32)value); }
#endif
    // only here, not natively: what depends on VC6 or on 32 bits
    void PutOwn(const void *data, U32 size);
    void PutOwn(U32 value) { PutOwn(&value, sizeof(value)); }
    // Whether to leave this case out: natively, for what is chance there
    // (memory nobody has set) or can't happen (a new that fails).
    bool IsNotForPort();

    // an empty directory, the same for both sides: its path ends with a backslash
    const char *EmptyDirectory();

private:
    friend class Runner;

    template <class F>
    static void Bind(F &function, void *address)
    {
#ifdef PORT
        // a member function's has what to add to `this` behind it
        memset(&function, 0, sizeof(function));
        memcpy(&function, &address, sizeof(address));
#else
        union {
            F mFunction;
            void *mAddress;
        } both;
        typedef char IsPlainPointer[sizeof(F) == sizeof(void *) ? 1 : -1];
        both.mAddress = address;
        function = both.mFunction;
#endif
    }
    void LeaveOut();
    void PutNumber(U32 value);
    void Keep(const void *data, U32 size);
    // for the native build
    void Record(U32 kind, const void *data, U32 size);
    bool NextCase(U32 count);
    void Start(const char *name, bool isOriginal, U32 mostCases);

    const char *mName;
    bool mIsOriginal;
    U32 mCase;
    U32 mSeed;
    char *mData;
    U32 mSize;
    U32 mRoom;
    U32 *mCases;                // where each case begins in mData
    char *mRecord;              // each Put, with its kind before it (Shared.cpp)
    U32 mRecordSize;
    U32 mRecordRoom;
    U32 *mRecordCases;
    bool mIsLeftOut;            // this case is, from the record
};

// What a record's file begins with. After it, where each case begins, and the record.
struct RecordHeader {
    U32 mHash[2];
    U32 mCases;
    U32 mSize;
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

// How wide a text is, instead of the system's fonts: something for each
// character. All fonts are kFontHeight high.
enum { kFontHeight = 15 };
S32 MeasureText(const char *text, S32 length);

// The module's part (tests/<module>/): called once before the tests, for what
// our side has to get from the original.
void SetUp();
void *Original(const char *name);       // an address on the original's side

#endif
