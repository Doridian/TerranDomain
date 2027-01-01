// EEEMStorm: a storm of the weather (EEEnvironmentManager): rain or snow that goes
// over the map. What's drawn is an EEE3DStorm; this one has it move. The game
// makes none by itself any more: they come from saved games and scenarios only.
#ifndef EE_EEEMSTORM_H
#define EE_EEEMSTORM_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UWideString.h"
#include "EEAIPathGoalModifiers.h"

#include <vector>

class EEAutoPathRequest;
class EEE3DStorm;
class EEEnvironmentManager;
class FSFile;

// EEEMStorm::mKind
enum {
    kStormNone = 0,
    kStormRain = 1,                                 // the names are those of ee:0052306d
    kStormSnow = 2,
    kStormHurricane = 3,
    kStormBlizzard = 4
};

// EEEMStorm::mState (our names)
enum {
    kStormNew = 1,
    kStormSearches = 2,                             // for a way
    kStormMoves = 3,
    kStormRests = 4,
    kStormEnds = 5,
    kStormEnded = 6,
    kStormArrived = 7,                              // waits until it ends
    kStormLoaded = 8                                // has to search anew
};

// (our name) what it is called
UWideString FUN_0052306d(S32 kind);

class EEEMStorm {
public:
#ifdef PORT
    void SetEndTime(U32 time) { mEndTime = time; }
#endif
    EEEMStorm(S32 kind, EEEnvironmentManager *manager);
    virtual ~EEEMStorm();
    virtual S32 Slot04(U32 major, U32 minor, FSFile *file);     // loads it; always keseOK
    virtual S32 Slot08();                                       // its effect again, once all is loaded
    virtual S32 Slot0c(U32 major, U32 minor, FSFile *file);     // saves it; always keseOK

    void FUN_00523211();                            // chooses from where to where, and makes its effect
    void FUN_005237d1();                            // a step stronger
    void FUN_00523807();                            // a step weaker
    bool FUN_00523836() const;                      // whether it's over
    void FUN_005239fc();                            // searches its way
    void FUN_00523ac5();                            // has found it
    void FUN_00523c50(PASSED strength);              // mStrength
    void FUN_00523c6b(PASSED strength);              // mWantedStrength, 0 to 2
    void FUN_00523c99();                            // lets go of its search and its effect
    void FUN_00523cf6(U32 time);                    // a tick
    bool GetIsRain() const { return mKind == kStormRain || mKind == kStormHurricane; }      // (our names)
    bool GetIsSnow() const { return mKind == kStormSnow || mKind == kStormBlizzard; }
    bool GetIsHeavy() const { return mKind == kStormBlizzard || mKind == kStormHurricane; }

    S32 GetKind() const { return mKind; }
    bool IsOver(const U2DPoint<S32> &tile) const { return mArea.FUN_0040ddc6(tile); }

    UWideString mName;                              // 4
    std::vector<U2DPoint<S32> > mWay;               // 18   backwards: the next one is the last
    U2DRectangle<S32> mArea;                        // 28   what it covers
    U2DPoint<S32> mFrom;                            // 38
    U2DPoint<S32> mTo;                              // 40
    EEE3DStorm *mEffect;                            // 48   it holds a reference; its number while loading
    EEAutoPathRequest *mRequest;                    // 4c   too
    EEEnvironmentManager *mManager;                 // 50
    float mWantedStrength;                          // 54
    float mStrength;                                // 58   how much falls
    float mStep;                                    // 5c   the part of it that it changes by
    S32 mKind;                                      // 60
    S32 mState;                                     // 64
    U32 mNextTime;                                  // 68   when it does something next
    U32 mEndTime;                                   // 6c   -1: nothing sets another
    bool mIsHeavy;                                  // 70

    static const U32 DAT_0082c75c;                  // no effect: 0
    static UString DAT_00913380;                    // the name of its data, used by none
};

ASSERT_SIZE(EEEMStorm, 0x74);

// Which tiles belong to a storm: a search from the middle that takes what's near,
// and of what's further away some, at random.
class EEAIBPGModifierStormShaper : public EEAIBoundedPathGoalModifierBase {
public:
    EEAIBPGModifierStormShaper();
    virtual U32 FUN_00414b77(S32 fromX, S32 fromY, S32 x, S32 y);
    virtual bool FUN_00414b7d(RTSTile *tile, S32 x, S32 y, bool isEnd);
    virtual bool FUN_00414b9b(EEAIAStarNode *node);

    U2DRectangle<S32> mInner;                       // 10   all of it is taken (these are our names)
    U2DRectangle<S32> mOuter;                       // 20   four tiles more on each side
    S32 mReach;                                     // 30   the square of a distance
    S32 mCount;                                     // 34   nothing counts them
    S32 mMost;                                      // 38
    bool mIsSnow;                                   // 3c   goes along hills
    bool mIsRain;                                   // 3d   goes along water
};

ASSERT_SIZE(EEAIBPGModifierStormShaper, 0x40);

#endif
