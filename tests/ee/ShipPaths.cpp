// The smoothing of ships' paths: which points are left out.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/EEUnitGoal.h"
#include "../../src/ee/RTSRegionTable.h"
#include "../../src/ee/UnitFunctions.h"

static bool sIsBlocked[20 * 20];
static bool sIsWatched;

static U32 __cdecl CanStand(const U2DPoint<S32> &tile, EEComplexUnit *unit)
{
    S32 x = tile.GetX(), y = tile.GetY();
    if (sIsWatched) {
        sTest->Put(&tile, 8);
        PutThing(*sTest, unit);
    }
    return x < 0 || y < 0 || x > 19 || y > 19 || sIsBlocked[y * 20 + x] ? 0xcdcdcd00 : 0xcdcdcd01;
}

DIFFTEST(ShipPath, "FUN_006291a0")
{
    static Made<RTSRegionTable<EEComplexUnit *> > sTable;
    static U32 sGoal[8];
    void (*smooth)(EEUnit *, std::vector<GE3DPoint> *, bool);
    t.Function(smooth);
    sTest = &t;
    Replace(t, "FUN_0062c7c8", (void *)CanStand);
    while (t.Case(30000)) {
        std::vector<GE3DPoint> path;
        RTSRegion<EEComplexUnit *> regions[49];
        S32 i;
        S32 blocked = t.Random(3, 200);

        MakeWorld(t);
        sIsWatched = t.OneIn(4);
        sTable->mRegions = regions;
        sTable->mTilesPerRegion = 3;
        sTable->mTilesInRegion = 9;
        sTable->mWidth = t.OneIn(4) ? 5 : 7;
        sTable->mHeight = 7;
        sMap->mUnitRegions = sTable;
        for (i = 0; i < 400; i++)
            sIsBlocked[i] = t.OneIn(blocked);
        for (i = t.OneIn(2) ? t.Random(0, 4) : 0; i > 0; i--)
            regions[t.Random(0, 48)].mUnits.push_back(sThings[0]);
        ((unsigned char *)sGoal)[5] = t.OneIn(3) ? 3 : 2;
        sThings[0]->mCurrentGoal = t.OneIn(2) ? NULL : (EEUnitGoal *)sGoal;
        sUpgrades[0]->mRange = t.Random(0, 40) * 0.5f;
        float x = t.RandomFloat(0.0f, 20.0f), y = t.RandomFloat(0.0f, 20.0f);
        float dx = t.RandomFloat(-1.5f, 1.5f), dy = t.RandomFloat(-1.5f, 1.5f);
        for (i = t.Random(0, 30); i > 0; i--) {
            path.push_back(GE3DPoint(x, y, (float)i));
            if (t.OneIn(5)) {
                dx = t.OneIn(4) ? 0.0f : t.RandomFloat(-1.5f, 1.5f);
                dy = t.OneIn(4) ? 0.0f : t.RandomFloat(-1.5f, 1.5f);
            }
            if (x + dx < 0.0f || x + dx >= 20.0f)
                dx = -dx;
            if (y + dy < 0.0f || y + dy >= 20.0f)
                dy = -dy;
            x += dx;
            y += dy;
        }
        smooth(sThings[0], &path, !t.OneIn(20));
        t.Put((U32)path.size());
        for (U32 j = 0; j < path.size(); j++)
            t.Put(&path[j], sizeof(path[j]));
    }
}
