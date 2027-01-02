// The settings in the registry. In the original they are in the file before "EEWorld.cpp",
// whose name isn't known.
#include <windows.h>

#include "Class_0052aa81.h"

#include "../lle/ErrorSystem.h"
#include "../lle/UEncryption.h"
#include "../lle/FileSystem.h"
#include "../lle/UResourceFile.h"
#include "../lle/UShutdown.h"
#include "EETechTree.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#include "../common/Look.h"
#endif

static const S32 kCurrentUser = 0x80000001;    // HKEY_CURRENT_USER
#define kKey "Software\\SSSI\\Empire Earth"
#define kGameKey "Software\\SSSI\\Empire Earth\\Game Options"

Class_0052779d Class_0052779d::DAT_009133e8;

Class_0052779d::~Class_0052779d()
{
}

Class_0052779d::Class_0052779d()
{
    mHostGameName = "";
    mPlayerName = "";
    mSierraUserID = "";
    mSierraGameName = "";
    mRasterizerName = "Direct3D";
    mInstalledFromDirectory = "";
    mInstalledFromVolume = "";
    mLastGameFile = "";
    mLastQuickSave = "";
    mLastAutoSave = "";
    mLastScenarioFile = "";
    mWonNetPassword = "";
    mMouseSensitivity = 0.3125f;
    mSideScrollSpeed = 2.0f;
    mGrabScrollSpeed = 0.2f;
    mSoundVolume = 1.0f;
    mMusicVolume = 0.65f;
    mMaxNumberOfSounds = 1.0f;
    mUnitScaleFactor = 1.0f;
    mZoomLock = 1.0f;
    mZoomStyle = 0;
    mUnknown524 = 1;
    mGameBitDepth = 16;
    mGameWindowHeight = 600;
    mGameWindowWidth = 800;
    mMaxPTsPerSecond = 125;
    mMinPTsPerSecond = 15;
    mPTRateTuningThreshold = 30;
    mScreenID = 0;
    mTextureBitDepth = 16;
    mUnknown51c = 14020;
    mUnknown520 = 0;
    mMaxCTSendInterval = 2250;
    mCTSendIntervalStepDown = 10;
    mCTSendIntervalStepUp = 125;
    mStartingKeyboardLayout = 0;
    mMIPLevelsToDrop = 0;
    mButtonMIPLevelsToDrop = 0;
    mTerrainMIPLevelsToDrop = 0;
    mModelDetail = 2;
    mNetworkAdapter = 0;
    mEffectDetail = 2;
    mNumberOfAutoSaves = 10;
    mAutoSaveInMilliseconds = 600000;
    mLastOpenPostGameStatsPage = 1;
    mUnknown59c = 1;
    mAnimationSmoothing = true;
    mDisplayClouds = true;
    mDisplayShadows = true;
    mUnknown5a6 = false;
    mUnitLighting = true;
    mIsFullScreen = true;
    mReverbEnabled = true;
    mUnknown5a0 = true;
    mWaitForVSync = true;
    mUnknown5a2 = true;
    mAmbientSounds = true;
    mUnknown5a9 = true;
    mUnknown5aa = true;
    mUnknown5ab = true;
    mEnableAnimalHerds = true;
    mUnknown5a5 = true;
    mShowBlood = true;
    mUnknown5a1 = true;
    mMusicEnabled = true;
    mRightHandMouseOrientation = true;
    mUnknown5a4 = false;
    mTrilinearFilter = true;
    mUnknown5b5 = false;
    mUseAreaEffectOverlays = true;
    mUnknown5b9 = false;
    mUseCandidateWindow = false;
    mDebugOOSHandling = true;
    mTakeJPGScreenshots = false;
    mUnknown5bc = false;
    mTakeEndGameScreenshots = false;
    mShowAutoWaypoints = false;
#ifdef PORT
    mBattlefieldMarks = true;
#endif
    mUnknown52c = 0;
    mUnknown530 = 0;
    mUnknown534 = 0;
    mUnknown538 = 0;
    mUnknown53c = 0;
    mUnknown540 = 0;
    mComputerPlayerDifficultyLevel = 1;
    mUnknown598 = 0;
}

Class_0052aa81::Class_0052aa81()
{
}

Class_0052aa81::~Class_0052aa81()
{
}

// May blood be shown? Not with Korean strings, nor on a Korean Windows.
bool Class_0052aa81::FUN_00527ac5()
{
    bool result = true;

    if (gResource->GetLanguage() == 0x412 || UGetOSLanguage() == 0x412)
        result = false;
    return result;
}

void Class_0052aa81::FUN_00527ae7()
{
    UWideString text;

    gResource->GetString(30491, text);
    Class_0052779d::DAT_009133e8.mHostGameName = text;
    Class_0052779d::DAT_009133e8.mPlayerName = text;
    Class_0052779d::DAT_009133e8.mSierraUserID = text;
    Class_0052779d::DAT_009133e8.mSierraGameName = text;
    Class_0052779d::DAT_009133e8.mWonNetPassword = "";
}

// Some values are in whole percents. Where nothing is there, the default is written.
S32 Class_0052aa81::FUN_00527b5a()
{
    S32 value;
    S32 result;
    UWideString volume(gStartupVolume);
    UWideString directory(gStartupDirectory);
    UWideString text;
    UString password;
    UString encrypted;

    mRegistry.CreateRegistryKey(kCurrentUser, UWideString(kKey));
    mRegistry.CreateRegistryKey(kCurrentUser, UWideString(kGameKey));
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Rasterizer Name"), text);
    if (result == keseOK) {
        mValues.mRasterizerName = (const char *)text;
    } else {
        mValues.mRasterizerName = Class_0052779d::DAT_009133e8.mRasterizerName;
        text = (const char *)mValues.mRasterizerName;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Rasterizer Name"), text);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Mouse Sensitivity"), value);
    if (result == keseOK) {
        if (value <= 1)
            value = 1;
        mValues.mMouseSensitivity = value * 0.01f;
    } else {
        mValues.mMouseSensitivity = Class_0052779d::DAT_009133e8.mMouseSensitivity;
        value = (S32)(mValues.mMouseSensitivity * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Mouse Sensitivity"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Side Scroll Speed"), value);
    if (result == keseOK) {
        mValues.mSideScrollSpeed = value * 0.01f;
    } else {
        mValues.mSideScrollSpeed = Class_0052779d::DAT_009133e8.mSideScrollSpeed;
        value = (S32)(mValues.mSideScrollSpeed * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Side Scroll Speed"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Grab Scroll Speed"), value);
    if (result == keseOK) {
        mValues.mGrabScrollSpeed = value * 0.01f;
    } else {
        mValues.mGrabScrollSpeed = Class_0052779d::DAT_009133e8.mGrabScrollSpeed;
        value = (S32)(mValues.mGrabScrollSpeed * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Grab Scroll Speed"), value);
    }
    mValues.mUnknown524 = Class_0052779d::DAT_009133e8.mUnknown524;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Bit Depth"), value);
    if (result == keseOK) {
        mValues.mGameBitDepth = value;
    } else {
        mValues.mGameBitDepth = Class_0052779d::DAT_009133e8.mGameBitDepth;
        value = mValues.mGameBitDepth;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Bit Depth"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Network Adapter"), value);
    if (result == keseOK) {
        mValues.mNetworkAdapter = value;
    } else {
        mValues.mNetworkAdapter = Class_0052779d::DAT_009133e8.mNetworkAdapter;
        value = mValues.mNetworkAdapter;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Network Adapter"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Window Height"), value);
    if (result == keseOK) {
        mValues.mGameWindowHeight = value;
    } else {
        mValues.mGameWindowHeight = Class_0052779d::DAT_009133e8.mGameWindowHeight;
        value = mValues.mGameWindowHeight;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Window Height"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Window Width"), value);
    if (result == keseOK) {
        mValues.mGameWindowWidth = value;
    } else {
        mValues.mGameWindowWidth = Class_0052779d::DAT_009133e8.mGameWindowWidth;
        value = mValues.mGameWindowWidth;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Window Width"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Screen ID"), value);
    if (result == keseOK) {
        mValues.mScreenID = value;
    } else {
        mValues.mScreenID = Class_0052779d::DAT_009133e8.mScreenID;
        value = mValues.mScreenID;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Screen ID"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Texture Bit Depth"), value);
    if (result == keseOK) {
        mValues.mTextureBitDepth = value;
    } else {
        mValues.mTextureBitDepth = Class_0052779d::DAT_009133e8.mTextureBitDepth;
        value = mValues.mTextureBitDepth;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Texture Bit Depth"), value);
    }
    mValues.mUnknown59c = Class_0052779d::DAT_009133e8.mUnknown59c;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Wait for VSync"), value);
    if (result == keseOK) {
        mValues.mWaitForVSync = value != 0;
    } else {
        mValues.mWaitForVSync = Class_0052779d::DAT_009133e8.mWaitForVSync;
        value = mValues.mWaitForVSync ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Wait for VSync"), value);
    }
    mValues.mIsFullScreen = true;
    mValues.mUnknown598 = 0;
    mValues.mShowAutoWaypoints = false;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Volume"), text);
    if (result == keseOK) {
        mValues.mInstalledFromVolume = (const char *)text;
    } else {
        mValues.mInstalledFromVolume = (const char *)volume;
        if (mValues.mInstalledFromVolume.GetLength() != 0) {
            text = (const char *)mValues.mInstalledFromVolume;
            mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Volume"), text);
        } else {
            char current[500];
            GetCurrentDirectory(sizeof(current) - 1, current);
            text = current;
            if (text.GetLength() > 1) {
                U32 i = text.operator[](0) == '\\' ? 2 : 0;
                while (i < text.GetLength() && text.operator[](i) != '\\')
                    i++;
                if (i < text.GetLength()) {
                    text = text.GetIndexedSubstring(0, i - 1);
                    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Volume"), text);
                    mValues.mInstalledFromVolume = (const char *)text;
                }
            }
        }
    }
    mValues.mInstalledFromVolume.ToUpper();
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Directory"), text);
    if (result == keseOK) {
        mValues.mInstalledFromDirectory = (const char *)text;
    } else {
        mValues.mInstalledFromDirectory = (const char *)directory;
        if (mValues.mInstalledFromDirectory.GetLength() != 0) {
            text = (const char *)mValues.mInstalledFromDirectory;
            mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Directory"), text);
        } else {
            char current[500];
            GetCurrentDirectory(sizeof(current) - 1, current);
            text = current;
            if (text.GetLength() > 1) {
                U32 i = text.operator[](0) == '\\' ? 2 : 0;
                while (i < text.GetLength() && text.operator[](i) != '\\')
                    i++;
                if (i < text.GetLength()) {
                    text = text.GetIndexedSubstring(i, text.GetLength() - 1);
                    text += "\\";
                    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Directory"), text);
                    mValues.mInstalledFromDirectory = (const char *)text;
                }
            }
        }
    }
    mValues.mInstalledFromDirectory.ToUpper();
#ifdef PORT
    if (IsConquest()) {                     // where EditionSetConquest puts it
        mValues.mInstalledFromVolume = "D:";
        mValues.mInstalledFromDirectory = "\\";
    }
#endif
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Player Name"), text);
    if (result == keseOK) {
        mValues.mPlayerName = text;
    } else {
        mValues.mPlayerName = Class_0052779d::DAT_009133e8.mPlayerName;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Player Name"), mValues.mPlayerName);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("WonNet Password"), text);
    if (result == keseOK && text.GetLength() > 0) {
        encrypted = (const char *)text;
        if (UEDecryptUString(encrypted, password) == true) {
            mValues.mWonNetPassword = password;
            DAT_008cf538 = password;
        }
    } else {
        mValues.mWonNetPassword = Class_0052779d::DAT_009133e8.mWonNetPassword;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("WonNet Password"),
            UWideString(mValues.mWonNetPassword));
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Host Game Name"), text);
    if (result == keseOK) {
        mValues.mHostGameName = text;
    } else {
        mValues.mHostGameName = Class_0052779d::DAT_009133e8.mHostGameName;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Host Game Name"), mValues.mHostGameName);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sierra.com User ID"), text);
    if (result == keseOK) {
        mValues.mSierraUserID = text;
    } else {
        mValues.mSierraUserID = Class_0052779d::DAT_009133e8.mSierraUserID;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sierra.com User ID"), mValues.mSierraUserID);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sierra.com Game Name"), text);
    if (result == keseOK) {
        mValues.mSierraGameName = text;
    } else {
        mValues.mSierraGameName = Class_0052779d::DAT_009133e8.mSierraGameName;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sierra.com Game Name"), mValues.mSierraGameName);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Quick Save"), text);
    if (result == keseOK) {
        mValues.mLastQuickSave = text;
    } else {
        mValues.mLastQuickSave = Class_0052779d::DAT_009133e8.mLastQuickSave;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Quick Save"), mValues.mLastQuickSave);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Auto Save"), text);
    if (result == keseOK) {
        mValues.mLastAutoSave = text;
    } else {
        mValues.mLastAutoSave = Class_0052779d::DAT_009133e8.mLastAutoSave;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Auto Save"), mValues.mLastAutoSave);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Load Game Name"), text);
    if (result == keseOK) {
        mValues.mLoadGameName = text;
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Music Volume"), value);
    if (result == keseOK) {
        mValues.mMusicVolume = value * 0.01f;
    } else {
        mValues.mMusicVolume = Class_0052779d::DAT_009133e8.mMusicVolume;
        value = (S32)(mValues.mMusicVolume * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Music Volume"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sound Volume"), value);
    if (result == keseOK) {
        mValues.mSoundVolume = value * 0.01f;
    } else {
        mValues.mSoundVolume = Class_0052779d::DAT_009133e8.mSoundVolume;
        value = (S32)(mValues.mSoundVolume * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sound Volume"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Reverb Enabled"), value);
    if (result == keseOK) {
        mValues.mReverbEnabled = value == 1;
    } else {
        mValues.mReverbEnabled = Class_0052779d::DAT_009133e8.mReverbEnabled;
        value = mValues.mReverbEnabled ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Reverb Enabled"), value);
    }
    mValues.mUnknown5a0 = true;
    mValues.mUnknown51c = 14020;
    mValues.mUnknown520 = 0;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("AutoSave In Milliseconds"), value);
    if (result == keseOK) {
        mValues.mAutoSaveInMilliseconds = value;
    } else {
        mValues.mAutoSaveInMilliseconds = Class_0052779d::DAT_009133e8.mAutoSaveInMilliseconds;
        value = mValues.mAutoSaveInMilliseconds;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("AutoSave In Milliseconds"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Number Of AutoSaves"), value);
    if (result == keseOK) {
        mValues.mNumberOfAutoSaves = value;
    } else {
        mValues.mNumberOfAutoSaves = Class_0052779d::DAT_009133e8.mNumberOfAutoSaves;
        value = mValues.mNumberOfAutoSaves;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Number Of AutoSaves"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max PTs per Second"), value);
    if (result == keseOK) {
        mValues.mMaxPTsPerSecond = value;
    } else {
        mValues.mMaxPTsPerSecond = Class_0052779d::DAT_009133e8.mMaxPTsPerSecond;
        value = mValues.mMaxPTsPerSecond;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max PTs per Second"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Min PTs per Second"), value);
    if (result == keseOK) {
        mValues.mMinPTsPerSecond = value;
    } else {
        mValues.mMinPTsPerSecond = Class_0052779d::DAT_009133e8.mMinPTsPerSecond;
        value = mValues.mMinPTsPerSecond;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Min PTs per Second"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("PT Rate Tuning Threshold (percent)"), value);
    if (result == keseOK) {
        mValues.mPTRateTuningThreshold = value;
    } else {
        mValues.mPTRateTuningThreshold = Class_0052779d::DAT_009133e8.mPTRateTuningThreshold;
        value = mValues.mPTRateTuningThreshold;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("PT Rate Tuning Threshold (percent)"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max CT Send Interval"), value);
    if (result == keseOK) {
        mValues.mMaxCTSendInterval = value;
    } else {
        mValues.mMaxCTSendInterval = Class_0052779d::DAT_009133e8.mMaxCTSendInterval;
        value = mValues.mMaxCTSendInterval;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max CT Send Interval"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("CT Send Interval Step Down"), value);
    if (result == keseOK) {
        mValues.mCTSendIntervalStepDown = value;
    } else {
        mValues.mCTSendIntervalStepDown = Class_0052779d::DAT_009133e8.mCTSendIntervalStepDown;
        value = mValues.mCTSendIntervalStepDown;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("CT Send Interval Step Down"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("CT Send Interval Step Up"), value);
    if (result == keseOK) {
        mValues.mCTSendIntervalStepUp = value;
    } else {
        mValues.mCTSendIntervalStepUp = Class_0052779d::DAT_009133e8.mCTSendIntervalStepUp;
        value = mValues.mCTSendIntervalStepUp;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("CT Send Interval Step Up"), value);
    }
    mValues.mUnknown5a5 = true;
    mValues.mUnknown5a2 = true;
    mValues.mUnknown5a9 = true;
    mValues.mUnknown5aa = true;
    mValues.mUnknown5ab = true;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Enable Animal Herds"), value);
    if (result == keseOK) {
        mValues.mEnableAnimalHerds = value == 1;
    } else {
        mValues.mEnableAnimalHerds = Class_0052779d::DAT_009133e8.mEnableAnimalHerds;
        value = mValues.mEnableAnimalHerds ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Enable Animal Herds"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Ambient Sounds"), value);
    if (result == keseOK) {
        mValues.mAmbientSounds = value == 1;
    } else {
        mValues.mAmbientSounds = Class_0052779d::DAT_009133e8.mAmbientSounds;
        value = mValues.mAmbientSounds ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Ambient Sounds"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("UseAreaEffectOverlays"), value);
    if (result == keseOK) {
        mValues.mUseAreaEffectOverlays = value == 1;
    } else {
        mValues.mUseAreaEffectOverlays = Class_0052779d::DAT_009133e8.mUseAreaEffectOverlays;
        value = mValues.mUseAreaEffectOverlays ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("UseAreaEffectOverlays"), value);
    }
    mValues.mUnknown5b9 = false;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("UseCandidateWindow"), value);
    if (result == keseOK) {
        mValues.mUseCandidateWindow = value == 1;
    } else {
        mValues.mUseCandidateWindow = Class_0052779d::DAT_009133e8.mUseCandidateWindow;
        value = mValues.mUseCandidateWindow ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("UseCandidateWindow"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Game File"), text);
    if (result == keseOK) {
        mValues.mLastGameFile = (const char *)text;
    } else {
        mValues.mLastGameFile = Class_0052779d::DAT_009133e8.mLastGameFile;
        text = (const char *)mValues.mLastGameFile;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Game File"), text);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Scenario File"), text);
    if (result == keseOK) {
        mValues.mLastScenarioFile = (const char *)text;
    } else {
        mValues.mLastScenarioFile = Class_0052779d::DAT_009133e8.mLastScenarioFile;
#ifdef PORT
        text = (const char *)mValues.mLastScenarioFile;
#else
        text = (const char *)mValues.mLastGameFile;
#endif
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Scenario File"), text);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Show Blood"), value);
    if (result == keseOK) {
        mValues.mShowBlood = value == 1;
    } else {
        mValues.mShowBlood = Class_0052779d::DAT_009133e8.mShowBlood;
        value = mValues.mShowBlood ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Show Blood"), value);
    }
#ifdef PORT
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Battlefield Ambients"), value);
    mValues.mBattlefieldMarks = result == keseOK ? value == 1 : Class_0052779d::DAT_009133e8.mBattlefieldMarks;
#endif
    if (!FUN_00527ac5())
        mValues.mShowBlood = false;
    mValues.mUnknown5a1 = true;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Right Hand Mouse Orientation"), value);
    if (result == keseOK) {
        mValues.mRightHandMouseOrientation = value == 1;
    } else {
        mValues.mRightHandMouseOrientation = Class_0052779d::DAT_009133e8.mRightHandMouseOrientation;
        value = mValues.mRightHandMouseOrientation ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Right Hand Mouse Orientation"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Music Enabled"), value);
    if (result == keseOK) {
        mValues.mMusicEnabled = value == 1;
    } else {
        mValues.mMusicEnabled = Class_0052779d::DAT_009133e8.mMusicEnabled;
        value = mValues.mMusicEnabled ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Music Enabled"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max Number Of Sounds (percent)"), value);
    if (result == keseOK) {
        mValues.mMaxNumberOfSounds = value * 0.01f;
    } else {
        mValues.mMaxNumberOfSounds = Class_0052779d::DAT_009133e8.mMaxNumberOfSounds;
        value = (S32)(mValues.mMaxNumberOfSounds * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max Number Of Sounds (percent)"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("ZoomStyle"), value);
    if (result == keseOK) {
        mValues.mZoomStyle = value;
    } else {
        mValues.mZoomStyle = Class_0052779d::DAT_009133e8.mZoomStyle;
        value = mValues.mZoomStyle;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("ZoomStyle"), value);
    }
    mValues.mUnknown52c = 0;
    mValues.mUnknown5a4 = false;
    mValues.mUnknown530 = 0;
    mValues.mUnknown534 = 0;
    mValues.mUnknown538 = 0;
    mValues.mUnknown53c = 0;
    mValues.mUnknown540 = 0;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Starting Keyboard Layout"), value);
    mValues.mStartingKeyboardLayout = result == keseOK ? value : Class_0052779d::DAT_009133e8.mStartingKeyboardLayout;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Unit Scale Factor"), value);
    if (result == keseOK) {
        mValues.mUnitScaleFactor = value * 0.01f;
    } else {
        mValues.mUnitScaleFactor = Class_0052779d::DAT_009133e8.mUnitScaleFactor;
        value = (S32)(mValues.mUnitScaleFactor * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Unit Scale Factor"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Unit Lighting"), value);
    if (result == keseOK) {
        mValues.mUnitLighting = value == 1;
    } else {
        mValues.mUnitLighting = Class_0052779d::DAT_009133e8.mUnitLighting;
        value = mValues.mUnitLighting ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Unit Lighting"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Model Detail"), value);
    if (result == keseOK) {
        if (value > 2)
            value = 2;
        mValues.mModelDetail = value;
    } else {
        mValues.mModelDetail = Class_0052779d::DAT_009133e8.mModelDetail;
        value = mValues.mModelDetail;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Model Detail"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("MIP Levels to Drop"), value);
    if (result == keseOK) {
        mValues.mMIPLevelsToDrop = value;
    } else {
        mValues.mMIPLevelsToDrop = Class_0052779d::DAT_009133e8.mMIPLevelsToDrop;
        value = mValues.mMIPLevelsToDrop;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("MIP Levels to Drop"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Zoom Lock"), value);
    if (result == keseOK) {
        mValues.mZoomLock = value * 0.01f;
    } else {
        mValues.mZoomLock = Class_0052779d::DAT_009133e8.mZoomLock;
        value = (S32)(mValues.mZoomLock * 100.0f);
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Zoom Lock"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Effect Detail"), value);
    if (result == keseOK) {
        if (value > 2)
            value = 2;
        mValues.mEffectDetail = value;
    } else {
        mValues.mEffectDetail = Class_0052779d::DAT_009133e8.mEffectDetail;
        value = mValues.mEffectDetail;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Effect Detail"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Trilinear Filter"), value);
    if (result == keseOK) {
        mValues.mTrilinearFilter = value == 1;
    } else {
        mValues.mTrilinearFilter = Class_0052779d::DAT_009133e8.mTrilinearFilter;
        value = mValues.mTrilinearFilter ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Trilinear Filter"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Button MIP Levels to Drop"), value);
    if (result == keseOK) {
        mValues.mButtonMIPLevelsToDrop = value;
    } else {
        mValues.mButtonMIPLevelsToDrop = Class_0052779d::DAT_009133e8.mButtonMIPLevelsToDrop;
#ifdef PORT
        value = mValues.mButtonMIPLevelsToDrop;
#else
        value = mValues.mButtonMIPLevelsToDrop != 0;
#endif
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Button MIP Levels to Drop"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Terrain MIP Levels to Drop"), value);
    if (result == keseOK) {
        mValues.mTerrainMIPLevelsToDrop = value;
    } else {
        mValues.mTerrainMIPLevelsToDrop = Class_0052779d::DAT_009133e8.mTerrainMIPLevelsToDrop;
#ifdef PORT
        value = mValues.mTerrainMIPLevelsToDrop;
#else
        value = mValues.mTerrainMIPLevelsToDrop != 0;
#endif
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Terrain MIP Levels to Drop"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Animation Smoothing"), value);
    if (result == keseOK) {
        mValues.mAnimationSmoothing = value == 1;
    } else {
        mValues.mAnimationSmoothing = Class_0052779d::DAT_009133e8.mAnimationSmoothing;
        value = mValues.mAnimationSmoothing ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Animation Smoothing"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Shadows"), value);
    if (result == keseOK) {
        mValues.mDisplayShadows = value == 1;
    } else {
        mValues.mDisplayShadows = Class_0052779d::DAT_009133e8.mDisplayShadows;
        value = mValues.mDisplayShadows ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Shadows"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Clouds"), value);
    if (result == keseOK) {
        mValues.mDisplayClouds = value == 1;
    } else {
        mValues.mDisplayClouds = Class_0052779d::DAT_009133e8.mDisplayClouds;
        value = mValues.mDisplayClouds ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Clouds"), value);
    }
    mValues.mUnknown5a6 = false;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Computer Player Difficulty Level"), value);
    if (result == keseOK) {
        mValues.mComputerPlayerDifficultyLevel = value;
    } else {
        mValues.mComputerPlayerDifficultyLevel = Class_0052779d::DAT_009133e8.mComputerPlayerDifficultyLevel;
        value = mValues.mComputerPlayerDifficultyLevel;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Computer Player Difficulty Level"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Debug OOS Handling"), value);
    if (result == keseOK) {
        mValues.mDebugOOSHandling = value == 1;
    } else {
        mValues.mDebugOOSHandling = Class_0052779d::DAT_009133e8.mDebugOOSHandling;
        value = mValues.mDebugOOSHandling ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Debug OOS Handling"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Take JPG Screenshots"), value);
    if (result == keseOK) {
        mValues.mTakeJPGScreenshots = value == 1;
    } else {
        mValues.mTakeJPGScreenshots = Class_0052779d::DAT_009133e8.mTakeJPGScreenshots;
        value = mValues.mTakeJPGScreenshots ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Take JPG Screenshots"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Take End Game Screenshots"), value);
    if (result == keseOK) {
        mValues.mTakeEndGameScreenshots = value == 1;
    } else {
        mValues.mTakeEndGameScreenshots = Class_0052779d::DAT_009133e8.mTakeEndGameScreenshots;
        value = mValues.mTakeEndGameScreenshots ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Take End Game Screenshots"), value);
    }
    mValues.mUnknown5bc = false;
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Show Auto Waypoints"), value);
    if (result == keseOK) {
        mValues.mShowAutoWaypoints = value == 1;
    } else {
        mValues.mShowAutoWaypoints = Class_0052779d::DAT_009133e8.mShowAutoWaypoints;
        value = mValues.mShowAutoWaypoints ? 1 : 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Show Auto Waypoints"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Open Post Game Stats Page"), value);
    if (result == keseOK) {
        mValues.mLastOpenPostGameStatsPage = value;
    } else {
        mValues.mLastOpenPostGameStatsPage = Class_0052779d::DAT_009133e8.mLastOpenPostGameStatsPage;
        value = mValues.mLastOpenPostGameStatsPage;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Open Post Game Stats Page"), value);
    }
    return FUN_0052a19a();
}

// "Victory Allowed" is only asked for: it is always true.
S32 Class_0052aa81::FUN_0052a19a()
{
    S32 value;
    S32 result;
    UWideString text;

    mRegistry.CreateRegistryKey(kCurrentUser, UWideString(kGameKey));
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Map Size"), value);
    if (result == keseOK) {
        mValues.mMapSize = value;
    } else {
        mValues.mMapSize = 1;
        value = 1;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Map Size"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Map Type"), text);
    if (result == keseOK) {
        mValues.mMapType = text;
    } else {
        mValues.SetMapType("");
        text = "Continental";
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Map Type"), text);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Starting Resources"), value);
    if (result == keseOK) {
        mValues.mStartingResources = value;
    } else {
        mValues.mStartingResources = 5;
        value = 5;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Starting Resources"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Starting Epoch"), value);
    if (result == keseOK) {
        mValues.mStartingEpoch = value;
    } else {
        mValues.mStartingEpoch = 0;
        value = 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Starting Epoch"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Ending Epoch"), value);
    if (result == keseOK) {
        mValues.mEndingEpoch = value;
    } else {
        mValues.mEndingEpoch = kEpochCount - 1;
        value = kEpochCount - 1;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Ending Epoch"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Unit Limit"), value);
    if (result == keseOK) {
        mValues.mGameUnitLimit = value;
    } else {
        mValues.mGameUnitLimit = 500;
        value = 500;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Unit Limit"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Wonders For Victory"), value);
    if (result == keseOK) {
        mValues.mWondersForVictory = value;
    } else {
        mValues.mWondersForVictory = 3;
        value = 3;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Wonders For Victory"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Variant"), value);
    if (result == keseOK) {
        mValues.mGameVariant = value;
    } else {
        mValues.mGameVariant = 2;
        value = 2;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Variant"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Difficulty Level"), value);
    if (result == keseOK) {
#ifdef PORT
        mValues.mDifficultyLevel = LineToDifficulty(value);
#else
        mValues.mDifficultyLevel = value;
#endif
    } else {
#ifdef PORT
        mValues.mDifficultyLevel = LineToDifficulty(1);
#else
        mValues.mDifficultyLevel = 1;
#endif
        value = 1;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Difficulty Level"), value);
    }
#ifdef PORT
    if (mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Rules"), value) == keseOK)
        mValues.mDifficultyLevel |= value & kRules;
#endif
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Speed"), value);
    if (result == keseOK) {
        mValues.mGameSpeed = value;
    } else {
        mValues.mGameSpeed = 1;
        value = 1;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Speed"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Record Game"), value);
    if (result == keseOK) {
        mValues.mRecordGame = value == 1;
    } else {
        mValues.mRecordGame = false;
        value = 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Record Game"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Reveal Map"), value);
    if (result == keseOK) {
        mValues.mRevealMap = value == 1;
    } else {
        mValues.mRevealMap = false;
        value = 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Reveal Map"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Allow Custom Civs"), value);
    if (result == keseOK) {
        mValues.mAllowCustomCivs = value == 1;
    } else {
        mValues.mAllowCustomCivs = true;
        value = 1;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Allow Custom Civs"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Lock Teams"), value);
    if (result == keseOK) {
        mValues.mLockTeams = value == 1;
    } else {
        mValues.mLockTeams = false;
        value = 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Lock Teams"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Lock Speed"), value);
    if (result == keseOK) {
        mValues.mLockSpeed = value == 1;
    } else {
        mValues.mLockSpeed = false;
        value = 0;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Lock Speed"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Cheat Codes"), value);
    if (result == keseOK) {
        mValues.mCheatCodes = value == 1;
    } else {
        mValues.mCheatCodes = true;
        value = 1;
        mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Cheat Codes"), value);
    }
    result = mRegistry.GetRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Victory Allowed"), value);
    if (result == keseOK)
        mValues.mVictoryAllowed = true;
    else
        mValues.mVictoryAllowed = true;
    return keseOK;
}

// The original cuts it, so that many go down by one
#ifdef PORT
#define ROUNDED + 0.5f
#else
#define ROUNDED
#endif

S32 Class_0052aa81::FUN_0052aa81()
{
    UWideString rasterizer(mValues.mRasterizerName);
    UWideString volume(mValues.mInstalledFromVolume);
    UWideString directory(mValues.mInstalledFromDirectory);
    UWideString gameFile(mValues.mLastGameFile);
    UWideString scenarioFile(mValues.mLastScenarioFile);
    UWideString quickSave((const char *)mValues.mLastQuickSave);
    UWideString autoSave((const char *)mValues.mLastAutoSave);
    UString encrypted;
    S32 value = 0;

    mRegistry.CreateRegistryKey(kCurrentUser, UWideString(kKey));
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Rasterizer Name"), rasterizer);
    value = (S32)(mValues.mMouseSensitivity * 100.0f ROUNDED);
    if (value <= 1)
        value = 1;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Mouse Sensitivity"), value);
    value = (S32)(mValues.mSideScrollSpeed * 100.0f ROUNDED);
    if (value <= 1)
        value = 1;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Side Scroll Speed"), value);
    value = (S32)(mValues.mGrabScrollSpeed * 100.0f ROUNDED);
    if (value <= 1)
        value = 1;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Grab Scroll Speed"), value);
    value = mValues.mGameBitDepth;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Bit Depth"), value);
    value = mValues.mNetworkAdapter;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Network Adapter"), value);
#ifdef PORT
    if (!gLook.mFillsWindow) {              // else it's the window's, not a setting
#endif
    value = mValues.mGameWindowHeight;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Window Height"), value);
    value = mValues.mGameWindowWidth;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Game Window Width"), value);
#ifdef PORT
    }
#endif
    value = mValues.mScreenID;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Screen ID"), value);
    value = mValues.mTextureBitDepth;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Texture Bit Depth"), value);
    value = mValues.mWaitForVSync;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Wait for VSync"), value);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Volume"), volume);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Installed From Directory"), directory);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Player Name"), mValues.mPlayerName);
    if (mValues.mWonNetPassword.GetLength() > 0)
        UEEncryptUString(mValues.mWonNetPassword, encrypted);
    else
        encrypted = "";
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("WonNet Password"), UWideString(encrypted));
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Host Game Name"), mValues.mHostGameName);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sierra.com User ID"), mValues.mSierraUserID);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sierra.com Game Name"), mValues.mSierraGameName);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Game File"), gameFile);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Scenario File"), scenarioFile);
    value = (S32)(mValues.mMusicVolume * 100.0f ROUNDED);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Music Volume"), value);
    value = (S32)(mValues.mSoundVolume * 100.0f ROUNDED);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Sound Volume"), value);
    value = mValues.mReverbEnabled ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Reverb Enabled"), value);
    value = mValues.mAmbientSounds ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Ambient Sounds"), value);
    value = mValues.mUseAreaEffectOverlays ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("UseAreaEffectOverlays"), value);
    mValues.mUnknown5b9 = false;
    value = mValues.mAutoSaveInMilliseconds;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("AutoSave In Milliseconds"), value);
    value = mValues.mNumberOfAutoSaves;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Number Of AutoSaves"), value);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Quick Save"), quickSave);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Auto Save"), autoSave);
    value = mValues.mMaxPTsPerSecond;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max PTs per Second"), value);
    value = mValues.mMinPTsPerSecond;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Min PTs per Second"), value);
    value = mValues.mPTRateTuningThreshold;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("PT Rate Tuning Threshold (percent)"), value);
#ifdef PORT
    value = mValues.mBattlefieldMarks ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Battlefield Ambients"), value);
#endif
    value = mValues.mShowBlood ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Show Blood"), value);
    value = mValues.mRightHandMouseOrientation ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Right Hand Mouse Orientation"), value);
    value = mValues.mMusicEnabled ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Music Enabled"), value);
    value = (S32)(mValues.mMaxNumberOfSounds * 100.0f ROUNDED);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Max Number Of Sounds (percent)"), value);
    value = mValues.mZoomStyle;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("ZoomStyle"), value);
    value = mValues.mUnitLighting ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Unit Lighting"), value);
    value = mValues.mTrilinearFilter ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Trilinear Filter"), value);
    value = mValues.mModelDetail;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Model Detail"), value);
    value = mValues.mMIPLevelsToDrop;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("MIP Levels to Drop"), value);
    value = mValues.mButtonMIPLevelsToDrop;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Button MIP Levels to Drop"), value);
    value = mValues.mTerrainMIPLevelsToDrop;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Terrain MIP Levels to Drop"), value);
    value = (S32)(mValues.mZoomLock * 100.0f ROUNDED);
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Zoom Lock"), value);
    value = mValues.mEffectDetail;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Effect Detail"), value);
    value = mValues.mAnimationSmoothing ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Animation Smoothing"), value);
    value = mValues.mDisplayShadows ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Shadows"), value);
    value = mValues.mDisplayClouds ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Display Clouds"), value);
    value = mValues.mComputerPlayerDifficultyLevel;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Computer Player Difficulty Level"), value);
    value = mValues.mDebugOOSHandling ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Debug OOS Handling"), value);
    value = mValues.mTakeJPGScreenshots ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Take JPG Screenshots"), value);
    value = mValues.mTakeEndGameScreenshots ? 1 : 0;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Take End Game Screenshots"), value);
    value = mValues.mLastOpenPostGameStatsPage;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kKey), UWideString("Last Open Post Game Stats Page"), value);
    return FUN_0052b80c();
}

S32 Class_0052aa81::FUN_0052b80c()
{
    S32 value;
    UWideString text;

    mRegistry.CreateRegistryKey(kCurrentUser, UWideString(kGameKey));
    value = mValues.mMapSize;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Map Size"), value);
    text = mValues.mMapType;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Map Type"), text);
    value = mValues.mStartingResources;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Starting Resources"), value);
    value = mValues.mStartingEpoch;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Starting Epoch"), value);
    value = mValues.mEndingEpoch;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Ending Epoch"), value);
    value = mValues.mGameUnitLimit;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Unit Limit"), value);
    value = mValues.mWondersForVictory;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Wonders For Victory"), value);
    value = mValues.mGameVariant;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Variant"), value);
#ifdef PORT
    value = mValues.mDifficultyLevel & kRules;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Rules"), value);
    value = DifficultyToLine(mValues.mDifficultyLevel);
#else
    value = mValues.mDifficultyLevel;
#endif
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Difficulty Level"), value);
    value = mValues.mGameSpeed;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Game Speed"), value);
    value = mValues.mRecordGame == true;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Record Game"), value);
    value = mValues.mRevealMap == true;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Reveal Map"), value);
    value = mValues.mAllowCustomCivs == true;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Allow Custom Civs"), value);
    value = mValues.mLockTeams == true;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Lock Teams"), value);
    value = mValues.mLockSpeed == true;
    mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Lock Speed"), value);
    value = mValues.mCheatCodes == true;
    S32 result = mRegistry.CreateRegistryValue(kCurrentUser, UWideString(kGameKey), UWideString("Cheat Codes"), value);
    return result;
}

void Class_0052aa81::FUN_0052bc48(const EEGameOptions &options)
{
    if (options.mGameType == 0)
        mValues.EEGameOptions::operator=(options);
    FUN_0052aa81();
}
