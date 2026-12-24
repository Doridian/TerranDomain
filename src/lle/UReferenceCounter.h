// UReferenceCounter: a base for objects that count who uses them (lle's
// exports). To join with the Utilities: this is what FSPath needs. The
// overloads for debugging, by line and file, and their static map are missing.
#ifndef LLE_UREFERENCECOUNTER_H
#define LLE_UREFERENCECOUNTER_H

#include "LLEApi.h"

class LLE_API UReferenceCounter {
public:
    U32 GetReferenceCount() const { return mReferenceCount; }
    void Reference() { mReferenceCount++; }
    void Dereference()
    {
        if (--mReferenceCount == 0)
            delete this;
    }

protected:
    UReferenceCounter() { mReferenceCount = 1; }
    virtual ~UReferenceCounter() {}

    void SetReferenceCountToZeroWithoutDeleting() { mReferenceCount = 0; }

private:
    U32 mReferenceCount;
};

#endif
