// What the game keeps in the registry, under HKEY_CURRENT_USER: read at its start and
// written at its end. The classes' names aren't known; the fields are named for their
// values in the registry, those that have none for their place. (Until the others use them
// from here, "EmpireEarth.h" has names for many of them too: they are at 00918ea8.)
#ifndef EE_CLASS_0052AA81_H
#define EE_CLASS_0052AA81_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/URegistry.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EEGameOptions.h"

// All settings, each with its default
class Class_0052779d : public EEGameOptions {
public:
    Class_0052779d();
    ~Class_0052779d();

    UWideString mHostGameName;                  // 40c
    UWideString mLoadGameName;                  // 420 only read
    UWideString mLastQuickSave;                 // 434
    UWideString mLastAutoSave;                  // 448 the last saved game
    UWideString mPlayerName;                    // 45c
    UWideString mSierraUserID;                  // 470
    UWideString mSierraGameName;                // 484
    UString mRasterizerName;                    // 498
    UString mInstalledFromVolume;               // 4a8 in capitals
    UString mInstalledFromDirectory;            // 4b8 in capitals
    UString mLastGameFile;                      // 4c8
    UString mLastScenarioFile;                  // 4d8
    UString mWonNetPassword;                    // 4e8 encrypted in the registry
    float mMouseSensitivity;                    // 4f8
    float mSideScrollSpeed;                     // 4fc how fast the mouse moves the camera at the edges
    float mGrabScrollSpeed;                     // 500
    float mSoundVolume;                         // 504
    float mMusicVolume;                         // 508
    float mMaxNumberOfSounds;                   // 50c of what the mixer can play
    float mUnitScaleFactor;                     // 510
    float mZoomLock;                            // 514
    U32 mZoomStyle;                             // 518
    U32 mUnknown51c;                            // 51c
    U32 mUnknown520;                            // 520
    U32 mUnknown524;                            // 524
    U32 mButtonMIPLevelsToDrop;                 // 528
    U32 mUnknown52c;                            // 52c
    U32 mUnknown530;                            // 530
    U32 mUnknown534;                            // 534
    U32 mUnknown538;                            // 538
    U32 mUnknown53c;                            // 53c
    U32 mUnknown540;                            // 540
    U32 mComputerPlayerDifficultyLevel;         // 544 of a campaign or scenario
    U32 mGameBitDepth;                          // 548
    U32 mGameWindowHeight;                      // 54c
    U32 mGameWindowWidth;                       // 550
    U32 mCTSendIntervalStepUp;                  // 554
    U32 mCTSendIntervalStepDown;                // 558
    U32 mMaxPTsPerSecond;                       // 55c
    U32 mMinPTsPerSecond;                       // 560
    U32 mMaxCTSendInterval;                     // 564
    U32 mMIPLevelsToDrop;                       // 568
    S32 mModelDetail;                           // 56c 0 to 2
    S32 mEffectDetail;                          // 570 0 to 2
    U32 mNetworkAdapter;                        // 574
    U32 mPTRateTuningThreshold;                 // 578 percent
    U32 mScreenID;                              // 57c
    U32 mStartingKeyboardLayout;                // 580
    U32 mTerrainMIPLevelsToDrop;                // 584
    U32 mTextureBitDepth;                       // 588
    U32 mNumberOfAutoSaves;                     // 58c
    U32 mAutoSaveInMilliseconds;                // 590 of the time played
    U32 mLastOpenPostGameStatsPage;             // 594
    U32 mUnknown598;                            // 598
    U32 mUnknown59c;                            // 59c
    bool mUnknown5a0;                           // 5a0
    bool mUnknown5a1;                           // 5a1
    bool mUnknown5a2;                           // 5a2
    bool mAnimationSmoothing;                   // 5a3
    bool mUnknown5a4;                           // 5a4
    bool mUnknown5a5;                           // 5a5
    bool mUnknown5a6;                           // 5a6
    bool mDisplayClouds;                        // 5a7
    bool mDisplayShadows;                       // 5a8
    bool mUnknown5a9;                           // 5a9
    bool mUnknown5aa;                           // 5aa
    bool mUnknown5ab;                           // 5ab
    bool mEnableAnimalHerds;                    // 5ac
    bool mTrilinearFilter;                      // 5ad
    bool mIsFullScreen;                         // 5ae always (our name): nothing in the registry (ee:0052823c)
    bool mReverbEnabled;                        // 5af
    bool mWaitForVSync;                         // 5b0
    bool mAmbientSounds;                        // 5b1
    bool mShowBlood;                            // 5b2 never with Korean strings or on a Korean Windows
    bool mMusicEnabled;                         // 5b3
    bool mRightHandMouseOrientation;            // 5b4
    bool mUnknown5b5;                           // 5b5
    bool mUnitLighting;                         // 5b6
    bool mUseAreaEffectOverlays;                // 5b7
    bool mUseCandidateWindow;                   // 5b8 the text is written with an input method (IME)
    bool mUnknown5b9;                           // 5b9
    bool mDebugOOSHandling;                     // 5ba
    bool mTakeJPGScreenshots;                   // 5bb
    bool mUnknown5bc;                           // 5bc the interface is drawn anew in each frame
    bool mTakeEndGameScreenshots;               // 5bd
    bool mShowAutoWaypoints;                    // 5be

    static Class_0052779d DAT_009133e8;         // the defaults
};

ASSERT_SIZE(Class_0052779d, 0x5c0);

class Class_0052aa81 {
public:
    Class_0052aa81();
    ~Class_0052aa81();

    bool FUN_00527ac5();                        // may blood be shown?
    static void FUN_00527ae7();                 // makes the defaults of the language
    S32 FUN_00527b5a();                         // reads it, and writes what isn't there
    S32 FUN_0052a19a();                         // the same for "Game Options", the last game's
    S32 FUN_0052aa81();                         // writes it
    S32 FUN_0052b80c();                         // and "Game Options"

    void FUN_0052bc48(const EEGameOptions &options);        // keeps those of a random map, for the next time

    const Class_0052779d &FUN_0049740f() const { return mValues; }
    float GetGrabScrollSpeed() const { return mValues.mGrabScrollSpeed; }
    float GetSideScrollSpeed() const { return mValues.mSideScrollSpeed; }
    U32 GetNetworkAdapter() const { return mValues.mNetworkAdapter; }
    // (the getters' names are ours)
    U32 GetGameBitDepth() const { return mValues.mGameBitDepth; }
    U32 GetTextureBitDepth() const { return mValues.mTextureBitDepth; }
    U32 GetGameWindowWidth() const { return mValues.mGameWindowWidth; }
    U32 GetGameWindowHeight() const { return mValues.mGameWindowHeight; }
    bool GetIsFullScreen() const { return mValues.mIsFullScreen; }
    float GetMusicVolume() const { return mValues.mMusicVolume; }
    U32 GetScreenID() const { return mValues.mScreenID; }
    U32 GetBackBufferCount() const { return mValues.mUnknown524; }              // (our name)
    float GetMaxNumberOfSounds() const { return mValues.mMaxNumberOfSounds; }
    const UWideString &GetPlayerName() const { return mValues.mPlayerName; }
    const UWideString &GetHostGameName() const { return mValues.mHostGameName; }
    const UWideString &GetSierraUserID() const { return mValues.mSierraUserID; }
    const UWideString &GetSierraGameName() const { return mValues.mSierraGameName; }
    const UString &GetWonNetPassword() const { return mValues.mWonNetPassword; }
    void SetPlayerName(const UWideString &name) { mValues.mPlayerName = name; }
    void SetHostGameName(const UWideString &name) { mValues.mHostGameName = name; }
    void SetSierraUserID(const UWideString &name) { mValues.mSierraUserID = name; }
    void SetWonNetPassword(const UString &password) { mValues.mWonNetPassword = password; }

    URegistry mRegistry;
    Class_0052779d mValues;
};

ASSERT_SIZE(Class_0052aa81, 0x5c4);

#endif
