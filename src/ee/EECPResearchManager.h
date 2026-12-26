// EECPResearchManager: what a computer player researches next. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EECPRESEARCHMANAGER_H
#define EE_EECPRESEARCHMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EECPCivilizationManager;
class FSFile;

class EECPResearchManager {
public:
    EECPResearchManager(EECPCivilizationManager *civilization);
    virtual ~EECPResearchManager();

    S32 FUN_00485d95(U32 major, U32 minor, FSFile &file);           // loads it
    bool FUN_00485ef7();                            // whether it is to research one of a later epoch
    void FUN_00485f32(S32 unitClass);               // researches what makes a unit class
    void FUN_00485f57(S32 technology);              // researches one, or first builds where
    void FUN_004860d6(U32 count);                   // researches so many, for the next epoch to be possible
    void FUN_00486511();
    S32 FUN_004865bc(U32 major, U32 minor);         // after loading everything
    S32 FUN_00486808(U32 major, U32 minor, FSFile &file);           // saves it
    void Update(U32 time);                          // 00486a74
    void FUN_00486977(S32 technology);              // the player has a technology

    unsigned char mUnknown4[0x116];
    bool mIsActive;                     // 11a  it has chosen the task
    unsigned char mUnknown11b;
};

ASSERT_SIZE(EECPResearchManager, 0x11c);

#endif
