// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// the few objects whose destructors insert calls from a level deeper. Those of a type that the
// linker folded with another's aren't here.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_FILL_CALLED

#include "../common/Types.h"
#include "EECPMilitaryAidPackage.h"
#include "EERenderObject.h"
#include "EESEAPlaceWall.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEColor.h"

#include <map>
#include <vector>

typedef std::vector<U32> Item1;
typedef std::vector<Item1> Vector1;

typedef std::vector<GE3DPoint> Item2;
typedef std::vector<Item2> Vector2;

typedef std::vector<GEColor> Item3;
typedef std::vector<Item3> Vector3;

typedef EECPThreat Item4;
typedef std::vector<Item4> Vector4;

typedef EEPlacedWall Item5;
typedef std::vector<Item5> Vector5;

typedef RenderPlacedBuilding Item6;
typedef std::vector<Item6> Vector6;

#define INSERT(N) void (Vector##N::*gInsertDeep##N)(Vector##N::iterator, size_t, const Item##N &) = &Vector##N::insert;
#define RESERVE(N) void (Vector##N::*gReserve##N)(size_t) = &Vector##N::reserve;
INSERT(1)
INSERT(2)
INSERT(3)
INSERT(4)
INSERT(5)
INSERT(6)

#endif
