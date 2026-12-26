#include "EESEAPlaceWall.h"

#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

void EESEAPlaceWall::FUN_0040164c()
{
    std::vector<EEUnit *> parts;
    EEPlacedWall wall;
    while (mWalls.size() != 0) {
        wall = mWalls.back();
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(wall.mPlayer);
        EEUnitClass *unitClass
            = EEUnitClass::DAT_009418a0[player->GetTechTree()->FUN_004019a1(wall.mTechnology)->GetMadeObject()];
        FUN_00629ddb(wall.mStart, wall.mEnd, unitClass, player, false, true, parts);
        player->FUN_0055c0a2(DAT_00917de8.FUN_004019a1(wall.mTechnology)->GetMadeObject());
        mWalls.pop_back();
    }
}

bool EESEAPlaceWall::FUN_0059a050(const GE2DPoint &start, const GE2DPoint &end, U32 player, S32 technology)
{
    EEPlacedWall wall;
    EETechTreeNode *node = DAT_00917de8.FUN_004019a1(technology);
    EEWorld::DAT_00918300.GetPlayer(player)->FUN_00558cb6(node->mData->mObject, 0x7f);
    wall.mStart = start;
    wall.mEnd = end;
    wall.mPlayer = player;
    wall.mTechnology = technology;
    mWalls.push_back(wall);
    gUserInterfaceThread->FUN_0066192f(this);
    return true;
}
