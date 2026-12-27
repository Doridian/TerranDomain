#include "EESEAPaintTerrain.h"

#include "../lle/TMTimer.h"
#include "../lle/URandom.h"
#include "EEMap.h"
#include "EEMiniMap.h"
#include "EEPlayer.h"
#include "EETerrainTable.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

void EESEAPaintTerrain::FUN_00598b7a(S32 left, S32 right, S32 top, S32 bottom)
{
    URandomIntegers random;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    const EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(mTerrain);
    if (terrain->mField_a4 > 0) {
    // the original has something that is gone but counts for the compiler's inlining (docs/GAMECODE.md)
    mBoxes.size(), mBoxes.size();
        random.SetSeed(TMGetTime());
        for (S32 y = top; y >= bottom; y--) {
            for (S32 x = left; x <= right; x++) {
                if (map->GetTile(x, y) != NULL && random.Generate(1, 100) < terrain->mField_a4) {
                    // random.Generate(0, last), but for its two calls
                    S32 last = terrain->GetObjectCount() - 1;
                    S32 end = last + 1;
                    S32 index = URound(random.URandom::Generate() * end);
                    if (index == end)
                        index = last;
                    U32 object = terrain->mObjects.begin()[index];
                    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[object];
                    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(0);
                    if (FUN_00638d2a(player, object, x, y, false, false))
                        unitClass->FUN_0061ed60(x, y, player->GetPlayerNumber(), false, NULL);
                }
            }
        }
    }
}

void EESEAPaintTerrain::FUN_0040164c()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EETerrainTable *terrain = EETerrainTable::FUN_004d5d21(mTerrain);

    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
    while (!mBoxes.empty()) {
        EEPaintBox box = mBoxes.back();
        mBoxes.pop_back();
        S32 left = box.mLeft;
        if (!terrain->mField_cb)
            map->FUN_00512c6a(left, box.mRight, box.mTop, box.mBottom, mTerrain, mColors);
        FUN_00598b7a(left, box.mRight, box.mTop, box.mBottom);
        map->FUN_00512fb0(left - 2, box.mRight + 3, box.mBottom - 2, box.mTop + 3);
        DAT_009428a8->FUN_00515ac4(left, box.mRight, box.mTop, box.mBottom);
    }
    DAT_009428a8->FUN_00515611();
}

bool EESEAPaintTerrain::FUN_00598362(S32 left, S32 top, S32 right, S32 bottom)
{
    EEPaintBox box;
    bool isChanged = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    for (S32 y = top; y >= bottom; y--)
        for (S32 x = left; x <= right; x++)
            if (map->GetTile(x, y) != NULL)
                isChanged = true;
    if (isChanged) {
        box.mLeft = left;
        box.mTop = top;
        box.mRight = right;
        box.mBottom = bottom;
        mBoxes.push_back(box);
    }
    return isChanged;
}
