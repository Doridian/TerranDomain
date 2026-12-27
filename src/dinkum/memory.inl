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
struct nothrow_t {};
extern __declspec(dllimport) const nothrow_t nothrow;
}
void *__cdecl operator new(size_t size, const std::nothrow_t &) throw();      // NULL when there is none

namespace std {

// what the library calls when its checks fail: a file, a line and the condition
extern __declspec(dllimport) void (*gPointerToAssertFunction)(const char *, unsigned long, const char *);

struct forward_iterator_tag {};
struct bidirectional_iterator_tag {};
struct random_access_iterator_tag {};

template <class T, class U>
inline void Construct(T *at, const U &value)
{
    new ((void *)at) T(value);
}

template <class T>
inline void Destroy(T *at)
{
    at->~T();
}

// empty, but a container has it as its first member, a byte
template <class T>
class allocator {
public:
    T *allocate(size_t count, const void *) { return (T *)operator new(count * sizeof(T)); }
    void deallocate(void *at, size_t) { operator delete(at); }
    void construct(T *at, const T &value) { Construct(at, value); }
    void destroy(T *at) { Destroy(at); }
};

// how many there are, added to count
template <class It, class Size>
inline void Distance(It first, It last, Size &count, random_access_iterator_tag)
{
    count += last - first;
}

template <class It, class Size>
inline void Distance(It first, It last, Size &count, bidirectional_iterator_tag)
{
    for (; first != last; ++first)
        ++count;
}

template <class It, class Size>
inline void Distance(It first, It last, Size &count)
{
    Distance(first, last, count, IteratorCategory(first));
}

template <class It, class T>
inline void fill(It first, It last, const T &value)
{
    for (; first != last; ++first)
        *first = value;
}

template <class In, class Out>
inline Out copy_backward(In first, In last, Out to)
{
    while (first != last)
        *--to = *--last;
    return to;
}

}

#endif
