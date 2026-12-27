// Stand-ins for what a function under test calls: each writes down its name and
// its arguments, and answers at random. For functions with many callees, of
// which the order and the arguments are what matters.
//
// What it's given and gives back is a string: a letter for each argument (not
// for this), then after ':' one for the result.
//   i a number   s a short one   b a bool   f a float   m where a GETransformation is   l where a GE3DPoint is   x a GE2DPoint
//   q a GERectangle   c a GEColor
//   t a U2DPoint<S32>   u one of the things   p a pointer that isn't written down
//   L, T: the same as l and t, and it's set; B, F, U: a bool, a float or one of the things that is set
//   results: v nothing   b a bool   r 0 to 3   f a float from -1 to 1   d one from 0 to 200
//            o one of sOthers
//            u one of the things or NULL   w one of the things   n NULL   g sGiven   h this, with sMade's functions
// A function that isn't a member starts with '_'. One that starts with '@' says
// first which of the things it was called for.
#ifndef TESTS_EE_WATCH_H
#define TESTS_EE_WATCH_H

#include "Replace.h"
#include "SmallWorld.h"

static Test *sTest;
static void *sGiven;                    // what g gives
static void *sOthers[3];                // one of which o gives
static U32 sMade[0x100];                // the virtual functions of what h makes

// which of the things it is, as pointers aren't the same on both sides
static void PutThing(Test &t, void *unit)
{
    S32 i;
    for (i = 0; i < kThings && (void *)(EEComplexUnit *)sThings[i] != unit; i++)
        ;
    t.Put(unit == NULL ? -1 : i);
}

struct Watched {
    const char *mName;
    const char *mWhat;
    bool mSaysWhose;
};

static Watched sWatched[200];
static U32 sWatchedCount;

static void NoteArguments(const Watched &watched, U32 *arguments)
{
    Test &t = *sTest;
    t.Put(watched.mName);
    for (const char *what = watched.mWhat; *what != ':'; what++) {
        void *pointer = (void *)*arguments;
        switch (*what) {
        case '_':
            continue;
        case 'i':
        case 'f':
            t.Put(*arguments);
            break;
        case 's':
            t.Put(*arguments & 0xffff);
            break;
        case 'm':
            t.Put(pointer, sizeof(GETransformation));
            break;
        case 'b':
            t.Put((*arguments & 0xff) != 0);
            break;
        case 'l':
            t.Put(pointer, sizeof(GE3DPoint));
            break;
        case 'q':
            t.Put(pointer, sizeof(GERectangle));
            break;
        case 'c':
            t.Put(pointer, sizeof(GEColor));
            break;
        case 'x':
        case 't':
            t.Put(pointer, 8);
            break;
        case 'u':
            PutThing(t, pointer);
            break;
        case 'L':
            t.Put(pointer, sizeof(GE3DPoint));
            ((GE3DPoint *)pointer)->SetXYZ(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(-1.0f, 4.0f));
            break;
        case 'T':
            ((U2DPoint<S32> *)pointer)->SetXY(t.Random(0, 8), t.Random(0, 8));
            break;
        case 'B':
            *(bool *)pointer = t.OneIn(2);
            break;
        case 'F':
            *(float *)pointer = t.RandomFloat(-1.0f, 1.0f);
            break;
        case 'U':
            *(EEUnit **)pointer = sThings[t.Random(0, kThings - 1)];
            break;
        }
        arguments++;
    }
}

static U32 Answer(const Watched *watched, U32 *arguments, void *object)
{
    Test &t = *sTest;
    if (watched->mSaysWhose)
        PutThing(t, object);
    NoteArguments(*watched, arguments);
    switch (*(strchr(watched->mWhat, ':') + 1)) {
    case 'b':
        return t.OneIn(2) ? 0xcdcdcd01 : 0xcdcdcd00;
    case 'r':
        return t.Random(0, 3);
    case 'u':
        return t.OneIn(4) ? 0 : (U32)(EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
    case 'w':
        return (U32)(EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
    case 'g':
        return (U32)sGiven;
    case 'o':
        return (U32)sOthers[t.Random(0, 2)];
    case 'h':
        *(U32 **)object = sMade;
        return (U32)object;
    }
    return 0;
}

static double AnswerFloat(const Watched *watched, U32 *arguments, void *object)
{
    if (watched->mSaysWhose)
        PutThing(*sTest, object);
    NoteArguments(*watched, arguments);
    return strchr(watched->mWhat, ':')[1] == 'd' ? sTest->Random(0, 200) * 0.5 : sTest->RandomFloat(-1.0f, 1.0f);
}

// the stand-in for a function, for a table of virtual ones
static void *Watch(const char *name, const char *what)
{
    static unsigned char sCode[200][32];
    unsigned char *code = sCode[sWatchedCount];
    Watched *watched = &sWatched[sWatchedCount++];
    DWORD old;
    watched->mSaysWhose = *what == '@';
    if (watched->mSaysWhose)
        what++;
    const char *end = strchr(what, ':');
    bool isMember = *what != '_';
    void *answer = end[1] == 'f' || end[1] == 'd' ? (void *)AnswerFloat : (void *)Answer;

    watched->mName = name;
    watched->mWhat = what;
    // lea eax, [esp + 4]; push ecx; push eax; push watched; call answer; add esp, 12; ret
    static const unsigned char kStart[] = { 0x8d, 0x44, 0x24, 0x04, 0x51, 0x50, 0x68 };
    memcpy(code, kStart, 7);
    *(void **)(code + 7) = watched;
    code[11] = 0xe8;
    *(U32 *)(code + 12) = (U32)answer - (U32)(code + 16);
    code[16] = 0x83;
    code[17] = 0xc4;
    code[18] = 12;
    code[19] = 0xc2;
    *(U16 *)(code + 20) = isMember ? (U16)((end - what) * 4) : (U16)0;
    VirtualProtect(code, sizeof(sCode[0]), PAGE_EXECUTE_READWRITE, &old);
    return code;
}

// in the place of a function, on this side
static void Watch(Test &t, const char *name, const char *what) { Replace(t, name, Watch(name, what)); }

// and of one that nobody has written yet
static void Watch(U32 address, const char *name, const char *what) { Replace(address, Watch(name, what)); }

// The virtual functions of a class: the original's, with its type, on both
// sides. A test puts its own in the place of some.
class Virtuals {
public:
    void Copy(const char *table, U32 count) { memcpy(mAll, (U32 *)Original(table) - 1, (count + 1) * 4); }
    void Fill(void *function)
    {
        for (S32 i = 1; i < 0x101; i++)
            mAll[i] = (U32)function;
    }
    void Set(U32 index, void *function) { mAll[index + 1] = (U32)function; }
    template <class T>
    void Give(T *object) { *(U32 **)object = mAll + 1; }

private:
    U32 mAll[0x101];
};

// what isn't a pointer of a unit's: all of its numbers
static void PutUnit(Test &t, EEComplexUnit *unit)
{
    t.Put(&unit->mCruiseAltitude, (char *)&unit->mUnknown347 + 1 - (char *)&unit->mCruiseAltitude);
    t.Put(&unit->mAngularVelocity, sizeof(unit->mAngularVelocity));
    t.Put(&unit->mUnknown188, sizeof(unit->mUnknown188));
    t.Put(&unit->mUnknown118, sizeof(unit->mUnknown118));
}

#endif
