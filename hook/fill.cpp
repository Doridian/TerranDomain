// Memory that is read without having been set, or after it was freed, or behind
// its end: what's there differs from machine to machine, and so does what the
// game makes of it. To find such mistakes, the original's as well as ours, this
// fills it with a byte of our choice. Two runs with other bytes have to go the
// same way (docs/REPLAY.md, "Memory that isn't set").
//
// The modules' imports of malloc, free, new and delete lead here instead, so it
// goes for the original's code and ours alike. Environment variables:
//   TD_HOOK_FILL        NEW FREED STACK: a byte in hex for each, or - to leave it.
//                       NEW: new blocks, with PAD bytes behind them; FREED: before a block is given back;
//                       STACK: below the caller's frames, at every call that comes by here
//   TD_HOOK_FILL_ONLY   a file of places in the code (module:address, a line each):
//                       NEW and FREED only for calls that return there, 0 for the others
//   TD_HOOK_FILL_SEEN   a file: every place that called, as they come

#include <windows.h>
#include "hook.h"

const DWORD PAD = 32;
const DWORD BELOW = 1024;           // of the stack
const DWORD PLACES = 0x4000;        // a power of two, many more than there are

typedef void *(__cdecl *Allocate)(size_t);
typedef void (__cdecl *Free)(void *);
typedef size_t (__cdecl *Size)(void *);

static int g_new = -1, g_freed = -1, g_stack = -1;
static Allocate g_malloc, g_operatorNew;
static Free g_free, g_operatorDelete;
static Size g_size;
static char *g_only;                // the file's text, or NULL: all of them
static HANDLE g_seen = INVALID_HANDLE_VALUE;
static LONG g_places[PLACES];       // return addresses, by their hash
static volatile char g_chosen[PLACES];      // 1 yes, 2 no, 0 not known yet

static void set(void *p, int with, DWORD bytes)
{
    __asm {
        mov edi, p
        mov eax, with
        mov ecx, bytes
        cld
        rep stosb
    }
}

static bool listed(const char *place)
{
    int n = lstrlenA(place);
    for (const char *p = g_only; *p;) {
        int i = 0;
        while (i < n && p[i] == place[i])
            i++;
        if (i == n && p[n] <= ' ')
            return true;
        while (*p && *p++ != '\n')
            ;
    }
    return false;
}

// Whether calls from there get the byte
static bool chosen(LONG place)
{
    if (!g_only && g_seen == INVALID_HANDLE_VALUE)
        return true;
    for (DWORD i = (DWORD)place * 0x9e3779b1 >> 18;; i = (i + 1) & PLACES - 1) {
        LONG was = g_places[i];
        if (!was)
            was = InterlockedExchangeAdd(&g_places[i], 0);
        if (was == place) {
            while (!g_chosen[i])
                Sleep(0);
            return g_chosen[i] == 1;
        }
        if (was || InterlockedCompareExchange((void **)&g_places[i], (void *)place, NULL) != NULL) {
            if (g_places[i] == place)
                i--;                // another thread's just now: look again
            continue;
        }
        char line[80];
        DWORD n;
        hook_where(line, place);
        g_chosen[i] = !g_only || listed(line + 1) ? 1 : 2;
        if (g_seen != INVALID_HANDLE_VALUE) {
            lstrcatA(line, "\n");
            WriteFile(g_seen, line + 1, lstrlenA(line + 1), &n, NULL);
        }
        return g_chosen[i] == 1;
    }
}

static void below()
{
    char room[BELOW];
    if (g_stack >= 0)
        set(room, g_stack, sizeof room);
}

static void *filled(Allocate allocate, size_t size, LONG place)
{
    if (g_new < 0)
        return allocate(size);
    char *p = (char *)allocate(size + PAD);
    if (p)
        set(p, chosen(place) ? g_new : 0, size + PAD);
    return p;
}

static void given_back(Free release, void *p, LONG place)
{
    if (p && g_freed >= 0)
        set(p, chosen(place) ? g_freed : 0, g_size(p));
    release(p);
}

// The return address is right below the first argument. One in new[] or delete[], which only pass
// their argument on, says nothing: then theirs
static LONG caller(const void *argument)
{
    const LONG *at = (const LONG *)argument;
    const BYTE *code = (const BYTE *)at[-1];
    if (code[0] == 0x83 && code[1] == 0xc4 && code[2] == 4 && code[3] == 0x5d && code[4] == 0xc3)      // add esp, 4; pop ebp; ret
        return at[2];
    if (code[0] == 0x59 && code[1] == 0xc3)             // pop ecx; ret
        return at[1];
    return at[-1];
}

static void *__cdecl fill_malloc(size_t size)
{
    void *p = filled(g_malloc, size, caller(&size));
    below();
    return p;
}

static void *__cdecl fill_new(size_t size)
{
    void *p = filled(g_operatorNew, size, caller(&size));
    below();
    return p;
}

static void __cdecl fill_free(void *p)
{
    given_back(g_free, p, caller(&p));
    below();
}

static void __cdecl fill_delete(void *p)
{
    given_back(g_operatorDelete, p, caller(&p));
    below();
}

static int byte_at(const char *&p)
{
    int v = -1;
    while (*p == ' ')
        p++;
    for (; *p > ' '; p++) {
        int d = *p >= '0' && *p <= '9' ? *p - '0' : (*p | 32) >= 'a' && (*p | 32) <= 'f' ? (*p | 32) - 'a' + 10 : -1;
        if (d >= 0)
            v = (v < 0 ? 0 : v * 16) + d;
    }
    return v;
}

void fill_install()
{
    char value[MAX_PATH];
    if (!GetEnvironmentVariableA("TD_HOOK_FILL", value, sizeof value))
        return;
    HMODULE crt = GetModuleHandleA("msvcrt.dll");
    g_malloc = (Allocate)GetProcAddress(crt, "malloc");
    g_free = (Free)GetProcAddress(crt, "free");
    g_operatorNew = (Allocate)GetProcAddress(crt, "??2@YAPAXI@Z");
    g_operatorDelete = (Free)GetProcAddress(crt, "??3@YAXPAX@Z");
    g_size = (Size)GetProcAddress(crt, "_msize");
    if (!g_malloc || !g_free || !g_operatorNew || !g_operatorDelete || !g_size)
        return;
    const char *p = value;
    g_new = byte_at(p);
    g_freed = byte_at(p);
    g_stack = byte_at(p);
    if (GetEnvironmentVariableA("TD_HOOK_FILL_ONLY", value, sizeof value)) {
        DWORD n = 0;
        HANDLE f = CreateFileA(value, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        DWORD size = f == INVALID_HANDLE_VALUE ? 0 : GetFileSize(f, NULL);
        g_only = (char *)VirtualAlloc(NULL, size + 1, MEM_COMMIT, PAGE_READWRITE);
        if (size)
            ReadFile(f, g_only, size, &n, NULL);
        if (f != INVALID_HANDLE_VALUE)
            CloseHandle(f);
    }
    if (GetEnvironmentVariableA("TD_HOOK_FILL_SEEN", value, sizeof value))
        g_seen = CreateFileA(value, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    // Dinkumware's strings are made in there
    HMODULE strings = GetModuleHandleA("sxlrt233.dll");
    if (strings)
        fill_attach(strings);
}

void fill_attach(void *module)
{
    static const struct { const char *name; void *ours; } IMPORTS[] = {
        { "malloc", (void *)fill_malloc }, { "free", (void *)fill_free },
        { "??2@YAPAXI@Z", (void *)fill_new }, { "??3@YAXPAX@Z", (void *)fill_delete },
    };
    if (!g_size)
        return;
    BYTE *base = (BYTE *)module;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    DWORD table = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!table)
        return;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(base + table); d->Name; d++) {
        if (lstrcmpiA((char *)base + d->Name, "msvcrt.dll") != 0 || !d->OriginalFirstThunk)
            continue;
        DWORD *name = (DWORD *)(base + d->OriginalFirstThunk), *slot = (DWORD *)(base + d->FirstThunk);
        for (; *name; name++, slot++) {
            if (*name & IMAGE_ORDINAL_FLAG32)
                continue;
            for (DWORD i = 0; i < sizeof IMPORTS / sizeof *IMPORTS; i++) {
                DWORD old;
                if (lstrcmpA((char *)((IMAGE_IMPORT_BY_NAME *)(base + *name))->Name, IMPORTS[i].name) != 0
                    || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old))
                    continue;
                *slot = (DWORD)IMPORTS[i].ours;
                VirtualProtect(slot, sizeof *slot, old, &old);
                hook_log("hook: fills what goes through ", IMPORTS[i].name);
            }
        }
    }
}
