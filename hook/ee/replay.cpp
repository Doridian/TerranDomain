// The replay harness's side in the game (docs/REPLAY.md): starts a game from a
// recording without the menus, feeds the simulation its communications ticks
// and orders, and hashes its state after every tick. tools/replay.py drives it
// with environment variables:
//   TD_REPLAY        the recording to play; unset, nothing here does anything
//   TD_REPLAY_HASH   the hashes, a line a tick
//   TD_REPLAY_OUT    the orders as they were executed, to make a recording of
//   TD_REPLAY_LIVE   1: orders from the interface count too, and time is real
//   TD_REPLAY_TICKS  end the process after this many ticks
//   TD_REPLAY_DUMP   FIRST-LAST:FILE, the fields hashed, a line an object, for these ticks; of more than a
//                    hundred the last ones only
//   TD_REPLAY_DRAW   1: draw frames while replaying (slower)
// and tools/netgame.py, for a game of several copies (docs/REPLAY.md, "Several copies"):
//   TD_REPLAY_HOST   this many people play: host it, and start when all are there
//   TD_REPLAY_ORDERS 1: and its player gives the recording's orders, too
//   TD_REPLAY_JOIN   NUMBER ADDRESS: join the one there, as the player of this number, from 1
// The offsets are docs/SIMULATION.md's.

#include <windows.h>
#include "../hook.h"
#include "replay.h"
#include "../../src/lle/LLEApi.h"

LLE_API U32 TMGetTime();

class NEMessage {       // lle's; what's needed of it
public:
    virtual ~NEMessage();
    virtual bool GetIsAvailableToSend() const;
    virtual bool GetCanSendWhilePaused() const;
    virtual bool GetCountsTowardsPlayerInputThrottle() const;
    virtual bool GetSendToAllAndWaitMessageID(unsigned long &) const;
    virtual void SetSendToAllAndWaitMessageID(unsigned long);
    virtual void ExportMessage(unsigned char **, unsigned long &);
    virtual unsigned long ExportSize();
    virtual void ImportMessage(unsigned char *);
    virtual bool IsResponse(NEMessage *);
    virtual void Execute();
    virtual char *GetMessageLabel() const;
    LLE_API static NEMessage *ConvertMemoryToMessage(unsigned char *);

    U32 mReferences;            // +4
    unsigned char mType;        // +8
    unsigned char mForSlot;
    unsigned char mFromSlot;
    unsigned char mUnknown0b;
    unsigned char mSerial;      // +0xc: a game message's
    unsigned char mForce;       // +0xd: executed whatever the selection's serial is
};

class __declspec(dllimport) UReferenceCounter {
public:
    void Dereference();
};

const unsigned char PHYSICS_TICK = 0x28;
const unsigned char GAME_MESSAGES = 0x41;       // from here on ee's, below lle's
const U32 TICKS_PER_SECOND = 25;                // 40 ms exactly
const U32 TICKS_PER_CT = 8;                     // what the server grants at 25 a second and 350 ms

class PhysicsTick {     // NEMPhysicsTick
public:
    virtual ~PhysicsTick();
    U32 mReferences;
    unsigned char mType, mForSlot, mFromSlot, mUnknown0b;
    U32 mMessages;              // +0xc: how many follow
    unsigned char mTicks;       // +0x10
    unsigned char mTicksPerSecond;
    bool mChecksum;
    bool mDump;
};

struct QueueIterator {
    U32 at;
    void *queue;
};

class MessageQueue {    // a deque of NEMessage *
public:
    void FUN_00402314(NEMessage *const &);      // push_back
    QueueIterator *FUN_005e7d54(QueueIterator *);        // begin
    void FUN_00662a5f();                        // pop_front

    U32 mUnknown00[3];
    U32 mFirst;
    U32 mCount;         // +0x10
};

class QueueElement : public QueueIterator {
public:
    NEMessage **FUN_005f1bc6();                 // operator *
};

class EEConnection {    // EEServer: 0091984c
public:
    virtual void Delete(int);
    virtual void s1();
    virtual void s2();
    virtual bool IsClient();
    virtual bool IsServer();    // so may be who joined, once the host is gone

    U32 mUnknown04[3];
    U32 mExecuted;      // +0x10: communications ticks executed
    U32 mUnknown14[(0x190 - 0x14) / 4];     // from here on only a server's
    U32 mSent;          // +0x190
    U32 mUnknown194;
    U32 mSendInterval;  // +0x198, ms
    U32 mUnknown19c[8];
    U32 mSlowCount;     // +0x1bc: how often a machine was too slow
    U32 mUnknown1c0[5];
    U32 mTuningState;   // +0x1d4: 0 and 1 while nobody is late
};

class __declspec(dllimport) NESynchronousServer {
public:
    void SetSendInterval(U32 ms);
    U32 SendToAllAndWait(NEMessage *message, U32 waitTime, U32 retries);
};

class EEPhysics {
public:
    void FUN_005470b0();
    void FUN_005478bb();
    void FUN_00546c63();
    void FUN_00547365();
    void replay_tick();
    void replay_take();
    void replay_statistics();

    U32 mVtable;
    MessageQueue mQueue;        // +0x04
    U32 mSeed;                  // +0x18
    U32 mUnknown1c[4];
    bool mRunning;              // +0x2c
    char mUnknown2d[3];
    U32 mUnknown30[7];
    void *mQueueLock;           // +0x4c, a TSCriticalSection
    float mInterval;
    U32 mUnknown54[0xb];
    U32 mGrantedTotal;          // +0x80
    U32 mUnknown84[4];
    float mGameTime;            // +0x94, ms
    float mGameTimePerTick;     // +0x98
    U32 mUnknown9c[6];
    U32 mTickNumber;            // +0xb4
    U32 mTicksLeft;             // +0xb8
    U32 mUnknownbc[5];
    U32 mGameTimeInteger;       // +0xd0
    U32 mUnknownd4[4];
    char mUnknowne4[2];
    bool mOver;                 // +0xe6
};

class __declspec(dllimport) TSCriticalSection {
public:
    void Enter();
    void Leave();
};

extern EEPhysics *gPhysicsThread;
extern EEConnection *DAT_0091984c;
extern unsigned char *DAT_00918318;     // the first unit
extern unsigned char DAT_0091881c[];     // the game's settings
extern MessageQueue DAT_00918ddc;       // the units, for the tick (the same container)
extern U32 DAT_009183cc;                // the players
extern unsigned char *DAT_00918374[16];
extern U32 DAT_00919b68;                // messages executed

class EEEnvironmentManager {        // the weather
public:
    void FUN_005244a9(bool isOn);
    U32 mUnknown00[3];
    class EEEMStorm **mFirst;   // +0x0c: the storms, a vector
    class EEEMStorm **mLast;
    class EEEMStorm **mEnd;
};

class EEEMStorm {
public:
    EEEMStorm(S32 kind, EEEnvironmentManager *manager);
    U32 mUnknown00[29];
};

extern EEEnvironmentManager *DAT_00918e28;      // the world's

class FSFile;

class LLE_API FSMemoryFile {                    // lle's; it owns its data
public:
    FSMemoryFile(unsigned char *data, U32 size, U32 increment, bool doubles);
    virtual ~FSMemoryFile();
    U32 mUnknown04[0x100];                      // more than it needs
};

class EEScenarioManager {
public:
    S32 FUN_005a3dfa(U32 major, U32 minor, FSFile *file);       // loads triggers in place of its own
};

// --- the recording ---

struct Order {
    U32 tick;
    U32 size;
    bool force;
    unsigned char *bytes;
};

static bool g_on, g_storms, g_triggers, g_live, g_take, g_draw, g_started;
static U32 g_people;            // a game of several copies: hosted here, for this many
static U32 g_number;            // or joined, as this one
static bool g_ordersToo;        // the host's player gives the recording's orders
static char g_address[64];
static bool g_ended;            // and over, for this copy
static U32 g_randomSeed, g_randomEvery;     // `random SEED EVERY`: orders at random after so many ticks
static bool g_randomWithout[256];           // and the types that aren't among them
static HANDLE g_hash = INVALID_HANDLE_VALUE, g_out = INVALID_HANDLE_VALUE, g_dump = INVALID_HANDLE_VALUE;
static U32 g_seed, g_haveSeed, g_end, g_dumpFirst, g_dumpLast;
static char g_dumpName[MAX_PATH];
static char *g_text;            // the recording's lines
static Order *g_orders;
static U32 g_orderCount, g_next;
static U32 g_granted;           // live: ticks the server has granted
static U32 g_ticks;             // ticks simulated
static U32 g_begun;             // when the first one was, TMGetTime's ms
static char g_buffer[0x10000];  // the hashes not written yet
static U32 g_used;

static HANDLE create(const char *name)
{
    return CreateFileA(name, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

static void put(HANDLE file, const char *text, U32 size)
{
    DWORD n;
    if (file != INVALID_HANDLE_VALUE)
        WriteFile(file, text, size, &n, NULL);
}

static void say(const char *what)
{
    put(g_hash, g_buffer, g_used);
    g_used = 0;
    put(g_hash, what, lstrlenA(what));
}

static U32 number(const char *&p, U32 base)
{
    U32 v = 0;
    while (*p == ' ' || *p == '\t')
        p++;
    for (;; p++) {
        U32 d = *p >= '0' && *p <= '9' ? *p - '0' : (*p | 32) >= 'a' && (*p | 32) <= 'f' ? (*p | 32) - 'a' + 10 : 99;
        if (d >= base)
            return v;
        v = v * base + d;
    }
}

static HANDLE output(const char *variable)
{
    char path[MAX_PATH];
    if (!GetEnvironmentVariableA(variable, path, sizeof path))
        return INVALID_HANDLE_VALUE;
    return CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool begins(const char *line, const char *word)
{
    int n = lstrlenA(word);
    for (int i = 0; i < n; i++)
        if (line[i] != word[i])
            return false;
    return line[n] == '\t';
}

static const char *next_line(const char *p)
{
    while (*p && *p != '\n')
        p++;
    return *p ? p + 1 : p;
}

// The value of the first line that starts with word and a tab, or NULL.
static const char *field(const char *word)
{
    for (const char *p = g_text; p && *p; p = next_line(p))
        if (begins(p, word))
            return p + lstrlenA(word) + 1;
    return NULL;
}

// The bytes at p, in hex, to the end of the line; returns the end of them.
static unsigned char *unhex(const char *p, unsigned char *bytes)
{
    while (*p == '\t' || *p == ' ')
        p++;
    for (; *p > ' '; p += 2) {
        char pair[3] = { p[0], p[1], 0 };
        const char *r = pair;
        *bytes++ = (unsigned char)number(r, 16);
    }
    return bytes;
}

static void load()
{
    char value[MAX_PATH + 40];
    const char *p;
    if (!GetEnvironmentVariableA("TD_REPLAY", value, sizeof value))
        return;
    HANDLE f = CreateFileA(value, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD size = GetFileSize(f, NULL), n = 0;
    g_text = (char *)VirtualAlloc(NULL, size + 1, MEM_COMMIT, PAGE_READWRITE);
    ReadFile(f, g_text, size, &n, NULL);
    CloseHandle(f);
    U32 count = 0;
    for (p = g_text; *p; p = next_line(p))
        count += begins(p, "order");
    g_orders = (Order *)VirtualAlloc(NULL, count * sizeof(Order) + 1, MEM_COMMIT, PAGE_READWRITE);
    unsigned char *bytes = (unsigned char *)VirtualAlloc(NULL, size + 1, MEM_COMMIT, PAGE_READWRITE);
    for (p = g_text; *p; p = next_line(p)) {
        if (!begins(p, "order"))
            continue;
        // order TICK FORCE NAME BYTES
        Order &o = g_orders[g_orderCount++];
        const char *q = p + 6;
        o.tick = number(q, 10);
        o.force = number(q, 10) != 0;
        while (*q == '\t')
            q++;
        while (*q && *q != '\t' && *q != '\n')
            q++;
        o.bytes = bytes;
        bytes = unhex(q, bytes);
        o.size = bytes - o.bytes;
    }
    g_storms = field("storm") != NULL;
    g_triggers = field("triggers") != NULL;
    p = field("seed");
    if (p) {
        g_seed = number(p, 10);
        g_haveSeed = 1;
    }
    p = field("random");
    if (p) {
        g_randomSeed = number(p, 10);
        g_randomEvery = number(p, 10);
        while (*p == '\t' || *p == ' ')
            g_randomWithout[number(p, 16) & 0xff] = true;
    }
    g_hash = output("TD_REPLAY_HASH");
    g_out = output("TD_REPLAY_OUT");
    if (GetEnvironmentVariableA("TD_REPLAY_TICKS", value, sizeof value)) {
        p = value;
        g_end = number(p, 10);
    }
    if (GetEnvironmentVariableA("TD_REPLAY_DUMP", value, sizeof value)) {
        p = value;
        g_dumpFirst = number(p, 10);
        g_dumpLast = number(++p, 10);
        lstrcpynA(g_dumpName, p + 1, sizeof g_dumpName);
        g_dump = create(g_dumpName);
    }
    g_live = GetEnvironmentVariableA("TD_REPLAY_LIVE", value, sizeof value) && value[0] == '1';
    g_take = g_live || value[0] == '2';
    g_draw = GetEnvironmentVariableA("TD_REPLAY_DRAW", value, sizeof value) && value[0] == '1';
    if (GetEnvironmentVariableA("TD_REPLAY_HOST", value, sizeof value)) {
        p = value;
        g_people = number(p, 10);
        g_ordersToo = GetEnvironmentVariableA("TD_REPLAY_ORDERS", value, sizeof value) && value[0] == '1';
    }
    if (GetEnvironmentVariableA("TD_REPLAY_JOIN", value, sizeof value)) {
        p = value;
        g_number = number(p, 10);
        lstrcpynA(g_address, p + 1, sizeof g_address);
    }
    g_on = true;
}

static bool together() { return g_people || g_number; }

static bool on()
{
    static bool loaded;
    if (!loaded) {
        loaded = true;
        load();
    }
    return g_on;
}

static void finish(const char *why)
{
    char line[64];
    wsprintfA(line, "end\t%lu\t%s\t%lu\n", g_ticks, why, TMGetTime() - g_begun);
    say(line);
    if (together())         // the others may need this one for their last ticks: netgame.py ends it
        g_ended = true;
    else
        hook_finish();
}

// --- hashing ---

struct Hash {           // FNV-1a over dwords
    U32 v;
    Hash() : v(0x811c9dc5) {}
    void add(U32 x) { v = (v ^ x) * 0x01000193; v ^= v >> 15; }
};

static inline U32 at(const unsigned char *p, U32 offset) { return *(const U32 *)(p + offset); }

// The id (+0x24) of the unit a pointer leads to: a pointer itself differs from run to run
static U32 id_of(const unsigned char *unit) { return (U32)unit > 0xffff ? at(unit, 0x24) : (U32)unit; }

static bool dumping() { return g_dump != INVALID_HANDLE_VALUE && g_ticks >= g_dumpFirst && g_ticks <= g_dumpLast; }

static bool is_long() { return g_dumpLast - g_dumpFirst > 100; }    // without the raw objects

// Of a long dump the last 500 to 1,000 ticks are kept, in the file and in the one before it, NAME.old
static void next_dump()
{
    char old[MAX_PATH + 4];
    if (!dumping() || !is_long() || g_ticks % 500)
        return;
    wsprintfA(old, "%s.old", g_dumpName);
    CloseHandle(g_dump);
    DeleteFileA(old);
    MoveFileA(g_dumpName, old);
    g_dump = create(g_dumpName);
}

class Object : public Hash {    // an object's fields: hashed, and dumped if asked
public:
    Object(const char *kind, U32 id) : mDump(dumping())
    {
        if (mDump) {
            mAt = wsprintfA(sLine, "%lu\t%s\t%lu", g_ticks, kind, id);
        }
    }
    ~Object()
    {
        if (mDump) {
            sLine[mAt++] = '\n';
            put(g_dump, sLine, mAt);
        }
    }
    void field(U32 offset, U32 value)
    {
        add(value);
        if (mDump && mAt < sizeof sLine - 32)
            mAt += wsprintfA(sLine + mAt, "\t%lx=%lx", offset, value);
    }
    void range(const unsigned char *p, U32 first, U32 last)
    {
        for (U32 o = first; o <= last; o += 4)
            field(o, at(p, o));
    }
    // The same for what isn't mapped out: anything that may be a pointer counts as 1
    void loose(const unsigned char *p, U32 first, U32 last)
    {
        for (U32 o = first; o <= last; o += 4) {
            U32 v = at(p, o);
            field(o, v >= 0x400000 && v < 0x38000000 || v >= 0x50000000 && v < 0x80000000 ? 1 : v);
        }
    }

private:
    bool mDump;
    U32 mAt;
    static char sLine[0x8000];
};

char Object::sLine[0x8000];

// The whole object, for a dump: pointers and all, to look at.
static void dump_raw(const char *kind, const unsigned char *p, U32 size)
{
    if (!dumping() || is_long())
        return;
    Object raw(kind, at(p, kind[0] == 'u' ? 0x24 : 0x45c));
    raw.range(p, 0, size - 4);
}

static U32 hash_unit(const unsigned char *u)
{
    Object h("unit", at(u, 0x24));
    const unsigned char *owner = (const unsigned char *)at(u, 0x18);
    h.field(0x18, owner ? at(owner, 0x45c) : 0xff);
    h.range(u, 0x1c, 0x24);
    h.field(0x2c, at((const unsigned char *)at(u, 0x2c), 0x4b8));       // the kind of unit, dbobjects' index
    h.field(0x28, at(u, 0x28) & 0xff);
    h.field(0x3c, at(u, 0x3c));
    if (at(u, 0x30) == (U32)u) {        // an EEComplexUnit
        h.range(u, 0x84, 0x8c);
        h.field(0xc8, at(u, 0xc8));
        h.range(u, 0x10c, 0x114);       // the constructor leaves the point it guards, at 0x118, as it found it
        h.range(u, 0x130, 0x16c);
        h.range(u, 0x174, 0x18c);
        h.range(u, 0x1a4, 0x1a8);
        h.field(0x1c8, at(u, 0x1c8) != 0);
        h.field(0x1e8, at(u, 0x1e8) ? at((const unsigned char *)at(u, 0x1e8), 0x24) : 0);     // the script's state
        h.field(0x1f0, at(u, 0x1f0) != 0);
        h.range(u, 0x210, 0x254);
        h.range(u, 0x25c, 0x264);
        h.range(u, 0x278, 0x290);
        h.range(u, 0x29c, 0x2a0);
        h.range(u, 0x2ac, 0x2b8);
        h.range(u, 0x2d0, 0x2d8);
        h.range(u, 0x2e4, 0x2ec);
        h.range(u, 0x2fc, 0x324);
    }
    return h.v;
}

extern unsigned char DAT_008264c0[];    // EEComputerPlayer's vtable

static U32 hash_player(const unsigned char *p)
{
    Object h("player", at(p, 0x45c));
    h.loose(p, 0x2c, 0x464);
    h.loose(p, 0x9e4, 0x9ec);
    h.loose(p, 0xa2c, 0xa70);
    h.range(p, 0xaf8, 0xb18);           // resources from food on (the two before are never set), population
    if (at(p, 0) == (U32)DAT_008264c0) {
        h.loose(p, 0xb60, 0xb68);
        h.loose(p, 0xb70, 0xb78);       // the lists' first bytes, at 0xb6c and 0xb7c, are never set
        h.loose(p, 0xb80, 0xc88);       // nor is 0xc8c, which nothing seems to use
        h.loose(p, 0xc90, 0xf00);
        h.field(0xf04, at(p, 0xf04) & 0xff);        // a bool; the bytes after it are never set
    }
    return h.v;
}

class World {           // 00545ebf: the game's own checksum, with its parts by flag
public:
    int FUN_00545ebf(U32 dump, U32 flags);
};

class RTSWorld {
public:
    unsigned char *FUN_0053b889(U32 id);        // a unit, or NULL
};

extern RTSWorld DAT_00918300;

static void hash_tick(EEPhysics *physics)
{
    static U32 world;           // the map and more: not every tick, it's slow
    char line[160];
    Hash units, order, players, clock;
    U32 sum = 0, count = 0, i;
    const unsigned char *u;
    clock.add(physics->mSeed);
    clock.add(physics->mTickNumber);
    clock.add(*(U32 *)&physics->mGameTime);
    clock.add(*(U32 *)&physics->mGameTimePerTick);
    for (u = DAT_00918318; u; u = *(const unsigned char **)at(u, 8)) {
        sum += hash_unit(u);
        if (at(u, 0x30) == (U32)u)
            dump_raw("unit raw", u, 0x348);
        count++;
    }
    // what stands about without a tick of its own, trees and mines: nature's, for a dump only
    for (i = 0; dumping() && i < 0x10000; i++) {
        u = DAT_00918300.FUN_0053b889(i);
        if (u && at(u, 0x30) != (U32)u)
            hash_unit(u);
    }
    // the order the tick goes through them, last to first
    for (i = 0; i < DAT_00918ddc.mCount; i++) {
        QueueElement e;
        e.at = DAT_00918ddc.mFirst + i;
        e.queue = &DAT_00918ddc;
        order.add(id_of((const unsigned char *)*e.FUN_005f1bc6()));
    }
    for (i = 0; i < DAT_009183cc; i++)
        if (DAT_00918374[i]) {
            players.add(hash_player(DAT_00918374[i]));
            dump_raw("player raw", DAT_00918374[i],
                     at(DAT_00918374[i], 0) == (U32)DAT_008264c0 ? 0xf08 : 0xb60);
        }
    // map, area effects, calamities, continents, selections, air traffic; less what's in the other columns
    if (g_ticks % 32 == 1)
        world = ((World *)physics)->FUN_00545ebf(0, 0x35f) - physics->mSeed - DAT_00919b68 - physics->mGrantedTotal;
    int n = wsprintfA(line, "%lu\t%08lx\t%08lx\t%08lx\t%08lx\t%08lx\t%08lx\t%lu\n", g_ticks, physics->mSeed, clock.v, sum,
                      order.v, players.v, world, count);
    if (g_used + n > sizeof g_buffer)
        say("");
    CopyMemory(g_buffer + g_used, line, n);
    g_used += n;
    if (g_ticks % 64 == 0 || g_randomEvery)     // such a game may crash
        say("");
}

// --- the communications ticks ---

static void export_order(NEMessage *m)
{
    char line[1200];
    unsigned char *bytes = NULL;
    unsigned long size = 0;
    if (g_out == INVALID_HANDLE_VALUE)
        return;
    m->ExportMessage(&bytes, size);
    int n = wsprintfA(line, "order\t%lu\t%lu\t%s\t", g_ticks, (U32)m->mForce, m->GetMessageLabel());
    for (U32 i = 0; bytes && i < size && n < (int)sizeof line - 4; i++)
        n += wsprintfA(line + n, "%02x", (U32)bytes[i]);
    line[n++] = '\n';
    put(g_out, line, n);
    operator delete(bytes);
}

static void queue(EEPhysics *physics, NEMessage *m)
{
    ((TSCriticalSection *)physics->mQueueLock)->Enter();
    physics->mQueue.FUN_00402314(m);
    ((TSCriticalSection *)physics->mQueueLock)->Leave();
}

extern U32 DAT_0091943c;                // the time between autosaves

// In place of the tick's call of 005470b0, which takes the next communications
// tick from the queue and executes its orders. What the server sent is taken
// out first: its grants count only live, its orders only live or for the
// engine (pausing). Then one of ours goes in, always of TICKS_PER_CT ticks at
// 25 a second, or as many as there are to the recording's next order, with the
// orders that are due.
// In a game of several copies the server's ticks count, with their orders. Only
// how long they are is ours: the same on every machine, whatever the server made of its speed.
static void set_lengths(EEPhysics *physics)
{
    for (U32 i = 0; i < physics->mQueue.mCount; i++) {
        QueueElement e;
        e.at = physics->mQueue.mFirst + i;
        e.queue = &physics->mQueue;
        PhysicsTick *t = (PhysicsTick *)*e.FUN_005f1bc6();
        if (t->mType == PHYSICS_TICK && t->mTicks) {
            t->mTicks = (unsigned char)TICKS_PER_CT;
            t->mTicksPerSecond = (unsigned char)TICKS_PER_SECOND;
        }
    }
}

// The orders that the next call of 005470b0 will execute: as far as a tick in which time passes
static void export_next(EEPhysics *physics)
{
    U32 left = 0;
    bool isLast = false;
    for (U32 i = 0; i < physics->mQueue.mCount; i++) {
        QueueElement e;
        e.at = physics->mQueue.mFirst + i;
        e.queue = &physics->mQueue;
        NEMessage *m = *e.FUN_005f1bc6();
        if (left) {
            left--;
            if (m->mType >= GAME_MESSAGES)
                export_order(m);
        } else if (isLast || m->mType != PHYSICS_TICK) {
            break;
        } else {
            left = ((PhysicsTick *)m)->mMessages;
            isLast = ((PhysicsTick *)m)->mTicks != 0;
        }
    }
}

// The host sends the next tick at once if the simulation keeps up, and not after 350 ms. While
// somebody's answer is late, the server's own waiting stays.
static void set_pace()
{
    const U32 FAST = 8, SLOW = 1000, AHEAD = 6;     // ms, ms, communications ticks
    EEConnection *server = DAT_0091984c;
    if (!together() || !server || !server->IsServer() || server->mTuningState > 1)
        return;
    server->mSlowCount = 0;
    U32 interval = g_ended || server->mSent - server->mExecuted > AHEAD ? SLOW : FAST;
    if (server->mSendInterval != interval)
        ((NESynchronousServer *)server)->SetSendInterval(interval);
}

static bool random_is_due()
{
    static U32 last;
    if (!g_randomEvery || g_ticks < 100 || g_ticks - last < g_randomEvery)
        return false;
    last = g_ticks;
    return true;
}

static U32 random_messages(NEMessage **out, U32 room)
{
    static RandomOrder orders[16];
    U32 made = random_orders(g_randomSeed, g_randomWithout, together(), orders, min(room, 16));
    for (U32 i = 0; i < made; i++)
        out[i] = NEMessage::ConvertMemoryToMessage(orders[i].bytes);
    return made;
}

void EEPhysics::replay_take()
{
    static NEMessage *due[1024];
    U32 count = 0, taken = 0, i;
    if (!on()) {
        FUN_005470b0();
        return;
    }
    if (together()) {
        DAT_0091943c = 0;
        // one that came in between would keep the server's length
        ((TSCriticalSection *)mQueueLock)->Enter();
        set_lengths(this);
        if (!mTicksLeft)
            export_next(this);
        FUN_005470b0();
        ((TSCriticalSection *)mQueueLock)->Leave();
        return;
    }
    // An order to save waits for the server's pause between two communications
    // ticks, and there is none here: now, on the same tick every time. The game
    // orders its autosaves by way of another thread, on any tick: none.
    DAT_0091943c = 0;
    FUN_005478bb();
    TSCriticalSection *lock = (TSCriticalSection *)mQueueLock;
    lock->Enter();
    while (mQueue.mCount) {
        QueueElement first;
        mQueue.FUN_005e7d54(&first);
        NEMessage *m = *first.FUN_005f1bc6();
        mQueue.FUN_00662a5f();
        if (m->mType == PHYSICS_TICK) {
            g_granted += ((PhysicsTick *)m)->mTicks;
            taken++;
            ((UReferenceCounter *)m)->Dereference();
        } else if ((m->mType < GAME_MESSAGES || g_take) && count < 512)
            due[count++] = m;
        else
            ((UReferenceCounter *)m)->Dereference();
    }
    // The lock stays ours until our tick is in: the server's thread could put
    // one of its own before it, of 44 ticks a second.
    U32 ticks = TICKS_PER_CT;
    for (; g_next < g_orderCount && g_orders[g_next].tick <= g_ticks && count < 1024; g_next++) {
        NEMessage *m = NEMessage::ConvertMemoryToMessage(g_orders[g_next].bytes);
        if (!m)
            continue;
        m->mForce = g_orders[g_next].force;
        due[count++] = m;
    }
    if (random_is_due()) {
        U32 made = random_messages(due + count, 1024 - count);
        while (made--)
            due[count++]->mForce = true;
    }
    if (g_next < g_orderCount && g_orders[g_next].tick - g_ticks < ticks)
        ticks = g_orders[g_next].tick - g_ticks;
    if (g_live) {
        if (g_granted < ticks)
            ticks = g_granted;
        g_granted = ticks == g_granted ? 0 : min(g_granted - ticks, 4 * TICKS_PER_CT);
    }
    if (!ticks && !count && !taken) {
        lock->Leave();
        return;
    }
    unsigned char bytes[11] = { 0, PHYSICS_TICK, 0xff, 0xff };
    *(U32 *)(bytes + 4) = count;
    bytes[8] = (unsigned char)ticks;
    PhysicsTick *t = (PhysicsTick *)NEMessage::ConvertMemoryToMessage(bytes);
    t->mTicksPerSecond = (unsigned char)TICKS_PER_SECOND;
    U32 executed = DAT_0091984c->mExecuted;
    queue(this, (NEMessage *)t);
    for (i = 0; i < count; i++) {
        if (due[i]->mType >= GAME_MESSAGES)
            export_order(due[i]);
        queue(this, due[i]);
    }
    lock->Leave();
    FUN_005470b0();
    DAT_0091984c->mExecuted = executed + taken;     // the server counts its own
}

// In place of 00547365: it sends the statistics to everybody when the clock says so.
void EEPhysics::replay_statistics()
{
    if (!on())
        FUN_00547365();
}

// In place of the tick (slot +0x20). Replaying, as many as there is time for:
// the world's lock is left now and then, for the threads that wait for it.
// A line `storm TICK KIND` of the recording: the game itself never makes one any more (docs/BUGS.md)
static void make_storms()
{
    DAT_00918e28->FUN_005244a9(true);           // off without the dialog of a game's settings, and after loading
    for (const char *p = g_text; *p; p = next_line(p)) {
        if (!begins(p, "storm"))
            continue;
        const char *q = p + 6;
        EEEnvironmentManager *weather = DAT_00918e28;
        if (number(q, 10) != g_ticks)
            continue;
        U32 count = weather->mFirst ? weather->mLast - weather->mFirst : 0;
        EEEMStorm **storms = (EEEMStorm **)operator new(4 * (count + 1));
        for (U32 i = 0; i < count; i++)
            storms[i] = weather->mFirst[i];
        storms[count] = new EEEMStorm(number(q, 10), weather);
        operator delete(weather->mFirst);
        weather->mFirst = storms;
        weather->mLast = weather->mEnd = storms + count + 1;
    }
}

// The line `triggers TICK BYTES` of the recording: a scenario's, for this game, as the editor's
// "triggers only" loads them (0058d34e). tools/replay.py makes the bytes.
static void load_triggers()
{
    const char *p = field("triggers");
    if (number(p, 10) != g_ticks)
        return;
    g_triggers = false;
    unsigned char *bytes = (unsigned char *)operator new(lstrlenA(p));
    FSMemoryFile file(bytes, unhex(p, bytes) - bytes, 1000, true);
    EEScenarioManager *manager = *(EEScenarioManager **)((char *)&DAT_00918300 + 0xb24);
    if (manager->FUN_005a3dfa(0, 231, (FSFile *)&file))
        finish("triggers");
}

static void send_random();
static void send_recorded();

void EEPhysics::replay_tick()
{
    if (!on() || !mRunning) {
        FUN_00546c63();
        return;
    }
    set_pace();
    if (g_ended)
        return;
    U32 start = TMGetTime(), turns = 0;       // when taking the game's own orders, not too far ahead of them
    if (!g_begun)
        g_begun = start;
    do {
        U32 before = mTickNumber;
        if (g_storms)
            make_storms();
        if (g_triggers)
            load_triggers();
        FUN_00546c63();
        if (mTickNumber != before) {
            g_ticks++;
            next_dump();
            hash_tick(this);
            if (g_end && g_ticks >= g_end)
                finish("ticks");
            if (together() && !g_ended && random_is_due())
                send_random();
            if (g_people && g_ordersToo && !g_ended)
                send_recorded();
        } else if (together()) {
            say("");            // for who watches; and the next tick comes over the network
            Sleep(1);
        }
        if (mOver && !g_ended)
            finish("over");
        set_pace();
        if (g_ended)
            return;
    } while (!g_live && mRunning && TMGetTime() - start < 100 && !(g_take && ++turns >= 20));
}

// --- the seed ---

class EEMStartLoading {
public:
    void FUN_004bee57();
    void replay_execute();
    U32 mUnknown00[5];
    U32 mSeed;          // +0x14
};

void EEMStartLoading::replay_execute()
{
    if (on() && g_haveSeed)
        mSeed = g_seed;
    if (on() && g_dump != INVALID_HANDLE_VALUE) {
        U32 first = g_dumpFirst;
        g_dumpFirst = 0;
        for (U32 i = 0; i < 0x410; i += 0x38) {
            Object settings("settings", i / 0x38);
            settings.range(DAT_0091881c, i, min(i + 0x34, 0x40c));
        }
        g_dumpFirst = first;
    }
    FUN_004bee57();
}

// --- drawing ---

class EEGraphics {
public:
    void FUN_0051015d(int, int);
    void replay_frame(int, int);
};

void EEGraphics::replay_frame(int a, int b)
{
    if (on() && !g_draw && !g_live && g_ticks)
        return;
    FUN_0051015d(a, b);
}

// --- the start ---

class __declspec(dllimport) UWideString {
public:
    UWideString(const char *);
    virtual ~UWideString();
    UWideString &operator=(const UWideString &);
    U32 mUnknown04[4];
};

class UIForm;
class __declspec(dllimport) UIManager {
public:
    UIForm *GetFormByID(unsigned long) const;
    long Push(UIForm *);
    char mUnknown00[0x13c];
    bool mUnknown13c;
};

class Slot {            // a player in the settings, 0x38 bytes
public:
    void FUN_0052478b();        // the defaults
    U32 mType;                  // 0 computer, 1 this machine's, 3 open, 4 closed
    U32 mUnknown04;
    UWideString mName;          // +0x08
    float mPing;
    U32 mIndex;                 // +0x20
    U32 mColor;                 // +0x24
    U32 mTeam;
    U32 mCivilization;          // +0x2c
    U32 mUnknown30;
    bool mLocal;                // +0x34
    bool mReady;
    bool mUnknown36;
};

class Settings {
public:
    void FUN_00524b8f(const void *);    // a copy, within the limits
    void FUN_00524ed6();                // a scenario's defaults
    Slot mSlots[16];
};

class EEServer {
public:
    virtual void Delete(int);
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual long SendAnywhere(NEMessage *, unsigned char);      // guaranteed
    virtual long ProcessLocalUserInput(NEMessage *, unsigned char);
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void s10();
    virtual void s11();
    virtual void s12();
    virtual void s13();
    virtual void s14();
    virtual void Start();       // +0x3c
    EEServer *FUN_004c2536(const UWideString &, U32, int, int, int, int);
};

class StartLoading {
public:
    void FUN_00522dfc(unsigned char players, U32 seed);
    U32 mUnknown00[6];
};

extern UIManager *gUIManager;
extern unsigned char DAT_00918eac[];    // the settings of the last game, from the registry
extern U32 DAT_00918bf4;                // the settings' kind of game: 0 random map, 1 scenario, 2 saved, 4 a campaign's
extern bool DAT_00918c24;
extern UWideString DAT_00919308;        // the player's name, for games without WON's lobby
extern unsigned char DAT_00918c20[];    // the settings' cheat codes
extern bool DAT_00917998;
extern U32 DAT_00919420;
extern U32 DAT_008a55f0[16];            // colours by slot
extern U32 DAT_00917968;
unsigned char FUN_00522a36(const char *);

// The recording's, by the host. To save or load, everybody has to be asked, and waited for
static void send_recorded()
{
    const unsigned char LOAD_OR_SAVE = 0x64;
    for (; g_next < g_orderCount && g_orders[g_next].tick <= g_ticks; g_next++) {
        NEMessage *m = NEMessage::ConvertMemoryToMessage(g_orders[g_next].bytes);
        if (m && m->mType == LOAD_OR_SAVE)
            ((NESynchronousServer *)DAT_0091984c)->SendToAllAndWait(m, 15000, 12);
        else if (m)
            ((EEServer *)DAT_0091984c)->SendAnywhere(m, 0xff);
    }
}

// This machine's player, as the interface sends his orders. Of a client's only ten a second pass, by the clock
static void send_random()
{
    const U32 THROTTLED_INPUTS = 0xc8;          // NESynchronousClient's count
    NEMessage *orders[16];
    U32 made = random_messages(orders, 16);
    for (U32 i = 0; i < made; i++) {
        if (DAT_0091984c->IsClient())
            *(U32 *)((char *)DAT_0091984c + THROTTLED_INPUTS) = 0;
        ((EEServer *)DAT_0091984c)->SendAnywhere(orders[i], 0xff);
    }
}

class EEAJoinOrHostAGame {
public:
    EEAJoinOrHostAGame *FUN_00402b1e(S32 kind, const UWideString &player, const UWideString &game);
    void FUN_00402bb8();        // does it
    U32 mUnknown00[14];
};

void FUN_0067e1d6();            // the lobby's: starts the game with who is there

// This machine's name, as the host's list has it: P1 is the host
static UWideString player_name(U32 place)
{
    char name[8];
    wsprintfA(name, "P%lu", place + 1);
    return UWideString(name);
}

static DWORD WINAPI start_when_all_are_there(void *)
{
    Settings *settings = (Settings *)DAT_0091881c;
    for (U32 i = 0; i < g_people; Sleep(100))
        while (i < g_people && settings->mSlots[i].mReady)
            i++;
    Sleep(500);
    FUN_0067e1d6();
    return 0;
}

// As the game's own lobby does it once all is agreed on: the host has the list
// of players already, and who connects gets the place with his name.
static void play_together()
{
    const S32 JOIN = 3, HOST = 4;
    DAT_00919308 = player_name(g_people ? 0 : g_number);        // the world knows this machine's player by it
    EEAJoinOrHostAGame *action = (EEAJoinOrHostAGame *)operator new(sizeof(EEAJoinOrHostAGame));
    action->FUN_00402b1e(g_people ? HOST : JOIN, player_name(g_people ? 0 : g_number),
                         UWideString(g_people ? "TerranDomain" : g_address));
    action->FUN_00402bb8();
    gUIManager->mUnknown13c = false;
    if (!g_people)
        return;
    if (!DAT_0091984c || !((bool *)DAT_0091984c)[0x201])
        finish("no server");
    DAT_00918c20[0] = DAT_00918eac[0x404];      // cheat codes, which it has turned off
    CloseHandle(CreateThread(NULL, 0, start_when_all_are_there, NULL, 0, NULL));
}

static void word(char *out, U32 size, const char *line)
{
    U32 n = 0;
    while (line[n] && line[n] != '\n' && line[n] != '\r' && line[n] != '\t' && n < size - 1) {
        out[n] = line[n];
        n++;
    }
    out[n] = 0;
}

// In place of WinMain's call that handles the switches: the recording's game,
// the way loadgame (00521f94), a scenario (005d77db) and the lobby (005c9b91)
// start one.
unsigned char replay_start(const char *command)
{
    char name[MAX_PATH];
    const char *p = on() ? field("start") : NULL;
    if (!p)
        return FUN_00522a36(command);
    word(name, sizeof name, p);
    U32 kind = name[0] == 'r' ? 0 : name[0] == 'c' ? 4 : name[1] == 'c' ? 1 : 2;       // random, campaign, scenario, saved
    Settings *settings = (Settings *)DAT_0091881c;
    if (!kind) {
        if (together())             // these are what the game copies then
            settings = (Settings *)DAT_00918eac;
        else
            settings->FUN_00524b8f(DAT_00918eac);
        U32 computers = 1, people = max(g_people, 1);
        p = field("computers");
        if (p)
            computers = number(p, 10);
        for (U32 i = 0; i < 16; i++) {
            Slot &s = settings->mSlots[i];
            s.mType = i < people ? 1 : i < people + computers ? 0 : 4;
            if (i < people && together())
                s.mName = player_name(i);
            s.mIndex = i;
            s.mColor = DAT_008a55f0[i];
            s.mCivilization = 5;
            s.mLocal = i == 0;
            s.mReady = 0;
            s.mUnknown36 = 1;
        }
        if (together()) {
            play_together();
            gUIManager->Push(gUIManager->GetFormByID(0xc));
            return 1;
        }
    } else {
        settings->FUN_00524ed6();
        p = field("file");
        word(name, sizeof name, p ? p : "");
        *(UWideString *)(DAT_0091881c + 0x3a8) = UWideString(name);
        p = field("campaign");              // its archive's name: the game opens it (0052599b)
        if (p) {
            word(name, sizeof name, p);
            *(UWideString *)(DAT_0091881c + 0x380) = UWideString(name);
        }
        DAT_00917968 = 2;
    }
    DAT_00918bf4 = kind;
    DAT_00918c24 = false;
    DAT_00917998 = false;
    EEServer *server = (EEServer *)operator new(0x350);
    server->FUN_004c2536(UWideString("EEName"), DAT_00919420, 0, 0, 1, 1);
    // Another game on this machine has the one port every game listens on
    // (tcp:10002147). The server is then half made, and the game would crash.
    if (!((bool *)server)[0x201])
        finish("no server");
    DAT_0091984c = (EEConnection *)server;
    server->Start();
    ((bool *)server)[0x335] = false;
    ((bool *)server)[0x202] = false;
    ((bool *)server)[0x336] = true;
    gUIManager->mUnknown13c = false;
    StartLoading *m = (StartLoading *)operator new(0x18);
    m->FUN_00522dfc(1, g_seed);
    server->ProcessLocalUserInput((NEMessage *)m, 0xff);
    gUIManager->Push(gUIManager->GetFormByID(0xc));
    return 1;
}

// --- the user's number format ---

extern "C" __declspec(dllimport) char *__cdecl setlocale(int, const char *);

class MainLoop {
public:
    int FUN_0065ff57();
    int replay_locale();
};

// In the main loop, after its setlocale(LC_NUMERIC, "English") (00660456). With
// Microsoft's C library that takes the user's own separators if English is the
// user's locale; Wine's doesn't. TD_REPLAY_COMMA=1 makes it so here.
int MainLoop::replay_locale()
{
    char value[8];
    if (GetEnvironmentVariableA("TD_REPLAY_COMMA", value, sizeof value) && value[0] == '1')
        trace_write(setlocale(4, "German"));
    return FUN_0065ff57();
}
