// All memory is 0 at first (docs/PORT.md): the original reads some of what it never sets, and a game mustn't depend on
// what was there before.
#include <new>
#include <stdlib.h>

void *operator new(size_t size)
{
    void *memory = calloc(1, size != 0 ? size : 1);
    if (memory == NULL)
        throw std::bad_alloc();
    return memory;
}

void *operator new[](size_t size) { return operator new(size); }
void operator delete(void *memory) noexcept { free(memory); }
void operator delete[](void *memory) noexcept { free(memory); }
void operator delete(void *memory, size_t) noexcept { free(memory); }
void operator delete[](void *memory, size_t) noexcept { free(memory); }
