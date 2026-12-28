// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// plain values, and what they share. Those of a type that the
// linker folded with another's aren't here.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES

#include "../common/Types.h"
#include "DbRows.h"
#include "EEAIPathArea.h"
#include "EECPASTargetUnit.h"
#include "EECPILocation.h"
#include "EECPIntelligence.h"
#include "EECPMilitaryAidPackage.h"
#include "EECPPersonnel.h"
#include "EEPlayerStatistics.h"
#include "EESEAMoveUnit.h"
#include "EESEAPlaceUnit.h"
#include "EEScenarioManager.h"
#include "EEUnitPicker.h"
#include "../lle/GE3DPoint.h"
#include "../lle/U2DPoint.h"

#include <map>
#include <vector>

typedef U16 Item1;
typedef std::vector<Item1> Vector1;

typedef unsigned char Item2;
typedef std::vector<Item2> Vector2;

typedef EECPASTargetUnit *Item3;
typedef std::vector<Item3> Vector3;

typedef EECPILocation Item4;
typedef std::vector<Item4> Vector4;

typedef GE3DPoint Item5;
typedef std::vector<Item5> Vector5;

typedef U2DPoint<S32> Item6;
typedef std::vector<Item6> Vector6;

typedef DbWorldRow Item7;
typedef std::vector<Item7> Vector7;

typedef EECPIntelligencePlayerFile::ClassCount Item8;
typedef std::vector<Item8> Vector8;

typedef EECPIntelligencePlayerFile::FamilyCount Item9;
typedef std::vector<Item9> Vector9;

typedef EECPPersonnelRequest::Unit Item10;
typedef std::vector<Item10> Vector10;

typedef EECPThreat Item11;
typedef std::vector<Item11> Vector11;

typedef EEMovedUnit Item12;
typedef std::vector<Item12> Vector12;

typedef EEPlacedUnit Item13;
typedef std::vector<Item13> Vector13;

typedef EEPlayerStatisticValue Item14;
typedef std::vector<Item14> Vector14;

typedef EESMPendingEffect Item15;
typedef std::vector<Item15> Vector15;

typedef EEUnitPicker::Pick Item16;
typedef std::vector<Item16> Vector16;

typedef std::pair<S32, float> Item17;
typedef std::vector<Item17> Vector17;

typedef std::pair<U2DPoint<S32>, EEAIPathArea *> Item18;
typedef std::vector<Item18> Vector18;

typedef DbPremadeCivRow Item19;
typedef std::vector<Item19> Vector19;

class GERasterizer;
typedef std::vector<GERasterizer *> Rasterizers;

GERasterizer *&(Rasterizers::*gRasterizerAt)(size_t) = &Rasterizers::operator[];       // EmpireEarthParts' isn't optimised

#define INSERT(N) void (Vector##N::*gInsertPlain##N)(Vector##N::iterator, size_t, const Item##N &) = &Vector##N::insert;
#define RESERVE(N) void (Vector##N::*gReserve##N)(size_t) = &Vector##N::reserve;
INSERT(1)
RESERVE(1)
INSERT(2)
RESERVE(3)
RESERVE(4)
RESERVE(5)
RESERVE(6)
INSERT(7)
INSERT(8)
INSERT(9)
INSERT(10)
RESERVE(11)
INSERT(12)
INSERT(13)
INSERT(14)
INSERT(15)
INSERT(16)
INSERT(17)
RESERVE(17)
RESERVE(18)
INSERT(19)

#endif
