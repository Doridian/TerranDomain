// Players that are made up here: only the fields that the functions read, and a
// table of virtual functions of our own where they call one.
#include "TableFile.h"

#include <windows.h>

#define private public
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEGoalQueueContainer.h"
#include "../../src/ee/EEMap.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/RTSTile.h"

const S32 kSize = 6;                // tiles, both ways
const S32 kThings = 8;

template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Made<EEPlayer> sPlayer;
static Made<EEComplexUnit> sThings[kThings];
static Made<EEUnitClass> sClasses[kThings];

static void MakeThings(Test &t)
{
    sPlayer.Clear();
    for (S32 i = 0; i < kThings; i++) {
        sClasses[i].Clear();
        sClasses[i]->mField_224 = t.OneIn(3) ? 27 : t.Random(26, 28);
        sThings[i].Clear();
        sThings[i]->mClass = sClasses[i];
        sThings[i]->mComplexUnit = t.OneIn(6) ? NULL : (EEComplexUnit *)sThings[i];
        sThings[i]->mHitPoints = t.OneIn(5) ? 0 : 5;
        sThings[i]->mTileX = t.Random(0, 14);
        sThings[i]->mTileY = t.Random(0, 14);
        sThings[i]->mNext = i + 1 < kThings ? (EEComplexUnit *)sThings[i + 1] : NULL;
        new (&sThings[i]->mBuildingQueue) std::vector<S32>;
    }
    sPlayer->mFirstUnit = sThings[0];
}

DIFFTEST(PlayerNearest, "?FUN_00556490@EEPlayer@@QBEPAVEEComplexUnit@@PAVEEUnit@@@Z")
{
    EEComplexUnit *(EEPlayer::*nearest)(EEUnit *) const;
    t.Function(nearest);
    while (t.Case(5000)) {
        MakeThings(t);
        std::vector<EEComplexUnit *> &units = *new (&sPlayer->mUnknown8a4.mItems) std::vector<EEComplexUnit *>;
        for (S32 i = t.Random(1, kThings); --i > 0;)
            units.push_back(sThings[i]);
        EEComplexUnit *found = (((EEPlayer *)sPlayer)->*nearest)(sThings[0]);
        t.Put(found != NULL ? found->mTileX * 100 + found->mTileY : -1);
        t.Put((U32)found);          // both sides have the same units
        units.~vector();
    }
}

DIFFTEST(PlayerWonderTime, "EEPlayer::FUN_005570fd")
{
    U32 (EEPlayer::*since)(U32);
    t.Function(since);
    while (t.Case(200)) {
        S32 i;
        MakeThings(t);
        std::vector<EEComplexUnit *> &units = *new (&sPlayer->mUnknown8f8.mItems) std::vector<EEComplexUnit *>;
        for (i = 0; i < kThings; i++) {
            sThings[i]->mUnknown31c = t.Random();
            units.push_back(sThings[i]);
        }
        t.Put((((EEPlayer *)sPlayer)->*since)(t.Random(0, kThings - 1)));
        units.~vector();
    }
}

static Made<EETechTreeNode> sNodes[kThings];

static EETechTreeNode *__fastcall NodeOf(EETechTreeEpoch *, int, S32 id)
{
    return id % 5 != 4 ? (EETechTreeNode *)sNodes[id % kThings] : NULL;
}

DIFFTEST(PlayerWonders, "EEPlayer::FUN_0055cc03")
{
    static Made<EETechTree> sTree;
    static Made<TechData_005bd8cf> sData[kThings];
    EEUnitClass *(*classes)[kThings];
    void (EEPlayer::*count)();
    void (*find)();
    t.Function(count);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    t.Find("EETechTreeEpoch::FUN_005bdfc1", find);
    unsigned char *code = (unsigned char *)find;        // what the tree has is up to us
    DWORD old;
    VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &old);
    code[0] = 0xe9;                                     // jmp
    *(U32 *)(code + 1) = (U32)NodeOf - ((U32)code + 5);
    while (t.Case(5000)) {
        S32 i;
        MakeThings(t);
        sPlayer->mTechTree = sTree;
        sPlayer->mUnknownb24 = sPlayer->mUnknownb28 = 77;
        for (i = 0; i < kThings; i++) {
            (*classes)[i] = i == 3 ? NULL : (EEUnitClass *)sClasses[i];
            sNodes[i]->mData = sData[i];
            sData[i]->mObject = t.Random(-1, kThings - 1);
            sThings[i]->mUnknown25c = t.OneIn(3) ? kNoTechnology : t.Random(0, kEpochCount - 1);
            for (S32 j = t.Random(0, 3); j > 0; j--)
                sThings[i]->mBuildingQueue.push_back(t.Random(0, kEpochCount - 1));
        }
        (((EEPlayer *)sPlayer)->*count)();
        t.Put(sPlayer->mUnknownb24);
        t.Put(sPlayer->mUnknownb28);
        for (i = 0; i < kThings; i++)
            sThings[i]->mBuildingQueue.~vector();
    }
}

static S32 sCalled;

static void __fastcall LeaveGroup(EEActiveGroup *, int, EEComplexUnit *)
{
    sCalled++;
}

DIFFTEST(PlayerIdle, "EEPlayer::FUN_0055c567")
{
    static void *sTable[32];
    static Made<EEActiveGroup> sGroup;
    void (EEPlayer::*idle)(EEComplexUnit *);
    t.Function(idle);
    sTable[0x28 / 4] = (void *)LeaveGroup;
    *(void ***)(EEActiveGroup *)sGroup = sTable;
    while (t.Case(1000)) {
        MakeThings(t);
        EEComplexUnit *unit = sThings[0];
        static Made<EEGoalQueueContainer> sQueue;       // only how many goals it has is read
        ((U32 *)&unit->mGoalQueues)[1] = (U32)(EEGoalQueueContainer *)sQueue;
        ((U32 *)&unit->mGoalQueues)[2] = (U32)((EEGoalQueueContainer *)sQueue + 1);
        ((U32 *)&sQueue->mGoals)[4] = t.Random(0, 3);
        unit->mUnknown341 = RandomBool(t);
        unit->mActiveGroup = t.OneIn(4) ? NULL : (EEActiveGroup *)sGroup;
        ((U32 *)&unit->mCitizenBuildQueue)[4] = t.OneIn(3);
        sCalled = 0;
        (((EEPlayer *)sPlayer)->*idle)(unit);
        t.Put(sCalled);
        t.Put(unit->mUnknown341);
    }
}

static S32 __fastcall Cost(EETechTreeNode *node, int, S32 cost, S32 object, float factor)
{
    return node->mEpoch * cost % 7 * 10 + object + (S32)factor;
}

static S32 __fastcall Pays(EEPlayer *player, int, S32 cost)
{
    return cost - (S32)player->mPlayerNumber;
}

DIFFTEST(PlayerPaysOther, "EEPlayer::FUN_00556ed1")
{
    static void *sPlayerTable[64];
    static void *sNodeTable[16];
    static Made<EETechTreeNode> sNode;
    static Made<TechData_005bd8cf> sData;
    bool (EEPlayer::*pays)(EETechTreeNode *, S32, S32);
    t.Function(pays);
    sPlayerTable[0x6c / 4] = (void *)Pays;
    sNodeTable[0xc / 4] = (void *)Cost;
    while (t.Case(5000)) {
        MakeThings(t);
        *(void ***)(EEPlayer *)sPlayer = sPlayerTable;
        *(void ***)(EETechTreeNode *)sNode = sNodeTable;
        sPlayer->mPlayerNumber = t.Random(0, 3);
        for (S32 i = 0; i < 7; i++)
            sPlayer->mResources[i] = t.Random(0, 150);
        sNode->mData = sData;
        sNode->mEpoch = t.Random(1, 9);
        sData->mField_c0 = t.OneIn(8) ? 0 : t.Random(1, 6);
        sData->mField_c4 = t.Random(0, 3);
        sData->mField_c8 = t.OneIn(8) ? 0 : t.Random(1, 4);
        for (S32 kind = 0; kind < 4; kind++) {
            new (&sPlayer->mStatistics.mStatistics[kind].mValues) std::vector<EEPlayerStatisticValue>;
            sPlayer->mStatistics.mStatistics[kind].mValues.resize(1);
            sPlayer->mStatistics.mStatistics[kind].mValues[0].mValue = t.Random(0, 6);
        }
        t.Put((((EEPlayer *)sPlayer)->*pays)(sNode, t.Random(0, 9), t.Random(1, 3)));
    }
}

DIFFTEST(PlayerShowsSeen, "EEPlayer::FUN_0055bc4e")
{
    static Made<EEMap> sMap;
    static Made<RTSTile> sTiles[kSize * kSize];
    static RTSTile *sTilePointers[kSize * kSize];
    static U32 sSeen[kSize * kSize][4];
    static U32 sRows[kSize][3];
    static U16 sCells[kSize][kSize][2];
    void (EEPlayer::*show)();
    t.Function(show);
    while (t.Case(500)) {
        S32 i;
        MakeThings(t);
        sPlayer->mPlayerNumber = t.Random(0, 7);
        for (i = 0; i < kSize * kSize; i++) {
            sTilePointers[i] = t.OneIn(6) ? NULL : (RTSTile *)sTiles[i];
            sTiles[i]->mSeenBy = sSeen[i];
            for (S32 j = 0; j < 4; j++)
                sSeen[i][j] = t.Random();
        }
        for (i = 0; i < kSize; i++) {
            sRows[i][0] = 0;
            sRows[i][2] = (U32)sCells[i];
        }
        memset(sCells, 0, sizeof(sCells));
        *(U32 (**)[3])&sMap->mTerrainMesh.mTileRows = sRows;
        sMap->mTiles = sTilePointers;
        sMap->mSize = kSize;
        EEWorld::DAT_00918300.mMap = sMap;
        (((EEPlayer *)sPlayer)->*show)();
        t.Put(sCells, sizeof(sCells));
    }
}

DIFFTEST(PlayerWorldGroup, "EEPlayer::FUN_0055701a")
{
    struct Group {
        U32 mUnknown0;
        std::vector<U32> mPlayers;
        U32 mUnknown14;
    };
    U32 (EEPlayer::*find)();
    t.Function(find);
    while (t.Case(2000)) {
        Group ones[4];
        S32 count = t.Random(0, 4);
        MakeThings(t);
        sPlayer->mPlayerNumber = t.Random(0, 7);
        for (S32 i = 0; i < 4; i++) {
            for (S32 j = t.Random(0, 3); j > 0; j--)
                ones[i].mPlayers.push_back(t.Random(0, 7));
        }
        U32 *groups = (U32 *)&EEWorld::DAT_00918300.mUnknown9b0;
        groups[1] = (U32)ones;
        groups[2] = (U32)(ones + count);
        U32 found = (((EEPlayer *)sPlayer)->*find)();
        t.Put(found);
        groups[1] = groups[2] = 0;
    }
}

// one class with an improvement, its level and what the table allows
static void MakeImproved(Test &t)
{
    static Made<EEUnitClassUpgrade> sUpgrade;
    static Made<EEUCUpgradeTable> sTable;
    static EEUnitClassUpgrade *sUpgrades[kThings];
    static DbWorldRow sRows[80];
    EEUnitClass *(*classes)[kThings];
    EEWorldTable *world;
    U32 *upgrades = (U32 *)&sPlayer->mUpgrades;
    S32 i;

    t.Find("EEUnitClass::DAT_009418a0", classes);
    t.Find("DAT_00917bb0", world);
    MakeThings(t);
    memset(&sUpgrade, 0, sizeof(sUpgrade));
    for (i = 0; i < kThings; i++) {
        (*classes)[i] = i == 3 ? NULL : (EEUnitClass *)sClasses[i];
        sClasses[i]->mTech = t.OneIn(6) ? kNoTechnology : i;
        sClasses[i]->mIndex = i;
        sClasses[i]->mAttack = 1;
        sClasses[i]->mUpgrade = sTable;
        sUpgrades[i] = sUpgrade;
    }
    sUpgrade->mUnitClass = sClasses[0];
    sUpgrade->mImprovement.mTotal = t.Random(0, 10);
    for (i = 0; i < kUpgradeCount; i++) {
        sUpgrade->mImprovement.mLevels[i] = t.Random(0, 6);
        sTable->mUpgrades[i].mStep = t.OneIn(5) ? 0.0f : t.RandomFloat(-0.5f, 2.0f);
    }
    sTable->mField_d8 = t.Random(1, 5);
    upgrades[1] = (U32)sUpgrades;
    upgrades[2] = (U32)(sUpgrades + kThings);
    for (i = 0; i < 80; i++) {
        sRows[i].field_10 = i == 47 ? t.Random(4, 14) : i * 3;
        sRows[i].field_14 = i * 5;
    }
    ((U32 *)&world->mRows)[1] = (U32)sRows;
    ((U32 *)&world->mRows)[2] = (U32)(sRows + 80);
}

DIFFTEST(PlayerImproves, "EEPlayer::FUN_00555954")
{
    bool (EEPlayer::*can)(U32, S32, S32);
    t.Function(can);
    while (t.Case(5000)) {
        MakeImproved(t);
        t.Put((((EEPlayer *)sPlayer)->*can)(t.Random(0, kThings - 1), t.Random(0, kUpgradeCount - 1), 0));
    }
}
