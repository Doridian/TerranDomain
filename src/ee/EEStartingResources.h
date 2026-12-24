// EEStartingResources: what a player begins with, db\dbstartingresources.dat.
// The rows are the choices the game's options offer.
#ifndef EE_EESTARTINGRESOURCES_H
#define EE_EESTARTINGRESOURCES_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;

class EEStartingResources {
public:
    EEStartingResources();
    virtual ~EEStartingResources();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static U32 FUN_0052577b() { return DAT_008d1f90.size(); }
    static EEStartingResources *FUN_00526bc1(U32 index) { return DAT_008d1f90[index]; }

    // in the order of the player's resources
    S32 mResources[5];                  // food, wood, stone, gold, iron
    S32 mNameString;                    // a string of Language.dll

private:
    static std::vector<EEStartingResources *> DAT_008d1f90;
};

ASSERT_SIZE(EEStartingResources, 0x1c);

#endif
