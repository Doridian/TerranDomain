// EECPPersonnel: which of a computer player's units belong to which of its
// managers, and what they ask for. It isn't decompiled yet: this is only what
// others need of it.
#ifndef EE_EECPPERSONNEL_H
#define EE_EECPPERSONNEL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

#include <vector>

class EEComplexUnit;

// Units that a manager wants
class EECPPersonnelRequest : public UReferenceCounter {
public:
    // (our name) one of them
    struct Unit {
        EEComplexUnit *mUnit;               // NULL until it's there
        U32 mUnknown4;                      // 4 its class?
        U32 mUnknown8[2];
    };

    virtual ~EECPPersonnelRequest();

    void FUN_0048199a();                    // has those trained that are missing
    void FUN_00482028();                    // the last unit isn't its any more

    std::vector<Unit> mUnits;               // 8
    unsigned char mUnknown18[0x20];
    S32 mState;                             // 38   1 once all are there
    U32 mNumber;                            // 3c
};

ASSERT_SIZE(EECPPersonnelRequest, 0x40);

class EECPPersonnel {
public:
    virtual ~EECPPersonnel();

    void FUN_00482520();
    void FUN_004825c6(U32 unitClass, S32 count);    // so many of a class won't be trained
    void FUN_00482908(U32 request);         // forgets one
    void FUN_00482b10();
    // asks for a unit of each of some classes, or for certain ones
    EECPPersonnelRequest *FUN_00482f68(std::vector<U32> &classes, std::vector<U32> &units, U16 area);
};

#endif
