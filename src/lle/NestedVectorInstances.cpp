// The members of the library's vectors that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL"): those of vectors, and of the few
// objects whose destructors insert calls from a level deeper. Those of
// a type that the linker folded with another's aren't here.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_ASSIGN

#include "../common/Types.h"
#include "GEBoundingBox.h"
#include "GEModelLegacy.h"
#include "GETerrainMesh.h"

#include "VectorInstances.h"

typedef GETerrainMesh::GETMMaterial Item1;
typedef std::vector<Item1> Vector1;

typedef std::vector<U32> Item2;
typedef std::vector<Item2> Vector2;

typedef NewMaterial Item3;
typedef std::vector<Item3> Vector3;

typedef std::vector<GEBoundingBox> Item4;
typedef std::vector<Item4> Vector4;

typedef SplitVertex Item5;
typedef std::vector<Item5> Vector5;

typedef MaterialVertices Item6;
typedef std::vector<Item6> Vector6;

INSERT(1)
INSERT(2)
INSERT(3)
INSERT(4)
INSERT(5)
INSERT(6)
ASSIGN(1)
ASSIGN(2)
COPY(1)
COPY(2)

#endif
