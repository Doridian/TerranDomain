#include "Paratroopers.h"

#include <math.h>

#include "../common/Edition.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEMap.h"
#include "../ee/EEPlayer.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUGLocation.h"
#include "../ee/EEUGUnloadTransport.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEWorld.h"
#include "../ee/RTSTile.h"
#include "../ee/UnitAIWords.h"
#include "../ee/UnitFunctions.h"

static const S32 kForever = 1000000;                        // as a flight time
static const float kPi = 3.1415927f;
static const float kOutside = -10000.0f;
static const S32 kMarine = 31;                              // dbobjects: without any of the technologies
static const S32 kSoldierTechnologies[] = {15027, 14101, 13012};        // dbtechtree: the best first

bool IsParatrooperPlane(const EEUnitClass *unitClass)
{
    return IsConquest() && unitClass->mIndex == kParatrooperPlane;
}

// aoc:0060b687
bool CanDropParatroopers(S32 x, S32 y)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile = map->GetTile(x, y);
    // not at the edge, where the planes come from
    return tile != NULL && tile->mTerrainType != 9 && tile->mTerrainType != 1 && tile->mTerrainType != kTerrainSpace
           && x + y != map->mLeftEdge && x + y != map->mRightEdge && y - x != map->mPlayableHeight
           && x - y != map->mPlayableHeight;
}

// aoc:0060b6ff
void FillWithParatroopers(EEComplexUnit *plane, S32 player)
{
    GETransformation nowhere;
    S32 soldier = kMarine;

    if (player == -1)
        player = plane->GetPlayer()->GetPlayerNumber();
    EETechTree *technologies = EEWorld::DAT_00918300.GetPlayer(player)->mTechTree;
    for (S32 technology : kSoldierTechnologies) {
        if (technologies->GetIsResearched(technology)) {
            soldier = technologies->FUN_004019a1(technology)->GetMadeObject();
            break;
        }
    }
    nowhere.SetPosition(kOutside, kOutside, 0.0f);
    EEUnitClass *soldiers = EEUnitClass::FUN_005e7c16(soldier);
    for (S32 i = plane->FUN_0042e347(); i < plane->mClass->mField_1b0; i++)
        plane->FUN_005e8715(soldiers->FUN_0061eb9d(nowhere, player, false, plane)->GetComplexUnit(), true);
}

// aoc:0061393c
void CallParatroopers(EEComplexUnit *radioMan)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClass *planes = EEUnitClass::FUN_005e7c16(kParatrooperPlane);
    GETransformation start;
    GE3DPoint to;
    S32 x = radioMan->mTileX;
    S32 y = radioMan->mTileY;

    if (radioMan->mCurrentGoal == NULL)
        return;
    while (map->FUN_004039ac(x, y) != NULL)
        y++;
    start.SetPosition((float)x, (float)(y - 1), planes->mField_1d4);
    start.SetOrientationYPR(kPi, 0.0f, 0.0f);
    EEComplexUnit *plane = planes->FUN_0061eb9d(start, 0, false, radioMan)->GetComplexUnit();
    FillWithParatroopers(plane, radioMan->GetPlayer()->GetPlayerNumber());
    plane->SetUnknown188(GEOrientation(kPi, 0.0f, 0.0f));
    radioMan->mCurrentGoal->FUN_0060aaf0(to);
    plane->FUN_004412d4(new EEUGUnloadTransport(plane, UMFloor(to.GetX()), UMFloor(to.GetY()), false), 0);
    plane->SetFlightTime(kForever);
    planes->FUN_00621277(plane, start.GetPosition(), to, true);
    plane->FUN_005efcf0(kStateFly);
    planes->FUN_0061ad41(plane);
}

// aoc:0060b824
void LeaveMap(EEComplexUnit *plane)
{
    const float kFar = 1000.0f;
    GE3DPoint at;
    S32 x = (S32)kOutside;
    S32 y = (S32)kOutside;

    plane->FUN_00616b0c(at);
    float distance = (float)sqrt(at.GetX() * at.GetX() + at.GetY() * at.GetY());
    if (distance > 0.0f) {
        S32 farX = UMFloor(at.GetX() / distance * kFar);
        S32 farY = UMFloor(at.GetY() / distance * kFar);
        if (EEWorld::DAT_00918300.GetMap()->GetTile(farX, farY) == NULL) {
            x = farX;
            y = farY;
        }
    }
    plane = FUN_00638670(plane, 0, false);
    if (plane == NULL)
        return;
    plane->SetFlightTime(kForever);
    plane->FUN_005e9770();
    plane->mClass->FUN_0061d72c(plane, x + 0.5f, y + 0.5f, plane->mClass->mField_1d4, true);
    plane->FUN_005f05bd(new EEUGLocation(x + 0.5f, y + 0.5f, 0.0f, true, true, false, 0.0f, false, 0), false, 0);
    plane->FUN_005efcf0(kStateFly);
    plane->mClass->FUN_0061ad41(plane);
}
