// EECPWallManager: a computer player's walls and gates. It isn't decompiled
// yet: this is only what others need of it.
#ifndef EE_EECPWALLMANAGER_H
#define EE_EECPWALLMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EECPCivilizationManager;
class EEComplexUnit;
class EEUnit;
class FSFile;
struct EEReplacedUnit;

class EECPWallManager {
public:
    EECPWallManager(EECPCivilizationManager *civilization);
    virtual ~EECPWallManager();

    void FUN_00497f51();
    S32 FUN_00499178(U32 major, U32 minor, FSFile &file);           // loads it
    void FUN_004997ee(std::vector<EEReplacedUnit> &units);          // units become others
    void FUN_004998a2() { FUN_00497f51(); }
    S32 FUN_004998a7(U32 major, U32 minor);         // after loading everything
    S32 FUN_00499a82(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_00499c34(EEUnit *unit);                // it has a building or a wall more
    void FUN_00499c79(EEUnit *unit, bool);          // and one less
    void FUN_00499e20(U32 time);                    // plays
    void FUN_00498017(EEComplexUnit *building);     // it's finished

    unsigned char mUnknown4[0x84];
};

ASSERT_SIZE(EECPWallManager, 0x88);

#endif
