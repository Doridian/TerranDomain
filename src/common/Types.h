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
// A cast to float doesn't round either as long as the value stays in the register: there it's (KEPT), too.
// Constants are different: VC6 works out an expression of them itself, and rounds it to a float: (float)(1.0f / kPi).
// It also divides by a constant by multiplying with that: x / 0.9f is written x * (float)(1.0f / 0.9f).
//
// PASSED: a float parameter that a function changes in the register. It arrives rounded, and isn't after that.
// KEPT_OF(T): in a template, T, and KEPT where that is float.
// tools/kept.py finds both in VC6's listing.
#ifdef PORT
typedef double KEPT;
template<class T> struct Kept { typedef T Type; };
template<> struct Kept<float> { typedef double Type; };
#define KEPT_OF(T) typename Kept<T>::Type

class PASSED {
public:
    PASSED(double value) { mValue = (float)value; }
    PASSED &operator=(double value) { mValue = value; return *this; }

    operator double() const { return mValue; }
    operator double &() { return mValue; }

private:
    double mValue;
};
#else
#define KEPT float
#define KEPT_OF(T) T
#define PASSED float
#endif

#endif
