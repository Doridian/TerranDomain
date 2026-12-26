// "Scenario Manager\EEScenarioManager.cpp" by the order of .text; the name is the class's.
// Not all of it is written yet: loading and saving, and what the scenario editor calls.
#define U2DPOINT_INLINE     // its constructor is inline here
#include "EEScenarioManager.h"

#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/UResourceFile.h"
#include "../lle/FSFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEWindow.h"
#include "DeleteAll.h"
#include "EECameraControl.h"
#include "EEGraphics.h"
#include "EEMouse.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESelectedGroup.h"
#include "EESMArea.h"
#include "EESMCondition.h"
#include "EESMEffect.h"
#include "EESMObject.h"
#include "EESMPlaces.h"
#include "EESMTrigger.h"
#include "EEUIManager.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

#include <algorithm>
#include <mbstring.h>
#include <stdio.h>
#include <stdlib.h>

// spend the inliner's budget (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

#define MAGNITUDE(number) ((number) < 0.0f ? -(number) : (number))


// a line for a log that this build doesn't have
void FUN_00496648(const char *format, UString text, ...)
{
}

const float DAT_008306dc = 500.0f;      // ms between two tests of the triggers
const float DAT_008306e0 = 0.0f;
const U32 kScenarioManagerTag = 6;      // of FSPersistent (our name)
const U32 kAfterCinematic = 3000;       // ms for which what waited goes on waiting (our name)

// EEUIFMainGame::mUnknown5c0 and RTSMouse::mPointer in a cinematic (our names)
const U32 kMainGameCinematic = 17;
const U32 kPointerCinematic = 6;

// names of what is always in the lists: strings of Language.dll (our names)
const U32 kNameNoObject = 13001;
const U32 kNameAlways = 13004;
const U32 kNameNoEffect = 13005;
const U32 kNameOffTheMap = 13006;
const U32 kNameAnywhere = 13007;

// what is wrong with a file of texts, the same (our names)
const U32 kTextNoLabel = 10027;
const U32 kTextNoEffect = 10028;
const U32 kTextEffectWithoutText = 10029;
const U32 kTextEffectRenamed = 10030;
const U32 kTextConditionWithoutText = 10053;
const U32 kTextNoCondition = 10054;
const U32 kTextConditionRenamed = 10055;
const U32 kTextNoPlayer = 10056;

const U32 kNamesObject = 10;        // an effect's mObjectAction
const U32 kConditionChat = 7;       // a condition's mKind

bool FUN_0053db96();                                                 // a setting of whoever loads the game

template <class T>
S32 LoadAll(U32 major, U32 minor, FSFile *file, std::vector<T> &things)
{
    U32 count;
    S32 result = file->Read(count);

    things.resize(count);
    for (std::vector<T>::iterator at = things.begin(); at != things.end() && result == keseOK; ++at)
        result = (*at).Load(major, minor, file);
    return result;
}

template <class T>
S32 SaveAll(U32 major, U32 minor, FSFile *file, std::vector<T> &things)
{
    U32 count = things.size();
    S32 result = file->Write(count);

    for (std::vector<T>::iterator at = things.begin(); at != things.end() && result == keseOK; ++at)
        result = (*at).Save(major, minor, file);
    return result;
}

S32 EESMDialogMessage::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    if (major == 0 && minor < 200) {
        result = mText.Load(*file);
        if (result == keseOK)
            result = file->Read(mUnknown30);
        if (result == keseOK)
            result = mSound.Load(*file);
        if (result == keseOK)
            result = file->Read(mUnknown34);
        if (result == keseOK)
            result = file->Read(mUnit);
        if (result == keseOK)
            result = file->Read(mCameraTime);
    } else {
        result = mText.Load(*file);
        if (result == keseOK)
            result = file->Read(mUnknown30);
        if (result == keseOK)
            result = mSound.Load(*file);
        if (result == keseOK)
            result = file->Read(mUnknown34);
        if (result == keseOK)
            result = file->Read(mUnit);
        if (result == keseOK)
            result = file->Read(mCameraTime);
        if (result == keseOK)
            result = file->Read(mIsCinematic);
    }
    return result;
}

S32 EESMDialogMessage::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mText.Save(*file);
    if (result == keseOK)
        result = file->Write(mUnknown30);
    if (result == keseOK)
        result = mSound.Save(*file);
    if (result == keseOK)
        result = file->Write(mUnknown34);
    if (result == keseOK)
        result = file->Write(mUnit);
    if (result == keseOK)
        result = file->Write(mCameraTime);
    if (result == keseOK)
        result = file->Write(mIsCinematic);
    return result;
}

EEScenarioManager::EEScenarioManager()
    : FSPersistent(kScenarioManagerTag)
{
    FUN_0059f9a8();
}

void EEScenarioManager::FUN_0059f9a8()
{
    UWideString name;

    mUnknown235 = false;
    mElapsed = 0.0f;
    mShowsIDs = false;
    mSinceTest = 0.0f;
    mCinematicStart = 0.0f;
    mLastTriggerID = 0;
    mLastConditionID = 0;
    mLastEffectID = 0;
    mLastObjectID = 0;
    mLastAreaID = 0;
    mUnknown200 = 0;
    mUnknown208 = 0.0f;
    mUnknown20c = 0.0f;
    DeleteAll(mTriggers);

    DeleteAll(mConditions);
    EESMCondition *condition = new EESMCondition;
    gResource->GetString(kNameAlways, name);
    condition->mName = name;
    condition->mKind = 0;
    mConditions.push_back(condition);

    DeleteAll(mEffects);
    EESMEffect *effect = new EESMEffect;
    gResource->GetString(kNameNoEffect, name);
    effect->mName = name;
    effect->mKind = 0;
    mEffects.push_back(effect);

    DeleteAll(mObjects);
    EESMObject *object = new EESMObject;
    gResource->GetString(kNameNoObject, name);
    object->FUN_005b8f23(name);
    mObjects.push_back(object);

    DeleteAll(mAreas);
    mAreas.clear();
    EESMArea *area = new EESMArea;
    gResource->GetString(kNameOffTheMap, name);
    area->mName = name;
    area->FUN_0056e126(U2DPoint<S32>((S32)kNoTile, (S32)kNoTile));
    mAreas.push_back(area);
    area = new EESMArea;
    gResource->GetString(kNameAnywhere, name);
    area->mName = name;
    area->FUN_0056e126(U2DPoint<S32>(-1, -1));
    mAreas.push_back(area);

    mPending.clear();
    mStartEffects.clear();
    mShowsIDs = false;
    mUnknown237 = false;
    mUnknown238 = false;
    mUnknown234 = true;
}

EEScenarioManager::~EEScenarioManager()
{
    for (U32 i = 0; i < mPreloads.size(); i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPreloads[i].mPlayer);
        player->GetUpgrade(mPreloads[i].mUnitClass)->FUN_00628285(player);
        mPreloads[i];
    }
    DeleteAll(mTriggers);
    DeleteAll(mConditions);
    DeleteAll(mEffects);
    DeleteAll(mObjects);
    DeleteAll(mAreas);
    mPending.clear();
    DeleteAll(mStartEffects);
}

void EEScenarioManager::FUN_0059fdf2(const EESMDialogMessage &message)
{
    mDialog.push_back(message);
}

void EEScenarioManager::FUN_0059fe04(const EESMEffect *effect)
{
    if (!mUnknown234) {
        EESMEffect *copy = new EESMEffect;
        copy->FUN_005ac31b(effect);
        mStartEffects.push_back(copy);
    }
}

void EEScenarioManager::FUN_0059fe52(U32 effect, U32 due, bool isCinematic)
{
    EESMPendingEffect pending;

    pending.mIsDone = false;
    pending.mEffect = effect;
    pending.mDue = due;
    pending.mIsCinematic = isCinematic;
    mPending.push_back(pending);
    std::sort(mPending.begin(), mPending.end(), EESMPendingOrder());
}

FSPersistent *EEScenarioManager::CreateDefault() const
{
    return new EEScenarioManager;
}

void EEScenarioManager::FUN_005a0fbd(U32 place)
{
    mPending.erase(mPending.begin() + place);
}

void EEScenarioManager::FUN_005a18d0()
{
    float length = mElapsed - mCinematicStart;

    if (!EEWorld::DAT_00918300.mUnknownba0 || mUnknown238)
        return;
    gSoundManager->SetLatency(100);
    for (U32 i = 0; i < mPending.size(); i++) {
        if (!mPending[i].mIsCinematic) {
            mPending[i].mDue += (U32)length + kAfterCinematic;
            mPending[i];
            FUN_00573183(mPending[i].mEffect);
        } else if (!mPending[i].mIsDone) {
            FUN_00573183(mPending[i].mEffect);
            mPending[i].mIsDone = true;
        }
    }
    std::sort(mPending.begin(), mPending.end(), EESMPendingOrder());
    for (U32 j = 0; j < mTriggers.size(); j++) {
        if (!FUN_0057ed54(j)->mUnknown5b && FUN_0057ed54(j)->mHoldSeconds > 0) {
            U32 since = FUN_0057ed54(j)->mTrueSince;
            FUN_0057ed54(j)->mTrueSince = since + (U32)length + kAfterCinematic;
        }
    }
    gUserInterfaceThread->FUN_00661d82();
    if (mDialog.size() > 0) {
        for (S32 k = mDialog.size() - 1; k >= 0; k--) {
            if (mDialog[k].mIsCinematic == true)
                mDialog.erase(mDialog.begin() + k);
        }
    }
    for (U32 l = 0; l < EEWorld::DAT_00918300.mPlayerCount; l++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(l);
        if (player != NULL)
            player->FUN_00554932((U32)length);
    }
    mCinematicStart = 0.0f;
    gGraphicsThread->FUN_004ffdf2(3000);
    mUnknown238 = true;
    EEWorld::DAT_00918300.mCamera.FUN_0051cc0a();
    EEWorld::DAT_00918300.mCamera.FUN_0051ee45();
    EEWorld::DAT_00918300.mCamera.FUN_0051ee2e();
    EEWorld::DAT_00918300.mCamera.mUnknownec = 0.0f;
    EEWorld::DAT_00918300.mCamera.FUN_0051ee01(mCameraMode);
    EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(mCameraZoom);
    EEWorld::DAT_00918300.mCamera.FUN_0051e988(mCamera.mOffset, true);
    EEWorld::DAT_00918300.mCamera.FUN_0051ec85(mCamera.mPlace, true, false);
    EEWorld::DAT_00918300.mCamera.FUN_0051ea3e(mCamera.mTurn, true);
    EEWorld::DAT_00918300.mCamera.FUN_0051eaf7(mCamera.mOrientation, true);
    EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
    EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
    SPEND16(mPending);
}

void EEScenarioManager::FUN_005a1c33()
{
    EEWorld::DAT_00918300.mUnknownba0 = false;
    EEWorld::DAT_00918300.SetGameSpeed(EEWorld::DAT_00918300.mUnknownb70);
    gUIManager->mUnknown12c->FUN_0064fc01(0);
    gUIManager->mUnknown12c->mUnknown5de = false;
    gMouse->mPointer = 0;
    gMouse->mPosition = GE2DPoint((float)(DAT_009197a4->GetWidth() / 2), (float)(DAT_009197a4->GetHeight() / 2));
    gMouse->FUN_00510dad();
    gGraphicsThread->FUN_004ffda7(0);
    gSoundManager->StopAllOneShotSounds();
}

void EEScenarioManager::FUN_005a1cda()
{
    if (EEWorld::DAT_00918300.mUnknownba0)
        return;
    gSoundManager->SetLatency(300);
    mCinematicStart = mElapsed;
    EEWorld::DAT_00918300.mUnknownb70 = EEWorld::DAT_00918300.GetGameSpeed();
    EEWorld::DAT_00918300.mUnknownba0 = true;
    gUserInterfaceThread->FUN_00661db4(gUIManager->mUnknown12c);
    gSoundManager->StopAllOneShotSounds();
    EEWorld::DAT_00918300.mCamera.FUN_0051d46c(EEWorld::DAT_00918300.mCamera.GetProgress(), mCamera.mOffset);
    EEWorld::DAT_00918300.mCamera.FUN_0051d56a(EEWorld::DAT_00918300.mCamera.GetProgress(), mCamera.mPlace);
    EEWorld::DAT_00918300.mCamera.FUN_0051d4ca(EEWorld::DAT_00918300.mCamera.GetProgress(), mCamera.mTurn);
    EEWorld::DAT_00918300.mCamera.FUN_0051d528(EEWorld::DAT_00918300.mCamera.GetProgress(), mCamera.mOrientation);
    mCameraMode = EEWorld::DAT_00918300.mCamera.GetMode();
    mCameraZoom = EEWorld::DAT_00918300.mCamera.GetZoom();
    EEWorld::DAT_00918300.mCamera.FUN_0051cc0a();
    EEWorld::DAT_00918300.mCamera.FUN_0051ee45();
    EEWorld::DAT_00918300.mCamera.FUN_0051ee2e();
    gUIManager->mUnknown12c->FUN_0064fc01(kMainGameCinematic);
    gUIManager->mUnknown12c->mUnknown5de = true;
    gMouse->mPointer = kPointerCinematic;
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEWorld::DAT_00918300.GetPlayer(i)->FUN_0055c618();
        EEWorld::DAT_00918300.GetPlayer(i)->mPredictedSelection->FUN_005f92ff(
            EEWorld::DAT_00918300.GetPlayer(i)->mSelection);
    }
    gUserInterfaceThread->FUN_00661d82();
    if (mDialog.size() > 0) {
        for (S32 j = mDialog.size() - 1; j >= 0; j--) {
            if (!mDialog.begin()[j].mIsCinematic)
                mDialog.erase(mDialog.begin() + j);
        }
    }
    gGraphicsThread->FUN_004ffdd9(3000);
}

void EEScenarioManager::FUN_005a1ed2()
{
    bool isPlaying = false;
    float speed = EEWorld::DAT_00918300.mGameSpeed;
    float step = gPhysicsThread->mUnknown8c * 1000.0f;
    S32 i;
    S32 count;

    if (mDialog.size() > 0 && !mUnknown237)
        FUN_005a45ca();
    for (i = 0; i < (S32)EEWorld::DAT_00918300.mPlayerCount; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        if (player != NULL && player->Slot74() && !EEWorld::DAT_00918300.GetPlayer(i)->mUnknown467)
            isPlaying = true;
    }
    if (EEWorld::DAT_00918300.mUnknownba0)
        step /= speed;
    mElapsed += step;
    mSinceTest += step;
    if (isPlaying) {
        if (mUnknown235 && mSinceTest >= DAT_008306e0)
            FUN_005a4f23();
        if (mSinceTest >= DAT_008306dc) {
            count = mTriggers.size();
            for (i = 0; i < count; i++)
                FUN_0057ed54(i)->FUN_005b93b0(mElapsed);
            for (i = 0; i < (S32)mPending.size(); i++) {
                if (mPending[i].mDue <= mElapsed) {
                    EESMEffect *effect = FUN_005a9cdb(i);
                    if (effect != NULL && !mPending[i].mIsDone
                        && (!EEWorld::DAT_00918300.mUnknownba0 || mPending[i].mIsCinematic)) {
                        mPending[i].mIsDone = true;
                        effect->FUN_005ad29b(mPending[i].mIsCinematic);
                    }
                }
            }
            for (i = mPending.size() - 1; i >= 0; i--) {
                if (mPending[i].mIsDone) {
                    mEffects[mPending[i].mEffect];
                    FUN_005a0fbd(i);
                }
            }
            mSinceTest = 0.0f;
            mChat.Clear();
        }
    }
    if (mUnknown238 && EERenderObject::DAT_008a7f74 == 1.0f) {
        mUnknown238 = false;
        FUN_005a1c33();
    }
    SPEND4(mPending);
}

// writes the texts of the scenario, for somebody to translate them (FUN_005a3899 reads them)
S32 EEScenarioManager::FUN_005a21c8(FSFileSpec &file)
{
    UWideString text;
    S32 result = mMedia.FUN_005b5580(file);
    U32 i;

    if (result == keseOK) {
        for (i = 0; i < mEffects.size() && result == keseOK; i++) {
            EESMEffect *effect = mEffects[i];
            if (effect != NULL) {
                text = "";
                if (effect->mKind == kEffectText) {
                    switch (effect->mTextAction) {
                    case 1:
                        text = effect->mObjective;
                        break;
                    case 2:
                    case 3:
                        text = effect->mText;
                        break;
                    }
                } else if (effect->mKind == kEffectObject && effect->mObjectAction == kNamesObject)
                    text = effect->mUnknown8c;
                if (text.GetLength() > 0) {
                    const char *name = effect->mName;
                    U32 id = effect->mID;
                    if (fprintf(file, "{%d_Effect:%s}\n", id, name) < 0
                        || fprintf(file, "%s\n\n", (const char *)text) < 0)
                        result = 9;
                }
            }
        }
        for (i = 0; i < mConditions.size() && result == keseOK; i++) {
            EESMCondition *condition = mConditions[i];
            if (condition != NULL) {
                text = "";
                if (condition->mKind == kConditionChat)
                    text = condition->mChat;
                if (text.GetLength() > 0) {
                    const char *name = condition->mName;
                    U32 id = condition->mID;
                    if (fprintf(file, "{%d_Condition:%s}\n", id, name) < 0
                        || fprintf(file, "%s\n\n", (const char *)text) < 0)
                        result = 9;
                }
            }
        }
        for (i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
            if (player != NULL && fprintf(file, "{%d_Player Name:%s}\n", i, (const char *)player->mName) < 0)
                result = 9;
        }
    }
    SPEND4(mEffects);
    return result;
}

S32 EEScenarioManager::FUN_005a23f6(U32 which, std::vector<U32> *players, bool onlyOne)
{
    U32 count = EEWorld::DAT_00918300.mPlayerCount;
    S32 player = -1;
    std::vector<U32> found;
    U32 i;

    switch (which) {
    case 0:
        player = 0;
        found.push_back(0);
        break;
    case 1:
    case 3:
        for (i = 1; i < count; i++) {
            if (EEWorld::DAT_00918300.GetPlayer(i)->mHumanPlayer != NULL)
                found.push_back(i);
        }
        if (found.size() != 0 && which == 1) {
            FUN_00440311(found.begin(), found.end());
            player = found[0];
            if (onlyOne) {
                found.clear();
                found.push_back(player);
            }
        }
        break;
    case 2:
    case 4:
        for (i = 1; i < count; i++) {
            if (EEWorld::DAT_00918300.GetPlayer(i)->mComputerPlayer != NULL)
                found.push_back(i);
        }
        if (found.size() != 0 && which == 2) {
            FUN_00440311(found.begin(), found.end());
            player = found[0];
            if (onlyOne) {
                found.clear();
                found.push_back(player);
            }
        }
        break;
    case 5:
        for (i = 0; i < count; i++)
            found.push_back(i);
        player = gPhysicsThread->FUN_005531c2(0, count - 1);
        if (onlyOne) {
            found.clear();
            found.push_back(player);
        }
        break;
    case 6:
        for (i = 1; i < count; i++)
            found.push_back(i);
        player = gPhysicsThread->FUN_005531c2(1, count - 1);
        if (onlyOne) {
            found.clear();
            found.push_back(player);
        }
        break;
    default:
        player = which - 6;
        if (player < (S32)count)
            found.push_back(player);
        else
            player = -1;
        break;
    }
    if (players != NULL)
        *players = found;
    return player;
}

void EEScenarioManager::FUN_005a2659()
{
    mSinceTest = DAT_008306dc;
    U32 count = mStartEffects.size();
    for (U32 i = 0; i < count; i++) {
        EESMEffect *effect = mStartEffects[i];
        if (effect != NULL)
            effect->FUN_005ad29b(false);
    }
    mUnknown234 = false;
}

void EEScenarioManager::FUN_005a26ac()
{
    std::vector<U32> players;
    U32 i;

    if (mPreloads.size() > 0) {
        for (i = 0; i < mPreloads.size(); i++) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(mPreloads[i].mPlayer);
            EEUnitClassUpgrade *upgrade = player->GetUpgrade(mPreloads[i].mUnitClass);
            upgrade->FUN_00628285(player);
            FUN_00496648("Scenario:: Unloading Media for %S for player %d", upgrade->GetUnitClass()->FUN_004973e0(), mPreloads[i].mPlayer);
        }
    }
    mPreloads.clear();

    for (i = 0; i < mTriggers.size(); i++) {
        EESMTrigger *trigger = mTriggers[i];
        for (U32 j = 0; j < trigger->mEffects.size(); j++) {
            EESMEffect *effect = mEffects[trigger->FUN_005b962d(j)->mEffect];
            if (effect->mKind == kEffectObject && effect->mObjectAction == 0) {
                EESMObject *object = mObjects[effect->mObject];
                if (!object->GetUnknown80()) {
                    FUN_005a23f6(object->GetPlayers(), &players, false);
                    if (players.size() == 1) {
                        U32 number = players[0];
                        U32 unitClass = object->GetDbObject();
                        if (unitClass != 0 && EEUnitClass::DAT_009418a0[unitClass] != NULL) {
                            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
                            player->mUpgrades[unitClass]->FUN_00627d0f(player, 0x7f);
                            EESMPreload preload;
                            preload.mPlayer = number;
                            preload.mUnitClass = unitClass;
                            mPreloads.push_back(preload);
                        }
                    }
                }
            }
        }
    }
    SPEND4(players), SPEND4(players), players.size(), players.size();
}

void EEScenarioManager::FUN_005a2964(U32 trigger, U32 other)
{
    U32 i;
    U32 count;

    count = mConditions.size();
    for (i = 0; i < count; i++)
        mConditions[i]->FUN_005ab08a(trigger, other);
    count = mEffects.size();
    for (i = 0; i < count; i++)
        mEffects[i]->FUN_005aed8b(trigger, other);
    count = mStartEffects.size();
    for (i = 0; i < count; i++)
        mStartEffects[i]->FUN_005aed8b(trigger, other);
}

void EEScenarioManager::FUN_005a2a1b(std::map<U32, U32> &places)
{
    U32 i;
    U32 count;

    count = mConditions.size();
    for (i = 0; i < count; i++)
        mConditions[i]->FUN_005ab0d2(places);
    count = mEffects.size();
    for (i = 0; i < count; i++)
        mEffects[i]->FUN_005aee85(places);
    count = mStartEffects.size();
    for (i = 0; i < count; i++)
        mStartEffects[i]->FUN_005aee85(places);
}

void EEScenarioManager::FUN_005a2ac8(U32 condition, U32 other)
{
    U32 i;
    U32 count;

    count = mTriggers.size();
    for (i = 0; i < count; i++)
        mTriggers[i]->FUN_005b98c8(condition, other);
}

void EEScenarioManager::FUN_005a2b0d(std::map<U32, U32> &places)
{
    U32 i;
    U32 count;

    count = mTriggers.size();
    for (i = 0; i < count; i++)
        mTriggers[i]->FUN_005b9940(places);
}

void EEScenarioManager::FUN_005a2b4e(U32 effect, U32 other)
{
    U32 i;
    U32 count;

    count = mTriggers.size();
    for (i = 0; i < count; i++)
        mTriggers[i]->FUN_005b9904(effect, other);
    count = mPending.size();
    for (i = 0; i < count; i++) {
        if (mPending[i].mEffect == effect) {
            if (other == -1) {
                mPending.erase(mPending.begin() + i);
                i--;
            } else {
                mPending[i].mEffect = other;
            }
        }
    }
}

void EEScenarioManager::FUN_005a2c1f(std::map<U32, U32> &places)
{
    U32 i;
    U32 count;

    count = mTriggers.size();
    for (i = 0; i < count; i++)
        mTriggers[i]->FUN_005b9977(places);
    count = mPending.size();
    for (i = 0; i < count; i++)
        FUN_005a9d1b(mPending[i].mEffect, places);
}

void EEScenarioManager::FUN_005a2c9e(U32 object, U32 other)
{
    U32 i;
    U32 count;

    count = mConditions.size();
    for (i = 0; i < count; i++)
        mConditions[i]->FUN_005ab054(object, other);
    count = mEffects.size();
    for (i = 0; i < count; i++)
        mEffects[i]->FUN_005aec46(object, other);
    count = mObjects.size();
    for (i = 0; i < count; i++)
        mObjects[i]->FUN_005b7d9f(object, other);
    count = mStartEffects.size();
    for (i = 0; i < count; i++)
        mStartEffects[i]->FUN_005aec46(object, other);
}

void EEScenarioManager::FUN_005a2d8d(std::map<U32, U32> &places)
{
    U32 i;
    U32 count;

    count = mConditions.size();
    for (i = 0; i < count; i++)
        mConditions[i]->FUN_005ab0c0(places);
    count = mEffects.size();
    for (i = 0; i < count; i++)
        mEffects[i]->FUN_005aee0e(places);
    count = mObjects.size();
    for (i = 0; i < count; i++)
        mObjects[i]->FUN_005b7e0e(places);
    count = mStartEffects.size();
    for (i = 0; i < count; i++)
        mStartEffects[i]->FUN_005aee0e(places);
}

void EEScenarioManager::FUN_005a2e70(U32 area, U32 other)
{
    U32 i;
    U32 count;

    count = mEffects.size();
    for (i = 0; i < count; i++)
        mEffects[i]->FUN_005aeb75(area, other);
    count = mObjects.size();
    for (i = 0; i < count; i++)
        mObjects[i]->FUN_005b7d69(area, other);
    count = mStartEffects.size();
    for (i = 0; i < count; i++)
        mStartEffects[i]->FUN_005aeb75(area, other);
}

void EEScenarioManager::FUN_005a2f27(std::map<U32, U32> &places)
{
    U32 i;
    U32 count;

    count = mEffects.size();
    for (i = 0; i < count; i++)
        mEffects[i]->FUN_005aedca(places);
    count = mObjects.size();
    for (i = 0; i < count; i++)
        mObjects[i]->FUN_005b7dfc(places);
    count = mStartEffects.size();
    for (i = 0; i < count; i++)
        mStartEffects[i]->FUN_005aedca(places);
}

void EEScenarioManager::FUN_005a2fd4(U32 unit, U32 other)
{
    U32 i;
    U32 count;

    count = mObjects.size();
    for (i = 0; i < count; i++)
        mObjects[i]->FUN_005b7e32(unit, other);
}

EESMCondition *EEScenarioManager::FUN_005a3019(U32 id)
{
    EESMCondition *result = NULL;

    for (U32 i = 0, count = mConditions.size(); i < count; i++) {
        if (GetCondition(i)->mID == id) {
            result = GetCondition(i);
            break;
        }
    }
    return result;
}

EESMEffect *EEScenarioManager::FUN_005a3055(U32 id)
{
    EESMEffect *result = NULL;

    for (U32 i = 0, count = mEffects.size(); i < count; i++) {
        if (GetEffect(i)->mID == id) {
            result = GetEffect(i);
            break;
        }
    }
    return result;
}

U32 EEScenarioManager::FUN_005a3094(const EESMObject *object)
{
    for (U32 i = 0, count = mObjects.size(); i < count; i++) {
        if (mObjects[i] == object)
            return i;
    }
    return -1;
}

S32 EEScenarioManager::Load(U32 major, U32 minor, FSFile *file)
{
    std::vector<U32> unknown1;
    std::vector<U32> unknown2;
    S32 result;
    U32 count;
    U32 i;
    EESMTrigger *trigger;
    EESMCondition *condition;
    EESMEffect *effect;
    EESMObject *object;
    EESMArea *area;
    U32 place = 0;
    U32 due = 0;
    bool isCinematic = false;

    FUN_0059f9a8();
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        trigger = new EESMTrigger;
        result = trigger->Load(major, minor, file);
        if (result != keseOK) {
            delete trigger;
            goto failed;
        }
        mTriggers.push_back(trigger);
    }
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        condition = new EESMCondition;
        result = condition->Load(major, minor, file);
        if (result != keseOK) {
            delete condition;
            goto failed;
        }
        if (condition->mKind != 1 || condition->mObject != 0)
            mConditions.push_back(condition);
    }
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        effect = new EESMEffect;
        result = effect->Load(major, minor, file);
        if (result != keseOK) {
            delete effect;
            goto failed;
        }
        mEffects.push_back(effect);
    }
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        object = new EESMObject;
        result = object->Load(major, minor, file);
        if (result != keseOK) {
            delete object;
            goto failed;
        }
        mObjects.push_back(object);
    }
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        area = new EESMArea;
        result = area->Load(major, minor, file);
        if (result != keseOK) {
            delete area;
            goto failed;
        }
        mAreas.push_back(area);
    }
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        place = 0;
        due = 0;
        isCinematic = false;
        result = file->Read(place);
        if (result != keseOK)
            return result;
        result = file->Read(due);
        if (result != keseOK)
            return result;
        result = file->Read(isCinematic);
        if (result != keseOK)
            return result;
        EESMPendingEffect pending;
        pending.mEffect = place;
        pending.mDue = due;
        pending.mIsCinematic = isCinematic;
        pending.mIsDone = false;
        mPending.push_back(pending);
    }
    result = file->Read(count);
    if (result != keseOK)
        return result;
    for (i = 0; i < count; i++) {
        effect = new EESMEffect;
        result = effect->Load(major, minor, file);
        if (result != keseOK) {
            delete effect;
            goto failed;
        }
        if (!FUN_0053db96())
            mStartEffects.push_back(effect);
        else
            delete effect;
    }
    result = file->Read(mLastTriggerID);
failed:
    if (result == keseOK)
        result = file->Read(mLastConditionID);
    if (result == keseOK)
        result = file->Read(mLastEffectID);
    if (result == keseOK)
        result = file->Read(mLastObjectID);
    if (result == keseOK)
        result = file->Read(mLastAreaID);
    if (result == keseOK)
        result = file->Read(mElapsed);
    if (result == keseOK)
        result = file->Read(mSinceTest);
    if (result == keseOK)
        result = mMedia.FUN_005b56ca(major, minor, file);
    if (result == keseOK)
        result = file->Read(mUnknown235);
    if (result == keseOK)
        result = file->Read(mUnknown208);
    if (result == keseOK)
        result = file->Read(mUnknown20c);
    if (result == keseOK)
        result = file->Read(mShowsIDs);
    if (result == keseOK)
        result = LoadAll(major, minor, file, mDialog);
    if (result == keseOK)
        result = mUnknownac.Load(*file);
    if (result == keseOK)
        result = mChat.Load(*file);
    return result;
}

// Sets the texts that were read
S32 EEScenarioManager::FUN_005a4845(std::vector<UString> &names, U32 version, std::vector<UWideString> &texts)
{
    UWideString name;
    U32 id;
    S32 result = keseOK;

    for (U32 i = 0; i < names.size() && result == keseOK; i++) {
        result = mMedia.FUN_005b5650(names[i], version, texts[i]);
        if (result != keseOK) {
            result = FUN_005a446f(names[i], version, id, name);
            if (result == keseOK) {
                EESMEffect *effect = FUN_005a3055(id);
                if (effect != NULL) {
                    effect->mName = name;
                    if (effect->mKind == kEffectText) {
                        switch (effect->mTextAction) {
                        case 1:
                            effect->mObjective = texts[i];
                            break;
                        case 2:
                        case 3:
                            effect->mText = texts[i];
                            break;
                        default:
                            result = 9;
                            break;
                        }
                    } else if (effect->mKind == kEffectObject) {
                        if (effect->mObjectAction == kNamesObject)
                            effect->mUnknown8c = UWideString(texts[i]);
                        else
                            result = 9;
                    }
                } else
                    result = 9;
            } else {
                result = FUN_005a43eb(names[i], version, id, name);
                if (result == keseOK) {
                    EESMCondition *condition = FUN_005a3019(id);
                    if (condition != NULL && condition->mKind == kConditionChat) {
                        condition->mName = name;
                        condition->mChat = texts[i];
                    } else
                        result = 9;
                } else {
                    result = FUN_005a4546(names[i], version, id, name);
                    if (result == keseOK && id > 0 && id < EEWorld::DAT_00918300.mPlayerCount) {
                        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(id);
                        if (player != NULL)
                            player->mName = name;
                        else
                            result = 9;
                    }
                }
            }
        }
    }
    SPEND4(names);
    return result;
}

S32 EEScenarioManager::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    S32 error;
    U32 count;
    U32 place;

    count = mTriggers.size();
    error = file->Write(count);
    if (error == keseOK) {
        for (U32 i = 0; i < count; i++) {
            error = GetTrigger(i)->Save(major, minor, file);
            if (error != keseOK)
                break;
        }
    }

    count = mConditions.size() - 1;
    error = file->Write(count);
    if (error == keseOK) {
        for (U32 i = 1; i < count + 1; i++) {
            error = GetCondition(i)->Save(major, minor, file);
            if (error != keseOK)
                break;
        }
    }

    count = mEffects.size() - 1;
    error = file->Write(count);
    if (error == keseOK) {
        for (U32 i = 1; i < count + 1; i++) {
            error = GetEffect(i)->Save(major, minor, file);
            if (error != keseOK)
                break;
        }
    }

    count = mObjects.size() - 1;
    error = file->Write(count);
    if (error == keseOK) {
        for (U32 i = 1; i < count + 1; i++) {
            error = GetScenarioObject(i)->Save(major, minor, file);
            if (error != keseOK)
                break;
        }
    }

    count = mAreas.size() - 2;
    error = file->Write(count);
    if (error == keseOK) {
        for (U32 i = 2; i < count + 2; i++) {
            error = GetArea(i)->Save(major, minor, file);
            if (error != keseOK)
                break;
        }
    }

    count = mPending.size();
    if (error == keseOK)
        error = file->Write(count);
    if (error == keseOK) {
        for (U32 i = 0; i < count; i++) {
            error = file->Write(mPending[i].mEffect);
            if (error == keseOK)
                error = file->Write(mPending[i].mDue);
            if (error == keseOK)
                error = file->Write(mPending[i].mIsCinematic);
            if (error != keseOK)
                break;
        }
    }

    count = mStartEffects.size();
    result = file->Write(count);
    if (result != keseOK)
        goto done;
    for (place = 0; place < count; place++) {
        result = GetStartEffect(place)->Save(major, minor, file);
        if (result != keseOK)
            goto done;
    }
    result = file->Write(mLastTriggerID);
    if (result == keseOK)
        result = file->Write(mLastConditionID);
    if (result == keseOK)
        result = file->Write(mLastEffectID);
    if (result == keseOK)
        result = file->Write(mLastObjectID);
    if (result == keseOK)
        result = file->Write(mLastAreaID);
    if (result == keseOK)
        result = file->Write(mElapsed);
    if (result == keseOK)
        result = file->Write(mSinceTest);
    if (result == keseOK)
        result = mMedia.FUN_005b571e(major, minor, file);
    if (result == keseOK && minor >= 20) {
        result = file->Write(mUnknown235);
        if (result == keseOK)
            result = file->Write(mUnknown208);
        if (result == keseOK)
            result = file->Write(mUnknown20c);
    }
    if (result == keseOK)
        result = file->Write(mShowsIDs);
    if (result == keseOK)
        result = SaveAll(major, minor, file, mDialog);
    if (result == keseOK)
        result = mUnknownac.Save(*file);
    if (result == keseOK)
        result = mChat.Save(*file);
done:
    return result;
}

// without the end of a line at its end
#define CUT_LINE(text)                                                          \
    if ((text).GetLength() > 0 && (text)[(int)(text).GetLength() - 1] == '\n') {     \
        if ((text).GetLength() > 1)                                             \
            (text) = (text).GetIndexedSubstring(0, (text).GetLength() - 2);     \
        else                                                                    \
            (text) = "";                                                        \
    }

// Reads the texts that FUN_005a21c8 wrote, each after its name in brackets. mUnknown154 says
// what doesn't fit, if it is checked.
S32 EEScenarioManager::FUN_005a3899(FSFileSpec &file, U32 version, bool isChecked)
{
    char line[512];
    EESMMediaStrings media;                     // nothing uses it
    std::vector<UString> parts;
    UWideString text;
    std::vector<UString> names;
    std::vector<UWideString> texts;
    UString read;
    UString brackets("{}");
    bool hasName = false;
    S32 result = keseOK;

    while (!feof((FILE *)file) && result == keseOK) {
        const char *got = fgets(line, sizeof(line), file);
        if (got != NULL) {
            read = got;
            read.Tokenize(brackets, parts);
            if (parts.size() == 2) {            // the name, and the end of the line
                if (hasName == true) {
                    CUT_LINE(text);
                    CUT_LINE(text);
                    texts.push_back(text);
                    result = texts.size() != names.size() ? 9 : keseOK;
                }
                names.push_back(parts[0]);
                text = "";
                hasName = true;
            } else if (parts.size() <= 2) {
                if (hasName == true)
                    text += got;
            }
        } else {
            if (hasName == true) {
                CUT_LINE(text);
                CUT_LINE(text);
                texts.push_back(text);
            }
            result = texts.size() != names.size() ? 9 : keseOK;
        }
    }
    if (result == keseOK) {
        if (isChecked == true)
            result = FUN_005a506b(names, version, texts);
        if (result == keseOK)
            result = FUN_005a4845(names, version, texts);
    }
    return result;
}

void EEScenarioManager::FUN_005a437b(EESMEffect *effect, bool isDone)
{
    for (U32 i = 0; i < mPending.size(); i++) {
        if (FUN_00573183(mPending[i].mEffect) == effect && mPending[i].mIsDone != isDone) {
            mPending[i].mIsDone = isDone;
            break;
        }
    }
}

// These three take a label apart: a condition's, an effect's and a player's number and name
S32 EEScenarioManager::FUN_005a43eb(const UString &label, U32 version, U32 &id, UWideString &name)
{
    UWideString number;
    S32 result;

    U32 at = label.Find("_Condition:");
    if (at > 0 && at < label.GetLength()) {
        number.CopyString((const char *)label, at);
        id = atoi(number);
        if (at + 1 < label.GetLength())
            name = (const char *)_mbsninc((const unsigned char *)(const char *)label, at + 11);
        result = keseOK;
    } else
        result = 9;
    return result;
}

S32 EEScenarioManager::FUN_005a446f(const UString &label, U32 version, U32 &id, UWideString &name)
{
    UWideString number;
    S32 result;

    if (version <= 0) {
        U32 at = label.Find("_");
        if (at > 0 && at < label.GetLength()) {
            number.CopyString((const char *)label, at);
            id = atoi(number);
            if (at + 1 < label.GetLength())
                name = (const char *)_mbsninc((const unsigned char *)(const char *)label, at + 1);
            result = keseOK;
        } else
            result = 9;
    } else {
        U32 at = label.Find("_Effect:");
        if (at > 0 && at < label.GetLength()) {
            number.CopyString((const char *)label, at);
            id = atoi(number);
            if (at + 1 < label.GetLength())
                name = (const char *)_mbsninc((const unsigned char *)(const char *)label, at + 8);
            result = keseOK;
        } else
            result = 9;
    }
    return result;
}

S32 EEScenarioManager::FUN_005a4546(const UString &label, U32 version, U32 &id, UWideString &name)
{
    UWideString number;
    S32 result;

    U32 at = label.Find("_Player Name:");
    if (at > 0 && at < label.GetLength()) {
        number.CopyString((const char *)label, at);
        id = atoi(number);
        if (at + 1 < label.GetLength())
            name = (const char *)_mbsninc((const unsigned char *)(const char *)label, at + 13);
        result = keseOK;
    } else
        result = 9;
    return result;
}

void EEScenarioManager::FUN_005a45ca()
{
    U32 at = 0;
    S32 i = -1;

    mUnknown237 = false;
    if (DAT_0091984c == NULL || DAT_0091984c->GetIsGamePaused())
        return;
    if (mDialog.size() > 0) {
        if (EEWorld::DAT_00918300.mUnknownba0) {
            // in a cinematic only what belongs to it
            for (; at < mDialog.size(); at++) {
                if (mDialog[at].mIsCinematic) {
                    i = at;
                    break;
                }
            }
        } else {
            i = at;
        }
    }
    if (i != -1) {
        if (mDialog[i].mSound.GetLength() > 0)
            gSoundManager->StopAllOneShotSounds();
        gUserInterfaceThread->FUN_00661b69(mDialog[i]);
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mDialog[i].mUnit);
        if (unit != NULL && mDialog[i].mCameraTime >= 0) {
            EEWorld::DAT_00918300.mCamera.FUN_0051ee2e();
            EEWorld::DAT_00918300.mCamera.FUN_0051ee45();
            GE3DPoint none(-10000.0f, 0.0f, 0.0f);
            EEWorld::DAT_00918300.mCamera.FUN_0051ee01(kCameraUsual);
            float yaw = mDialog[i].mCameraTime == 0 ? 3.1415927f : 0.0f;
            EEWorld::DAT_00918300.mCamera.FUN_0051ddd7(unit, none, true, (float)mDialog[i].mCameraTime,
                                                       mDialog[i].mCameraTime == 0 ? unit : NULL, none, false,
                                                       0.1f, yaw, 0.0f);
        }
        mDialog.erase(mDialog.begin() + i);
        mUnknown237 = true;
        return;
    }
    gUserInterfaceThread->FUN_00661d82();
    gSoundManager->StopAllOneShotSounds();
}

void EEScenarioManager::FUN_005a4f23()
{
    GE3DPoint place = EEWorld::DAT_00918300.mUnknown5c.GetStart();
    if (place.GetX() == mUnknown208 && place.GetY() == mUnknown20c) {
        mUnknown235 = false;
        return;
    }

    float speed = DAT_009193a8;
    float step = (EEWorld::DAT_00918300.mCamera.GetZoom() + 0.5f) * speed;
    float x = place.GetX() - mUnknown208;
    float xSize = MAGNITUDE(x);
    float y = place.GetY() - mUnknown20c;
    float ySize = MAGNITUDE(y);
    float stepX = xSize * step / (ySize + xSize);
    float stepY = ySize * step / (ySize + xSize);
    if (stepX > MAGNITUDE(x))
        stepX = MAGNITUDE(x);
    if (place.GetX() > mUnknown208)
        stepX = -stepX;
    if (stepY > MAGNITUDE(y))
        stepY = MAGNITUDE(y);
    if (place.GetY() > mUnknown20c)
        stepY = -stepY;
    place.SetX(place.GetX() + stepX);
    place.SetY(place.GetY() + stepY);
    EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, false, true);
}

// Looks whether the texts that were read are this scenario's: mUnknown154 gets what is wrong
S32 EEScenarioManager::FUN_005a506b(std::vector<UString> &names, U32 version, std::vector<UWideString> &texts)
{
    UWideString format;
    UWideString line;
    UWideString name;
    U32 id;

    mUnknown154.clear();
    for (U32 i = 0; i < names.size(); i++) {
        if (mMedia.FUN_005b5772(names[i], version) == keseOK)
            continue;
        if (FUN_005a446f(names[i], version, id, name) == keseOK) {
            EESMEffect *effect = FUN_005a3055(id);
            if (effect != NULL) {
                if ((effect->mKind == kEffectText
                     && (effect->mTextAction == 1 || effect->mTextAction == 2 || effect->mTextAction == 3))
                    || (effect->mKind == kEffectObject && effect->mObjectAction == kNamesObject)) {
                    if (name != effect->mName) {
                        gResource->GetString(kTextEffectRenamed, format);
                        sprintf(line, format, (const char *)names[i], (const char *)effect->mName);
                        mUnknown154.push_back(line);
                    }
                } else {
                    gResource->GetString(kTextEffectWithoutText, format);
                    sprintf(line, format, (const char *)names[i]);
                    mUnknown154.push_back(line);
                }
            } else {
                gResource->GetString(kTextNoEffect, format);
                sprintf(line, format, id, (const char *)names[i]);
                mUnknown154.push_back(line);
            }
        } else if (FUN_005a43eb(names[i], version, id, name) == keseOK) {
            EESMCondition *condition = FUN_005a3019(id);
            if (condition != NULL) {
                if (condition->mKind == kConditionChat) {
                    if (name != condition->mName) {
                        gResource->GetString(kTextConditionRenamed, format);
                        sprintf(line, format, (const char *)names[i], (const char *)condition->mName);
                        mUnknown154.push_back(line);
                    }
                } else {
                    gResource->GetString(kTextConditionWithoutText, format);
                    sprintf(line, format, (const char *)names[i]);
                    mUnknown154.push_back(line);
                }
            } else {
                gResource->GetString(kTextNoCondition, format);
                sprintf(line, format, id, (const char *)names[i]);
                mUnknown154.push_back(line);
            }
        } else if (FUN_005a4546(names[i], version, id, name) == keseOK) {
            if (id == 0 || id >= EEWorld::DAT_00918300.mPlayerCount) {
                gResource->GetString(kTextNoPlayer, format);
                sprintf(line, format, id);
                mUnknown154.push_back(line);
            }
        } else {
            gResource->GetString(kTextNoLabel, format);
            sprintf(line, format, (const char *)names[i]);
            mUnknown154.push_back(line);
        }
    }
    SPEND4(names);
    return mUnknown154.size() > 0 ? 9 : keseOK;
}
