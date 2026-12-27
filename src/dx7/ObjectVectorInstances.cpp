// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// objects, where insert calls Fill and has the destructor's call in place.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_FILLS_CALLED
#define DINKUM_DESTROYED_IN_PLACE
#undef DINKUM_INLINE_DEEPER
#undef DINKUM_COPY_CALLED
#define DINKUM_MADE_IN_PLACE

#include "../lle/GEColor.h"
#include "../lle/GEVector.h"

#include <map>
#include <vector>

typedef std::pair<GEColor, GEVector> LightOfTile;       // what DX7Rasterizer::Light makes
typedef std::vector<LightOfTile> Lights;

void (Lights::*gInsertLight)(Lights::iterator, size_t, const LightOfTile &) = &Lights::insert;
void (Lights::*gPushLight)(const LightOfTile &) = &Lights::push_back;

#endif
