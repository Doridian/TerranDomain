// EECPWallManager: a computer player's walls and gates. It isn't decompiled
// yet: this is only what others need of it.
#ifndef EE_EECPWALLMANAGER_H
#define EE_EECPWALLMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"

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

    // builds a wall between two tiles
    void FUN_00497c3f(const U2DPoint<S32> &from, const U2DPoint<S32> &to, U32 unitClass, bool);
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

    unsigned char mUnknown4[0x40];
    S32 mUnknown44;                                 // 44  these two: 0 before there is a place for the walls?
    S32 mUnknown48;                                 // 48
    unsigned char mUnknown4c[0x3c];
};

ASSERT_SIZE(EECPWallManager, 0x88);

#endif
