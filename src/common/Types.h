// The integers of the original's signatures. In VC6 they are long, which the
// exported names record (K is unsigned long, J is long); the port's compilers
// have a 64-bit long, so there they are int. 32 bits everywhere.
#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#ifdef PORT
typedef unsigned int U32;
typedef int S32;
#else
typedef unsigned long U32;
typedef long S32;
#endif
typedef unsigned short U16;

// Before a parameter that the function only reads, where the original's name has no const and
// callers pass temporaries: VC6 binds these to any reference, other compilers don't.
#ifdef PORT
#define UNCHANGED const
#else
#define UNCHANGED
#endif

#endif
