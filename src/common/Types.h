// The integers of the original's signatures. In VC6 they are long, which the
// exported names record (K is unsigned long, J is long); the port's compilers
// have a 64-bit long, so there they are int. 32 bits everywhere.
#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#ifdef PORT
#include <stdint.h>

typedef unsigned int U32;
typedef int S32;
typedef uintptr_t UPTR;         // a number that holds a pointer
typedef intptr_t SPTR;
#else
typedef unsigned long U32;
typedef long S32;
typedef unsigned long UPTR;
typedef long SPTR;
#endif
typedef unsigned short U16;

// Before a parameter that the function only reads, where the original's name has no const and
// callers pass temporaries: VC6 binds these to any reference, other compilers don't.
#ifdef PORT
#define UNCHANGED const
#else
#define UNCHANGED
#endif

// A float that VC6 had in a register of the FPU, where it isn't rounded: a local variable, what a function
// returns, a parameter of an inline function. The port computes in doubles and rounds where a float is
// stored, so there it's a double. A parameter also needs it where there is an overload for a S32, as the
// port's sums and products of floats are doubles (docs/PORT.md, "Floating point").
#ifdef PORT
typedef double KEPT;
#else
#define KEPT float
#endif

// A parameter that the function changes, and VC6 had the changed one in a register. It arrives as a float, so
// the port goes on with a copy:    KEPT Cos(float GIVEN(angle)) { TAKE(angle); while (angle < -PI) ...
#ifdef PORT
#define GIVEN(name) name##Given
#define TAKE(name) double name = name##Given
#else
#define GIVEN(name) name
#define TAKE(name)
#endif

#endif
