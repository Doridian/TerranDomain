// The library's vector::operator=, once for each type that the original has one of (docs/DECOMPILING.md, "The
// STL"). Those of a type that the linker folded with another's aren't here, and those of the video modes
// are in EmpireEarthParts.cpp, as they aren't optimised.
#ifndef PORT

#define DINKUM_ASSIGN
#include "../common/RandomMap.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/UWideString.h"
#include "../lle/ESChecksum.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEColor.h"
#include "../lle/U2DPoint.h"
#include "EECPUnitRequirement.h"
#include "EECPWallManager.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EETeam.h"
#include "EEUIFSETerrain.h"

#include <map>
#include <vector>

typedef std::pair<EEComplexUnit *, EEPlayer *> UnitAndPlayer;       // (our names)
typedef std::pair<GE3DPoint, float> PointAndNumber;
typedef U2DPoint<S32> Tile;
typedef std::vector<GEColor> Colors;

// numbers and pointers
#define ASSIGN(N, T) std::vector<T > &(std::vector<T >::*gAssign##N)(const std::vector<T > &) = &std::vector<T >::operator=;
ASSIGN(1, U16)
ASSIGN(2, U32)
ASSIGN(3, UnitAndPlayer)
ASSIGN(17, bool)

// objects
ASSIGN(4, EECPUnitRequirement)
ASSIGN(5, EESEUITTData)
ASSIGN(6, EETeam)
ASSIGN(7, ESChecksumEntry)
ASSIGN(8, GE3DPoint)
ASSIGN(9, GEColor)
ASSIGN(10, Colors)
ASSIGN(11, PointAndNumber)
ASSIGN(12, Tile)
ASSIGN(13, WallLine)
ASSIGN(14, GE2DPoint)
ASSIGN(15, RandomMapClump)
ASSIGN(16, UWideString)

#endif
