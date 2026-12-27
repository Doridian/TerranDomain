// The members of the library's vectors that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL"): those of plain values. Those of
// a type that the linker folded with another's aren't here.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_ASSIGN

#include "../common/Types.h"
#include "GEModelLegacy.h"
#include "NESynchronousServer.h"
#include "SESoundManager.h"

#include "VectorInstances.h"

typedef Corner Item1;
typedef std::vector<Item1> Vector1;

typedef U32 Item2;
typedef std::vector<Item2> Vector2;

typedef NEPendingMessage Item3;
typedef std::vector<Item3> Vector3;

typedef SESoundManager::OneShotSound Item4;
typedef std::vector<Item4> Vector4;

INSERT(1)
INSERT(2)
INSERT(3)
INSERT(4)
ASSIGN(1)
ASSIGN(2)
ASSIGN(3)
ASSIGN(4)
COPY(1)
COPY(2)
COPY(3)
COPY(4)

#endif
