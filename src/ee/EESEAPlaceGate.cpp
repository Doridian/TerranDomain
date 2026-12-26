// U2DPoint's constructor is inline here
#define U2DPOINT_INLINE
#include "EESEAPlaceGate.h"

#include "../lle/GE2DPoint.h"
#include "../lle/TSLocks.h"
#include "EEGhostUnit.h"
#include "EEPlayer.h"
#include "EEPlayerOrders.h"
#include "EESEUnit.h"
#include "EETechTree.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

void EESEAPlaceGate::FUN_0040164c()
{
    EEPlacedGate gate;
    while (mGates.size() != 0) {
        gate = mGates.back();
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(gate.mPlayer);
        FUN_006022e3((const Class_00409914 &)gate.mTile, gate.mPlayer, gate.mTechnology, gate.mDirection);
        player->FUN_0055c0a2(DAT_00917de8.FUN_004019a1(gate.mTechnology)->GetMadeObject());
        mGates.pop_back();
    }
    gUIManager->GetScenarioEditor()->FUN_00405a81()->FUN_0058c025(GE2DPoint(0.0f, 0.0f));
}

bool EESEAPlaceGate::FUN_00598f3d(const U2DPoint<S32> &tile, U32 player, S32 technology, S32 direction)
{
    EEPlacedGate gate;
    bool canBeThere = true;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    SPEND4(mGates), SPEND4(mGates), SPEND4(mGates), (mGates).size(), (mGates).size();
    U32 i = 0;
    while (canBeThere && i < EEWorld::DAT_00918300.FUN_004dd727()) {
        canBeThere = EEWorld::DAT_00918300.mUnknown9c0[i]->mCanBeThere;
        i++;
    }
    if (canBeThere) {
        EETechTreeNode *node = DAT_00917de8.FUN_004019a1(technology);
        EEWorld::DAT_00918300.GetPlayer(player)->FUN_00558cb6(node->mData->mObject, 0x7f);
        gate.mTile = tile;
        gate.mPlayer = player;
        gate.mTechnology = technology;
        gate.mDirection = direction;
        mGates.push_back(gate);
        gUserInterfaceThread->FUN_0066192f(this);
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
    return canBeThere;
}
