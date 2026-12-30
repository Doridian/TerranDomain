// Functions that give way to one of the test's for as long as it runs. Each
// test has a process of its own, so nothing has to be put back.
#ifndef TESTS_EE_REPLACE_H
#define TESTS_EE_REPLACE_H

#include "../difftest/Difftest.h"

#ifdef PORT

#include <sys/mman.h>
#include <unistd.h>

// Where the compiler has put a copy of the function into its caller, that one
// stays: such a test is only for Wine. x86-64 only.
static void WriteJump(void *from, void *to)
{
    char code[5];               // functions can be 8 bytes apart; the program isn't larger than a jump
    S32 distance = (S32)((char *)to - ((char *)from + 5));
    code[0] = (char)0xe9;
    memcpy(code + 1, &distance, 4);
    size_t page = sysconf(_SC_PAGESIZE);
    char *start = (char *)((UPTR)from & ~(UPTR)(page - 1));
    mprotect(start, (char *)from + sizeof(code) - start, PROT_READ | PROT_WRITE | PROT_EXEC);
    memcpy(from, code, sizeof(code));
}

#else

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

#endif

// One that's written, on this side
static void Replace(Test &t, const char *name, void *by)
{
    WriteJump(t.Address(name), by);
}

#endif
