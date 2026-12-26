// EECPAGTask: what a computer player's attack group is to do: where to, and
// whom to attack. The name is its RTTI's.
#ifndef EE_EECPAGTASK_H
#define EE_EECPAGTASK_H

#include "EECPILocation.h"

class EEComplexUnit;
class EEPlayer;

class EECPAGTask {
public:
    EECPAGTask();
    EECPAGTask(const EECPAGTask &other);
    virtual ~EECPAGTask();
    virtual S32 FUN_0044203e(U32 major, U32 minor, FSFile &file);   // loads it
    virtual S32 FUN_004420da(U32 major, U32 minor);                 // after loading everything
    virtual S32 FUN_0044213e(U32 major, U32 minor, FSFile &file);   // saves it
    EECPAGTask &operator=(const EECPAGTask &other);

    void FUN_00442246(EEComplexUnit *target);
    S32 GetPlayerNumber() const { return mPlayer != NULL ? mPlayer->mPlayerNumber : -1; }   // (our name)

    EECPILocation mLocation;            // 4
    EEComplexUnit *mTarget;             // 1c   it holds a reference
    EEPlayer *mPlayer;                  // 20   whom to attack
    float mUnknown24;                   // 24
    S32 mUnknown28;                     // 28
    S32 mUnknown2c;                     // 2c
    bool mUnknown30;                    // 30
    bool mUnknown31;                    // 31
};

ASSERT_SIZE(EECPAGTask, 0x34);

#endif
