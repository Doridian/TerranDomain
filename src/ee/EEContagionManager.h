// EEContagionManager: the units that calamities have caught. A calamity has an
// EEContagionHelper for them, and knows it by its number.
#ifndef EE_EECONTAGIONMANAGER_H
#define EE_EECONTAGIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/UString.h"

#include <stdio.h>

#include <vector>

class EECalamity;
class EEComplexUnit;
class EEContagionFunctor;

class EEContagionHelper : public FSRestorable {
public:
    EEContagionHelper();
    EEContagionHelper(EEContagionFunctor *functor, EECalamity *calamity);
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEContagionHelper();
    virtual void FUN_004aead2(FILE *file);                      // all of it, for the out of sync dump
    virtual U32 FUN_004aeb5c();                                 // its share of a checksum
    virtual S32 FUN_004aee76();                                 // finds the units of a loaded game

    bool FUN_004aea34(EEComplexUnit *unit, bool isNew);         // a unit gets it
    bool FUN_004aeda3(EEComplexUnit *unit, bool isRid);         // a unit is rid of it
    std::vector<EEComplexUnit *>::iterator FUN_004aee1a(std::vector<EEComplexUnit *>::iterator unit, bool isRid);
    void FUN_004aeba5(float reach, EEComplexUnit *unit, std::vector<EEComplexUnit *> &units);   // who is near one
    void FUN_004aef93(float milliseconds);                      // it spreads
    void FUN_004af19e(EEComplexUnit *unit, EEComplexUnit *other);   // another in the place of a unit
    void FUN_004af208(float milliseconds);                      // a tick

    void FUN_004aef75(EECalamity *calamity);
    void FUN_004aef7f(EEContagionFunctor *functor);
    void FUN_004aef89(S32 number);

    // (our name; a const vector's element isn't got the way another's is)
    EEComplexUnit *GetUnit(U32 index) const { return mUnits[index]; }

    std::vector<EEComplexUnit *> mUnits;                        // 4  with a reference each
    EEContagionFunctor *mFunctor;                               // 14
    EECalamity *mCalamity;                                      // 18
    S32 mNumber;                                                // 1c
    float mTimeSinceLastSpread;                                 // 20 since the last time was due
    float mTimeSinceSpread;                                     // 24 since it really was, a tick later at most
    std::vector<U32> mUnitIDs;                                  // 28 of a loaded game, until the units are there

    // names of what is saved, used by none
    static UString DAT_008cf930;
    static UString DAT_008cf918;
    static UString DAT_008cf908;
    static UString DAT_008cf8f8;
};

ASSERT_SIZE(EEContagionHelper, 0x38);

class EEContagionManager : public FSRestorable {
public:
    EEContagionManager();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEContagionManager();
    virtual void FUN_004af4dc(FILE *file);                      // all of it, for the out of sync dump
    virtual U32 FUN_004af573();                                 // its share of a checksum
    // a loaded game's helpers get their calamities; those without one go
    virtual S32 FUN_004af67a(std::vector<EECalamity *> *calamities);

    // a new helper, for a calamity that has caught a unit (or none yet); its number
    S32 FUN_004af420(EEContagionFunctor *functor, EECalamity *calamity, EEComplexUnit *unit);
    bool FUN_004af484(S32 number);                              // deletes one
    EECalamity *FUN_004af54e(std::vector<EECalamity *> *calamities, U32 index);     // NULL without
    EEContagionHelper *FUN_004af5a8(S32 number);                // NULL without
    void FUN_004af7da(EEComplexUnit *unit, EEComplexUnit *other);   // another in the place of a unit

    EEContagionHelper *GetHelper(U32 index) const { return mHelpers[index]; }

    std::vector<EEContagionHelper *> mHelpers;                  // 4
    S32 mLastNumber;                                            // 14
    std::vector<U32> mCalamityOffsets;                          // 18 of a loaded game's helpers

    // the names of what is saved
    static UString DAT_008cf968;
    static UString DAT_008cf950;
    static UString DAT_008cf940;
};

ASSERT_SIZE(EEContagionManager, 0x28);

#endif
