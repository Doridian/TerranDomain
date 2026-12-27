// The members of the library's vectors that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL"): those of bytes. Those of
// a type that the linker folded with another's aren't here.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_ASSIGN
#define DINKUM_BYTES

#include "../common/Types.h"

#include "VectorInstances.h"

typedef unsigned char Item1;
typedef std::vector<Item1> Vector1;

INSERT(1)
ASSIGN(1)
COPY(1)

#endif
