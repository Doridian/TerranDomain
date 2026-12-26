// EECCEarthquake: an earthquake: a crack goes from its prophet to where it's
// cast, the ground opens there, and all buildings in a circle that grows are
// hurt in steps.
#ifndef EE_EECCEARTHQUAKE_H
#define EE_EECCEARTHQUAKE_H

#include "EECalamityClass.h"

class EEGraphicEffect;

class EECCEarthquake : public EELocationCalamityClass {
public:
    EECCEarthquake();
    virtual ~EECCEarthquake();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot2c(EECalamity *calamity);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    bool FUN_004a9fb6(EECalamity *calamity);                    // the first crack, and how long it takes
    bool FUN_004aa0af(EECalamity *calamity);                    // those from the middle out
    bool FUN_004aa262(EECalamity *calamity);                    // what it covers
    S32 FUN_004aa2c9(const GE3DPoint &from, float x, float y);  // draws a crack
    // only for who watches: how strong it is at the camera, how that shakes, and the sound
    void FUN_004aa409(EECalamity *calamity);
    void FUN_004aa52e(EECalamity *calamity, float seconds);
    void FUN_004aa4e7(EECalamity *calamity);

    // what's drawn: the first crack and the others
    EEGraphicEffect *mFirstEffect;                              // 28
    EEGraphicEffect *mEffect;                                   // 2c
    EESoundObject *mSoundObject;                                // 30 and heard

    S32 mDamage;                                                // 34 in a step
    S32 mInterval;                                              // 38 milliseconds of one
    S32 mShake;                                                 // 3c how far the camera goes in a second
    S32 mCrackCount;                                            // 40
    float mSeconds;                                             // 44 how long the ground opens
    float mReach;                                               // 48 tiles
    float mShakeInterval;                                       // 4c seconds
    float mFirstVolume;                                         // 50 how strong it is while the first crack goes,
    float mVolume;                                              // 54 and afterwards
    float mUnknown58;                                           // 58 field_64: not used in the end
    float mUnknown5c;                                           // 5c field_6c: the same
    float mSpeed;                                               // 60 tiles in a second, from the middle out
    float mFirstSpeed;                                          // 64 of the first crack
    float mFalloff;                                             // 68 1 / the distance at which it is half as strong
};

ASSERT_SIZE(EECCEarthquake, 0x6c);

#endif
