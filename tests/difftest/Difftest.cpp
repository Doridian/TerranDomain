// Runs one test (Difftest.h):
//
//   difftest.exe MODULE TABLE list
//   difftest.exe MODULE TABLE run|run53|run24 ID [ADDRESS BYTES]
//
// MODULE is one of the game's DLLs, or its executable: that is copied to its
// own address, which the linker has left free for it (tools/difftest.py), and
// never started. Of its code only the static initialisers run, anew for each
// side, and what a test calls.
//
// run is with the FPU at 53 bits, then at 24. For the executable each has to be
// a process of its own: ours keeps its variables from the first to the second,
// the original's side doesn't.
//
// TABLE has the functions' addresses on both sides, which tools/difftest.py
// writes from config/ and the linker's map: the original's image base, then
// lines of original, ours (0: none), the mangled name, the plain one, between
// tabs. ADDRESS and BYTES change our code
// first, for the check that a test notices. Exits with 0 if both sides agree,
// 1 if they differ, 2 if it can't run, 4 if one crashed and 5 if it takes too
// long.
#include "Difftest.h"

#include <float.h>
#include <new.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The module has to be there before the constructors of our globals run: they
// may call what only the original has.
#pragma warning(disable: 4073)
#pragma init_seg(lib)

enum {
    kAgree = 0,
    kDiffer = 1,
    kCannotRun = 2,
    kCrashed = 4,
    kTooLong = 5,

    kMaximumCases = 200000,
    kTimeLimit = 20000,
    kFill = 0xcd,               // new memory
    kFreed = 0xdd,
    kGuard = 16,                // bytes behind a block, to see who writes there
    kMagic = 0x7d1ff7e5
};

struct Name {
    char *mOriginal;
    char *mOurs;
    char *mMangled;
    char *mPlain;
};

static Name *sNames;
static U32 sNameCount;
static TestEntry *sEntries;
static char *sModule;           // where it is
static U32 sModuleOffset;       // where it's loaded, from its image base
static bool sIsProgram;         // it's the executable, not a DLL
static const char *sWhat = "starting";
static Test *sRunning;
System gSystem;

static void Fail(const char *what, const char *which)
{
    printf("difftest: %s: %s\n", what, which);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), kCannotRun);
}

// Called instead of a function of ours that nobody has written yet (tools/difftest.py).
extern "C" void MissingFunction(const char *name)
{
    Fail("nobody has written this yet, and where the original's is isn't known", name);
}

TestEntry::TestEntry(const char *name, void (*run)(Test &)) : mName(name), mRun(run), mNext(sEntries)
{
    sEntries = this;
}

// --- the heap: both modules' operators new and delete

struct Block {
    U32 mMagic;
    Block *mSelf;
    U32 mSize;
    U32 mGuard;                 // what the bytes behind it are, not the same for every block
};

static S32 sLiveBlocks;
static S32 sLiveBytes;
static U32 sNews;
static U32 sNewBytes;
static U32 sOverruns;

static void *__cdecl New(size_t size)
{
    if (gSystem.mFailingNew != 0 && --gSystem.mFailingNew == 0)
        return 0;
    Block *block = (Block *)malloc(sizeof(Block) + size + kGuard);
    block->mMagic = kMagic;
    block->mSelf = block;
    block->mSize = size;
    block->mGuard = sNews % 100 + 1;
    memset(block + 1, kFill, size);
    memset((char *)(block + 1) + size, block->mGuard, kGuard);
    InterlockedIncrement(&sLiveBlocks);
    sLiveBytes += size;
    sNews++;
    sNewBytes += size;
    return block + 1;
}

static void __cdecl Delete(void *memory)
{
    Block *block = (Block *)memory - 1;
    if (memory == 0)
        return;
    if (block->mMagic != kMagic || block->mSelf != block) {
        free(memory);           // from before the operators were replaced
        return;
    }
    unsigned char *guard = (unsigned char *)memory + block->mSize;
    for (int i = 0; i < kGuard; i++) {
        if (guard[i] != block->mGuard) {
            sOverruns++;
            break;
        }
    }
    InterlockedDecrement(&sLiveBlocks);
    sLiveBytes -= block->mSize;
    block->mMagic = 0;
    memset(memory, kFreed, block->mSize);
    free(block);
}

// --- the system

static DWORD __stdcall GetTime() { return gSystem.mTime; }
static DWORD __stdcall GetSystemVersion() { return gSystem.mVersion; }
static UINT __stdcall BeginPeriod(UINT period) { gSystem.mPeriods += period; return 0; }
static UINT __stdcall EndPeriod(UINT period) { gSystem.mPeriods -= period; return 0; }

static BOOL __stdcall GetCounter(LARGE_INTEGER *counter)
{
    counter->QuadPart = gSystem.mCounter;
    return gSystem.mFrequency != 0;
}

static BOOL __stdcall GetFrequency(LARGE_INTEGER *frequency)
{
    if (gSystem.mFrequency == 0)
        return FALSE;           // and the variable is as it was
    frequency->QuadPart = gSystem.mFrequency;
    return TRUE;
}

static DWORD __stdcall Wait(DWORD count, const HANDLE *handles, BOOL all, DWORD milliseconds)
{
    if (gSystem.mWait != 0)
        return gSystem.mWait(count, handles, all, milliseconds);
    return WaitForMultipleObjectsEx(count, handles, all, milliseconds, FALSE);
}

static struct Hook {
    const char *mName;
    void *mFunction;
} sHooks[] = {
    { "??2@YAPAXI@Z", (void *)New },
    { "??3@YAXPAX@Z", (void *)Delete },
    { "timeGetTime", (void *)GetTime },
    { "timeBeginPeriod", (void *)BeginPeriod },
    { "timeEndPeriod", (void *)EndPeriod },
    { "WaitForMultipleObjects", (void *)Wait },
    { "GetVersion", (void *)GetSystemVersion },
    { "QueryPerformanceCounter", (void *)GetCounter },
    { "QueryPerformanceFrequency", (void *)GetFrequency },
};

static IMAGE_NT_HEADERS *Headers(char *base)
{
    return (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
}

// headers: at base, if it's a module that the system has loaded
static void ReplaceImports(char *base, const IMAGE_NT_HEADERS *headers)
{
    IMAGE_IMPORT_DESCRIPTOR *library = (IMAGE_IMPORT_DESCRIPTOR *)(
        base + headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; library->Name != 0; library++) {
        U32 *name = (U32 *)(base + (U32)library->OriginalFirstThunk);
        U32 *slot = (U32 *)(base + (U32)library->FirstThunk);
        for (; *name != 0; name++, slot++) {
            if (*name & 0x80000000)
                continue;
            const char *text = (const char *)((IMAGE_IMPORT_BY_NAME *)(base + *name))->Name;
            for (int i = 0; i < sizeof(sHooks) / sizeof(*sHooks); i++) {
                if (strcmp(text, sHooks[i].mName) == 0) {
                    DWORD old;
                    VirtualProtect(slot, 4, PAGE_READWRITE, &old);
                    *slot = (U32)sHooks[i].mFunction;
                }
            }
        }
    }
}

static void ReplaceImports(char *module)
{
    ReplaceImports(module, Headers(module));
}

// --- the executable

// its place (tools/difftest.py): from the second page on, all of it
extern "C" char gOriginalEnd[];

typedef void (__cdecl *Initialiser)();

static char *sVariables;                // its .data
static char *sVariablesAtStart;         // as the file has it
static U32 sVariablesSize;

static char *ReadFile(const char *path, U32 *size)
{
    FILE *file = fopen(path, "rb");
    if (file == 0)
        Fail("can't read", path);
    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *data = (char *)malloc(*size + 1);
    fread(data, 1, *size, file);
    data[*size] = '\0';
    fclose(file);
    return data;
}

static void LoadImports(char *base, const IMAGE_NT_HEADERS *headers)
{
    IMAGE_IMPORT_DESCRIPTOR *library = (IMAGE_IMPORT_DESCRIPTOR *)(
        base + headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; library->Name != 0; library++) {
        HMODULE from = LoadLibrary(base + library->Name);
        if (from == 0)
            Fail("can't load", base + library->Name);
        U32 *name = (U32 *)(base + (U32)library->OriginalFirstThunk);
        U32 *slot = (U32 *)(base + (U32)library->FirstThunk);
        for (; *name != 0; name++, slot++) {
            bool isNumber = (*name & 0x80000000) != 0;
            const char *text = isNumber ? (const char *)(*name & 0xffff)
                                        : (const char *)((IMAGE_IMPORT_BY_NAME *)(base + *name))->Name;
            *slot = (U32)GetProcAddress(from, text);
            if (*slot == 0)
                Fail("an import is missing", isNumber ? base + library->Name : text);
        }
    }
}

// Its sections as the system would load them. Ours are behind them, and the
// first page is our header.
static void LoadProgram(const char *path)
{
    U32 size;
    char *file = ReadFile(path, &size);
    IMAGE_NT_HEADERS *headers = Headers(file);
    char *base = (char *)headers->OptionalHeader.ImageBase;
    if (base != (char *)GetModuleHandle(0)
        || base + headers->OptionalHeader.SizeOfImage != gOriginalEnd)
        Fail("there is no room for it", path);
    IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(headers);
    for (int i = 0; i < headers->FileHeader.NumberOfSections; i++, section++) {
        char *to = base + section->VirtualAddress;
        U32 count = section->SizeOfRawData;
        if (count > section->Misc.VirtualSize)
            count = section->Misc.VirtualSize;
        memcpy(to, file + section->PointerToRawData, count);
        if (strcmp((const char *)section->Name, ".data") == 0) {
            sVariables = to;
            sVariablesSize = section->Misc.VirtualSize;
            sVariablesAtStart = (char *)malloc(sVariablesSize);
            memcpy(sVariablesAtStart, to, sVariablesSize);
        }
    }
    if (sVariables == 0)
        Fail("no .data", path);
    LoadImports(base, headers);
    ReplaceImports(base, headers);
    ReplaceImports((char *)GetModuleHandle("Low-Level Engine.dll"));
    sModule = base;
    sIsProgram = true;
}

// Its variables as they are when WinMain starts. What they held is lost, not freed.
static void StartVariables()
{
    memcpy(sVariables, sVariablesAtStart, sVariablesSize);
    Initialiser *end = (Initialiser *)Original("__xc_z");
    for (Initialiser *at = (Initialiser *)Original("__xc_a"); at < end; at++) {
        if (*at != 0)
            (*at)();
    }
}

// --- the table

// Tests look names up in every case, so they are found by hash: each of a function's two names has
// a link, twice the function's index and one more for the plain name
const U32 kBuckets = 0x4000;
static U32 sFirstLinks[kBuckets];       // links are counted from 1
static U32 *sNextLinks;

static U32 Bucket(const char *name)
{
    U32 hash = 0;
    for (; *name != '\0'; name++)
        hash = hash * 33 + (unsigned char)*name;
    return (hash ^ hash >> 15) % kBuckets;
}

static void AddLink(U32 link, const char *name)
{
    U32 &first = sFirstLinks[Bucket(name)];
    sNextLinks[link] = first;
    first = link + 1;
}

static void ReadTable(const char *path)
{
    U32 size;
    char *text = ReadFile(path, &size);
    U32 lines = 0;
    char *c;
    for (c = text; *c != '\0'; c++)
        lines += *c == '\n';
    sNames = (Name *)malloc(lines * sizeof(Name));
    sNextLinks = (U32 *)malloc(lines * 2 * sizeof(U32));
    // the first line is the image base
    sModuleOffset = (U32)sModule - strtoul(strtok(text, "\n"), 0, 16);
    for (c = strtok(0, "\t"); c != 0 && sNameCount < lines; c = strtok(0, "\t")) {
        Name &name = sNames[sNameCount++];
        name.mOriginal = (char *)strtoul(c, 0, 16);
        name.mOurs = (char *)strtoul(strtok(0, "\t"), 0, 16);
        name.mMangled = strtok(0, "\t");
        name.mPlain = strtok(0, "\n");
        if (name.mOriginal != 0)
            name.mOriginal += sModuleOffset;
        AddLink((sNameCount - 1) * 2, name.mMangled);
        AddLink((sNameCount - 1) * 2 + 1, name.mPlain);
    }
}

void *Test::Address(const char *name) const
{
    char *result = 0;
    for (U32 link = sFirstLinks[Bucket(name)]; link != 0; link = sNextLinks[link - 1]) {
        const Name &found = sNames[(link - 1) / 2];
        if (strcmp((link - 1) % 2 != 0 ? found.mPlain : found.mMangled, name) != 0)
            continue;
        char *address = mIsOriginal ? found.mOriginal : found.mOurs;
        if (address == 0)
            continue;
        if (result != 0 && result != address)
            Fail("several have the name, the mangled one is needed", name);
        result = address;
    }
    if (result == 0)
        Fail(mIsOriginal ? "the original has no" : "we have no", name);
    return result;
}

// --- the tests

U32 Test::Random()
{
    // xorshift: nothing of the generators under test
    mSeed ^= mSeed << 13;
    mSeed ^= mSeed >> 17;
    mSeed ^= mSeed << 5;
    return mSeed;
}

S32 Test::Random(S32 low, S32 high)
{
    U32 count = (U32)(high - low) + 1;
    return count == 0 ? (S32)Random() : low + (S32)(Random() % count);
}

float Test::RandomFloat()
{
    static const U32 kSpecial[] = {
        0x00000000, 0x80000000, 0x3f800000, 0xbf800000, 0x3f7fffff, 0x3f800001, 0xbf7fffff, 0xbf800001,
        0x00000001, 0x80000001, 0x007fffff, 0x00800000, 0x7f7fffff, 0xff7fffff, 0x7f800000, 0xff800000,
        0x7fc00000, 0xffc00000, 0x40490fdb, 0xc0490fdb, 0x3fc90fdb, 0xbfc90fdb, 0x3f000000, 0xbf000000,
    };
    U32 bits = OneIn(4) ? kSpecial[Random(0, sizeof(kSpecial) / sizeof(*kSpecial) - 1)] : Random();
    if ((bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0)
        bits |= 0x400000;       // a signalling NaN changes when it's passed on
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

float Test::RandomFloat(float low, float high)
{
    return (float)(low + (double)Random() / 4294967295.0 * ((double)high - low));
}

void Test::RandomText(char *text, S32 maximumLength, const char *characters)
{
    S32 length = Random(0, maximumLength);
    S32 count = characters != 0 ? strlen(characters) : 0;
    for (S32 i = 0; i < length; i++)
        text[i] = count > 0 ? characters[Random(0, count - 1)] : (char)Random(1, 255);
    text[length] = '\0';
}

void Test::Put(const void *data, U32 size)
{
    if (mSize + size > mRoom) {
        mRoom = (mSize + size) * 2;
        mData = (char *)realloc(mData, mRoom);
    }
    memcpy(mData + mSize, data, size);
    mSize += size;
}

void Test::Put(const char *text)
{
    if (text == 0)
        Put((S32)-1);
    else
        Put(text, strlen(text) + 1);
}

struct FPU {
    U32 mControl;
    U32 mStatus;
    U32 mTags;
    U32 mRest[4];
};

static U32 sPrecision;          // the test's

bool Test::Case(U32 count)
{
    // what the last one did to the heap and the FPU: its precision, and
    // whether something is left on its stack
    FPU fpu;
    __asm fnstenv fpu
    __asm fldcw word ptr fpu.mControl
    if (mCase > 0) {
        Put((fpu.mControl & 0xffff) << 16 | (fpu.mTags & 0xffff));
        Put(sLiveBlocks);
        Put(sLiveBytes);
        Put(sNews);
        Put(sNewBytes);
        Put(sOverruns);
    }
    __asm fninit
    _controlfp(sPrecision, _MCW_PC);
    if (mCase >= count || mCase >= kMaximumCases)
        return false;
    mCases[mCase++] = mSize;
    mSeed = mCase * 0x9e3779b9;
    if (mSeed == 0)
        mSeed = 1;
    Random();
    Random();
    return true;
}

static void EmptyIt(const char *directory)
{
    char path[MAX_PATH];
    WIN32_FIND_DATA found;
    sprintf(path, "%s*.*", directory);
    HANDLE search = FindFirstFile(path, &found);
    if (search == INVALID_HANDLE_VALUE)
        return;
    do {
        if (strcmp(found.cFileName, ".") == 0 || strcmp(found.cFileName, "..") == 0)
            continue;
        sprintf(path, "%s%s", directory, found.cFileName);
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            strcat(path, "\\");
            EmptyIt(path);
            RemoveDirectory(path);
        } else {
            DeleteFile(path);
        }
    } while (FindNextFile(search, &found));
    FindClose(search);
}

const char *Test::EmptyDirectory()
{
    static char sDirectory[MAX_PATH];
    char temporary[MAX_PATH];
    GetTempPath(sizeof(temporary), temporary);
    sprintf(sDirectory, "%sdifftest-%x", temporary, GetCurrentProcessId());
    CreateDirectory(sDirectory, 0);
    strcat(sDirectory, "\\");
    EmptyIt(sDirectory);
    return sDirectory;
}

class Runner {
public:
    static void Run(Test &t, const TestEntry &entry, bool isOriginal);
    static void *OriginalAddress(const char *name)
    {
        Test t;
        t.mIsOriginal = true;
        return t.Address(name);
    }
    static bool Compare(const Test &original, const Test &ours, const char *precision);
};

void Runner::Run(Test &t, const TestEntry &entry, bool isOriginal)
{
    t.mName = entry.mName;
    t.mIsOriginal = isOriginal;
    t.mCase = 0;
    t.mSeed = 1;
    t.mSize = 0;
    t.mRoom = 1 << 20;
    t.mData = (char *)malloc(t.mRoom);
    t.mCases = (U32 *)malloc(kMaximumCases * sizeof(U32));
    sWhat = "the original's static initialisers";
    if (sIsProgram)
        StartVariables();
    sLiveBlocks = 0;
    sLiveBytes = 0;
    sNews = 0;
    sNewBytes = 0;
    sOverruns = 0;
    memset(&gSystem, 0, sizeof(gSystem));
    sWhat = isOriginal ? "the original's side" : "our side";
    sRunning = &t;
    _controlfp(sPrecision, _MCW_PC);
    entry.mRun(t);
    if (t.mCase == 0)
        Fail("no cases", entry.mName);
}

bool Runner::Compare(const Test &original, const Test &ours, const char *precision)
{
    U32 size = original.mSize < ours.mSize ? original.mSize : ours.mSize;
    U32 at = 0;
    while (at < size && original.mData[at] == ours.mData[at])
        at++;
    if (at == original.mSize && at == ours.mSize)
        return true;
    U32 which = 0;
    while (which < original.mCase && original.mCases[which] <= at)
        which++;
    U32 first = which > 0 ? original.mCases[which - 1] : 0;
    printf("%s: case %lu differs %lu bytes into it, with %s\n", original.mName, which, at - first, precision);
    for (int side = 0; side < 2; side++) {
        const Test &t = side == 0 ? original : ours;
        printf("  %s:", side == 0 ? "original" : "ours    ");
        for (U32 i = at & ~3; i < (at & ~3) + 32 && i < t.mSize; i++)
            printf(i % 4 == 0 ? " %02x" : "%02x", (unsigned char)t.mData[i]);
        printf("\n");
    }
    return false;
}

static LONG __stdcall ReportCrash(EXCEPTION_POINTERS *what)
{
    U32 at = what->ContextRecord->Eip;
    printf("%s: %s crashed in case %lu: %08lx at %08lx\n", sEntries != 0 ? sEntries->mName : "", sWhat,
           sRunning != 0 ? sRunning->GetCase() : 0, what->ExceptionRecord->ExceptionCode,
           sRunning != 0 && at >= (U32)sModule ? at - sModuleOffset : at);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), kCrashed);
    return EXCEPTION_EXECUTE_HANDLER;
}

static DWORD __stdcall Watch(void *thread)
{
    // the test's own time, as others may be using the machine; one that only waits gets longer
    U32 start = GetTickCount();
    FILETIME created, exited, kernel, user;
    do {
        // not Sleep: a test may have put its own function in the place of that
        WaitForSingleObject((HANDLE)thread, 100);
    } while (GetTickCount() - start < kTimeLimit * 10
             && (!GetThreadTimes((HANDLE)thread, &created, &exited, &kernel, &user)
                 || (user.dwLowDateTime / 10000 + kernel.dwLowDateTime / 10000 < kTimeLimit
                     && user.dwHighDateTime == 0 && kernel.dwHighDateTime == 0)));
    CONTEXT context;
    context.ContextFlags = CONTEXT_CONTROL;
    SuspendThread((HANDLE)thread);
    GetThreadContext((HANDLE)thread, &context);
    printf("%s takes too long, in case %lu. It's at %08lx", sWhat, sRunning != 0 ? sRunning->GetCase() : 0, context.Eip);
    // from the return addresses in its frames
    U32 *frame = (U32 *)context.Ebp;
    for (int i = 0; i < 12 && !IsBadReadPtr(frame, 8) && frame[0] > (U32)frame; i++) {
        printf(" < %08lx", frame[1]);
        frame = (U32 *)frame[0];
    }
    printf("\n");
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), kTooLong);
    return 0;
}

static void Patch(char *address, const char *bytes)
{
    U32 count = strlen(bytes) / 2;
    DWORD old;
    VirtualProtect(address, count, PAGE_EXECUTE_READWRITE, &old);
    for (U32 i = 0; i < count; i++) {
        unsigned value;
        sscanf(bytes + i * 2, "%2x", &value);
        address[i] = (char)value;
    }
}

void *Original(const char *name)
{
    return Runner::OriginalAddress(name);
}

static struct Loader {
    Loader();
} sLoader;

Loader::Loader()
{
    if (__argc < 4)
        Fail("usage", "difftest.exe MODULE TABLE list|run|run53|run24 ...");
    char **argv = __argv;
    DWORD id;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(ReportCrash);
    HANDLE self;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &self, 0, FALSE, DUPLICATE_SAME_ACCESS);
    CreateThread(0, 0, Watch, self, 0, &id);
    const char *path = argv[1];
    if (stricmp(path + strlen(path) - 4, ".exe") == 0) {
        LoadProgram(path);
    } else {
        sModule = (char *)LoadLibraryEx(path, 0, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (sModule == 0)
            Fail("can't load", path);
        ReplaceImports(sModule);
    }
    ReplaceImports((char *)GetModuleHandle(0));
    ReadTable(argv[2]);
}

int main(int argc, char **argv)
{
    // where tools/difftest.py wants the tests' files: Wine gives TMP itself, so it can't come from outside
    char temporary[MAX_PATH];
    if (GetEnvironmentVariable("TD_TEMP", temporary, sizeof(temporary)) != 0)
        SetEnvironmentVariable("TMP", temporary);
    static const struct {
        U32 mFlag;
        const char *mName;
    } kPrecisions[] = { { _PC_53, "53 bits" }, { _PC_24, "24 bits" } };
    TestEntry *entry;
    if (strcmp(argv[3], "list") == 0) {
        for (entry = sEntries; entry != 0; entry = entry->mNext)
            printf("%s\n", entry->mName);
        return 0;
    }
    for (entry = sEntries; entry != 0 && (argc < 5 || strcmp(entry->mName, argv[4]) != 0); entry = entry->mNext)
        ;
    if (entry == 0)
        Fail("no such test", argc < 5 ? "" : argv[4]);
    sEntries = entry;
    SetUp();
    if (argc > 6)
        Patch((char *)strtoul(argv[5], 0, 16), argv[6]);

    int result = kAgree;
    U32 cases = 0;
    for (int i = 0; i < sizeof(kPrecisions) / sizeof(*kPrecisions); i++) {
        if (argv[3][3] != '\0' && strncmp(argv[3] + 3, kPrecisions[i].mName, 2) != 0)
            continue;
        Test original;
        Test ours;
        sPrecision = kPrecisions[i].mFlag;
        Runner::Run(original, *entry, true);
        Runner::Run(ours, *entry, false);
        if (!Runner::Compare(original, ours, kPrecisions[i].mName))
            result = kDiffer;
        cases += original.GetCase();
    }
    printf("%lu cases\n", cases);
    fflush(stdout);
    // without the destructors of either module
    TerminateProcess(GetCurrentProcess(), result);
    return 0;
}
