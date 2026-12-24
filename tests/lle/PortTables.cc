// The tables a port computes for UMath, written as they are in memory:
// tools/difftest.py compares them with the original's.
#include "../../src/lle/UMathTables.h"

#include <stdio.h>

int main()
{
    fwrite(sArcCosines, sizeof(float), kArcCosines + 1, stdout);
    fwrite(sCosines, sizeof(float), kCosines + 1, stdout);
    return 0;
}
