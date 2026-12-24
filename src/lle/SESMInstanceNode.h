// SESMInstanceNode: one instance of a sound: playing in a channel, waiting for
// one, or free (lle's exports).
#ifndef LLE_SESMINSTANCENODE_H
#define LLE_SESMINSTANCENODE_H

#include "../common/StaticAssert.h"
#include "UReferenceCounter.h"

class SESample;

// mChannel's values besides channels; the names are ours
enum {
    kSENoChannel = -1,
    kSEPausedChannel = -2       // in the sound manager's queue
};

// They're from a pool of the sound manager's, and go back to it with their last
// reference.
class LLE_API SESMInstanceNode : public UReferenceCounter {
public:
    SESMInstanceNode();
    // copies nothing, and has a reference
    SESMInstanceNode(const SESMInstanceNode &other) {}
    virtual ~SESMInstanceNode();

    void Reference() { UReferenceCounter::Reference(); }
    void Dereference()
    {
        if (GetReferenceCount() > 1)
            UReferenceCounter::Dereference();
        else
            LastDereference();
    }
    void Clear();
    void LastDereference();
    void InitializeFromPool();

    // -1 for none in the integers
    U32 mCategory;
    U32 mSampleID;
    U32 mMaxInstances;          // of the sample
    U32 mInstanceID;
    U32 mIndex;                 // in the sample's instances
    U32 mChannel;
    SESample *mSample;          // 0 while it waits without one
    float mVolume;              // what it's to have once it gets a sample
    float mPan;
    float mPitch;
    bool mIsInPool;

private:
    SESMInstanceNode &operator=(const SESMInstanceNode &other);
    void DeleteThis() { mIsInPool = true; }
};

ASSERT_SIZE(SESMInstanceNode, 0x34);

#endif
