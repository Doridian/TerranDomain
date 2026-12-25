// The tech tree, loaded from a table made up here.
#include "TableFile.h"

#include "../../src/lle/UString.h"
#define private public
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

DIFFTEST(TechTreeChecksum, "EETechTree::FUN_005bbb15")
{
    void (EETechTree::*add)(ESChecksum &);
    t.Function(add);
    Tree made(t);
    while (t.Case(200)) {
        EETechTree *tree = made.Make(t);
        ESChecksum checksum(RandomBool(t));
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
