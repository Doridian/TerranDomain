// The members of the library's vectors that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL"): those of vectors and what has them,
// where they are done as for ObjectVectorInstances.cpp's, but operator= calls that of vectors of plain values. Those of
// a type that the linker folded with another's aren't here.
#ifndef PORT
#define LLE_EXPORTS_NOTHING
#define DINKUM_BODIES
#define DINKUM_FILL_CALLED
#define DINKUM_DESTROYED_IN_PLACE

#include "../common/Types.h"
#include "GEModelLegacy.h"
#include "GETerrainMesh.h"

#include "VectorInstances.h"

typedef SplitVertex Item1;
typedef std::vector<Item1> Vector1;

typedef MaterialVertices Item2;
typedef std::vector<Item2> Vector2;

INSERT(1)
INSERT(2)

// Only these two: DINKUM_ASSIGN would make the one for plain values, too, in the way of objects
typedef std::vector<U32> Item3;
typedef std::vector<Item3> Vector3;

typedef GETerrainMesh::GETMMaterial Item4;
typedef std::vector<Item4> Vector4;

#define T Item3
template <>
inline Vector3 &Vector3::operator=(const Vector3 &other)
{
#include "../dinkum/assign.inl"
}
#undef T

#define T Item4
template <>
inline Vector4 &Vector4::operator=(const Vector4 &other)
{
#include "../dinkum/assign.inl"
}
#undef T

ASSIGN(3)
ASSIGN(4)

#endif
