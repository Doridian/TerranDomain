// A check at compile time, for VC6 and the port's compilers alike.
#ifndef COMMON_STATICASSERT_H
#define COMMON_STATICASSERT_H

#define STATIC_ASSERT(name, condition) typedef char StaticAssert_##name[(condition) ? 1 : -1]

// The original's size of a class. The port's pointers are wider: not checked there.
#ifdef PORT
#define ASSERT_SIZE(type, size) STATIC_ASSERT(type, true)
#else
#define ASSERT_SIZE(type, size) STATIC_ASSERT(type, sizeof(type) == (size))
#endif

#endif
