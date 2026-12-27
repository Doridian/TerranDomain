// The tech tree, loaded from a table made up here.
#include "Replace.h"
#include "SmallWorld.h"

#include "../../src/lle/UString.h"
#include "../../src/ee/EEEvent.h"
#include "../../src/ee/EEGameVariant.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/DbRows.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/lle/ESChecksum.h"

static void AddNode(Test &t, TableFile &file, DbTechTreeRow &row)
{
    row.button = -1;                    // no such button
    row.timeMs = t.Random(0, 100000);
    row.costFood = t.Random(0, 1000);
    row.costWood = t.Random(0, 1000);
    row.costStone = t.Random(0, 1000);
    row.costGold = t.Random(0, 1000);
    row.costIron = t.Random(0, 1000);
    row.field_e4 = t.RandomFloat(0.0f, 4.0f);
    row.field_e8 = t.RandomFloat(0.0f, 4.0f);
    row.field_ec = t.RandomFloat(0.0f, 4.0f);
    row.field_f0 = t.RandomFloat(0.0f, 4.0f);
    row.field_f4 = RandomBool(t);
    row.field_f5 = RandomBool(t);
    file.Add(&row, sizeof(row));
    U32 objects = t.Random(0, 3);
    file.Add(objects);
    for (U32 i = 0; i < objects; i++)
        file.Add(t.Random(0, 700));
}

// A tree made by its side's own code: 14 epochs, ids as the game's.
class Tree {
public:
    Tree(Test &t)
    {
        t.Find("EETechTree::EETechTree", mConstruct);
        t.Find("EETechTree::~EETechTree", mDestroy);
        t.Find("EETechTree::Create", mCreate);
        t.Find("EETechTree::FUN_005bb8ad", mDeleteData);
    }

    EETechTree *Make(Test &t)
    {
        TableFile file(t, "techtree.dat");
        S32 i;
        U32 j;
        for (i = 0; i < kEpochCount; i++) {
            DbTechTreeRow row;
            U32 techs = t.Random(0, 6);
            S32 first = (i + 1) * kTechsPerEpoch + t.Random(0, 3);
            RandomRow(t, row);
            row.id = i;
            row.field_100 = first;
            file.Add(techs);
            AddNode(t, file, row);
            for (j = 0; j < techs; j++) {
                RandomRow(t, row);
                row.id = first + j;
                AddNode(t, file, row);
            }
        }
        mTree = (EETechTree *)operator new(sizeof(EETechTree));
        (mTree->*mConstruct)();
        t.Put((mTree->*mCreate)(file.Spec()));
        for (i = 0; i < kEpochCount; i++) {
            SetState(t, mTree->mEpochs[i]);
            for (j = 0; j < mTree->mEpochs[i].mTechs.size(); j++)
                SetState(t, mTree->mEpochs[i].mTechs[j]);
        }
        return mTree;
    }

    void Delete()
    {
        (mTree->*mDeleteData)();
        (mTree->*mDestroy)();
        operator delete(mTree);
    }

private:
    static void SetState(Test &t, EETechTreeNode &node)
    {
        node.mIsResearched = RandomBool(t);
        node.mIsObsolete = RandomBool(t);
    }

    void (EETechTree::*mConstruct)();
    void (EETechTree::*mDestroy)();
    S32 (EETechTree::*mCreate)(FSFileSpec &);
    void (EETechTree::*mDeleteData)();
    EETechTree *mTree;
};

// Its entries, which only itself and its heirs may read
class ReadableChecksum : public ESChecksum {
public:
    ReadableChecksum(bool isVerbose) : ESChecksum(isVerbose) {}
    using ESChecksum::mEntries;
};

DIFFTEST(TechTreeChecksum, "EETechTree::FUN_005bbb15")
{
    void (EETechTree::*add)(ESChecksum &);
    t.Function(add);
    Tree made(t);
    while (t.Case(200)) {
        EETechTree *tree = made.Make(t);
        ReadableChecksum checksum(RandomBool(t));
        (tree->*add)(checksum);
        t.Put(checksum.GetTotalChecksum());
        t.Put(checksum.mEntries.size());
        for (U32 i = 0; i < checksum.mEntries.size(); i++) {
            t.Put((const char *)checksum.mEntries[i].GetDescription());
            t.Put(checksum.mEntries[i].GetChecksum());
        }
        made.Delete();
    }
}

DIFFTEST(TechState, "EETechTree::GetTechIDState")
{
    bool (EETechTree::*get)(S32, bool &, bool &, bool &);
    t.Function(get);
    Tree made(t);
    while (t.Case(100)) {
        EETechTree *tree = made.Make(t);
        for (S32 i = 0; i < 200; i++) {
            bool state[3] = { false, false, false };
            S32 id = t.OneIn(4) ? t.Random(-2, 16) : t.Random(0, 15) * kTechsPerEpoch + t.Random(-1, 10);
            t.Put(id);
            t.Put((tree->*get)(id, state[0], state[1], state[2]));
            t.Put(state, sizeof(state));
        }
        made.Delete();
    }
}

static Test *sTest;

static bool __fastcall IsInSet(EEUnitSet *, void *, S32 unitClass)
{
    sTest->Put(unitClass);
    return sTest->OneIn(2);
}

// Any node of a tree, none if it has no technologies
static EETechTreeNode *AnyNode(Test &t, EETechTree *tree)
{
    std::vector<EETechTreeNode> &techs = tree->mEpochs[t.Random(0, kEpochCount - 1)].mTechs;

    return techs.size() == 0 ? NULL : &techs[t.Random(0, techs.size() - 1)];
}

DIFFTEST(TechCost, "EETechTreeNode::FUN_005be8b4")
{
    S32 (EETechTreeNode::*cost)(S32, U32, float);
    static EEUnitClassUpgrade *upgrades[kThings];
    static Made<EEGameVariant> variants[2];
    static EEGameVariant *variantPointers[2];
    static DbWorldRow rows[100];
    static U32 set[16];
    U32 *table;
    EEWorldTable *world;
    EEUnitSetManager *sets;
    t.Function(cost);
    sTest = &t;
    Tree made(t);
    Replace(t, "EEUnitSet::FUN_0052bfa4", IsInSet);
    t.Find("EEGameVariant::DAT_008cf528", table);
    t.Find("DAT_00917bb0", world);
    t.Find("DAT_00917570", sets);
    table[1] = (U32)variantPointers;
    table[2] = (U32)(variantPointers + 2);
    ((DbWorldRow **)&world->mRows)[1] = rows;
    ((DbWorldRow **)&world->mRows)[2] = rows + 100;
    ((DbWorldRow **)&world->mRows)[3] = rows + 100;
    sets->mSets.resize(4, NULL);
    sets->mSets[2] = (EEUnitSet *)set;
    EETechTree *tree = NULL;
    while (t.Case(2000)) {
        S32 i;
        MakeWorld(t);
        if (tree == NULL || t.GetCase() % 20 == 0) {        // it comes from a file, which takes far longer than what is asked of it
            if (tree != NULL)
                made.Delete();
            tree = made.Make(t);
        }
        for (i = 0; i < kThings; i++) {
            upgrades[i] = t.OneIn(5) ? NULL : (EEUnitClassUpgrade *)sUpgrades[i];
            sUpgrades[i]->mUnknown90 = t.RandomFloat(0.1f, 3.0f);
        }
        ((EEUnitClassUpgrade ***)&sPlayers[1]->mUpgrades)[1] = upgrades;
        ((EEUnitClassUpgrade ***)&sPlayers[1]->mUpgrades)[2] = upgrades + kThings;
        for (i = 0; i < 2; i++) {
            variantPointers[i] = variants[i];
            variants[i]->mField_d8 = t.RandomFloat(0.1f, 3.0f);
            variants[i]->mField_dc = t.Random(1, 2);
        }
        EEWorld::DAT_00918300.mOptions.mGameVariant = t.Random(0, 1);
        rows[80].field_0 = t.RandomFloat(0.0f, 1.0f);
        tree->mOwner = sPlayers[1];
        tree->mCurrentEpoch = t.Random(0, kEpochCount - 1);
        for (i = 0; i < 20; i++) {
            EETechTreeNode *node = AnyNode(t, tree);
            if (node == NULL)
                continue;
            node->mData->mMakesObject = !t.OneIn(3);
            node->mData->mObject = t.Random(0, kThings - 1);
            node->mData->mKind = t.OneIn(2) ? kTechWonder : t.Random(0, 9);
            U32 object = t.Random(0, 3);
            S32 *after = NULL;
            if (t.OneIn(2) && node->mData->mCostsAfter.find(1) == node->mData->mCostsAfter.end()) {
                after = new S32[kCostCount];
                for (S32 j = 0; j < kCostCount; j++)
                    after[j] = t.Random(0, 500);
                node->mData->mCostsAfter[1] = after;
            }
            t.Put((node->*cost)(t.Random(0, kCostCount - 1), object, t.RandomFloat(0.1f, 3.0f)));
        }
    }
    made.Delete();
    table[1] = table[2] = 0;
    for (S32 i = 1; i < 4; i++)
        ((DbWorldRow **)&world->mRows)[i] = NULL;
}

static void __fastcall NoteMedia(EEPlayer *player, void *, U32 object, unsigned char kinds)
{
    sTest->Put(player->mPlayerNumber);
    sTest->Put(object);
    sTest->Put((U32)kinds);
}

static void __fastcall NoteObject(EEPlayer *, void *, U32 object)
{
    sTest->Put("object");
    sTest->Put(object);
}

static void __fastcall NoteTechnology(EEPlayer *, void *, S32 id)
{
    sTest->Put("technology");
    sTest->Put(id);
}

DIFFTEST(EpochMedia, "EETechTreeEpoch::FUN_005bf168")
{
    void (EETechTreeEpoch::*reference)(EEPlayer *);
    static void *vtable[64];
    EEUnitClass **classes;
    t.Function(reference);
    sTest = &t;
    Tree made(t);
    Replace(t, "EEPlayer::FUN_00558cb6", NoteMedia);
    Replace(t, "EEPlayer::FUN_00558c93", NoteObject);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    vtable[0x88 / 4] = NoteTechnology;
    while (t.Case(500)) {
        S32 i;
        MakeWorld(t);
        EETechTree *tree = made.Make(t);
        *(void ***)(EEPlayer *)sPlayers[2] = vtable;
        tree->mOwner = sPlayers[2];
        tree->mStartEpoch = t.Random(0, kEpochCount - 1);
        for (i = 0; i < kThings; i++) {
            classes[i + 1] = t.OneIn(6) ? NULL : (EEUnitClass *)sClasses[i];
            sClasses[i]->mFamily = t.OneIn(3) ? t.Random(0, 30) : t.OneIn(2) ? 3 : 22;
        }
        EETechTreeEpoch &epoch = tree->mEpochs[t.Random(0, kEpochCount - 1)];
        epoch.mData->mEvent = -1;
        epoch.mData->mMakesObject = RandomBool(t);
        epoch.mData->mObject = t.Random(0, kThings);
        for (i = 0; i < (S32)epoch.mTechs.size(); i++) {
            EETechTreeNode &node = epoch.mTechs[i];
            node.mData->mObject = t.Random(0, kThings);
            // an id of an epoch's, the last or the first that isn't one
            if (t.OneIn(6))
                node.mData->mId = kEpochCount + t.Random(-1, 1);
            node.mIsObsoleteInEditor = t.OneIn(4);
            node.mToEpoch = tree->mStartEpoch + t.Random(-1, 2);
        }
        (epoch.*reference)(sPlayers[2]);
        t.Put(epoch.mUnknown30.size());
        for (i = 0; i < (S32)epoch.mUnknown30.size(); i++)
            t.Put(epoch.mUnknown30[i]);
        made.Delete();
    }
}

static void PutNode(Test &t, EETechTreeNode &node)
{
    t.Put(node.mData->mId);
    t.Put((U32)node.mData->mMakesObject);
    t.Put(&node.mIsResearched, 3);
    t.Put(node.mEpoch);
    t.Put(node.mToEpoch);
    t.Put(&node.mMet, 4);
    t.Put((U32)node.mButton);
    t.Put(node.mData->mCostsAfter.size());
    for (std::map<U32, S32 *>::iterator i = node.mData->mCostsAfter.begin(); i != node.mData->mCostsAfter.end(); ++i) {
        t.Put(i->first);
        t.Put(i->second, kCostCount * sizeof(S32));
    }
}

DIFFTEST(TechAssign, "??4EETechTreeNode@@QAEAAV0@ABV0@@Z")
{
    EETechTreeNode &(EETechTreeNode::*assign)(const EETechTreeNode &);
    t.Function(assign);
    Tree made(t);
    while (t.Case(500)) {
        EETechTree *tree = made.Make(t);
        EETechTreeNode *from = AnyNode(t, tree);
        EETechTreeNode *to = AnyNode(t, tree);
        if (from != NULL && to != NULL) {
            TechData_005bd8cf *data = to->mData;
            from->mUnknown06 = RandomBool(t);
            from->mMet = (unsigned char)t.Random(0, kMetAll);
            from->mUnknown1d = RandomBool(t);
            from->mIsObsoleteInEditor = RandomBool(t);
            from->mUnknown1f = RandomBool(t);
            from->mButton = (EEButtonObject *)t.Random(1, 100);
            from->mEpoch = t.Random(0, 13);
            from->mToEpoch = t.Random(0, 13);
            for (S32 i = t.Random(0, 3); i > 0; i--) {
                S32 *costs = new S32[kCostCount];
                for (S32 j = 0; j < kCostCount; j++)
                    costs[j] = t.Random(0, 500);
                from->mData->mCostsAfter[i * 7] = costs;
            }
            // the data are shared: with its own costs left, both use what was emptied before
            t.Put((U32)(&(to->*assign)(*from) == to));
            t.Put((U32)(to->mData == from->mData));
            t.Put((U32)(to->mTree == tree));
            PutNode(t, *to);
            PutNode(t, *from);
            to->mData = data;
            from->mButton = to->mButton = NULL;
        }
        made.Delete();
    }
}

// The table of what changes each unit is made by its own side's 005bb475, from
// its tree of all technologies, the events and their effects. It isn't emptied, so
// all cases have one tree, and the table grows.
DIFFTEST(TechUpgrades, "EETechTree::FUN_005bbd39")
{
    static const S32 types[] = { 6, 9, 15, 16, 17, 18, 20, 21, 2, 19 };
    static U32 effectsOf[100][4];
    bool (*isOfStart)(EETechTree *, U32, U32 &);
    void (*find)();
    EEUnitClass **classes;
    EEEvent *events;
    DbEffectRow *effects;
    EETechTree *all;
    S32 i;
    U32 j;
    t.Function(isOfStart);
    t.Find("EETechTree::FUN_005bb475", find);

    t.Find("EEUnitClass::DAT_009418a0", classes);
    t.Find("EEEvent::DAT_0093b1b8", events);
    t.Find("DAT_00919e70", effects);
    t.Find("DAT_00917de8", all);

    EETechTree *tree = NULL;
    Tree made(t);
    while (t.Case(60)) {
        MakeWorld(t);
        for (i = 0; i < kThings; i++) {
            classes[i + 1] = t.OneIn(8) ? NULL : (EEUnitClass *)sClasses[i];
            sClasses[i]->mIndex = i + 1;
        }
        if (tree == NULL)
            tree = made.Make(t);
        std::vector<S32> ids;
        for (i = 0; i < 100; i++) {
            events[i].mEffects = effectsOf[i];
            events[i].mEffectCount = t.Random(0, 4);
            for (j = 0; j < 4; j++)
                effectsOf[i][j] = t.Random(0, 99);
        }
        for (i = 0; i < kEpochCount; i++)
            for (j = 0; j < tree->mEpochs[i].mTechs.size(); j++)
                ids.push_back(tree->mEpochs[i].mTechs[j].mData->mId);
        for (i = 0; i < 100; i++) {
            effects[i].type = types[t.Random(0, 9)];
            effects[i].object = t.OneIn(4) ? -1 : t.Random(0, kThings);
            effects[i].tech = ids[t.Random(0, ids.size() - 1)];
        }
        // the tree of all is made of the same data
        for (i = 0; i < kEpochCount; i++) {
            all->mEpochs[i].mData = tree->mEpochs[i].mData;
            all->mEpochs[i].mField_100 = tree->mEpochs[i].mField_100;
            all->mEpochs[i].mTechs.resize(tree->mEpochs[i].mTechs.size());
            tree->mEpochs[i].mEpoch = i;
            tree->mEpochs[i].mData->mEvent = t.Random(-1, 99);
            for (j = 0; j < tree->mEpochs[i].mTechs.size(); j++) {
                EETechTreeNode &node = tree->mEpochs[i].mTechs[j];
                node.mEpoch = i;
                node.mIsObsoleteInEditor = t.OneIn(4);
                node.mData->mEvent = t.Random(-1, 99);
                node.mData->mObject = t.Random(0, kThings);
                all->mEpochs[i].mTechs[j].mData = node.mData;
                all->mEpochs[i].mTechs[j].mTree = all;
            }
        }
        find();
        for (tree->mStartEpoch = 0; tree->mStartEpoch < kEpochCount; tree->mStartEpoch++) {
            for (i = 0; i <= kThings + 1; i++) {
                U32 flags = 0;
                t.Put(isOfStart(tree, i, flags));
                t.Put(flags);
            }
        }
        for (i = 0; i < kEpochCount; i++) {
            for (j = 0; j < all->mEpochs[i].mTechs.size(); j++)
                all->mEpochs[i].mTechs[j].mData = NULL;
            all->mEpochs[i].mTechs.clear();
            all->mEpochs[i].mData = NULL;
        }
        for (i = 0; i < 100; i++)
            events[i].mEffects = NULL;
    }
    made.Delete();
}
