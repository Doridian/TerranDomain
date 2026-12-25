// Functions that give way to one of the test's for as long as it runs. Each
// test has a process of its own, so nothing has to be put back.
#ifndef TESTS_EE_REPLACE_H
#define TESTS_EE_REPLACE_H

#include "../difftest/Difftest.h"

static void WriteJump(void *from, void *to)
{
    DWORD old;
    VirtualProtect(from, 5, PAGE_EXECUTE_READWRITE, &old);
    *(char *)from = (char)0xe9;
    *(U32 *)((char *)from + 1) = (U32)to - ((U32)from + 5);
}

// A function that nobody has written gives way to one of ours: both sides call
// the original's. The program is always at its own addresses.
static void Replace(U32 address, void *by)
{
    WriteJump((void *)address, by);
}

// One that's written, on this side
static void Replace(Test &t, const char *name, void *by)
{
    void (*function)();
    t.Find(name, function);
    WriteJump((void *)function, by);
}

#endif
