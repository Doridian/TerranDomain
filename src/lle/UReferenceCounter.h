// UReferenceCounter: deletes itself with its last reference (from lle's
// exports).
#ifndef LLE_UREFERENCECOUNTER_H
#define LLE_UREFERENCECOUNTER_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

#include <map>

class FSFileSpec;

class LLE_API UReferenceCounter {
public:
    // how many references each place in the sources has
    typedef std::map<const char *, U32> ReferenceMap;
    typedef std::map<UReferenceCounter *, ReferenceMap *> ObjectMap;
    typedef std::map<U32, ObjectMap *> BucketMap;

    void Reference() { mReferenceCount++; }
    void Dereference()
    {
        if (--mReferenceCount == 0)
            delete this;
    }
    U32 GetReferenceCount() const { return mReferenceCount; }

    // these also record who holds the reference. The bucket is any number
    // that sorts them
    void Reference(U32 bucket, const char *owner);
    void Dereference(U32 bucket, const char *owner);
    void DereferenceWithoutDecrementingCount(U32 bucket, const char *owner);

    static void DumpAllLeakedReferences(FSFileSpec &file);
    static ObjectMap *GetBucketMap(U32 bucket);

protected:
    // with one reference
    UReferenceCounter() { mReferenceCount = 1; }
    UReferenceCounter(U32 bucket, const char *owner)
    {
        mReferenceCount = 0;
        Reference(bucket, owner);
    }
    virtual ~UReferenceCounter() {}

    void SetReferenceCountToZeroWithoutDeleting() { mReferenceCount = 0; }
    void SetReferenceCountToOne() { mReferenceCount = 1; }      // our name

private:
    U32 mReferenceCount;

    static BucketMap sReferenceDebugInfo;
};

ASSERT_SIZE(UReferenceCounter, 0x8);

#endif
