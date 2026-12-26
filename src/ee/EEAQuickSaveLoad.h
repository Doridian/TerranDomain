// EEAQuickSaveLoad: saves the game under a fixed name, or loads that one (from
// RTTI). It isn't decompiled yet: this is only what the interface needs of it.
#ifndef EE_EEAQUICKSAVELOAD_H
#define EE_EEAQUICKSAVELOAD_H

#include "../common/StaticAssert.h"
#include "../lle/UString.h"
#include "EEAction.h"

class Class_00525793;

class FSMemoryFile;

class EEAQuickSaveLoad : public EEAction {
public:
    EEAQuickSaveLoad(const UString &extension);
    virtual ~EEAQuickSaveLoad();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    void FUN_0059554b(const UString &name);     // writes the file from memory to the disk

    UString mExtension;                         // c  (our name)
    Class_00525793 *mUnknown1c;                 // 1c
    char *mUnknown20;                           // 20
    FSMemoryFile *mFile;                        // 24 what was saved (our name)
    bool mUnknown28;                            // 28 loads; the graphics thread has stopped. Otherwise saves
    bool mUnknown29;                            // 29 to the disk, too
};

ASSERT_SIZE(EEAQuickSaveLoad, 0x2c);

#endif
