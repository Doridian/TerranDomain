// Units on a small map that is made up here: their classes, players and the
// tiles are only the fields that the functions read.
#ifndef TESTS_EE_SMALLWORLD_H
#define TESTS_EE_SMALLWORLD_H

#include "TableFile.h"

#include "../../src/lle/U2DPoint.h"
#define private public
#include "../../src/ee/EEAIContinent.h"
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EECPDefenseCommander.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEInfluenceTable.h"
#include "../../src/ee/EETile.h"
#include "../../src/ee/EEUnit.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"
#include "../../src/ee/EEPhysics.h"
#include "../../src/ee/RTSTile.h"

const S32 kSize = 9;                // tiles, both ways
const S32 kThings = 6;

// room for an object that no constructor makes
template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Made<EEMap> sMap;
static Made<EETile> sTiles[kSize * kSize];
static RTSTile *sTilePointers[kSize * kSize];
static U32 sSeen[kSize * kSize][2];
static RTSTileUnit sNodes[kThings];
static Made<EEPlayer> sPlayers[3];
static Made<EEUnitClass> sClasses[kThings];
static Made<EEUnitClassUpgrade> sUpgrades[kThings];
static Made<EEComplexUnit> sThings[kThings];
static Made<EEPhysics> sPhysics;

// the map with nothing on it, the players, and kThings units that stand nowhere
static void MakeWorld(Test &t)
{
    S32 i;

    sMap->mTiles = sTilePointers;
    sMap->mSize = kSize;
    for (i = 0; i < kSize * kSize; i++) {
        sTiles[i].Clear();
        sTilePointers[i] = sTiles[i];
        sTiles[i]->mSeenBy = sSeen[i];
        sSeen[i][0] = t.OneIn(2) ? t.Random() : 0;
        sSeen[i][1] = t.OneIn(2) ? t.Random() : 0;
        sTiles[i]->mTerrainType = t.Random(0, 2);
    }
    for (i = 0; i < 3; i++) {
        sPlayers[i].Clear();
        sPlayers[i]->mPlayerNumber = i;
        sPlayers[i]->mUnknown465 = t.OneIn(5);
        for (S32 j = 0; j < 3; j++)
            sPlayers[i]->mIsEnemy[j] = t.Random(0, 1);
        EEWorld::DAT_00918300.mPlayers[i] = sPlayers[i];
    }
    EEWorld::DAT_00918300.mMap = sMap;
    EEWorld::DAT_00918300.mPlayerCount = 3;
    EEWorld::DAT_00918300.mOwnPlayer = 1;
    sPhysics->mTime = t.Random(0, 100000);
    gPhysicsThread = sPhysics;
    for (i = 0; i < kThings; i++) {
        static const S32 sTypes[] = { 0, 1, 4, 6, 22, 25 };
        sClasses[i].Clear();
        sClasses[i]->mClassType = sTypes[t.Random(0, 5)];
        sClasses[i]->mIndex = t.OneIn(3) ? 42 : 7;
        sClasses[i]->mField_194 = t.Random(0, 3);
        sClasses[i]->mField_3ae = t.OneIn(3);
        sClasses[i]->mIsProjectile = t.OneIn(5);
        sClasses[i]->mSpeed = t.OneIn(2) ? 1.5f : 0.0f;
        sUpgrades[i].Clear();
        sUpgrades[i]->mCarryAmount = t.Random(-1, 3);
        sUpgrades[i]->mHitPoints = t.Random(1, 2);
        sThings[i].Clear();
        EEComplexUnit *thing = sThings[i];
        thing->mClass = sClasses[i];
        thing->mUpgrade = sUpgrades[i];
        thing->mPlayer = sPlayers[t.Random(0, 2)];
        thing->mComplexUnit = t.OneIn(4) ? NULL : thing;
        thing->mTile = sTiles[t.Random(0, kSize * kSize - 1)];
        thing->mHitPoints = t.Random(0, 2);
        thing->mResource = t.Random(0, 8);
        thing->mResourceAmount = t.Random(-1, 2);
        thing->mUnknown340 = RandomBool(t);
        thing->mUnknown346 = RandomBool(t);
    }
}

#endif
