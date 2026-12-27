// Players that are made up here: only the fields that the functions read, and a
// table of virtual functions of our own where they call one.
#include "../difftest/Dinkum.inl"
#include "Replace.h"
#include "TableFile.h"

#include <windows.h>

#define private public
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEGoalQueueContainer.h"
#include "../../src/ee/EEMap.h"
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/RTSTile.h"
#include "../../src/lle/FSMemoryFile.h"
#include "../../src/lle/TMTimer.h"

typedef std::pair<const U32, EEQueuedImprovement> QueuedPair;
template class std::tree<U32, QueuedPair, std::less<U32>, std::allocator<QueuedPair> >;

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
        U32 *groups = (U32 *)&EEWorld::DAT_00918300.mTeams;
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
    static DbWorldRow sRows[90];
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
    for (i = 0; i < 90; i++) {
        sRows[i].field_10 = i == 47 ? t.Random(4, 14) : i * 3;
        sRows[i].field_14 = i * 5;
    }
    ((U32 *)&world->mRows)[1] = (U32)sRows;
    ((U32 *)&world->mRows)[2] = (U32)(sRows + 90);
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

// what the functions that gave way were called with, in order
static Test *sTest;

static void Note(const char *what, U32 value)
{
    sTest->Put(what);
    sTest->Put(value);
}

static void __fastcall NoteRefresh(void *, int)
{
    Note("interface", 0);
}

DIFFTEST(PlayerNextImprovement, "EEPlayer::FUN_0055a5cc")
{
    bool (EEPlayer::*next)(U32);
    t.Function(next);
    sTest = &t;
    Replace(t, "EEUserInterface::FUN_00661fd4", NoteRefresh);
    while (t.Case(5000)) {
        S32 i;
        MakeImproved(t);
        std::map<U32, EEQueuedImprovement> &queue
            = *new (&sPlayer->mQueuedImprovements) std::map<U32, EEQueuedImprovement>;
        for (i = 0; i < kThings; i++)
            if (!t.OneIn(4)) {
                queue[i].mUnknown0 = 0.0f;
                for (S32 j = t.Random(0, 3); j > 0; j--)
                    queue[i].mUnknown4.push_back(t.Random(0, kUpgradeCount - 1));
            }
        sPlayer->mUnknownb41 = t.OneIn(4);
        EEWorld::DAT_00918300.mPlayers[1] = t.OneIn(2) ? (EEPlayer *)sPlayer : NULL;
        EEWorld::DAT_00918300.mOwnPlayer = 1;
        for (i = 0; i < kThings; i++)
            t.Put((((EEPlayer *)sPlayer)->*next)(i));
        t.Put((U32)queue.size());
        for (i = 0; i < kThings; i++)
            if (queue.find(i) != queue.end()) {
                t.Put(queue[i].mUnknown0);
                t.Put((U32)queue[i].mUnknown4.size());
            }
        queue.~map();
    }
}

static void __fastcall GiveIds(EETechTree *tree, int, std::vector<U32> *ids)
{
    Note("tree", (U32)tree);
    for (S32 i = sTest->Random(0, 6); i > 0; i--)
        ids->push_back(sTest->Random(0, 39));
}

static S32 __fastcall SaveTree(EETechTree *tree, int, U32 major, U32 minor, FSFile &file)
{
    U32 value = sTest->Random();
    Note("tree", (U32)tree);
    Note("save", major);
    Note("save", minor);
    Note("save", value);
    file.Write(value);
    return keseOK;
}

static S32 __fastcall LoadTree(EETechTree *tree, int, U32 major, U32 minor, FSFile &file)
{
    U32 value = 0;
    file.Read(value);
    Note("tree", (U32)tree);
    Note("load", major);
    Note("load", minor);
    Note("load", value);
    return sTest->OneIn(4) ? 5 : keseOK;
}

static void __fastcall SetEpochs(EETechTree *tree, int, S32 start, S32 end)
{
    Note("tree", (U32)tree);
    Note("start", start);
    Note("end", end);
}

static void __fastcall UpdateTree(EETechTree *tree, int, bool first, bool second)
{
    Note("tree", (U32)tree);
    Note("first", first);
    Note("second", second);
}

static void __fastcall NoteWorld(EEWorld *, int)
{
    Note("world", 0);
}

static void __fastcall ResetTree(EEPlayer *player, int)
{
    // the epochs are to be taken before
    player->mTechTree->mStartEpoch = player->mTechTree->mEndEpoch = 77;
    Note("reset", (U32)player);
}

static void __fastcall ResetUpgrades(EEPlayer *player, int)
{
    Note("upgrades", (U32)player);
}

static void __fastcall NoteMade(EEPlayer *, int, U32 unitClass)
{
    Note("made", unitClass);
}

DIFFTEST(PlayerRebuildsTree, "EEPlayer::FUN_0055a781")
{
    static Made<EETechTree> sTree;
    static Made<TechData_005bd8cf> sData[kThings];
    void (EEPlayer::*rebuild)(bool);
    t.Function(rebuild);
    sTest = &t;
    Replace(t, "EETechTree::FUN_005bbad8", GiveIds);
    Replace(t, "EETechTreeEpoch::FUN_005bdfc1", NodeOf);
    Replace(t, "EEPlayer::FUN_0055a736", ResetTree);
    Replace(t, "EEPlayer::FUN_0055a912", ResetUpgrades);
    Replace(t, "EEPlayer::FUN_0055c0a2", NoteMade);
    Replace(t, "EETechTree::FUN_005bc632", SaveTree);
    Replace(t, "EETechTree::FUN_005bc1f2", LoadTree);
    Replace(t, "EETechTree::FUN_005bc8f6", SetEpochs);
    Replace(t, "EETechTree::FUN_005bc173", UpdateTree);
    Replace(t, "EEWorld::FUN_00530d4b", NoteWorld);
    while (t.Case(2000)) {
        MakeThings(t);
        sPlayer->mTechTree = sTree;
        sTree->mStartEpoch = t.Random(0, 14);
        sTree->mEndEpoch = t.Random(0, 14);
        for (S32 i = 0; i < kThings; i++) {
            sNodes[i]->mData = sData[i];
            sNodes[i]->mUnknown1f = t.OneIn(2);
            sData[i]->mObject = t.Random(0, 299);
        }
        (((EEPlayer *)sPlayer)->*rebuild)(t.OneIn(2));
    }
}

static S32 sNew[3];             // what an upgrade is to have afterwards

static void __fastcall NewNumbers(EEUnitClassUpgrade *upgrade, int)
{
    upgrade->mFlightTime = sNew[0];
    upgrade->mHitPoints = sNew[1];
    upgrade->mField_2f0[0] = sNew[2];
    Note("numbers", (U32)upgrade);
}

static void __fastcall SetHitPoints(EEUnit *unit, int, S32 hitPoints)
{
    Note("unit", (U32)unit);
    Note("hit points", hitPoints);
}

static void __fastcall NewAreaEffects(EEComplexUnit *unit, int)
{
    Note("area effects", (U32)unit);
}

static void __fastcall NoteCivilization(void *civilization, int, const std::vector<U16> &bought, U32 player, bool isNew)
{
    Note("civilization", (U32)civilization);
    Note("player", player);
    Note("new", isNew);
    for (U32 i = 0; i < bought.size(); i++)
        Note("bought", bought[i]);
}

static Made<EEUnitClassUpgrade> sUpgradeOf[kThings];
static EEUnitClassUpgrade *sAllUpgrades[kUnitClassCount];

// an upgrade for each class but one, and units of the first three
static void MakeUpgraded(Test &t)
{
    EEUnitClass *(*classes)[kThings];
    U32 *upgrades = (U32 *)&sPlayer->mUpgrades;
    t.Find("EEUnitClass::DAT_009418a0", classes);
    MakeThings(t);
    for (S32 i = 0; i < kThings; i++) {
        sUpgradeOf[i].Clear();
        sUpgradeOf[i]->mUnitClass = sClasses[i];
        sUpgradeOf[i]->mFlightTime = t.OneIn(4) ? 0 : t.Random(1, 500);
        sUpgradeOf[i]->mHitPoints = t.OneIn(8) ? 0 : t.Random(1, 900);
        sUpgradeOf[i]->mPower = t.OneIn(8) ? 0 : t.Random(1, 900);
        sUpgradeOf[i]->mField_2f0[0] = t.Random(0, 1);
        sClasses[i]->mIndex = i;
        sClasses[i]->mFlightTime = t.Random(0, 1);
        (*classes)[i] = i == 3 ? NULL : (EEUnitClass *)sClasses[i];
        sAllUpgrades[i] = i == 4 ? NULL : (EEUnitClassUpgrade *)sUpgradeOf[i];
        sThings[i]->mClass = sClasses[t.Random(0, 2)];
        sThings[i]->mHitPoints = t.OneIn(6) ? 0 : t.Random(1, 900);
        sThings[i]->mFlightTime = t.Random(0, 500);
        sThings[i]->mPower = t.Random(0, 900);
        sThings[i]->mUnknown340 = t.OneIn(2);
    }
    upgrades[1] = (U32)sAllUpgrades;
    upgrades[2] = (U32)(sAllUpgrades + kUnitClassCount);
}

DIFFTEST(PlayerNewNumbers, "EEPlayer::FUN_0055a912")
{
    void (EEPlayer::*reset)();
    t.Function(reset);
    sTest = &t;
    Replace(t, "EEUnitClassUpgrade::FUN_00627942", NewNumbers);
    Replace(t, "EEUnit::FUN_00616f30", SetHitPoints);
    Replace(t, "EEComplexUnit::FUN_005f17af", NewAreaEffects);
    Replace(t, "Class_0052198c::FUN_00521c9c", NoteCivilization);
    while (t.Case(5000)) {
        S32 i;
        MakeUpgraded(t);
        sPlayer->mPlayerNumber = t.Random(0, 7);
        sNew[0] = t.OneIn(3) ? sUpgradeOf[0]->mFlightTime : t.Random(0, 500);
        sNew[1] = t.OneIn(3) ? sUpgradeOf[0]->mHitPoints : t.Random(0, 900);
        sNew[2] = t.Random(0, 1);
        std::vector<U16> &bought = *new ((void *)&sPlayer->mUnknown468.FUN_00672f8e()) std::vector<U16>;
        for (i = t.Random(0, 3); i > 0; i--)
            bought.push_back((U16)t.Random());
        (((EEPlayer *)sPlayer)->*reset)();
        for (i = 0; i < kThings; i++)
            t.Put(sThings[i]->mFlightTime);
        bought.~vector();
    }
}

static void __fastcall ChangeUpgrade(EEUnitClassUpgrade *upgrade, int, U32 kind, S32 count)
{
    Note("kind", kind);
    Note("count", count);
    upgrade->mFlightTime = sNew[0];
    upgrade->mHitPoints = sNew[1];
    upgrade->mPower = sNew[2];
}

static void __fastcall SeesNoMore(EEUnit *unit, int)
{
    Note("sees no more", (U32)unit);
}

static void __fastcall Sees(EEUnit *unit, int)
{
    Note("sees", (U32)unit);
}

static void *sUnitTable[64];

DIFFTEST(PlayerImprovement, "EEPlayer::FUN_0055c0e0")
{
    void (EEPlayer::*improve)(U32, U32, bool);
    t.Function(improve);
    sTest = &t;
    Replace(t, "EEUnitClassUpgrade::FUN_0062792b", ChangeUpgrade);
    Replace(t, "EEUnit::FUN_00616f30", SetHitPoints);
    sUnitTable[0xc / 4] = (void *)Sees;
    sUnitTable[0x24 / 4] = (void *)SeesNoMore;
    while (t.Case(10000)) {
        S32 i;
        static const U32 sKinds[] = { 8, 9, 11, 3 };
        U32 kind = sKinds[t.Random(0, 3)];
        MakeUpgraded(t);
        sNew[0] = t.Random(0, 500);
        sNew[1] = t.Random(0, 900);
        sNew[2] = t.Random(0, 900);
        for (i = 0; i < kThings; i++) {
            *(void ***)(EEComplexUnit *)sThings[i] = sUnitTable;
            if (kind != 9)                  // else they're all complex
                sThings[i]->mComplexUnit = sThings[i];
        }
        (((EEPlayer *)sPlayer)->*improve)(t.Random(0, 4), kind, t.OneIn(2));
        for (i = 0; i < kThings; i++) {
            t.Put(sThings[i]->mFlightTime);
            t.Put(sThings[i]->mPower);
        }
    }
}

static Made<EEPlayer> sOther;

#define NOTE_PLAYER(name)                                       \
    static void __fastcall name(void *that, int, EEPlayer *player) \
    {                                                           \
        Note(#name, (U32)that);                                 \
        Note(#name, (U32)player);                               \
        Note(#name, sPlayer->mIsEnemy[1] * 2 + sOther->mIsEnemy[0]); \
    }

NOTE_PLAYER(SharesNoMore)
NOTE_PLAYER(SharesSight)
NOTE_PLAYER(BecomesFriend)
NOTE_PLAYER(EventsBefore)
NOTE_PLAYER(EventsAfter)
NOTE_PLAYER(AllyNoMore)

static void __fastcall NoteWonder(EEPlayer *player, int, EEUnit *unit, bool isAlone)
{
    Note("wonder", (U32)player);
    Note("wonder", (U32)unit);
    Note("wonder", isAlone);
}

static void __fastcall NoteShown(EEPlayer *player, int)
{
    Note("shown", (U32)player);
}

static void __fastcall NoteOther(void *, int)
{
    Note("other", 0);
}

DIFFTEST(PlayerDiplomacy, "EEPlayer::FUN_0055b8e1")
{
    void (EEPlayer::*change)(EEPlayer *, U32, U32);
    void **panel;
    t.Function(change);
    t.Find("DAT_009428a8", panel);
    sTest = &t;
    Replace(t, "EEPlayer::FUN_00559472", SharesNoMore);
    Replace(t, "EEPlayer::FUN_005545e3", SharesSight);
    Replace(t, "EEPlayer::FUN_0055cba4", BecomesFriend);
    Replace(t, "EEPPlayerEventList::FUN_0055f342", EventsBefore);
    Replace(t, "EEPPlayerEventList::FUN_0055efae", EventsAfter);
    Replace(t, "EEPlayer::FUN_0055940d", AllyNoMore);
    Replace(t, "EEPlayer::FUN_0055bb9f", NoteWonder);
    Replace(t, "EEPlayer::FUN_0055bc4e", NoteShown);
    Replace(t, "EEWorld::FUN_00530d4b", NoteWorld);
    Replace(t, "EEWorld::FUN_0052d3fe", NoteOther);
    Replace(t, "EEMiniMap::FUN_005150f2", NoteOther);
    sUnitTable[0xc / 4] = (void *)Sees;
    sUnitTable[0x24 / 4] = (void *)SeesNoMore;
    while (t.Case(5000)) {
        S32 i;
        U32 kinds[3];
        U32 one = 0;
        MakeThings(t);
        sOther.Clear();
        for (i = 0; i < kThings; i++)
            *(void ***)(EEComplexUnit *)sThings[i] = sUnitTable;
        sThings[3]->mNext = NULL;
        sOther->mFirstUnit = sThings[4];
        sOther->mPlayerNumber = 1;
        sPlayer->mUnknown466 = !t.OneIn(5);
        sOther->mUnknown466 = !t.OneIn(5);
        sPlayer->mIsEnemy[1] = t.Random(0, 1);
        sOther->mIsEnemy[0] = t.Random(0, 1);
        for (i = 0; i < 3; i++)
            kinds[i] = t.Random(4, 5);
        ((U32 *)&sPlayer->mUnknown8e8)[1] = (U32)kinds;
        ((U32 *)&sPlayer->mUnknown8e8)[2] = (U32)(kinds + t.Random(0, 3));
        sThings[5]->mPlayer = t.OneIn(3) ? (EEPlayer *)sPlayer : (EEPlayer *)sOther;
        sPlayer->mUnknown9d8 = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[5];
        std::vector<EEPlayer *> &allies = *new (&sPlayer->mAllies) std::vector<EEPlayer *>;
        std::vector<EEPlayer *> &others = *new (&sOther->mAllies) std::vector<EEPlayer *>;
        EEWorld::DAT_00918300.mOwnPlayer = 1;
        EEWorld::DAT_00918300.mPlayers[1] = t.OneIn(3) ? (EEPlayer *)NULL : t.OneIn(2) ? (EEPlayer *)sPlayer : (EEPlayer *)sOther;
        if (EEWorld::DAT_00918300.mPlayers[1] == NULL)
            one = 1;
        *panel = t.OneIn(2) ? (void *)&one : NULL;
        (((EEPlayer *)sPlayer)->*change)(sOther, t.Random(0, 1), t.Random(0, 1));
        t.Put(sPlayer->mIsEnemy[1]);
        t.Put(sOther->mIsEnemy[0]);
        t.Put((U32)allies.size());
        t.Put((U32)others.size());
        for (i = 0; i < (S32)allies.size(); i++)
            t.Put((U32)allies[i]);
        for (i = 0; i < (S32)others.size(); i++)
            t.Put((U32)others[i]);
        allies.~vector();
        others.~vector();
    }
}

static S32 __fastcall SaveUnit(EEUnit *unit, int, U32 major, U32 minor, FSFile &file)
{
    Note("unit", (U32)unit);
    Note("major", major);
    Note("minor", minor);
    file.Write(unit->mHitPoints);
    return sTest->Random(0, 2);
}

DIFFTEST(PlayerSavesUnit, "EEPlayer::FUN_0055b25c")
{
    S32 (EEPlayer::*save)(RTSUnit *, U32, U32, FSFile &);
    t.Function(save);
    sTest = &t;
    sUnitTable[0x2c / 4] = (void *)SaveUnit;
    while (t.Case(1000)) {
        FSMemoryFile file;
        S32 length = 0;
        MakeThings(t);
        *(void ***)(EEComplexUnit *)sThings[0] = sUnitTable;
        sClasses[0]->mIndex = t.OneIn(3) ? 223 : t.Random(0, 299);
        t.Put((((EEPlayer *)sPlayer)->*save)(sThings[0], t.Random(0, 9), t.Random(0, 300), file));
        file.GetPosition(length);
        t.Put(length);
        file.SetPosition(0, 0, false);
        for (S32 i = 0; i < length; i++) {
            unsigned char byte = 0;
            file.Read(byte);
            t.Put((S32)byte);
        }
    }
}

static bool __fastcall IsOnce(void *, int)
{
    return sTest->OneIn(2);
}

static void __fastcall NoteName(void *civilization, int, const UWideString &name)
{
    Note("civilization", (U32)civilization);
    sTest->Put((const char *)name);
}

DIFFTEST(MessageCivUpgradesPurchased, "EEMCivUpgradesPurchased::Execute")
{
    void (EEMCivUpgradesPurchased::*execute)();
    t.Function(execute);
    sTest = &t;
    Replace(t, "EEGameOptions::FUN_00524ebb", IsOnce);
    Replace(t, "Class_0052198c::FUN_00521eb4", NoteName);
    Replace(t, "Class_0052198c::FUN_00521c9c", NoteCivilization);
    while (t.Case(2000)) {
        char name[20];
        std::vector<U16> bought;
        MakeThings(t);
        sOther.Clear();
        for (S32 i = t.Random(0, 4); i > 0; i--)
            bought.push_back((U16)t.Random());
        t.RandomText(name, 12, "abcdefgh");
        EEMCivUpgradesPurchased message((unsigned char)t.Random(0, 1), bought, UWideString(name), 0);
        EEWorld::DAT_00918300.mPlayers[0] = sPlayer;
        EEWorld::DAT_00918300.mPlayers[1] = sOther;
        EEWorld::DAT_00918300.mOwnPlayer = 1;
        sPlayer->mUnknownb47 = t.OneIn(2);
        sOther->mUnknownb47 = t.OneIn(2);
        (message.*execute)();
        for (S32 j = 0; j < 2; j++) {
            EEPlayer *player = j == 0 ? (EEPlayer *)sPlayer : (EEPlayer *)sOther;
            t.Put(player->mUnknownb45);
            t.Put(player->mUnknownb46);
            t.Put(player->mUnknownb47);
        }
    }
}

static bool __fastcall CanPay(EEPlayer *, int, S32 technology, float share, UWideString *)
{
    Note("technology", technology);
    sTest->Put(share);
    return sTest->OneIn(2);
}

DIFFTEST(PlayerCanImprove, "EEPlayer::FUN_00555575")
{
    bool (EEPlayer::*can)(U32, S32, UWideString *);
    t.Function(can);
    sTest = &t;
    Replace(t, "EEPlayer::FUN_00555a06", CanPay);
    while (t.Case(10000)) {
        S32 i;
        MakeImproved(t);
        for (i = 0; i < kUpgradeCount; i++)
            sClasses[0]->mUpgrade->mUpgrades[i].mCost = t.RandomFloat(0.0f, 2.0f);
        std::map<U32, EEQueuedImprovement> &queue
            = *new (&sPlayer->mQueuedImprovements) std::map<U32, EEQueuedImprovement>;
        for (i = 0; i < kThings; i++)
            if (t.OneIn(2))
                for (S32 j = t.Random(0, 3); j > 0; j--)
                    queue[i].mUnknown4.push_back(t.Random(0, kUpgradeCount - 1));
        t.Put((((EEPlayer *)sPlayer)->*can)(t.Random(0, kThings - 1), t.Random(0, kUpgradeCount - 1), NULL));
        queue.~map();
    }
}

static U32 sNow;

static void __cdecl NoteEvent(EEPlayer *player, EESoundObject *sound)
{
    Note("sound", (U32)player);
    Note("sound", (U32)sound);
}

static EESoundObject *__fastcall SoundOf(EEUnitClassUpgrade *upgrade, int, U32 index)
{
    Note("index", index);
    return (EESoundObject *)upgrade;
}

DIFFTEST(PlayerSpeaks, "EEPlayer::FUN_00558f45")
{
    static Made<EESelectedGroup> sSelection;
    void (EEPlayer::*speak)(EEUnit *);
    EEWorldTable *world;
    t.Function(speak);
    sTest = &t;
    Replace(t, "FUN_0053bb1d", NoteEvent);
    Replace(t, "EEUnitClassUpgrade::FUN_006278b7", SoundOf);
    while (t.Case(1000)) {
        MakeUpgraded(t);
        MakeImproved(t);
        t.Find("DAT_00917bb0", world);
        ((DbWorldRow *)((U32 *)&world->mRows)[1])[83].field_10 = 5000;      // ms
        sPlayer->mSelection = sSelection;
        sSelection->mChanged = t.Random(0, 1);
        sPlayer->mUnknownae4 = t.Random(0, 1);
        sNow = TMGetTime();
        // long ago, or in the time to come, which counts as long ago
        sPlayer->mUnknownae0 = t.OneIn(2) ? sNow - 10000000 : sNow;
        sThings[0]->mUpgrade = sUpgradeOf[0];
        (((EEPlayer *)sPlayer)->*speak)(sThings[0]);
        t.Put(sPlayer->mUnknownae4);
        t.Put(sPlayer->mUnknownae0 - sNow < 1000);
    }
}
