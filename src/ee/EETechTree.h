// EETechTree: what a player has researched and can research,
// db\dbtechtree.dat: 14 epochs, each a node itself, with their technologies.
// Every player has a tree of his own, all of it read from the file; one more
// is nobody's, for looking things up.
#ifndef EE_EETECHTREE_H
#define EE_EETECHTREE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <map>
#include <vector>

class EEButtonObject;
class EEPlayer;
class EETechTree;
class ESChecksum;
class FSFile;
class FSFileSpec;

const S32 kEpochCount = 14;
const S32 kTechsPerEpoch = 1000;        // an epoch's technologies have ids from (epoch + 1) * 1000

// the resources a technology costs
enum {
    kFood = 2,
    kWood,
    kStone,
    kGold,
    kIron,
    kCostCount
};

// A row of the table.
struct TechData_005bd8cf {
    std::map<U32, S32 *> mCostsAfter;               // the costs once this one of mObjects is there
    std::vector<U32> mObjects;                      // the numbers after the row
    S32 mCosts[kCostCount];
    S32 mField_c0;
    S32 mField_c4;
    S32 mField_104;
    S32 mField_cc;
    S32 mKind;
    S32 mId;                                        // dbtechtree.id
    S32 mEvent;                                     // dbevents.row
    S32 mField_78;
    S32 mTimeMs;
    S32 mField_9c;                                  // dbtechtree.id, as the next three
    S32 mField_a0;
    S32 mField_a4;
    S32 mField_a8;
    S32 mObject;                                    // dbobjects.index
    S32 mField_c8;
    S32 mNameString;                                // a string of Language.dll
    S32 mField_d0;
    bool mMakesObject;
    bool mField_b5;
    bool mField_f4;
    bool mField_f5;
};

ASSERT_SIZE(TechData_005bd8cf, 0x80);

// The epoch of a technology's id; an epoch's own id is its number.
inline S32 TechEpoch(S32 id)
{
    return id >= 0 && id < kEpochCount ? id : id / kTechsPerEpoch - 1;
}

class RTSTechTreeNode {
public:
    RTSTechTreeNode()
        : mIsResearched(false), mIsObsolete(false), mUnknown06(false)
    {
    }
    virtual ~RTSTechTreeNode() {}
    virtual bool FUN_005be746() { return mUnknown06; }
    virtual bool FUN_005be74a() { return mIsObsolete; }

    bool mIsResearched;
    bool mIsObsolete;
    bool mUnknown06;
};

class EETechTreeNode : public RTSTechTreeNode {
public:
    EETechTreeNode();
    virtual ~EETechTreeNode();
    virtual bool FUN_005be746();
    virtual bool FUN_005be74a();
    virtual S32 FUN_005be8b4(S32 cost, S32 object, float factor);
    virtual S32 FUN_005be76b() { return mData->mTimeMs; }
    virtual void FUN_005bf168(EEPlayer *player);
    virtual void FUN_005bf335();
    virtual void FUN_005bf592(EEPlayer *player);

    S32 Load(FSFileSpec &file, EETechTree *tree);
    S32 FUN_005be88a();                             // lets go of the data
    U32 FUN_00487268() { return mData->mObjects.size(); }       // how many objects FUN_0042e31f has
    bool FUN_005befcb(S32 object);                  // whether it has that object
    void FUN_005be841();                            // empties mCostsAfter
    bool FUN_005befcb(U32 object);                  // whether an object is one of mObjects
    S32 FUN_0042e31f(U32 index)
    {
        return index < mData->mObjects.size() ? mData->mObjects[index] : mData->mField_104;
    }

    S32 GetEvent() const { return mData->mEvent; }
    S32 GetField_cc() const { return mData->mField_cc; }
    S32 GetMadeObject() const { return mData->mObject; }    // (our name)

    TechData_005bd8cf *mData;
    EETechTree *mTree;
    EEButtonObject *mButton;
    S32 mEpoch;
    S32 mToEpoch;
    unsigned char mUnmet;                           // a bit from 2 for each of mField_9c on that is none
    bool mUnknown1d;
    bool mIsObsoleteInEditor;                       // from the table's field_f5
    bool mUnknown1f;
};

ASSERT_SIZE(EETechTreeNode, 0x20);

class EETechTreeEpoch : public EETechTreeNode {
public:
    EETechTreeEpoch();
    virtual ~EETechTreeEpoch();
    virtual bool FUN_005be746();
    virtual bool FUN_005be74a();
    virtual S32 FUN_005be8b4(S32 cost, S32 object, float factor);
    virtual S32 FUN_005be76b();
    virtual void FUN_005bf168(EEPlayer *player);
    virtual void FUN_005bf335();
    virtual void FUN_005bf592(EEPlayer *player);

    S32 Load(FSFileSpec &file, EETechTree *tree);
    S32 FUN_005bd8fa();                             // lets go of the data, its technologies' too
    void FUN_005bd94c(std::vector<U32> *ids);       // adds its technologies' ids
    EETechTreeNode *FUN_005bdfc1(S32 id);           // itself or a technology; NULL without
    void FUN_005bdb5a(S32 kind);                    // calls FUN_005bf168 of its technologies of a kind
    void FUN_005bddbd(S32 kind);                    // FUN_005bf335
    void FUN_005bdf6f(S32 kind);                    // and FUN_005bf592
    S32 FUN_005bd681() const;                       // how many of its technologies there are already
    S32 GetField_fc() const { return mField_fc; }

private:
    std::vector<EETechTreeNode> mTechs;
    std::vector<S32> mUnknown30;
    S32 mField_fc;
    S32 mField_100;                                 // the id of its first technology
    S32 mUnknown48;
    S32 mField_f8;
    bool mUnknown50;
};

ASSERT_SIZE(EETechTreeEpoch, 0x54);

template <class T>
class RTSTechTree {
public:
    RTSTechTree() : mPlayer(0) {}
    virtual ~RTSTechTree() {}
    virtual void FUN_005bd4e4(T player) { mPlayer = player; }
    virtual void FUN_005bc3de(S32 id) = 0;
    virtual void FUN_005bc440(S32 id, S32) = 0;
    virtual void FUN_005bc4b6(S32 id) = 0;

    T mPlayer;                                      // its number
};

class EETechTree : public RTSTechTree<long> {
public:
    struct Class_0052c625 {
        S32 mUnknown0;
        S32 mUnknown4;
    };

    EETechTree();
    virtual ~EETechTree();
    virtual void FUN_005bc3de(S32 id);
    virtual void FUN_005bc440(S32 id, S32);
    virtual void FUN_005bc4b6(S32 id);

    S32 Create(FSFileSpec &file);
    void FUN_005bb8ad();                            // lets go of the epochs' data
    // false without such a technology
    bool GetTechIDState(S32 id, bool &isResearched, bool &isObsolete, bool &isObsoleteInEditor);
    void FUN_005bc15d();                            // the next epoch, up to the last
    S32 FUN_005bc1f2(U32 major, U32 minor, FSFile &file);       // loads it
    S32 FUN_005bc632(U32 major, U32 minor, FSFile &file);       // saves it
    S32 GetCurrentEpoch() const { return mCurrentEpoch; }   // (our name)
    void FUN_005bc8f6(S32 start, S32 end);          // the epochs it has
    S32 GetStartEpoch() const { return mStartEpoch; }       // (our name)
    S32 GetEndEpoch() const { return mEndEpoch; }           // (our name)
    void FUN_005bc927(S32 id, bool);
    void FUN_005bc93e(EEPlayer *player);            // mOwner
    void FUN_005bc9b1(EETechTree *other);           // the same as another
    void FUN_005bbad8(std::vector<U32> *ids);       // all technologies' ids, without the epochs'
    void FUN_005bbaf5(S32 epoch, std::vector<U32> *ids);
    void FUN_005bbb15(ESChecksum &checksum);        // adds the state of each technology
    void FUN_005bc95a(bool isNew);                  // what can be built is to be shown anew
    void FUN_005bc173(bool isLoaded, bool all);     // sets up what the epochs give
    bool GetUnknown4fc() const { return mUnknown4fc; }
    EEPlayer *FUN_005bc148();
    EETechTreeNode *FUN_004019a1(S32 id)            // NULL without
    {
        S32 epoch = TechEpoch(id);
        return (U32)epoch < kEpochCount ? mEpochs[epoch].FUN_005bdfc1(id) : NULL;
    }
    EETechTreeEpoch *GetEpoch(S32 epoch)            // NULL without (our name)
    {
        return epoch >= 0 && epoch < kEpochCount ? &mEpochs[epoch] : NULL;
    }
    bool GetIsResearched(S32 id)                    // (our name)
    {
        EETechTreeNode *node = FUN_004019a1(id);
        return node != NULL ? node->mIsResearched : false;
    }

private:
    EETechTreeEpoch mEpochs[kEpochCount];
    std::vector<S32> mUnknown4a0;
    std::vector<S32> mUnknown4b0;
    std::vector<S32> mUnknown4c0;
    std::vector<Class_0052c625> mUnknown4d0;
    EEPlayer *mOwner;                               // NULL: the one with mPlayer
    // these three in the order the names EETechTree-CurrentEpoch, -StartEpoch
    // and -EndEpoch have, and in which ee:5bc632 saves them
    S32 mCurrentEpoch;
    S32 mStartEpoch;
    S32 mEndEpoch;
    S32 mUnknown4f0;
    S32 mUnknown4f4;
    S32 mUnknown4f8;
    bool mUnknown4fc;
};

ASSERT_SIZE(EETechTree, 0x500);

#endif
