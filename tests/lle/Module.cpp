// What our lle takes from the original's: the tables of UMath (a port computes
// them), and PKWARE's library.
#include "../difftest/Difftest.h"
#include "../../src/lle/Pkware.h"

#include <string.h>

void operator delete[](void *memory) { operator delete(memory); }
void *operator new[](size_t size) { return operator new(size); }

extern const float sArcCosines[32768 + 1] = { 0.0f };
extern const float sCosines[16384 + 1] = { 0.0f };

static unsigned (*sImplode)(PkwareRead, PkwareWrite, char *, void *, unsigned *, unsigned *);
static unsigned (*sExplode)(PkwareRead, PkwareWrite, char *, void *);

unsigned implode(PkwareRead read, PkwareWrite write, char *work, void *parameter, unsigned *type,
                 unsigned *dictionarySize)
{
    return sImplode(read, write, work, parameter, type, dictionarySize);
}

unsigned explode(PkwareRead read, PkwareWrite write, char *work, void *parameter)
{
    return sExplode(read, write, work, parameter);
}

static void Fill(const float *ours, const char *name, U32 size)
{
    DWORD old;
    VirtualProtect((void *)ours, size, PAGE_READWRITE, &old);
    memcpy((void *)ours, Original(name), size);
}

void SetUp()
{
    Fill(sArcCosines, "sArcCosines", sizeof(sArcCosines));
    Fill(sCosines, "sCosines", sizeof(sCosines));
    *(void **)&sImplode = Original("implode");
    *(void **)&sExplode = Original("explode");
}
