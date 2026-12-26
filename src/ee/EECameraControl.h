// EECameraControl: the camera of the game's view. It isn't decompiled yet: this is
// only what units need of it.
#ifndef EE_EECAMERACONTROL_H
#define EE_EECAMERACONTROL_H

#include "../common/Types.h"

class EEUnit;
class GE3DPoint;

class GETransformation;

class EECameraControl {
public:
    EECameraControl();
    ~EECameraControl();

    EEUnit *GetUnknownd0() const { return mUnknownd0; }
    EEUnit *GetUnknownd4() const { return mUnknownd4; }
    bool GetUnknownfd() const { return mUnknownfd; }
    float GetUnknownd8() const { return mUnknownd8; }
    float GetZoom() const { return mZoom; }     // (our name)
    S32 GetUnknownf4() const { return mUnknownf4; }
    float GetUnknownec() const { return mUnknownec; }
    float GetUnknownf0() const { return mUnknownf0; }
    void FUN_0051ee2e();                        // lets go of mUnknownd0
    void FUN_0051ee45();                        // and of mUnknownd4

    void FUN_0051cc0a();                        // stops it
    void FUN_0051e790();
    void FUN_0051d56a(float part, GE3DPoint &point) const;          // between where it is and what it looks at
    void FUN_0051ec85(const GE3DPoint &where, bool, bool);          // looks at a point
    // looks from a unit or place at another, or -10000
    void FUN_0051ddd7(EEUnit *unit, GE3DPoint from, bool isFollowing, float, EEUnit *target, GE3DPoint to,
                      bool isTargetFollowed, float zoom, float, float);
    void FUN_0051e2e6(float x, float y);        // moves it by so much of the screen
    void FUN_0051ee01(S32 mode);                // mUnknownf4
    void FUN_0051f2f3(float zoom);
    void FUN_0051ee1d();
    void FUN_0051ee75(float seconds);           // moves it
    void FUN_0051f23f(EEUnit *unit, bool, float, float, float);     // looks at another

    unsigned char mUnknown0[0xd0];
    EEUnit *mUnknownd0;                         // d0 the unit it looks at
    EEUnit *mUnknownd4;                         // d4 and the one it follows
    float mUnknownd8;                           // d8 where on the line to what it looks at
    unsigned char mUnknowndc[4];
    float mZoom;                                // e0 (our name)
    unsigned char mUnknowne4[8];
    float mUnknownec;                           // ec
    float mUnknownf0;                           // f0
    S32 mUnknownf4;                             // f4 how it stands
    unsigned char mUnknownf8[5];
    bool mUnknownfd;                            // fd
    unsigned char mUnknownfe[2];
};

extern GETransformation DAT_00919560;           // from the world to the view

#endif
