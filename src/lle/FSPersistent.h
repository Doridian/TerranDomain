// FSPersistent: a restorable object whose class has a number, so that a file
// can say what to make (lle's exports). Abstract.
#ifndef LLE_FSPERSISTENT_H
#define LLE_FSPERSISTENT_H

#include "FSRestorable.h"

class LLE_API FSPersistent : public FSRestorable {
public:
    FSPersistent(S32 tagID) { mTagID = tagID; }
    virtual ~FSPersistent() {}

    virtual FSPersistent *CreateDefault() const = 0;    // of the same class; the name is ours
    virtual S32 GetTagID() const { return mTagID; }

private:
    FSPersistent() {}

    S32 mTagID;
};

ASSERT_SIZE(FSPersistent, 8);

#endif
