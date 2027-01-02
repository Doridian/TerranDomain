// EETechTree: what a player has researched and can research,
// db\dbtechtree.dat: 14 epochs, each a node itself, with their technologies.
// Every player has a tree of his own, all of it read from the file; one more
// is nobody's, for looking things up.
#ifndef EE_EETECHTREE_H
#define EE_EETECHTREE_H

#include "../common/Edition.h"
#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIHotKey.h"

#include <map>
#include <vector>

class EEButtonObject;
class EEComplexUnit;
class EEPlayer;
class EEUnit;
class EETechTree;
class ESChecksum;
class FSFile;
class FSFileSpec;
class UWideString;

#ifdef PORT
const S32 kEpochRoom = 15;              // kEpochCount is in Edition.h: one more in The Art of Conquest
#else
const S32 kEpochCount = 14;
const S32 kEpochRoom = kEpochCount;
#endif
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

// TechData_005bd8cf::mKind (our names)
enum {
    kTechOrder = 3,                     // in The Art of Conquest: that there is an order
    kTechWonder = 4,
    kTechCalamity = 5,                  // mField_cc is which
    kTechWall = 6,
    kTechUnitUpgrade = 7,
    kTechHeal = 10
};

const unsigned char kMetAll = 31;       // EETechTreeNode::mMet

// rows of dbevents (our names)
const S32 kEventTechReady = 2001;       // a technology can be researched: there are no such rows
const S32 kEventEpochReady = 2002;

const S32 kFoodName = 30116;            // strings of Language.dll: the resources, from food on
#ifdef PORT
const S32 kCarbonName = 30121;          // what The Art of Conquest's Mars has for wood
#endif
const S32 kEpochNames = 30145;          // and the epochs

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
#ifdef PORT
    // false for what The Art of Conquest's powers bring, which comes neither with its epoch nor with a later start
    bool mComesWithEpoch;
    bool mComesWithStart;
    float mFactors[5];                              // of the costs, for the first of mObjects (kRulePricesByPlace)
#endif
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
    virtual S32 FUN_005be8b4(S32 cost, U32 object, float factor);   // how much of a resource it costs
    virtual S32 FUN_005be76b() { return mData->mTimeMs; }
    virtual void FUN_005bf168(EEPlayer *player);    // references the media it will need
    virtual S32 FUN_005bf335();                     // it's researched now, if it can be: kErrorAlreadyDone if it was
    virtual void FUN_005bf592(EEPlayer *player);    // lets go of what 005bf168 references

    EETechTreeNode &operator=(const EETechTreeNode &other);     // all but the tree; the data stay shared
    S32 Load(FSFileSpec &file, EETechTree *tree);
    void FUN_005be9f9(UWideString &text, S32 object, float factor);     // what it costs, a line for each resource
    bool FUN_005bf041() const;                      // whether it makes a unit or building whose media it needs to have loaded
    bool FUN_005bf080(S32 id);                      // whether it is that technology or needs it, however far back
    void FUN_005bf283(S32 id);                      // that one is researched, or an epoch: enough for this one?
    void FUN_005bf31e();                            // can be researched, whatever it needs
    void FUN_005bf3b3(bool isObsolete, bool withOthers);        // mIsObsoleteInEditor; also those that need it, or that it needs
    void FUN_005bf4c8(bool isObsolete, bool keepMedia);
    void FUN_005bf53b(S32 button);                  // another button, here and where it's made
    S32 FUN_005be88a();                             // lets go of the data
    U32 FUN_00487268() { return mData->mObjects.size(); }       // how many objects FUN_0042e31f has
    void FUN_005be841();                            // empties mCostsAfter
    bool FUN_005befcb(U32 object);                  // whether an object is one of mObjects
    S32 FUN_0042e31f(U32 index)
    {
        return index < mData->mObjects.size() ? mData->mObjects[index] : mData->mField_104;
    }

    // the hot key that dbtechtree has for it, or NULL
    UIHotKey *FUN_00652668() const
    {
        return mData->mField_d0 > 0 && mData->mField_d0 < (S32)UIHotKey::GetHotKeyCount()
                   ? UIHotKey::GetHotKey(mData->mField_d0) : NULL;
    }
    S32 GetId() const { return mData->mId; }        // (our name)
    S32 GetEvent() const { return mData->mEvent; }
    S32 GetField_cc() const { return mData->mField_cc; }
    const std::vector<U32> &GetObjects() const { return mData->mObjects; }  // (our name)
    S32 GetMadeObject() const { return mData->mObject; }    // (our name)

    TechData_005bd8cf *mData;
    EETechTree *mTree;
    EEButtonObject *mButton;
    S32 mEpoch;
    S32 mToEpoch;
    unsigned char mMet;                             // what's there of what it needs: 1 the epoch, 2 to 16 mField_9c on; 31 is all
    bool mUnknown1d;
    bool mIsObsoleteInEditor;                       // from the table's field_f5
    bool mUnknown1f;                                // the media of mObject are referenced
#ifdef PORT
    U32 mTimesSkipped = 0;                          // a unit changed into its class isn't a new one: that often it has no effect

    // The Art of Conquest's that change who researches them, as often as they are
    bool IsRepeated() const { return mData->mKind == 3; }
#endif
};

ASSERT_SIZE(EETechTreeNode, 0x20);

class EETechTreeEpoch : public EETechTreeNode {
public:
    EETechTreeEpoch();
    virtual ~EETechTreeEpoch();
    virtual bool FUN_005be746();
    virtual bool FUN_005be74a();
    virtual S32 FUN_005be8b4(S32 cost, U32 object, float factor);
    virtual S32 FUN_005be76b();
    virtual void FUN_005bf168(EEPlayer *player);
    virtual S32 FUN_005bf335();
    virtual void FUN_005bf592(EEPlayer *player);

    S32 Load(FSFileSpec &file, EETechTree *tree);
    EETechTreeEpoch &operator=(const EETechTreeEpoch &other);   // all but the tree; the data stay shared
    S32 FUN_005bd8fa();                             // lets go of the data, its technologies' too
    S32 FUN_005bd681() const;                       // how many of its technologies there are already
    S32 GetField_fc() const { return mField_fc; }
    void FUN_005bd9b8();                            // one more of mCurrentSOL: at mField_fc the epoch can be researched
    S32 FUN_005bda10(U32 major, U32 minor, FSFile &file);       // loads it
    void FUN_005bda5d(EEPlayer *player);            // has no effect
    void FUN_005bdb5a(S32 kind);                    // references the media of its technologies of a kind
    void FUN_005bdbac(S32 id);                      // obsolete: it or a technology
    void FUN_005bdc1d();                            // obsolete are those whose time is over
    void FUN_005bdc72(S32 id, S32 researched);      // EETechTreeNode::FUN_005bf283 for one
    void FUN_005bdcaa();                            // it and its technologies can be researched
    void FUN_005bdcfe();                            // the same if mCurrentSOL is enough
    void FUN_005bdd8a();                            // researches it and all its technologies
    void FUN_005bddbd(S32 kind);                    // researches its technologies of a kind
    void FUN_005bddf9();                            // researches it
    S32 FUN_005bde0f(S32 id);                       // researches it or a technology
    S32 FUN_005bdf13(U32 major, U32 minor, FSFile &file);       // saves it
    void FUN_005bdf6f(S32 kind);                    // lets go of what 005bdb5a references
    void FUN_005bd94c(std::vector<S32> *ids);       // adds its technologies' ids
    EETechTreeNode *FUN_005bdfc1(S32 id);           // itself or a technology; NULL without

private:
    friend class EETechTree;
    friend class GameState;                         // port/StateHash.cpp

    std::vector<EETechTreeNode> mTechs;
    std::vector<S32> mUnknown30;                    // units and buildings whose media it references
    S32 mField_fc;                                  // mCurrentSOL that lets it be researched
    S32 mField_100;                                 // the id of its first technology
    S32 mCurrentSOL;                                // "EpochsCurrentSOL": technologies with field_b5 researched in the last
    S32 mField_f8;
    bool mUnknown50;                                // mCurrentSOL counts

    // the name of what is saved
    static const UString DAT_00941018;
};

ASSERT_SIZE(EETechTreeEpoch, 0x54);

template <class T>
class RTSTechTree {
public:
    RTSTechTree() : mPlayer(0) {}
    virtual ~RTSTechTree() {}
    virtual void FUN_005bd4e4(T player) { mPlayer = player; }
    virtual void FUN_005bc3de(S32 id) = 0;          // it's obsolete
    virtual void FUN_005bc440(S32 id, S32) = 0;
    virtual void FUN_005bc4b6(S32 id) = 0;

    T mPlayer;                                      // its number
};

class EETechTree : public RTSTechTree<S32> {
public:
    struct Class_0052c625 {
        S32 mEpoch;                                 // (our name)
        S32 mSOL;                                   // its mCurrentSOL (our name)
    };

    EETechTree();
    virtual ~EETechTree();
    virtual void FUN_005bc3de(S32 id);
    virtual void FUN_005bc440(S32 id, S32);
    virtual void FUN_005bc4b6(S32 id);

    S32 Create(FSFileSpec &file);
    static void FUN_005bb475();                     // finds what upgrades each unit: 005bbd39 and 005bc011
    void FUN_005bb8c5();                            // sets what a saved game had researched, and what was obsolete
    void FUN_005bb959();                            // and what its editor had made obsolete
    // adds what a technology costs, and all it needs that isn't researched; costs by the resource
    void FUN_005bbc04(S32 id, U32 object, S32 *costs);
    // whether a unit is of an epoch the player starts with or later. flags, a bit for each kind of media: none
    // that belongs to an upgrade of an epoch before
    static bool FUN_005bbd39(EETechTree *tree, S32 object, U32 &flags);
    // whether a technology's effect on a unit's media counts: none after it is of an epoch before the start
    static bool FUN_005bc011(EETechTree *tree, S32 id, S32 object, S32 effectType);
    void FUN_005bc3b1(S32 id);                      // tells the player that he has it
    void FUN_005bc417();                            // makes obsolete what is, of all epochs so far
    void FUN_005bc47d(S32 id);                      // notes it for 005bb8c5: obsolete
    void FUN_005bc490(S32 id);                      // researched
    void FUN_005bc4a3(S32 id);                      // for 005bb959
    void FUN_005bc54d(S32 epoch);                   // researches all until an epoch
    void FUN_005bc893(S32 epoch);                   // goes to an epoch, not back
    void FUN_005bc8d9(S32 start, S32 end);          // the epochs it has, and researches all until the first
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
    EETechTree &operator=(const EETechTree &other); // the data stay shared
    void FUN_005bbad8(std::vector<S32> *ids);       // all technologies' ids, without the epochs'
    void FUN_005bbaf5(S32 epoch, std::vector<S32> *ids);
    void FUN_005bbb15(ESChecksum &checksum);        // adds the state of each technology
    void FUN_005bc95a(bool isNew);                  // what can be built is to be shown anew
    void FUN_005bc173(bool isLoaded, bool all);     // sets up what the epochs give
    bool GetUnknown4fc() const { return mUnknown4fc; }
    void SetUnknown4f0(S32 epochs) { mUnknown4f0 = epochs; }          // (our name)
    S32 GetUnknown4f4() const { return mUnknown4f4; }                 // the same
    void SetUnknown4f4(S32 graphic) { mUnknown4f4 = graphic; }        // (our name)
    EEPlayer *FUN_005bc148();
    EETechTreeNode *FUN_004019a1(S32 id)            // NULL without
    {
        S32 epoch = TechEpoch(id);
        return (U32)epoch < kEpochCount ? mEpochs[epoch].FUN_005bdfc1(id) : NULL;
    }
    S32 GetKindOf(S32 id)                           // kTechWall and so on, -1 without (our name)
    {
        EETechTreeNode *node = FUN_004019a1(id);
        return node != NULL ? node->mData->mKind : -1;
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

    bool GetIsAvailable(S32 id)                     // whether it can be made now (our name)
    {
        EETechTreeNode *node = FUN_004019a1(id);
        return node != NULL ? node->FUN_005be746() : false;
    }

    S32 GetUnknown4f8() const { return mUnknown4f8; }      // (our name)
    S32 FUN_0065165a() const                        // two epochs after the start, but at most the last and at least 3
    {
        S32 epoch = mStartEpoch + 2 <= mEndEpoch ? mStartEpoch + 2 : mEndEpoch;
        return epoch > 3 ? epoch : 3;
    }
    void ClearSOL() { mEpochs[mCurrentEpoch].mCurrentSOL = 0; }     // (our name)

private:
    friend class EETechTreeEpoch;
    friend class EETechTreeNode;
    friend class GameState;

    EETechTreeEpoch mEpochs[kEpochRoom];
    std::vector<S32> mUnknown4a0;                   // from a saved game: the researched
    std::vector<S32> mUnknown4b0;                   // the obsolete
    std::vector<S32> mUnknown4c0;                   // the obsolete in the editor
    std::vector<Class_0052c625> mUnknown4d0;
    EEPlayer *mOwner;                               // NULL: the one with mPlayer
    // these three in the order the names EETechTree-CurrentEpoch, -StartEpoch
    // and -EndEpoch have, and in which ee:5bc632 saves them
    S32 mCurrentEpoch;
    S32 mStartEpoch;
    S32 mEndEpoch;
    S32 mUnknown4f0;                                // how many epochs after the start wonders can be built
    S32 mUnknown4f4;
    S32 mUnknown4f8;                                // the string of the epoch's name
    bool mUnknown4fc;

#ifdef PORT
public:
    void ResearchBy(S32 id, EEComplexUnit *unit);   // FUN_005bc4b6 by a unit, which its effects may change

    EEUnit *mResearcher = NULL;

private:
#endif

    // the names of what is saved
    static const UString DAT_00941000;
    static const UString DAT_00940fe8;
    static const UString DAT_00940fd8;
    static const UString DAT_00940fc8;
    static const UString DAT_00940fb8;
    static const UString DAT_00940fa8;
    static const UString DAT_00940f98;
    static const UString DAT_00940f88;
};

ASSERT_SIZE(EETechTree, 0x500);

#endif
