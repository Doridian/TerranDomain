// EEUnitClassUpgrade: a player's version of a unit class, with what technologies
// and improvements have made of its numbers. A unit has its player's; what a
// technology can't change is in its EEUnitClass.
#ifndef EE_EEUNITCLASSUPGRADE_H
#define EE_EEUNITCLASSUPGRADE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"
#include "EEUnitClass.h"
#include "EEUnitClassImprovement.h"

class Class_004cfb95;
class EEButtonObject;
class EEGraphicObject;
class EEPlayer;
class EESoundObject;
class FSFile;
class FSFileSpec;

// The media that FUN_00627d0f loads.
enum {
    kUpgradeMedia74 = 1,
    kUpgradeMedia78 = 2,
    kUpgradeMedia6c = 4,
    kUpgradeMedia70 = 8,
    kUpgradeMedia7c = 0x10,
    kUpgradeMedia80 = 0x20,
    kUpgradeMediaGraphic = 0x40
};

class EEUnitClassUpgrade {
public:
    EEUnitClassUpgrade(EEUnitClass *unitClass);
    virtual ~EEUnitClassUpgrade();

    float GetUnknown90() const { return mUnknown90; }       // (our name)
    S32 GetField350() const { return mField_350; }          // (our name)

    virtual void FUN_00627855(EEUnitClassUpgrade *from);
    void FUN_00627872(FSFileSpec &file);                    // writes whether it is loaded
    EESoundObject *FUN_006278b7(U32 index);                 // -1 for one after the other
    EEUnitClassImprovement *FUN_006278d8();
    EESoundObject *FUN_006278dc(U32 index);                 // the same
    void FUN_006278fd(UWideString &text, U32 kind, S32 level);
    void FUN_00627915(UWideString &text, U32 kind);         // the name of an improvement
    void FUN_0062792b(U32 kind, S32 count);
    void FUN_00627942();                                    // takes the class's numbers
    S32 FUN_00627c45(U32 major, U32 minor, FSFile &file);
    void FUN_00627c75(EEPlayer *player);                    // references the class's media
    void FUN_00627d0f(EEPlayer *player, unsigned char which);   // references the media: the first loads them
    S32 FUN_00627e8f(U32 major, U32 minor, FSFile &file);
    void FUN_00627ebb(EESoundObject *sound, S32 index);
    void FUN_00627f25(EESoundObject *sound);
    void FUN_00627f89(EESoundObject *sound);
    void FUN_00627fed(EEGraphicObject *graphic);
    void FUN_00628051(float speed);
    void FUN_006280e9(EEButtonObject *button);
    void FUN_0062814d(float range);
    void FUN_006281bb(EESoundObject *sound, S32 index);
    void FUN_00628225(EEPlayer *player);                    // drops a reference to the class's media
    void FUN_00628285(EEPlayer *player);                    // drops a reference: the last unloads them

    EEUnitClass *GetUnitClass() const { return mUnitClass; }    // (our name)
    bool GetCanImprove(U32 kind) { return mImprovement.FUN_006266b5(mUnitClass, kind); }    // (our name)
    EEUnitClassImprovement &GetImprovement() { return mImprovement; }
    S32 GetClassReferenceCount() const { return mClassReferenceCount; }
    U32 GetReferenceCount() const { return mReferenceCount; }
    S32 GetLevel(S32 improvement) { return mImprovement.FUN_00626954(improvement); }    // (our name)
    U32 GetImprovementCount() const { return mImprovement.GetTotal(); }                 // (our name)
    EEButtonObject *GetButton() const { return mButton; }                               // (our name)
    float GetTurretMaxAngularVelocity() const { return mTurretMaxAngularVelocity; }
    float GetAreaEffect() const { return mAreaEffect; }
    float GetField_e8() const { return mField_e8; }
    float GetUnknownc0() const { return mUnknownc0; }
    float GetUnknownf8() const { return mUnknownf8; }
    float GetConversionPercent() const { return mConversionPercent; }
    float GetField_240() const { return mField_240; }
    S32 GetField_38c() const { return mField_38c; }
    float GetUnknown84() const { return mUnknown84; }
    U32 GetField_2f0(U32 index) const { return index < 4 ? mField_2f0[index] : 0; }
    float GetAttack() const { return mAttack; }
    float GetLeadership() const { return mLeadership; }
    float GetRange() const { return mRange; }
    float GetUnknown94() const { return mUnknown94; }
    float GetLineOfSight() const { return mLineOfSight; }
    float GetSpeed() const { return mSpeed; }
    float GetPerSpeed() const { return mPerSpeed; }
    float GetPerMaxAngularVelocity() const { return mPerMaxAngularVelocity; }
    float GetAcceleration() const { return mAcceleration; }
    float GetPerAcceleration() const { return mPerAcceleration; }
    float GetUnknownbc() const { return mUnknownbc; }
    float GetPerAngularAcceleration() const { return mPerAngularAcceleration; }
    float GetAngularAcceleration() const { return mAngularAcceleration; }
    float GetMaxAngularVelocity() const { return mMaxAngularVelocity; }
    float GetArmor(S32 kind) const { return mArmor[kind]; }
    S32 GetFlightTime() const { return mFlightTime; }
    S32 GetPower() const { return mPower; }
    S32 GetReloadTime() const { return mReloadTime; }       // (our name)
    S32 GetHitPoints() const { return mHitPoints; }
    S32 GetRepairRate() const { return mRepairRate; }
    S32 GetCarryAmount() const { return mCarryAmount; }
    const UWideString &GetName() const { return mName; }           // (our name)
    void FUN_005b4775(UWideString name) { mName = name; }

private:
    friend class GameState;                                 // port/StateHash.cpp

    EEUnitClassImprovement mImprovement;                    // 4

public:
    UWideString mName;                          // 4c  a name of the player's, or empty
    EEUnitClass *mUnitClass;                    // 60
    EEButtonObject *mButton;                    // 64
    EEGraphicObject *mGraphic;                  // 68
    EESoundObject *mField_150;                  // 6c
    EESoundObject *mField_164;                  // 70
    EESoundObject *mField_154[2];               // 74  field_154, field_158
    EESoundObject *mField_15c[2];               // 7c  field_15c, field_160
    float mUnknown84;                           // 84  1
    float mField_240;                           // 88
    float mConversionPercent;                   // 8c
    float mUnknown90;                           // 90  1: the cost is so many times as much
    float mUnknown94;                           // 94  1
    float mField_e8;                            // 98
    float mRange;                               // 9c
    float mAreaEffect;                          // a0
    float mLineOfSight;                         // a4
    float mAcceleration;                        // a8
    float mSpeed;                               // ac
    float mAngularAcceleration;                 // b0
    float mMaxAngularVelocity;                  // b4
    float mTurretMaxAngularVelocity;            // b8
    float mUnknownbc;                           // bc  the lower of mAcceleration and mSpeed
    float mUnknownc0;                           // c0  the speed of what it shoots, to get mRange far at 45 degrees
    float mPerAcceleration;                     // c4  1 / mAcceleration
    float mPerAngularAcceleration;              // c8
    float mPerMaxAngularVelocity;               // cc
    float mPerSpeed;                            // d0
    float mPerTurretMaxAngularVelocity;         // d4
    float mAttack;                              // d8
    float mLeadership;                          // dc
    float mArmor[kArmorCount];                  // e0
    float mUnknownf8;                           // f8  0.5
    S32 mField_2f0[4];                          // fc  dbareaeffect's
    S32 mField_350;                             // 10c
    S32 mTimes[7];                              // 110
    S32 mField_38c;                             // 12c
    S32 mFlightTime;                            // 130
    S32 mWorkRate;                              // 134
    S32 mReloadTime;                            // 138
    S32 mMaxObjectsCarried;                     // 13c
    S32 mRepairRate;                            // 140
    S32 mHitPoints;                             // 144
    S32 mPower;                                 // 148
    S32 mCarryAmount;                           // 14c
    S32 mHealingPoints;                         // 150

private:
    S32 mReferenceCount;                        // 154  FUN_00627d0f's
    S32 mClassReferenceCount;                   // 158  FUN_00627c75's

public:
    bool mField_219;                            // 15c
    bool mBuildOnElevation;                     // 15d
    bool mConvertBuilding;                      // 15e
    bool mConvertPriest;                        // 15f
    bool mUnknown160;                           // 160  true

private:
    volatile bool mIsLoading;                   // 161  another thread is at it
    volatile bool mIsClassLoading;              // 162

};

ASSERT_SIZE(EEUnitClassUpgrade, 0x164);

// makes a player's class have more hit points: its own times that
void FUN_00638c1b(EEUnitClassUpgrade *upgrade, S32 unitClass, float share, EEPlayer *player);

#endif
