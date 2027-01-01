#include "EEGameState.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/TSLocks.h"
#include "../lle/URandom.h"
#include "../lle/UResourceFile.h"

#include "Class_00672a14.h"
#include "Class_0053db01.h"
#include "EEColorTable.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEEffectManager.h"
#include "EEHumanPlayer.h"
#include "EEMap.h"
#include "EEPCalamityHelper.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EERandomMap.h"
#include "EEScenarioManager.h"
#include "EEStartingResources.h"
#include "EETechTree.h"
#include "EETerrainTable.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "SavedGames.h"
#include "../common/Fixes.h"

const S32 kStringNoFile = 0x1bf0;               // keeCouldntOpenFile in the original
const S32 kStringComputer = 0x7621;
const S32 kStringLoading = 0x7654;
const S32 kStringMakingMap = 0x7655;

EEGameState::EEGameState() : mCamera(0.0f, 0.0f, 0.0f), mChecksum(true)
{
    FUN_005258aa();
}

EEGameState::~EEGameState()
{
    FUN_00525793();
}

void EEGameState::FUN_00525793()
{
    delete mMap;
    mMap = NULL;
    delete mScenarioManager;
    mScenarioManager = NULL;
    delete mEffects;
    mEffects = NULL;
    delete mCalamities;
    mCalamities = NULL;
    delete mEnvironment;
    mEnvironment = NULL;
    mUnknown4b0.clear();
    for (U32 i = 0; i < mPlayers.size(); i++)
        delete mPlayers[i];
    mPlayers.clear();
    FUN_005258aa();
    FUN_00526a78();
}

#ifdef PORT
// After a part that couldn't be loaded. Those before it have numbers of units
// where pointers are to come, so their destructors can't run (the original's do,
// and crash): the memory is given up
void EEGameState::ForgetWhatIsLoaded()
{
    mUnknown4b0.clear();
    mPlayers.clear();
    FUN_005258aa();
    FUN_00526a78();
}
#endif

void EEGameState::FUN_0052586e()
{
    for (U32 i = 0; i < mUnknown4b0.size(); i++) {
        FSRestorable *&part = mUnknown4b0[i];
        part->RepairPointers(mMajor, mMinor);
    }
}

void EEGameState::FUN_005258aa()
{
    mGameSpeed = 1.0f;
    mZoom = 1.0f;
    mMap = NULL;
    mScenarioManager = NULL;
    mEnvironment = NULL;
    mEffects = NULL;
    mCalamities = NULL;
    mOwnPlayer = 0;
    mSeed = 0;
    mMajor = 0;
    mMinor = 0;
    mTimeOfDay = 0.35f;
    mUnknown4f0 = 3;
    mWaterLevel = 0;
    mUnknown4fb = false;
    mIsLoaded = false;
    mUnknown4fd = false;
    mUnknown4fe = true;
    mUnknown4ff = true;
    mUnknown501 = false;
    mUnknown500 = false;
    mUnknown4f4 = 0;
    mUnknown4f8 = 0;
    mTeams.clear();
    mUnknown490.clear();
    ESChecksum checksum(false);
    mChecksum = checksum;
}

bool EEGameState::FUN_0052599b(const EEGameOptions &options, UWideString &error)
{
    std::vector<EEPlayer *> players;
    URandomIntegers random;
    Class_0053db01 loader(&DAT_00917588);
    EEPlayerOptions player;
    EEPlayerOptions other;
    FSArchive archive;
    UWideString archiveName;
    UWideString campaignName;
    UWideString computerName;
    GE3DPoint location;
    Class_00672a14 campaign;
    FSFileSpec *file = new FSFileSpec;
    FSFileSpec *archiveFile = NULL;
    U32 ownPlace = 0;
    bool isMade = true;
    U32 i;
    U32 j;

    FUN_005258aa();
    if (gPhysicsThread != NULL)
        EEComplexUnit::FUN_005ea0d9(500, 40);
    if (options.mGameType == kGameTypeRandomMap || options.mGameType == kGameTypeEditor) {
        gUserInterfaceThread->FUN_006620a1(0.1f);
        gUserInterfaceThread->FUN_0066214c(kStringMakingMap);

        bool isTaken[kNumPlayerOptions];

        for (i = 0; i < kNumPlayerOptions; i++)
            isTaken[i] = false;
        for (i = 0; i < kNumPlayerOptions; i++) {
            player = options.mPlayers[i];
            if (player.mType == kPlayerTypeHuman)
                isTaken[player.mColor] = true;
        }
        SetPlayerCount(1);
        EEPlayer *world = new EEHumanPlayer("World", 0);
        SetPlayer(0, world);

        U32 count = 1;
        U32 color = 0;
        for (i = 0; i < kNumPlayerOptions; i++) {
            player = options.mPlayers[i];
            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeComputer
                || player.mType == kPlayerTypeObserver) {
                EEPlayer *made;

                if (player.mType == kPlayerTypeComputer) {
                    while (isTaken[color])
                        color++;
                    player.mColor = color++;
                    gResource->GetString(kStringComputer, computerName);
                    made = new EEComputerPlayer(computerName, count);
                } else {
                    if (player.mType == kPlayerTypeObserver) {
                        while (isTaken[color])
                            color++;
                        player.mColor = color++;
                    }
                    made = new EEHumanPlayer(player.mName, count);
                    if (player.mField_34)
                        mOwnPlayer = count;
                    if (player.mType == kPlayerTypeObserver) {
                        made->mUnknown467 = true;
                        made->mUnknown465 = true;
                        player.mTeam = 0;
                    }
                }
                made->FUN_00526b3a(EEColorTable::FUN_00526b85(player.mColor));
                if (options.mGameType != kGameTypeEditor && !made->mUnknown467)
                    made->FUN_0055b8cf(DAT_00917bb0.GetField_10(kPointsOfNewCivilization));
                made->mUnknowna6c = player.mCivilization;
                for (S32 resource = 0; resource < 5; resource++)
                    made->mResources[resource + 2]
                        = EEStartingResources::FUN_00526bc1(options.mStartingResources)->mResources[resource];
                SetPlayerCount(count + 1);
                SetPlayer(count, made);
                count++;
            }
        }

        // those of one team are allies
        count = 1;
        for (i = 0; i < kNumPlayerOptions; i++) {
            player = options.mPlayers[i];
            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeComputer
                || player.mType == kPlayerTypeObserver) {
                if (player.mTeam > 0 && player.mType != kPlayerTypeObserver) {
                    U32 otherNumber = 1;
                    for (j = 0; j < kNumPlayerOptions; j++) {
                        other = options.mPlayers[j];
                        if (other.mType == kPlayerTypeHuman || other.mType == kPlayerTypeComputer
                            || other.mType == kPlayerTypeObserver) {
                            if (other.mType != kPlayerTypeObserver && j != i && other.mTeam == player.mTeam
                                && GetPlayer(count) != GetPlayer(otherNumber))
                                GetPlayer(count)->FUN_0055b8e1(GetPlayer(otherNumber), 0, NULL);
                            otherNumber++;
                        }
                    }
                }
                count++;
            }
        }
        for (i = 0; i < mPlayers.size(); i++) {
            GetPlayer(i)->mUnknown9e0 = 0;
            if (GetPlayer(i)->mAllies.size() > 0) {
                for (j = 0; j < GetPlayer(i)->mAllies.size(); j++) {
                    if (GetPlayer(i)->mAllies[j]->Slot74() == true) {
                        GetPlayer(i)->mUnknown9e0 = 1;
                        break;
                    }
                }
            }
        }

        switch (options.mGameSpeed) {
        case 0:
            SetGameSpeed(DAT_00917bb0.GetField_0(81));
            break;
        case 1:
            SetGameSpeed(DAT_00917bb0.GetField_4(81));
            break;
        case 2:
            SetGameSpeed(DAT_00917bb0.GetField_0(82));
            break;
        case 3:
            SetGameSpeed(DAT_00917bb0.GetField_4(82));
            break;
        default:
            SetGameSpeed(DAT_00917bb0.GetField_4(81));
            break;
        }

        S32 width;
        S32 height;
        options.FUN_00524e1f(width, height);
        mMap = new EEMap(width, height, mPlayers.size(), EETerrainTable::DAT_008d1fd0);
        KEPT middle = (U32)(width + height) * 0.5f;
        middle += 0.5f;
        mCamera.SetX(middle);
        mCamera.SetY(middle);
        mCamera.SetZ(0.0f);
        mScenarioManager = new EEScenarioManager;
        mEffects = new EEEffectManager;
        mCalamities = new EEPCalamityHelper;
        mEnvironment = new EEEnvironmentManager;
        for (i = 0; i < mPlayers.size(); i++) {
            EEPlayer *made = mPlayers[i];
            if (i == 0)
                made->mUnknown464 = 0xff;
            if (i == 1)
                made->mUnknown464 = 0xfe;
        }

        if (options.mGameType == kGameTypeRandomMap) {
            for (i = 0; i < mPlayers.size(); i++) {
                if (!mPlayers[i]->mUnknown467) {
                    players.push_back(mPlayers[i]);
                    if (i == mOwnPlayer)
                        ownPlace = players.size() - 1;
                }
            }
            mSeed = gUserInterfaceThread->mSeed;
#ifdef PORT
            if (IsFixed(kFixRandomMapsAreOfTheirEpoch) && options.mStartingEpoch == kEpochCount) {
                EEGameOptions drawn;

                // as it's drawn again below
                drawn = options;
                random.SetSeed(gUserInterfaceThread->mSeed);
                drawn.mStartingEpoch = random.Generate(0, options.mEndingEpoch);
                FUN_0066d402(drawn, players, ownPlace, options.mMapType, mSeed, mMap, location);
            } else
#endif
            FUN_0066d402(options, players, ownPlace, options.mMapType, mSeed, mMap, location);
            mCamera = location;
        }
        if (options.mGameType == kGameTypeEditor)
            mUnknown4f0 = 3;
        mOptions = options;
#ifdef PORT
        if (options.mGameType == kGameTypeEditor)   // a scenario's computer players are the original's
            mOptions.mDifficultyLevel &= ~kComputersPlayFair;
#endif
        if (options.mStartingEpoch == kEpochCount) {
            random.SetSeed(gUserInterfaceThread->mSeed);
            mOptions.mStartingEpoch = random.Generate(0, options.mEndingEpoch);
        }
        if (options.mRevealMap)
            mUnknown501 = true;
        EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
        if (options.mGameType == kGameTypeEditor) {
            EEWorld::DAT_00918300.mUnknown51c.mGameType = kGameTypeScenario;
            EEWorld::DAT_00918300.mUnknown51c.SetMapType(UString("ScenDefault") + DAT_00919718);
        }
        EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
    } else {
        S32 result;

        gUserInterfaceThread->FUN_006620a1(0.1f);
        gUserInterfaceThread->FUN_0066214c(kStringLoading);
        file->SetVolume(gStartupVolume);
        if (options.mGameType == kGameTypeSavedGame) {
            file->SetDirectory(gStartupDirectory + "data\\" + "Saved Games\\");
            UString name(options.mMapType);
            file->SetFile(name);
        } else if (options.mGameType == kGameTypeCampaign) {
            delete file;
            file = NULL;
            result = DAT_0091978c->FindFile(UString(options.mMapType), file);
            if (result != keseOK) {
                {
                    UWideString directory("Campaigns\\");

                    archiveName = directory + options.mField_380 + DAT_009196f8;
                }
                if (campaign.FUN_00672f9f(archiveName, error, false)) {
                    delete archiveFile;
                    archiveFile = NULL;
                    result = DAT_0091978c->FindFile(UString(archiveName), archiveFile);
                    if (result == keseOK) {
                        archive.SetArchive(*archiveFile);
                        DAT_0091978c->AddArchive(archive, true);
                        FUN_00535c70();
                        delete archiveFile;
                        delete file;
                        file = NULL;
                        DAT_0091978c->FindFile(UString(options.mMapType), file);
                    } else {
                        gResource->GetString(kStringNoFile, error);
                        sprintf(error, "%s\n\"%s\"", (const char *)error, (const char *)archiveName);
                    }
                } else {
                    gResource->GetString(kStringNoFile, error);
                    sprintf(error, "%s\n\"%s\"", (const char *)error, (const char *)archiveName);
                }
            }
        } else {
            file->SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
            UString name(options.mMapType);
            file->SetFile(name);
        }

        isMade = false;
        if ((file != NULL ? file->Open(1) : 9) == keseOK) {
            if (FUN_0054139e(file, error)) {
#ifdef PORT
                gResource->GetString(0x1bf1, error);            // in case: the original shows an empty message
#endif
                if (loader.FUN_0053dee3(*file)) {
#ifdef PORT
                    error = "";
#endif
                    isMade = true;
                    if (options.mGameType == kGameTypeSavedGame) {
                        if (mOptions.mField_380.GetLength() > 0 && mOptions.mField_3fc > 0) {
                            {
                                UWideString directory("Campaigns\\");

                                archiveName = directory + mOptions.mField_380 + DAT_009196f8;
                            }
                            if (campaign.FUN_00672f9f(archiveName, error, false)) {
                                delete file;
                                file = NULL;
                                result = DAT_0091978c->FindFile(UString(archiveName), file);
                                if (result == keseOK) {
                                    archive.SetArchive(*file);
                                    DAT_0091978c->AddArchive(archive, true);
                                    FUN_00535c70();
                                } else {
                                    isMade = false;
                                    gResource->GetString(kStringNoFile, error);
                                    sprintf(error, "%s\n\"%s\"", (const char *)error, (const char *)archiveName);
                                }
                            } else {
                                gResource->GetString(kStringNoFile, error);
                                sprintf(error, "%s\n\"%s\"", (const char *)error, (const char *)archiveName);
                                isMade = false;
                            }
                        }
                    } else if (options.mGameType == kGameTypeCampaign) {
                        if (!options.FUN_00524e74(campaignName))
                            campaignName = "";
                        mOptions.mField_3fc = options.mField_3fc;
                        mOptions.mField_380 = options.mField_380;
                        mOptions.mField_394 = options.mField_394;
                        mOptions.mField_3bc = campaignName;
                        mOptions.mField_409 = true;
                        mOptions.mDifficultyLevel = options.mDifficultyLevel;
                    } else {
                        mOptions.mField_409 = true;
                        U32 number = 1;
                        for (i = 0; i < kNumPlayerOptions; i++) {
                            player = options.mPlayers[i];
                            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) {
                                // the next place that a person may have
                                for (j = number - 1; j < kNumPlayerOptions; j++) {
                                    if (j == 0 || !mOptions.mPlayers[j].mField_36)
                                        break;
                                }
                                number = j + 1;
                                if (!mPlayers[number]->Slot74()) {
                                    mPlayers[number]->mName = player.mName;
                                    mPlayers[number]->mComputerPlayer->mUnknownf03 = true;
                                    other = mOptions.mPlayers[i];
                                    other.mType = player.mType;
                                    other.mName = player.mName;
                                    mOptions.mPlayers[i] = other;
                                } else {
                                    mPlayers[number]->mName = player.mName;
                                    other = mOptions.mPlayers[i];
                                    other.mType = player.mType;
                                    other.mName = player.mName;
                                    mOptions.mPlayers[i] = other;
                                }
                                number++;
                            }
                        }
                    }
                } else if (gResource->GetString(0x1bf1, error) != keseOK)
                    ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\EEGameState.cpp", 721,
                             "::gResource->GetString(keeslSaveGameInvalid, outErrorMessage) == keseOK");
            }
        } else if (gResource->GetString(kStringNoFile, error) != keseOK)
            ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\EEGameState.cpp", 727,
                     "::gResource->GetString(keeCouldntOpenFile, outErrorMessage) == keseOK");
    }
    SPEND(68, mPlayers.size());
    delete file;
    return isMade;
}

void EEGameState::FUN_00526a78()
{
    mMap = NULL;
    mScenarioManager = NULL;
    mEnvironment = NULL;
    mEffects = NULL;
    mPlayers.clear();
    mCalamities = NULL;
}

void EEGameState::FUN_00526aaa(EEPCalamityHelper *calamities)
{
    if (calamities != mCalamities) {
        if (mCalamities != NULL) {
            mCalamities->FUN_0053d0b9();
            delete mCalamities;
        }
        mCalamities = calamities;
    }
}

void EEGameState::FUN_00526ae1(EEEnvironmentManager *environment)
{
    delete mEnvironment;
    mEnvironment = environment;
}
