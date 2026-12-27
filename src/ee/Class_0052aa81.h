// What the game keeps in the registry (its class's name isn't known). It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_CLASS_0052AA81_H
#define EE_CLASS_0052AA81_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"
#include "EEGameOptions.h"

// The settings (the class's name isn't known, and the fields' names are ours, after those of the registry's values
// that FUN_0052aa81 writes). Others have the same ones by their addresses (EmpireEarth.h, from DAT_009192b8 on)
class Class_005c6a79 {
public:
    EEGameOptions mGameOptions;                 // those of a random map, the last time
    UWideString mHostGameName;                  // 40c
    UWideString mUnknown420;                    // 420
    UWideString mUnknown434;                    // 434
    UWideString mUnknown448;                    // 448 the last saved game
    UWideString mPlayerName;                    // 45c
    UWideString mUserID;                        // 470 in the lobby
    UWideString mLobbyGameName;                 // 484
    UString mRasterizerName;                    // 498
    UString mUnknown4a8;                        // 4a8
    UString mUnknown4b8;                        // 4b8
    UString mLastGameFile;                      // 4c8
    UString mLastScenarioFile;                  // 4d8
    UString mPassword;                          // 4e8
    float mMouseSensitivity;                    // 4f8
    float mSideScrollSpeed;                     // 4fc how fast the mouse moves the camera, at the screen's edge
    float mGrabScrollSpeed;                     // 500 and when it's held
    float mSoundVolume;                         // 504
    float mMusicVolume;                         // 508
    float mSoundChannels;                       // 50c how many of the sounds that can be there are, 0 to 1
    U32 mUnknown510;                            // 510
    U32 mUnknown514;                            // 514
    U32 mUnknown518;                            // 518
    U32 mUnknown51c;                            // 51c
    U32 mUnknown520;                            // 520
    U32 mUnknown524;                            // 524
    U32 mUnknown528;                            // 528
    U32 mUnknown52c;                            // 52c
    U32 mUnknown530;                            // 530
    U32 mUnknown534;                            // 534
    U32 mUnknown538;                            // 538
    U32 mUnknown53c;                            // 53c
    U32 mUnknown540;                            // 540
    U32 mUnknown544;                            // 544
    U32 mGameBitDepth;                          // 548
    U32 mGameWindowHeight;                      // 54c
    U32 mGameWindowWidth;                       // 550
    U32 mUnknown554;                            // 554
    U32 mUnknown558;                            // 558
    U32 mUnknown55c;                            // 55c
    U32 mUnknown560;                            // 560
    U32 mUnknown564;                            // 564
    U32 mTextureDetail;                         // 568 how many levels of detail are left out
    U32 mModelDetail;                           // 56c 0 low, 1, 2 high
    U32 mEffectsDetail;                         // 570 the same
    U32 mNetworkAdapter;                        // 574 0 for the system's choice, and then from 1 on
    U32 mUnknown578;                            // 578
    U32 mScreenID;                              // 57c
    U32 mUnknown580;                            // 580
    U32 mUnknown584;                            // 584 0 or 1 with mTextureDetail
    U32 mTextureBitDepth;                       // 588
    U32 mAutoSaveCount;                         // 58c how many games to save by itself
    U32 mAutoSaveTime;                          // 590 and after how much time each, in milliseconds
    U32 mUnknown594;                            // 594
    U32 mUnknown598;                            // 598
    U32 mUnknown59c;                            // 59c
    bool mUnknown5a0;                           // 5a0
    bool mAllowsZoom;                           // 5a1
    bool mUnknown5a2;                           // 5a2
    bool mUnknown5a3;                           // 5a3
    bool mUnknown5a4;                           // 5a4
    bool mUnknown5a5;                           // 5a5
    bool mUnknown5a6;                           // 5a6
    bool mHasClouds;                            // 5a7
    bool mHasShadows;                           // 5a8
    bool mUnknown5a9;                           // 5a9
    bool mUnknown5aa;                           // 5aa
    bool mUnknown5ab;                           // 5ab
    bool mUnknown5ac;                           // 5ac
    bool mFiltersTextures;                      // 5ad between their levels
    bool mUnknown5ae;                           // 5ae
    bool mReverbEnabled;                        // 5af
    bool mWaitsForVSync;                        // 5b0
    bool mAmbientSounds;                        // 5b1
    bool mShowsBlood;                           // 5b2
    bool mPlaysMusic;                           // 5b3
    bool mIsMouseRightHanded;                   // 5b4
    bool mUnknown5b5;                           // 5b5
    bool mLightsUnits;                          // 5b6
    bool mUnknown5b7;                           // 5b7
    bool mUnknown5b8;                           // 5b8
    bool mHasWeather;                           // 5b9
    bool mUnknown5ba;                           // 5ba
    bool mUnknown5bb;                           // 5bb
    bool mRedrawsInterface;                     // 5bc
    bool mUnknown5bd;                           // 5bd
    bool mUnknown5be;                           // 5be
};

ASSERT_SIZE(Class_005c6a79, 0x5c0);

class Class_0052aa81 {
public:
    S32 FUN_0052aa81();                         // writes it
    void FUN_0052bc48(const EEGameOptions &options);        // keeps those of a random map, for the next time
    bool FUN_00527ac5();                        // whether blood may be chosen: not in Korea

    const Class_005c6a79 &FUN_0049740f() const { return mSettings; }
    float GetUnknown500() const { return mSettings.mSideScrollSpeed; }
    float GetGrabScrollSpeed() const { return mSettings.mGrabScrollSpeed; }     // (our name)
    U32 GetUnknown578() const { return mSettings.mNetworkAdapter; }

    U32 mUnknown0;
    Class_005c6a79 mSettings;                   // 4
};

extern Class_005c6a79 DAT_009133e8;             // what they are at first

#endif
