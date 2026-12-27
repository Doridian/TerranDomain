// EECalamity: one that is going on: where or on what it is, how long it has
// been there, and room for what its kind (EECalamityClass, a subclass each)
// has to keep. The fields' names are from the names that its file had for them
// (the statics of EECalamity.cpp) and from the out of sync dump.
#ifndef EE_EECALAMITY_H
#define EE_EECALAMITY_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/U2DPoint.h"
#include "EEComplexUnit.h"
#include "EEWorld.h"

#include <stdio.h>

#include <vector>

class EECalamityClass;
class SESMInstanceNode;

class EECalamity : public FSRestorable {
public:
    EECalamity();
    EECalamity(EECalamityClass *calamityClass, EEComplexUnit *originatingUnit);

    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EECalamity();
    virtual void FUN_004a7dd3(FILE *file);              // all of it, for the out of sync dump
    virtual void FUN_006048ab(S32) {}
    virtual U32 FUN_004a7f6b();                         // its share of a checksum
    virtual void FUN_004a84ff();                        // it's loaded: its class goes on with it

    // (our names; the original's code differs with and without them)
    const GE3DPoint &GetTargetLocation() const { return mTargetLocation; }
    EEComplexUnit *GetOriginatingUnit() const { return mOriginatingUnit; }
    EEPlayer *GetPlayer() const         // whose it is, the world's without who cast it (our name)
    {
        return mOriginatingUnit != NULL ? mOriginatingUnit->GetPlayer() : EEWorld::DAT_00918300.GetPlayer(0);
    }
    S32 GetIntPlaceHolder1() const { return mIntPlaceHolder1; }
    void SetTargetLocation(const GE3DPoint &location) { mTargetLocation = location; }
    void SetFloatPlaceHolder1(float value) { mFloatPlaceHolder1 = value; }
    void SetFloatPlaceHolder2(float value) { mFloatPlaceHolder2 = value; }
    float GetFloatPlaceHolder2() const { return mFloatPlaceHolder2; }
    float GetEpicenterFactor() const { return mEpicenterFactor; }
    float GetFloatPlaceHolder1() const { return mFloatPlaceHolder1; }
    float GetTimeAlive() const { return mTimeAlive; }

    // how many of its class's steps are due; what is left of the time stays
    U32 FUN_004a8017();
    bool FUN_004a8058(EEComplexUnit *&unit);            // its target; false without one

    void FUN_004a850f(EEComplexUnit *unit);             // who it comes from
    void FUN_004a8577(EEComplexUnit *unit);             // its target
    void FUN_004a7d2d();                                // empties it

    // what's heard: two sounds that go on while it does
    void FUN_004a8543(SESMInstanceNode *sound);         // mSound
    void FUN_004a855d(SESMInstanceNode *sound);         // mSound2
    void FUN_004a8735();                                // lets go of them,
    void FUN_004d95e3();
    void FUN_004a8759();                                // and stops them first
    void FUN_004d9f94();

    GERectangle mUnknown4;                              // 4
    GE3DPoint mTargetLocation;                          // 14
    GE3DPoint mUnknown20;                               // 20
    std::vector<S32> mEffectGeneration;                 // 2c six of them
    U2DPoint<S32> mTilePlaceHolder1;                    // 3c what a class keeps here is its own affair
    EEComplexUnit *mTargetUnit;                         // 44
    EEComplexUnit *mOriginatingUnit;                    // 48 a prophet, NULL for the scenario's
    EECalamityClass *mClass;                            // 4c
    SESMInstanceNode *mSound;                           // 50
    SESMInstanceNode *mSound2;                          // 54
    float mEpicenterFactor;                             // 58
    float mFloatPlaceHolder1;                           // 5c
    float mFloatPlaceHolder2;                           // 60
    float mHeight;                                      // 64
    float mTimeAlive;                                   // 68 milliseconds
    float mDiscreteUpdateTime;                          // 6c between its class's steps, 0: none
    float mTimeElapsedSinceLastUpdate;                  // 70
    U32 mEffectHandle;                                  // 74 what's drawn of it
    S32 mIntPlaceHolder1;                               // 78
    S32 mIntPlaceHolder2;                               // 7c
    U32 mTargetUnitID;                                  // 80 of the units, -1 for none
    U32 mOriginatingUnitID;                             // 84
    U32 mPlayerNumber;                                  // 88
    bool mBoolPlaceHolder1;                             // 8c
    bool mBoolPlaceHolder2;                             // 8d
    bool mInitialized;                                  // 8e
    bool mHasTargetLocation;                            // 8f
    bool mHasTargetUnit;                                // 90

    // the names of what is saved
    static UString DAT_008cf8c0;
    static UString DAT_008cf8a8;
    static UString DAT_008cf898;
    static UString DAT_008cf888;
    static UString DAT_008cf878;
    static UString DAT_008cf868;
    static UString DAT_008cf858;
    static UString DAT_008cf848;
    static UString DAT_008cf838;
    static UString DAT_008cf820;
    static UString DAT_008cf810;
    static UString DAT_008cf800;
    static UString DAT_008cf7f0;
    static UString DAT_008cf7e0;
    static UString DAT_008cf7d0;
    static UString DAT_008cf7c0;
    static UString DAT_008cf7b0;
    static UString DAT_008cf798;
    static UString DAT_008cf788;
    static UString DAT_008cf778;
    static UString DAT_008cf768;
};

ASSERT_SIZE(EECalamity, 0x94);

#endif
