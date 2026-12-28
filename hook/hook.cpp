// The hook DLL (docs/HOOK.md). Loaded into Empire Earth.exe before it runs,
// it points every function in tools/hook.py's tables at ours: the original's
// first five bytes become a jump. That goes for the modules that are there
// when it's loaded (the executable, Low-Level Engine.dll) and for each one
// loaded later, before any of its code runs.
//
// It reads some environment variables, which tools/run.py sets:
//   TD_HOOKS_OFF    functions left the original's, to bisect: words separated
//                   by commas or spaces, each a name, a module (lle), an address
//                   (lle:10001000), a range of them (lle:10001000-10002000, its
//                   end not in it) or *. With ! before it, a word keeps its
//                   functions ours, whatever the others say
//   TD_HOOK_CALLS   a file: how often each of ours was called, every 2 seconds
//   TD_HOOK_TRACE   a file: the probes on, and what they write
//   TD_REPLAY       the probes on, for the replay harness (hook/ee/replay.cpp has its others)
//   TD_HOOK_FILL    memory that isn't set, filled with a byte (hook/fill.cpp has its others)
//   TD_HOOK_LOG     the log (default hook.log in the working directory): what
//                   was done with each function
// Nothing here uses a C runtime: our functions have the game's own.

#include <windows.h>
#include "hook.h"

// --- build/hook/obj/new.obj, written by tools/hook.py ---

struct Hook {
    DWORD original;     // the function, from its module's base
    DWORD via;          // under five bytes: where the room for its jump is, else 0
    void *ours;
    const char *name;
};

struct Probe {
    DWORD site;         // a call (E8 rel32), or a vtable's slot, from its module's base
    DWORD callee;       // what it calls, or points at
    void *ours;
    const char *name;
    void **slot;        // what the same call goes by in our function around it, or NULL
};

struct Module {
    const char *name;
    const char *file;
    DWORD stamp;        // its PE header's, to refuse another build
    DWORD preferred;    // the base the addresses in config/ are for
    DWORD size;
    BYTE *shadow;       // stands for the module in our code until it's bound
    const Hook *hooks;
    DWORD hookCount;
    const Probe *probes;
    DWORD probeCount;
};

extern "C" const Module g_modules[];
extern "C" const DWORD g_moduleCount;

// --- the modules as they are now ---

struct Use {            // an address in our image that points into a module
    DWORD *at;
    DWORD offset;       // from the module's base
};

struct Bound {
    BYTE *base;         // where it's loaded, or NULL
    Use *uses;
    DWORD useCount;
    DWORD *counts;      // by hook, with TD_HOOK_CALLS
    BYTE *stubs;        // STUB bytes a hook: lock inc [count]; jmp ours
    bool *on;           // by hook
};

const DWORD MODULES = 16;
const DWORD STUB = 16;
const DWORD JUMP = 5;

static Bound g_bound[MODULES];
static HINSTANCE g_self;
static HANDLE g_log = INVALID_HANDLE_VALUE;
static HANDLE g_trace = INVALID_HANDLE_VALUE;
static HANDLE g_calls = INVALID_HANDLE_VALUE;
static char g_off[32768];       // as long as a variable can be
static CRITICAL_SECTION g_traceLock, g_callsLock;
static bool g_probes;

static void write(HANDLE file, const char *text)
{
    DWORD n;
    if (file != INVALID_HANDLE_VALUE)
        WriteFile(file, text, lstrlenA(text), &n, NULL);
}

static HANDLE create(const char *path)
{
    return CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

void hook_log(const char *what, const char *name)
{
    write(g_log, what);
    write(g_log, name);
    write(g_log, "\r\n");
}

static void *allocate(DWORD size, DWORD protection = PAGE_READWRITE)
{
    return VirtualAlloc(NULL, size ? size : 1, MEM_COMMIT, protection);
}

void trace_write(const char *line)
{
    EnterCriticalSection(&g_traceLock);
    write(g_trace, line);
    LeaveCriticalSection(&g_traceLock);
}

// --- TD_HOOKS_OFF ---

// Hex digits at p, moving it past them.
static DWORD hex(const char *&p)
{
    DWORD v = 0;
    for (;; p++) {
        if (*p >= '0' && *p <= '9')
            v = v * 16 + (*p - '0');
        else if ((*p | 32) >= 'a' && (*p | 32) <= 'f')
            v = v * 16 + ((*p | 32) - 'a' + 10);
        else
            return v;
    }
}

static bool matches(const char *word, const Module &m, const Hook &h)
{
    if (lstrcmpA(word, "*") == 0 || lstrcmpiA(word, m.name) == 0 || lstrcmpiA(word, h.name) == 0)
        return true;
    int n = lstrlenA(m.name);
    if (CompareStringA(LOCALE_SYSTEM_DEFAULT, NORM_IGNORECASE, word, min(n, lstrlenA(word)), m.name, n) != CSTR_EQUAL
        || word[n] != ':')
        return false;
    if (lstrcmpiA(word + n + 1, h.name) == 0)
        return true;
    const char *p = word + n + 1;
    DWORD address = m.preferred + h.original, low = hex(p);
    if (*p == '-') {
        DWORD high = hex(++p);
        return !*p && address >= low && address < high;
    }
    return !*p && address == low;
}

static bool turned_off(const Module &m, const Hook &h)
{
    char word[256];
    bool off = false;
    for (const char *p = g_off; *p;) {
        int n = 0;
        while (*p == ',' || *p == ' ')
            p++;
        for (; *p && *p != ',' && *p != ' '; p++)
            if (n < (int)sizeof word - 1)
                word[n++] = *p;
        word[n] = 0;
        if (word[0] == '!') {
            if (matches(word + 1, m, h))
                return false;
        } else if (n && matches(word, m, h))
            off = true;
    }
    return off;
}

// --- binding our code to a module ---

static IMAGE_NT_HEADERS *headers(const void *module)
{
    return (IMAGE_NT_HEADERS *)((BYTE *)module + ((IMAGE_DOS_HEADER *)module)->e_lfanew);
}

// Our image's base relocations, by the module whose shadow they point into.
// After the first pass the arrays are there and the second fills them.
static void collect_uses(bool fill)
{
    BYTE *shadow[MODULES];
    DWORD m;
    for (m = 0; m < g_moduleCount; m++) {
        shadow[m] = g_modules[m].shadow;
        g_bound[m].useCount = 0;
    }
    const IMAGE_DATA_DIRECTORY &dir = headers(g_self)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    BYTE *p = (BYTE *)g_self + dir.VirtualAddress, *end = p + dir.Size;
    while (p < end) {
        IMAGE_BASE_RELOCATION *block = (IMAGE_BASE_RELOCATION *)p;
        if (!block->SizeOfBlock)
            break;
        const WORD *entry = (const WORD *)(block + 1);
        for (; (const BYTE *)entry < p + block->SizeOfBlock; entry++) {
            if (*entry >> 12 != IMAGE_REL_BASED_HIGHLOW)
                continue;
            DWORD *at = (DWORD *)((BYTE *)g_self + block->VirtualAddress + (*entry & 0xfff));
            if (at >= (DWORD *)g_modules && at < (DWORD *)(g_modules + g_moduleCount))
                continue;       // the table's own
            for (m = 0; m < g_moduleCount; m++) {
                DWORD offset = *at - (DWORD)shadow[m];
                if (offset > g_modules[m].size)
                    continue;
                if (fill) {
                    g_bound[m].uses[g_bound[m].useCount].at = at;
                    g_bound[m].uses[g_bound[m].useCount].offset = offset;
                }
                g_bound[m].useCount++;
                break;
            }
        }
        p += block->SizeOfBlock;
    }
}

// Our image's sections writable, or back as they were.
static void unprotect(bool open)
{
    static DWORD old[32];
    IMAGE_NT_HEADERS *nt = headers(g_self);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (DWORD i = 0; i < nt->FileHeader.NumberOfSections && i < 32; i++) {
        DWORD ignored;
        if (s[i].Characteristics & IMAGE_SCN_CNT_UNINITIALIZED_DATA)
            continue;           // the shadows, which nothing may touch
        VirtualProtect((BYTE *)g_self + s[i].VirtualAddress, s[i].Misc.VirtualSize,
                       open ? PAGE_EXECUTE_READWRITE : old[i], open ? &old[i] : &ignored);
    }
}

static bool patch(BYTE *at, BYTE opcode, const void *to, DWORD size = JUMP)
{
    DWORD old;
    if (!VirtualProtect(at, size, PAGE_EXECUTE_READWRITE, &old))
        return false;
    at[0] = opcode;
    if (size == JUMP)
        *(DWORD *)(at + 1) = (DWORD)to - (DWORD)(at + JUMP);
    else
        at[1] = (BYTE)((DWORD)to - (DWORD)(at + 2));    // jmp rel8
    VirtualProtect(at, size, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, size);
    return true;
}

static bool patch_pointer(BYTE *at, const void *to)
{
    DWORD old;
    if (!VirtualProtect(at, sizeof to, PAGE_READWRITE, &old))
        return false;
    *(const void **)at = to;
    VirtualProtect(at, sizeof to, old, &old);
    return true;
}

// Where the jump of hook i goes: with TD_HOOK_CALLS, a stub that counts first.
static const void *destination(Bound &b, const Hook &h, DWORD i)
{
    if (!b.stubs)
        return h.ours;
    BYTE *s = b.stubs + STUB * i;
    s[0] = 0xF0;        // lock inc dword ptr [count]
    s[1] = 0xFF;
    s[2] = 0x05;
    *(DWORD **)(s + 3) = &b.counts[i];
    s[7] = 0xE9;        // jmp rel32
    *(DWORD *)(s + 8) = (DWORD)h.ours - (DWORD)(s + 12);
    return s;
}

// The hook whose function has the room at via (an offset from the base).
static DWORD host(const Module &m, DWORD via)
{
    DWORD found = 0;
    for (DWORD i = 0; i < m.hookCount && m.hooks[i].original < via; i++)
        if (!m.hooks[i].via)
            found = i;
    return found;
}

static void attach(DWORD index, BYTE *base)
{
    char line[512];
    const Module &m = g_modules[index];
    Bound &b = g_bound[index];
    DWORD i, on = 0;
    if (b.base == base)
        return;
    if (headers(base)->FileHeader.TimeDateStamp != m.stamp || headers(base)->OptionalHeader.SizeOfImage < m.size) {
        wsprintfA(line, "%s: another build of %s (time stamp %08lx), nothing done\r\n", m.name, m.file,
                  headers(base)->FileHeader.TimeDateStamp);
        write(g_log, line);
        return;
    }
    b.base = base;
    unprotect(true);
    for (i = 0; i < b.useCount; i++)
        *b.uses[i].at = (DWORD)base + b.uses[i].offset;
    unprotect(false);
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);

    if (!b.on)
        b.on = (bool *)allocate(m.hookCount);
    if (g_calls != INVALID_HANDLE_VALUE && !b.stubs) {
        b.counts = (DWORD *)allocate(m.hookCount * sizeof(DWORD));
        b.stubs = (BYTE *)allocate(m.hookCount * STUB, PAGE_EXECUTE_READWRITE);
    }
    wsprintfA(line, "%s: %s at %08lx (config/ has it at %08lx)\r\n", m.name, m.file, (DWORD)base, m.preferred);
    write(g_log, line);
    // the short ones last: they need to know whether the function they go through is ours
    for (int pass = 0; pass < 2; pass++)
        for (i = 0; i < m.hookCount; i++) {
            const Hook &h = m.hooks[i];
            const char *what;
            if ((h.via != 0) != (pass == 1))
                continue;
            b.on[i] = false;
            if (turned_off(m, h))
                what = "off";
            else if (h.via && !b.on[host(m, h.via)])
                what = "off (short, and the one it goes through is off)";
            else if (h.via ? patch(base + h.via, 0xE9, destination(b, h, i))
                             && patch(base + h.original, 0xEB, base + h.via, 2)
                           : patch(base + h.original, 0xE9, destination(b, h, i))) {
                b.on[i] = true;
                on++;
                what = h.via ? "on (short)" : "on";
            } else
                what = "FAILED";
            wsprintfA(line, "%s:%08lx %s %.300s\r\n", m.name, m.preferred + h.original, what, h.name);
            write(g_log, line);
        }
    wsprintfA(line, "%s: %lu of %lu functions ours\r\n", m.name, on, m.hookCount);
    write(g_log, line);
    fill_attach(base);

    if (!g_probes)
        return;
    for (i = 0; i < m.probeCount; i++) {
        const Probe &p = m.probes[i];
        BYTE *site = base + p.site;
        const char *what = "on";
        if (*(BYTE **)site == base + p.callee)
            what = patch_pointer(site, p.ours) ? "on" : "FAILED";
        else if (site[0] != 0xE8 || site + JUMP + *(LONG *)(site + 1) != base + p.callee)
            what = "NOT A CALL, NOR A SLOT";
        else if (!patch(site, 0xE8, p.ours))
            what = "FAILED";
        if (p.slot != NULL)
            *p.slot = p.ours;
        wsprintfA(line, "%s:%08lx probe %s %s\r\n", m.name, m.preferred + p.site, what, p.name);
        write(g_log, line);
    }
}

// --- modules loaded later ---

// ntdll's, in no header of VC6's
struct UnicodeString {
    WORD length, room;
    const WCHAR *text;
};
struct DllNotification {
    ULONG flags;
    const UnicodeString *path, *file;
    BYTE *base;
    ULONG size;
};
typedef void (CALLBACK *DllNotify)(ULONG reason, const DllNotification *, void *);
typedef LONG (WINAPI *RegisterNotify)(ULONG flags, DllNotify, void *context, void **cookie);

// The loader calls this once a DLL is in place and relocated, before its DllMain
static void CALLBACK notify(ULONG reason, const DllNotification *n, void *)
{
    char file[MAX_PATH];
    int length = WideCharToMultiByte(CP_ACP, 0, n->file->text, n->file->length / 2, file, sizeof file - 1, NULL, NULL);
    file[length] = 0;
    for (DWORD m = 0; m < g_moduleCount; m++) {
        if (lstrcmpiA(file, g_modules[m].file) != 0)
            continue;
        if (reason == 1)
            attach(m, n->base);
        else if (g_bound[m].base == n->base) {
            g_bound[m].base = NULL;
            write(g_log, g_modules[m].name);
            write(g_log, ": unloaded\r\n");
        }
    }
}

// --- counting calls ---

static void write_counts()
{
    if (g_calls == INVALID_HANDLE_VALUE)
        return;
    EnterCriticalSection(&g_callsLock);
    SetFilePointer(g_calls, 0, NULL, FILE_BEGIN);
    for (DWORD m = 0; m < g_moduleCount; m++)
        for (DWORD i = 0; g_bound[m].counts && i < g_modules[m].hookCount; i++) {
            char line[512];
            const Hook &h = g_modules[m].hooks[i];
            wsprintfA(line, "%s:%08lx\t%lu\t%.300s\r\n", g_modules[m].name, g_modules[m].preferred + h.original,
                      g_bound[m].counts[i], h.name);
            write(g_calls, line);
        }
    SetEndOfFile(g_calls);
    LeaveCriticalSection(&g_callsLock);
}

static DWORD WINAPI count_calls(void *)
{
    for (;; Sleep(2000))
        write_counts();
}

void hook_finish()
{
    write_counts();
    TerminateProcess(GetCurrentProcess(), 0);
    Sleep(INFINITE);
}

// --- faults ---

void hook_where(char *out, DWORD address)
{
    for (DWORD m = 0; m < g_moduleCount; m++) {
        DWORD offset = address - (DWORD)g_bound[m].base;
        if (g_bound[m].base && offset < g_modules[m].size) {
            wsprintfA(out, " %s:%08lx", g_modules[m].name, g_modules[m].preferred + offset);
            return;
        }
    }
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery((void *)address, &info, sizeof info) && info.AllocationBase == g_self)
        wsprintfA(out, " tdhook:%08lx", address);
    else
        wsprintfA(out, " %08lx", address);
}

// The first bad accesses to the log, by module:address, with what looks like
// return addresses on the stack. Some of them the program may handle itself.
static LONG WINAPI fault(EXCEPTION_POINTERS *e)
{
    static LONG count;
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || InterlockedIncrement(&count) > 8)
        return EXCEPTION_CONTINUE_SEARCH;
    char line[64];
    write(g_log, "fault: at");
    hook_where(line, e->ContextRecord->Eip);
    write(g_log, line);
    wsprintfA(line, ", address %08lx; stack:", e->ExceptionRecord->ExceptionInformation[1]);
    write(g_log, line);
    const DWORD *sp = (const DWORD *)e->ContextRecord->Esp;
    for (int i = 0, n = 0; i < 400 && n < 24 && !IsBadReadPtr(sp + i, 4); i++) {
        hook_where(line, sp[i]);
        // code of a module we know, after a call (e8, or ff with a register or a slot)
        const BYTE *p = (const BYTE *)sp[i];
        if (!strchr(line, ':') || IsBadReadPtr(p - 6, 6) ||
            !(p[-5] == 0xe8 || p[-2] == 0xff || p[-3] == 0xff || p[-6] == 0xff))
            continue;
        write(g_log, line);
        n++;
    }
    write(g_log, "\r\n");
    return EXCEPTION_CONTINUE_SEARCH;
}

// --- DllMain ---

static bool install()
{
    char path[MAX_PATH], line[128];
    DWORD m, i, old;
    InitializeCriticalSection(&g_traceLock);
    InitializeCriticalSection(&g_callsLock);
    g_log = create(GetEnvironmentVariableA("TD_HOOK_LOG", path, sizeof path) ? path : "hook.log");
    if (g_moduleCount > MODULES)
        return false;

    // GOG's executable has no executable sections and runs because DEP is off
    // for it (docs/RUNNING.md): say so ourselves, where the system can be told
    typedef BOOL (WINAPI *SetPolicy)(DWORD);
    SetPolicy policy = (SetPolicy)GetProcAddress(GetModuleHandleA("kernel32.dll"), "SetProcessDEPPolicy");
    bool off = policy && policy(0);
    wsprintfA(line, "hook: SetProcessDEPPolicy(0): %s\r\n", off ? "done" : policy ? "refused" : "not there");
    write(g_log, line);

    if (GetEnvironmentVariableA("TD_HOOKS_OFF", g_off, sizeof g_off) >= sizeof g_off)
        g_off[0] = 0;
    if (GetEnvironmentVariableA("TD_HOOK_CALLS", path, sizeof path)) {
        g_calls = create(path);
        write(g_log, g_calls != INVALID_HANDLE_VALUE ? "hook: counting calls\r\n" : "hook: can't count calls\r\n");
    }
    if (GetEnvironmentVariableA("TD_HOOK_TRACE", path, sizeof path)) {
        g_trace = create(path);
        if (g_trace == INVALID_HANDLE_VALUE)
            write(g_log, "hook: can't write the trace\r\n");
    }
    g_probes = g_trace != INVALID_HANDLE_VALUE || GetEnvironmentVariableA("TD_REPLAY", path, sizeof path) != 0;

    typedef void *(WINAPI *AddHandler)(ULONG, LONG (WINAPI *)(EXCEPTION_POINTERS *));
    AddHandler handle = (AddHandler)GetProcAddress(GetModuleHandleA("kernel32.dll"), "AddVectoredExceptionHandler");
    if (handle)
        handle(1, fault);

    collect_uses(false);
    for (m = 0; m < g_moduleCount; m++)
        g_bound[m].uses = (Use *)allocate(g_bound[m].useCount * sizeof(Use));
    collect_uses(true);
    // a use of a module that isn't loaded, or one we missed, faults
    for (m = 0; m < g_moduleCount; m++)
        VirtualProtect(g_modules[m].shadow, g_modules[m].size, PAGE_NOACCESS, &old);

    fill_install();
    void *cookie;
    RegisterNotify watch = (RegisterNotify)GetProcAddress(GetModuleHandleA("ntdll.dll"), "LdrRegisterDllNotification");
    if (!watch || watch(0, notify, NULL, &cookie) != 0)
        write(g_log, "hook: no word of later modules, only those here now\r\n");
    for (i = 0; i < g_moduleCount; i++) {
        HMODULE h = GetModuleHandleA(g_modules[i].file);
        if (h)
            attach(i, (BYTE *)h);
    }
    if (g_calls != INVALID_HANDLE_VALUE)
        CloseHandle(CreateThread(NULL, 0, count_calls, NULL, 0, &old));
    return true;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID)
{
    // the game's end, which would be missing from the counts. A thread that ended while
    // it wrote them keeps the lock: then these are left out
    if (reason == DLL_PROCESS_DETACH && g_callsLock.OwningThread == NULL)
        write_counts();
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    g_self = self;
    return install();
}
