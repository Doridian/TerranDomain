// The probe in the simulation's tick (docs/HOOK.md, config/ee/probes.tsv).

#include <windows.h>
#include "../hook.h"
#include "../../src/lle/LLEApi.h"

LLE_API U32 TMGetTime();

class EEPhysics {       // only what the probe reads (docs/OBJECTS.md)
public:
    void FUN_00545c8f();
    void probe_tick();

private:
    U32 mVtable;
    U32 mUnknown04[0x16];
    U32 mTicks;         // +0x5c: the calls of the tick, with those that had no grant
    U32 mUnknown60[0x12];
    U32 mStart;         // +0xa8: TMGetTime at this tick's start
};

// In place of the tick's last call, so once for every tick that simulated
// something, after all of it: the tick's number, the calls of the tick
// function so far, when it started, and how long it took (TMGetTime's ms).
void EEPhysics::probe_tick()
{
    static U32 number;
    char line[64];
    FUN_00545c8f();
    wsprintfA(line, "%lu\t%lu\t%lu\t%lu\r\n", ++number, mTicks, mStart, TMGetTime() - mStart);
    trace_write(line);
}
