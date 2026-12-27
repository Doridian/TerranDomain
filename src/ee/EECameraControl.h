// EECameraControl: the camera of the game's view, and how it gets from one place to
// another. Where it is comes from four parts: a place, how the camera is turned around it,
// how far from it it is in its own directions, and how it's turned itself.
#ifndef EE_EECAMERACONTROL_H
#define EE_EECAMERACONTROL_H

#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEQuaternion.h"
#include "../lle/GETransformation.h"

#include <vector>

class EEUnit;
class GE2DPoint;
class GE3DLine;

// A state of the camera to go to (our names)
struct EECameraWaypoint {
    EECameraWaypoint() {}

    GETransformation mTurn;                     // 0  how it's turned itself
    GETransformation mOrientation;              // 40 and around the place
    GE3DPoint mOffset;                          // 80 from the place, as it's turned around it
    GE3DPoint mPlace;                           // 8c
    float mWait;                                // 98 seconds it stays there
    float mSpeed;                               // 9c of the usual one, or the part of the way in a second
    bool mIsAtOnce;                             // a0
};

ASSERT_SIZE(EECameraWaypoint, 0xa4);

// What the camera does (our names)
enum {
    kCameraUsual = 0,
    kCamera1,                                   // looks down more as it goes away
    kCameraKeepsOrientation,
    kCameraClose,                               // from a unit
    kNumCameraModes
};

class EECameraControl {
public:
    EECameraControl();
    virtual ~EECameraControl();

    EEUnit *GetUnknownd0() const { return mUnknownd0; }
    EEUnit *GetUnknownd4() const { return mUnknownd4; }
    bool GetUnknownfd() const { return mUnknownfd; }
    float GetProgress() const { return mProgress; }
    float GetZoom() const { return mZoom; }     // (our name)
    U32 GetMode() const { return mMode; }
    float GetUnknownec() const { return mUnknownec; }
    float GetUnknownf0() const { return mUnknownf0; }

    void FUN_0051cc0a();                        // stops it, and clears the way
    S32 FUN_0051cc26(const EECameraWaypoint &waypoint);     // one more, 5 while it's on its way
    void FUN_0051cc45(GETransformation &camera);            // keeps it above the ground
    void FUN_0051ce31();                        // how near and far is seen
    // how far along the line through a point of the screen something at a height is, up to a limit
    static float FUN_0051d04a(const GE2DPoint &screen, float z, float farthest);
    void FUN_0051d1f4(const EECameraWaypoint &from, EECameraWaypoint &to);
    void FUN_0051d29c();                        // to the next waypoint
    void FUN_0051d2f2(GETransformation &camera, float progress);    // where it is after a part of the way
    // these are each part's
    void FUN_0051d46c(float progress, GE3DPoint &offset);
    void FUN_0051d4ae(float progress, GEQuaternion &turn);
    void FUN_0051d4ca(float progress, GETransformation &turn);
    void FUN_0051d50c(float progress, GEQuaternion &orientation);
    void FUN_0051d528(float progress, GETransformation &orientation);
    void FUN_0051d56a(float progress, GE3DPoint &place);
    void GetPlace(GE3DPoint &place) { FUN_0051d56a(mProgress, place); }       // where it is now (our name)
    void FUN_0051d5af(const GE3DLine &way, GE3DPoint &place);       // the end of a way, on the map and its ground
    void FUN_0051d704(const GE3DLine &way, GE3DPoint &place);       // or where it leaves the map
    void FUN_0051d890(EEUnit *unit, GE3DPoint &place);              // a unit's middle
    void FUN_0051d95f(EEUnit *unit, GETransformation &orientation); // as a unit looks
    static float FUN_0051da2d(float zoom, U32 mode);                // the pitch
    void FUN_0051db3b();                        // starts on the way
    void FUN_0051db63(const GE3DPoint &angles); // turns around the place, by yaw and pitch
    void FUN_0051dcbe(const GE3DPoint &angles); // turns itself, the same way round
    // goes to a unit or a place (at) and looks at another (target): x is -10000 for none. It takes
    // so many seconds, 0 for none; and zoom below -1 is for the one that is
    void FUN_0051ddd7(EEUnit *unit, GE3DPoint at, bool staysAtUnit, float seconds, EEUnit *targetUnit,
                      GE3DPoint target, bool followsTarget, float zoom, float yaw, float pitch);
    void FUN_0051e2e6(float x, float y);        // scrolls
    void FUN_0051e790();                        // as far away as it can be
    void FUN_0051e79c(const EECameraWaypoint &waypoint);            // starts for it
    void FUN_0051e988(const GE3DPoint &offset, bool isAtOnce);
    void FUN_0051ea3e(const GETransformation &turn, bool isAtOnce);
    void FUN_0051eaf7(const GETransformation &orientation, bool isAtOnce);
    void FUN_0051ebb0();                        // starts from where it is
    void FUN_0051ec85(const GE3DPoint &where, bool isAtOnce, bool isOnGround);     // looks at a point
    void FUN_0051ee01(U32 mode);
    void FUN_0051ee1d();                        // it's at once where it's going to
    void FUN_0051ee2e();                        // lets go of mUnknownd0
    void FUN_0051ee45();                        // and of mUnknownd4
    void FUN_0051ee75(float seconds);           // moves it
    // looks at another unit
    void FUN_0051f23f(EEUnit *unit, bool follows, float seconds, float yaw, float pitch);
    void FUN_0051f2f3(float zoom);

    std::vector<EECameraWaypoint> mWaypoints;   // 4
    // where it comes from
    GEQuaternion mStartTurn;                    // 14
    GEQuaternion mStartOrientation;             // 24
    GE3DPoint mStartOffset;                     // 34
    GE3DPoint mStartPlace;                      // 40
    // and goes to
    GEQuaternion mTurn;                         // 4c
    GEQuaternion mOrientation;                  // 5c
    GE3DPoint mOffset;                          // 6c
    GE3DPoint mPlace;                           // 78
    GETransformation mCamera;                   // 84 where it is
    GE3DPoint mUnknownc4;                       // c4 the point it keeps looking at, x is -10000 for none
    EEUnit *mUnknownd0;                         // d0 the unit it looks at
    EEUnit *mUnknownd4;                         // d4 and the one it follows
    float mProgress;                            // d8 0 to 1
    float mSpeed;                               // dc of that in a second
    float mZoom;                                // e0 0 near to 1 far
    float mWait;                                // e4 seconds to stay at the waypoint
    float mWaited;                              // e8
    float mUnknownec;                           // ec yaw to where the unit looks
    float mUnknownf0;                           // f0 and pitch
    U32 mMode;                                  // f4 kCameraUsual and so on
    S32 mWaypoint;                              // f8 -1 for none
    bool mIsAtOnce;                             // fc
    bool mUnknownfd;                            // fd it follows the unit it looks at
    bool mIsOnItsWay;                           // fe from waypoint to waypoint: nothing else moves it

    static const float DAT_0082c6ac;            // the pixels across at the usual scale, orthographic
    static const float DAT_0082c6b0;            // the orthographic camera's yaw
    static const float DAT_0082c6b4;            // and pitch
    static const float DAT_0082c6b8;            // and how far away it is
    static const float DAT_0082c6bc;            // the offset from near
    static const float DAT_0082c6c0;            // to far
    static const float DAT_0082c6c4;            // the most in a second
    static const float DAT_0082c6c8;            // tiles in a second, for the offset
    static const float DAT_0082c6cc;            // and for the place
    static const float DAT_0082c6d0;            // the least height over the ground, close
    static const float DAT_0082c6d4;            // and otherwise
    static const float DAT_0082c6d8;            // an offset up to this is from close
    static const float DAT_0082c6dc;            // radians in a degree
    static const float DAT_0082c6e0;            // the yaw: the map's corner is ahead
    static const float DAT_0082c6e4;            // the offset with the zoom at 0
    static const float DAT_0082c6e8;            // and close
    static const float DAT_0082c6ec;            // the lowest ground that's seen
    static const float DAT_0082c6f0;            // and the highest thing
    static const float DAT_0082c6f4;            // the least front clipping distance
    static const float DAT_0082c6f8;            // the greatest rear one
    static const float DAT_0082c6fc;            // the one for a level view
    static const float DAT_0082c700;            // the offset with the zoom at 1
    static const float DAT_0082c704;            // the rear clipping distance
    static const float DAT_0082c708;            // the offset with the zoom at 1, close
    static const float DAT_0082c70c;            // and the rear clipping distance then

    static float DAT_00913274;                  // the difference of the two above
    static float DAT_00913278;                  // up to this pitch
    static float DAT_0091327c;                  // the pitch, close: with the zoom at 1
    static float DAT_00913280;                  // and at 0
    static float DAT_00913284;                  // the usual: at 1
    static float DAT_00913288;                  // and at 0
    static float DAT_0091328c;                  // the field of view, in radians
};

ASSERT_SIZE(EECameraControl, 0x100);

extern GETransformation DAT_00919560;           // from the world to the view

#endif
