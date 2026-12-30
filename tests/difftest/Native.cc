// Runs one of the tests (Difftest.h) in the native build, by clang, and compares
// what it Puts with what the original did under Wine (Difftest.cpp, WriteRecord).
//
//   difftest-MODULE TABLE list
//   difftest-MODULE TABLE run NAME [RECORD]
//
// TABLE has our functions by the names that the tests have for them, which
// tools/nativetest.py writes from this program's symbols: the name, a tab, and how
// far behind main it is. RECORD is the original's file. Says the count of cases
// and the record's hash. Exits with 0 if all is the same or there is no RECORD,
// 1 if it differs, 2 if it can't run, 4 if it crashed, 5 if it takes too long.
// first: they aren't meant for windows.h's min and max
#include <filesystem>
#include <string>
#include <unordered_map>

#include "Difftest.h"
#include "Record.h"
#include "../ee/Replace.h"

#include <mmsystem.h>
#include <signal.h>
#include <unistd.h>

#include "../../port/platform/Platform.h"

enum {
    kAgree = 0,
    kDiffer = 1,
    kCannotRun = 2,
    kCrashed = 4,
    kTooLong = 5,

    kMostCases = 200000,
    kTimeLimit = 60,            // seconds
    kFill = 0xcd,
    kFreed = 0xdd,
    kGuard = 16,
    kMostDifferences = 3        // that are printed
};

static std::unordered_map<std::string, char *> sAddresses;
static TestEntry *sEntries;
static Test *sRunning;
static const char *sReference;
System gSystem;

int main(int argc, char **argv);

static void Fail(const char *what, const char *which)
{
    printf("difftest: %s: %s\n", what, which);
    fflush(stdout);
    _exit(kCannotRun);
}

TestEntry::TestEntry(const char *name, void (*run)(Test &)) : mName(name), mRun(run), mNext(sEntries)
{
    sEntries = this;
}

// --- the heap: filled, so that what nobody sets is the same each time

struct Block {
    size_t mSize;
    size_t mGuard;
};

static bool sIsFilling;
static U32 sOverruns;

static void *New(size_t size)
{
    if (gSystem.mFailingNew != 0 && --gSystem.mFailingNew == 0)
        Fail("a new that fails", "only under Wine (IsNotForPort)");
    Block *block = (Block *)malloc(sizeof(Block) + size + kGuard);
    block->mSize = size;
    block->mGuard = size % 100 + 1;
    if (sIsFilling)
        memset((void *)(block + 1), kFill, size);
    memset((char *)(block + 1) + size, (int)block->mGuard, kGuard);
    return block + 1;
}

static void Delete(void *memory)
{
    if (memory == 0)
        return;
    Block *block = (Block *)memory - 1;
    const unsigned char *guard = (const unsigned char *)memory + block->mSize;
    for (int i = 0; i < kGuard; i++)
        if (guard[i] != block->mGuard) {
            sOverruns++;
            break;
        }
    if (sIsFilling)
        memset(memory, kFreed, block->mSize);
    free(block);
}

#if !__has_feature(address_sanitizer)           // which has its own, and looks closer
void *operator new(size_t size) { return New(size); }
void *operator new[](size_t size) { return New(size); }
void operator delete(void *memory) noexcept { Delete(memory); }
void operator delete[](void *memory) noexcept { Delete(memory); }
void operator delete(void *memory, size_t) noexcept { Delete(memory); }
void operator delete[](void *memory, size_t) noexcept { Delete(memory); }
#endif

// --- the system

static DWORD GetTime() { return gSystem.mTime; }
static DWORD GetSystemVersion() { return gSystem.mVersion; }
static MMRESULT BeginPeriod(UINT period) { gSystem.mPeriods += period; return 0; }
static MMRESULT EndPeriod(UINT period) { gSystem.mPeriods -= period; return 0; }

static BOOL GetCounter(LARGE_INTEGER *counter)
{
    counter->QuadPart = gSystem.mCounter;
    return gSystem.mFrequency != 0;
}

static BOOL GetFrequency(LARGE_INTEGER *frequency)
{
    if (gSystem.mFrequency == 0)
        return FALSE;
    frequency->QuadPart = gSystem.mFrequency;
    return TRUE;
}

// the fonts: the platform layer has none yet, so these have bodies here as long as it doesn't
static BOOL MeasureFont(HDC, TEXTMETRIC *metrics)
{
    memset(metrics, 0, sizeof(*metrics));
    metrics->tmHeight = kFontHeight;
    return TRUE;
}

static BOOL Measure(HDC, const char *text, int length, SIZE *size)
{
    size->cx = MeasureText(text, length);
    size->cy = kFontHeight;
    return TRUE;
}

#define NOT_THERE_YET __attribute__((weak, noinline))
NOT_THERE_YET HDC GetDC(HWND) { return (HDC)1; }
NOT_THERE_YET int ReleaseDC(HWND, HDC) { return 1; }
NOT_THERE_YET HGDIOBJ SelectObject(HDC, HGDIOBJ) { return (HGDIOBJ)1; }
NOT_THERE_YET BOOL DeleteObject(HGDIOBJ) { return TRUE; }
NOT_THERE_YET HFONT CreateFont(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR)
{
    return (HFONT)1;
}
NOT_THERE_YET BOOL GetTextMetrics(HDC context, TEXTMETRIC *metrics) { return MeasureFont(context, metrics); }
NOT_THERE_YET BOOL GetTextExtentPoint32(HDC context, LPCSTR text, int length, SIZE *size)
{
    return Measure(context, text, length, size);
}
extern "C" NOT_THERE_YET HRESULT CoCreateInstance(REFCLSID, IUnknown *, DWORD, REFIID, void **) { return -1; }

static void SetSystem()
{
    WriteJump((void *)GetTextMetrics, (void *)MeasureFont);
    WriteJump((void *)GetTextExtentPoint32, (void *)Measure);
    WriteJump((void *)timeGetTime, (void *)GetTime);
    WriteJump((void *)timeBeginPeriod, (void *)BeginPeriod);
    WriteJump((void *)timeEndPeriod, (void *)EndPeriod);
    WriteJump((void *)GetVersion, (void *)GetSystemVersion);
    WriteJump((void *)QueryPerformanceCounter, (void *)GetCounter);
    WriteJump((void *)QueryPerformanceFrequency, (void *)GetFrequency);
}

// WaitForMultipleObjects while a test has one of its own
void SetWait(DWORD (*wait)(DWORD count, const HANDLE *handles, BOOL all, DWORD milliseconds))
{
    WriteJump((void *)WaitForMultipleObjects, (void *)wait);
}

// --- the table

static void ReadTable(const char *path)
{
    std::string text;
    char part[65536];
    FILE *file = (fopen)(path, "rb");
    if (file == 0)
        Fail("can't read", path);
    for (size_t read; (read = fread(part, 1, sizeof(part), file)) != 0;)
        text.append(part, read);
    fclose(file);
    for (size_t at = 0; at < text.size();) {
        size_t tab = text.find('\t', at);
        size_t end = text.find('\n', at);
        sAddresses[text.substr(at, tab - at)] = (char *)&main + strtoll(text.c_str() + tab + 1, 0, 10);
        at = end + 1;
    }
}

void *Test::Address(const char *name) const
{
    std::unordered_map<std::string, char *>::const_iterator found = sAddresses.find(name);
    if (found == sAddresses.end())
        Fail("the native build hasn't, or has several of", name);
    return found->second;
}

// for a test that has the original's side make something
void *Original(const char *name)
{
    return sRunning->Address(name);
}

// --- the tests

bool Test::Case(U32 count)
{
    if (sOverruns != 0) {
        printf("%s: case %u wrote behind a block of memory\n", mName, mCase);
        sOverruns = 0;
    }
    return NextCase(count < kMostCases ? count : kMostCases);
}

bool Test::IsNotForPort()
{
    LeaveOut();
    return true;
}

static std::string gDirectory;

const char *Test::EmptyDirectory()
{
    std::error_code error;
    if (gDirectory.empty()) {
        gDirectory = std::filesystem::temp_directory_path().string() + "/difftest-" + std::to_string(getpid());
        PlatformUnmountAll();
        std::filesystem::create_directory(gDirectory, error);
        PlatformMount('C', gDirectory, true);
    }
    std::filesystem::remove_all(gDirectory + "/test", error);
    std::filesystem::create_directory(gDirectory + "/test", error);
    return "C:\\test\\";
}

class Runner {
public:
    static void Run(Test &t, const TestEntry &entry)
    {
        t.Start(entry.mName, false, kMostCases);
        sRunning = &t;
        sIsFilling = true;
        entry.mRun(t);
        sIsFilling = false;
        if (t.mCase == 0)
            Fail("no cases", entry.mName);
    }
    static bool Compare(const Test &t, bool isWhole);
    static void Print(const char *record, U32 at, U32 end);
    static U32 Next(const char *record, U32 at);
    static void PrintResult(const Test &t)
    {
        U32 hash[2];
        HashRecord(t.mRecord, t.mRecordSize, hash);
        printf("%u cases %08x%08x\n", t.mCase, hash[1], hash[0]);
    }
};

// where the Put after this one begins
U32 Runner::Next(const char *record, U32 at)
{
    U32 size;
    switch (record[at]) {
    case kRecordNumber:
    case kRecordFloat:
        return at + 5;
    case kRecordDouble:
        return at + 9;
    case kRecordLeftOut:
        return at + 1;
    }
    memcpy(&size, record + at + 1, 4);
    return at + 5 + size;
}

void Runner::Print(const char *record, U32 at, U32 end)
{
    for (int count = 0; count < 6 && at < end; count++, at = Next(record, at)) {
        U32 bits = 0;
        float value;
        double wide;
        if (record[at] != kRecordLeftOut)
            memcpy(&bits, record + at + 1, 4);
        memcpy(&value, &bits, 4);
        switch (record[at]) {
        case kRecordNumber:
            printf(" %d", (S32)bits);
            break;
        case kRecordFloat:
            printf(" %.9g(%08x)", value, bits);
            break;
        case kRecordDouble:
            memcpy(&wide, record + at + 1, 8);
            printf(" %.17g", wide);
            break;
        case kRecordLeftOut:
            printf(" left out");
            break;
        case kRecordText:
            printf(" \"%s\"", record + at + 5);
            break;
        default:
            printf(" [%u bytes]", bits);
        }
    }
    printf("\n");
}

// The first cases that differ, and how many do
bool Runner::Compare(const Test &t, bool isWhole)
{
    RecordHeader header;
    FILE *file = (fopen)(sReference, "rb");
    if (file == 0 || fread(&header, sizeof(header), 1, file) != 1)
        Fail("can't read", sReference);
    U32 *cases = (U32 *)malloc((header.mCases + 1) * sizeof(U32));
    char *record = (char *)malloc(header.mSize + 1);
    if (fread(cases, sizeof(U32), header.mCases, file) != header.mCases
        || fread(record, 1, header.mSize, file) != header.mSize)
        Fail("not whole", sReference);
    fclose(file);
    cases[header.mCases] = header.mSize;
    if (isWhole && header.mCases == t.mCase && header.mSize == t.mRecordSize
        && memcmp(record, t.mRecord, header.mSize) == 0)
        return true;
    if (isWhole && header.mCases != t.mCase)
        printf("%u cases, not %u\n", t.mCase, header.mCases);
    U32 differing = 0;
    for (U32 i = 0; i < header.mCases && i < t.mCase; i++) {
        U32 end = i + 1 < t.mCase ? t.mRecordCases[i + 1] : t.mRecordSize;
        U32 size = end - t.mRecordCases[i];
        if (i + 1 == t.mCase && !isWhole)
            break;
        if (size == cases[i + 1] - cases[i] && memcmp(record + cases[i], t.mRecord + t.mRecordCases[i], size) == 0)
            continue;
        if (++differing > kMostDifferences)
            continue;
        U32 at = cases[i];
        U32 ours = t.mRecordCases[i];
        U32 put = 0;
        while (at < cases[i + 1] && ours < end) {
            U32 next = Next(record, at);
            if (next - at > end - ours || memcmp(record + at, t.mRecord + ours, next - at) != 0)
                break;
            ours += next - at;
            at = next;
            put++;
        }
        printf("case %u differs in its Put %u", i + 1, put + 1);
        if (at < cases[i + 1] && ours < end && record[at] == t.mRecord[ours]
            && (record[at] == kRecordBytes || record[at] == kRecordFloats)) {
            U32 sizes[2];
            memcpy(&sizes[0], record + at + 1, 4);
            memcpy(&sizes[1], t.mRecord + ours + 1, 4);
            U32 byte = 0;
            while (byte < sizes[0] && byte < sizes[1] && record[at + 5 + byte] == t.mRecord[ours + 5 + byte])
                byte++;
            byte &= ~3;
            U32 bits[2] = { 0, 0 };
            float values[2];
            if (byte + 4 <= sizes[0])
                memcpy(&bits[0], record + at + 5 + byte, 4);
            if (byte + 4 <= sizes[1])
                memcpy(&bits[1], t.mRecord + ours + 5 + byte, 4);
            memcpy(values, bits, sizeof(values));
            printf(", %u bytes into it (of %u and %u): %08x (%.9g), and here %08x (%.9g)\n", byte, sizes[0], sizes[1],
                   bits[0], values[0], bits[1], values[1]);
            continue;
        }
        printf("\n  original:");
        Print(record, at, cases[i + 1]);
        printf("  here:    ");
        Print(t.mRecord, ours, end);
    }
    printf("%u of %u cases differ\n", differing, header.mCases);
    return false;
}

static void ReportCrash(int signal)
{
    ::signal(signal, SIG_DFL);
    printf("%s in case %u\n", signal == SIGALRM ? "takes too long" : strsignal(signal),
           sRunning != 0 ? sRunning->GetCase() : 0);
    if (sRunning != 0 && sReference != 0)
        Runner::Compare(*sRunning, false);
    fflush(stdout);
    _exit(signal == SIGALRM ? kTooLong : kCrashed);
}

int main(int argc, char **argv)
{
    TestEntry *entry;
    if (argc >= 3 && strcmp(argv[2], "list") == 0) {
        for (entry = sEntries; entry != 0; entry = entry->mNext)
            printf("%s\n", entry->mName);
        return 0;
    }
    if (argc < 4)
        Fail("usage", "TABLE list|run NAME [RECORD]");
    ReadTable(argv[1]);
    for (entry = sEntries; entry != 0 && strcmp(entry->mName, argv[3]) != 0; entry = entry->mNext)
        ;
    if (entry == 0)
        Fail("no such test", argv[3]);
    sReference = argc > 4 ? argv[4] : 0;
#if !__has_feature(address_sanitizer)
    signal(SIGSEGV, ReportCrash);
    signal(SIGBUS, ReportCrash);
    signal(SIGFPE, ReportCrash);
    signal(SIGABRT, ReportCrash);
    signal(SIGILL, ReportCrash);
#endif
    signal(SIGALRM, ReportCrash);
    alarm(kTimeLimit);
    SetSystem();

    Test t;
    Runner::Run(t, *entry);
    bool agrees = sReference == 0 || Runner::Compare(t, true);
    Runner::PrintResult(t);
    fflush(stdout);
    if (!gDirectory.empty()) {
        std::error_code error;
        std::filesystem::remove_all(gDirectory, error);
    }
    // the tests leave much behind on purpose
    _exit(agrees ? kAgree : kDiffer);
}
