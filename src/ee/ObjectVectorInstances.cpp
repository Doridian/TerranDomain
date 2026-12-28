// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// objects. Those of a type that the linker folded with another's aren't here.
//
// VC6 ignores `template void Vector::reserve(size_t);`, so pointers to the
// members ask for them. Nothing uses the pointers.
#ifndef PORT
#define DINKUM_BODIES

#include "../common/RandomMap.h"
#include "../common/Types.h"
#include "EEAIPathArea.h"
#include "EECPAGTask.h"
#include "EECPAttackSubGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPILocation.h"
#include "EECPUnitRequirement.h"
#include "EECPWallManager.h"
#include "EEAirTrafficControl.h"
#include "EEAmbientSoundManager.h"
#include "EECameraControl.h"
#include "EEE3DRain.h"
#include "EEE3DSnow.h"
#include "EEEffect2D.h"
#include "EEFormation.h"
#include "EEGameOptions.h"
#include "EEGoalQueueContainer.h"
#include "EEGraphicalGoal.h"
#include "EEPathManager.h"
#include "EESEAPlaceGate.h"
#include "EESMDialogMessage.h"
#include "EETechTree.h"
#include "EEUICWonNetStatBox.h"
#include "EEUIFSETerrain.h"
#include "EEVideoModes.h"
#include "EEWorld.h"
#include "../lle/ESChecksum.h"
#include "../lle/FSChunk.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEColor.h"
#include "../lle/U2DGrahamsAlgorithm.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <map>
#include <vector>

typedef Class_00532ba5 Item1;
typedef std::vector<Item1> Vector1;

typedef EECPAGTask Item2;
typedef std::vector<Item2> Vector2;

typedef EECPAttackSubGroupUnitPrejudice Item3;
typedef std::vector<Item3> Vector3;

typedef EECPILocation Item4;
typedef std::vector<Item4> Vector4;

typedef EECPUnitRequirement Item5;
typedef std::vector<Item5> Vector5;

typedef EEGoalQueueContainer Item6;
typedef std::vector<Item6> Vector6;

typedef EEGraphicalGoal Item7;
typedef std::vector<Item7> Vector7;

typedef EEPlayerOptions Item8;
typedef std::vector<Item8> Vector8;

typedef EESMDialogMessage Item9;
typedef std::vector<Item9> Vector9;

typedef EETechTreeNode Item11;
typedef std::vector<Item11> Vector11;

typedef GEColor Item12;
typedef std::vector<Item12> Vector12;

typedef U2DPoint<S32> Item13;
typedef std::vector<Item13> Vector13;

typedef U2DRectangle<S32> Item14;
typedef std::vector<Item14> Vector14;

typedef UString Item15;
typedef std::vector<Item15> Vector15;

typedef UWideString Item16;
typedef std::vector<Item16> Vector16;

typedef EECPASGLand::BadPlace Item17;
typedef std::vector<Item17> Vector17;

typedef EECPAttackSubGroup::WayPart Item18;
typedef std::vector<Item18> Vector18;

typedef EECameraWaypoint Item19;
typedef std::vector<Item19> Vector19;

typedef EEFormationSlot Item20;
typedef std::vector<Item20> Vector20;

typedef EEPlacedGate Item21;
typedef std::vector<Item21> Vector21;

typedef EESEUITTData Item22;
typedef std::vector<Item22> Vector22;

typedef Picture_004fa864 Item23;
typedef std::vector<Item23> Vector23;

typedef RasterizerEntry Item24;
typedef std::vector<Item24> Vector24;

typedef ScreenEntry Item25;
typedef std::vector<Item25> Vector25;

typedef TransportLoad Item26;
typedef std::vector<Item26> Vector26;

typedef VideoModeEntry Item27;
typedef std::vector<Item27> Vector27;

typedef WallLine Item28;
typedef std::vector<Item28> Vector28;

typedef std::pair<U32, U2DPoint<S32> > Item29;
typedef std::vector<Item29> Vector29;

typedef std::pair<U2DPoint<S32>, EEAIPathArea *> Item30;
typedef std::vector<Item30> Vector30;

typedef std::pair<U2DRectangle<S32>, U32> Item31;
typedef std::vector<Item31> Vector31;

typedef std::pair<UnitDestination_004a41ab, U32> Item32;
typedef std::vector<Item32> Vector32;

typedef EEE3DRain::Drop Item33;
typedef std::vector<Item33> Vector33;

typedef EEE3DRain::DrawnDrop Item34;
typedef std::vector<Item34> Vector34;

typedef EEE3DSnow::DrawnFlake Item35;
typedef std::vector<Item35> Vector35;

typedef EEAmbientSound Item36;
typedef std::vector<Item36> Vector36;

typedef ESChecksumEntry Item37;
typedef std::vector<Item37> Vector37;

typedef FSFileSpec Item38;
typedef std::vector<Item38> Vector38;

typedef FSChunk Item39;
typedef std::vector<Item39> Vector39;

typedef EEAirport Item40;
typedef std::vector<Item40> Vector40;

typedef RandomMapUnitName Item41;
typedef std::vector<Item41> Vector41;

typedef EEUICWNSBStat Item42;
typedef std::vector<Item42> Vector42;

typedef U2DGrahamsAlgorithm<S32>::IndexedPoint Item43;
typedef std::vector<Item43> Vector43;

typedef EEE3DSnowFlake Item44;
typedef std::vector<Item44> Vector44;

typedef RandomMapTeam Item45;
typedef std::vector<Item45> Vector45;

#define INSERT(N) void (Vector##N::*gInsertObject##N)(Vector##N::iterator, size_t, const Item##N &) = &Vector##N::insert;
#define RESERVE(N) void (Vector##N::*gReserve##N)(size_t) = &Vector##N::reserve;
INSERT(1)
INSERT(2)
INSERT(3)
INSERT(4)
INSERT(5)
INSERT(6)
INSERT(7)
INSERT(8)
INSERT(9)
INSERT(11)
INSERT(12)
INSERT(13)
INSERT(14)
INSERT(15)
INSERT(16)
INSERT(17)
INSERT(18)
INSERT(19)
INSERT(20)
INSERT(21)
INSERT(22)
INSERT(23)
INSERT(24)
INSERT(25)
INSERT(26)
INSERT(27)
INSERT(28)
INSERT(29)
INSERT(30)
INSERT(31)
INSERT(32)
INSERT(33)
INSERT(34)
INSERT(35)
INSERT(36)
INSERT(37)
INSERT(38)
INSERT(39)
INSERT(40)
INSERT(41)
INSERT(42)
INSERT(43)
INSERT(44)
INSERT(45)
size_t (Vector2::*gSize2)() const = &Vector2::size;
const Item22 &(Vector22::*gConstIndex22)(size_t) const = &Vector22::operator[];

#endif
