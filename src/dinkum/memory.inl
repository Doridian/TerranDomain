// What the stand-ins for Dinkumware's containers share (see vector).
#ifndef DINKUM_MEMORY
#define DINKUM_MEMORY

// a container or template in or under an exported class; an iterator's -> where
// T is no class
#pragma warning(disable: 4251 4275 4284)

#include <new.h>
#include <stddef.h>

// declared, these are what new[] and delete[] call; VC6's own headers don't
void *operator new[](size_t size);
void operator delete[](void *memory);

namespace std {

// empty, but a container has it as its first member, a byte
template <class T>
class allocator {
};

}

#endif
