// EECPBuildManager: what a computer player builds next and where. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EECPBUILDMANAGER_H
#define EE_EECPBUILDMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEUnit.h"

class EECPCivilizationManager;
class EEComplexUnit;
class FSFile;

class EECPBuildManager {
public:
    EECPBuildManager(EECPCivilizationManager *civilization);
    virtual ~EECPBuildManager();

    // whether a guard tower of its is nearer to a tile than a distance, squared
    bool FUN_00465508(S32 x, S32 y, float distance);
    const U2DPoint<S32> &GetStart() const { return mStart; }    // (our name)

    // whether a settlement, a town centre or a capitol is nearer to a tile than a distance
    bool FUN_0046528a(S32 x, S32 y, float distance);
    bool FUN_004660b9(S32 x, S32 y);                // whether armed units of others are around a tile
    bool GetIsDangerous(EEUnit *unit) { return FUN_004660b9(unit->GetTileX(), unit->GetTileY()); }  // (our name)
    // whether a building can stand at a tile: it's free, on the continent, not
    // where an enemy shoots ... isApart: with a tile free on each side
    bool FUN_004686e0(U16 continent, U32 unitClass, const U2DPoint<S32> &tile, S32 size, bool isApart, bool);
    bool FUN_00465640(U32 unitClass);               // whether one of a class is to be built
    bool FUN_00467b1e(U32 unitClass, U2DPoint<S32> &place);         // finds where a building can stand
    S32 FUN_00467d18(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_00467ff5();                            // whether it is to build one of a later epoch
    // builds one, after the others of its epoch or before them; not again if
    // it is to already, unless isAgain
    void FUN_0046802d(U32 unitClass, bool isAgain, bool isFirst);
    void FUN_00468189(U32 unitClass, S32 x, S32 y);                 // builds one there
    void FUN_0046831b();
    void FUN_00468386(S32 epoch);                   // forgets what is to be built of the epochs before one
    S32 FUN_00468438(U32 major, U32 minor);         // after loading everything
    S32 FUN_00468464(U32 major, U32 minor, FSFile &file);           // saves it
    void FUN_00468540(U32 time);                    // plays
    void FUN_00468218(EEComplexUnit *building);     // it isn't built after all

    void GetStart(U2DPoint<S32> &start) const { start = mStart; }   // (our name)

    unsigned char mUnknown4[0x128];
    U2DPoint<S32> mStart;               // 12c  where the player started; kOffTheMap for nowhere yet
    unsigned char mUnknown134[0x18];
};

ASSERT_SIZE(EECPBuildManager, 0x14c);

#endif
