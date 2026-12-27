// The members of the library's maps that are functions of their own in the
// original (docs/DECOMPILING.md, "The STL"): how Draw(GETerrainMesh) goes
// through the map of materials.
//
// VC6 ignores `template void Tree::clear();`, so pointers to the members ask
// for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES

#include "../common/Types.h"

#include <map>

class GETexture;

typedef std::map<GETexture *, U32> Materials;

Materials::iterator (Materials::iterator::*gNextMaterial)(int) = &Materials::iterator::operator++;      // calls Next

#endif
