// What the test program of the renderer needs besides its sources.
#include "../difftest/Difftest.h"

void operator delete[](void *memory) { operator delete(memory); }
void *operator new[](size_t size) { return operator new(size); }

void SetUp() {}
