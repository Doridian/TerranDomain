// EECPResourceManager: which citizen of a computer player gathers what. It
// isn't decompiled yet: this is only what others need of it.
#ifndef EE_EECPRESOURCEMANAGER_H
#define EE_EECPRESOURCEMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EEComplexUnit;
class EECPCivilizationManager;
class EETechTreeNode;
class FSFile;
struct EEReplacedUnit;

class EECPResourceManager {
public:
    EECPResourceManager(EECPCivilizationManager *civilization);
    virtual ~EECPResourceManager();

    void FUN_0048b2d5(EEComplexUnit *citizen);      // a citizen is gone
    void FUN_0048b344(EEComplexUnit *unit);
    bool FUN_0048b367(EEComplexUnit *unit);         // finds something else to do for a citizen
    void FUN_0048b6e8(S32 resource, S32 amount);    // the player has more of a resource
    void FUN_0048b9e9(EETechTreeNode *technology, S32 count);       // it needs what so many of one cost
    void FUN_0048c595(S32 resource, S32 amount);    // it's to have paid as much
    void FUN_0048c75b();
    S32 FUN_0048c5b2(U32 major, U32 minor, FSFile &file);           // loads it
    void FUN_0048c760(std::vector<EEReplacedUnit> &units);          // units become others
    void FUN_0048c95a();
    S32 FUN_0048c977(U32 major, U32 minor);         // after loading everything
    S32 FUN_0048ca54(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_0048d263(U32 time);                    // plays
    void FUN_0048ce8f(EEComplexUnit *unit);

    unsigned char mUnknown4[0x184];
    bool mIsActive;                     // 188  it has chosen the task
    unsigned char mUnknown189[3];
};

ASSERT_SIZE(EECPResourceManager, 0x18c);

#endif
