// "Scenario Manager\EEScenarioManager.cpp" by the order of .text; the name is the class's.
#define U2DPOINT_INLINE     // its constructor is inline here
#include "EEScenarioManager.h"

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/UResourceFile.h"
#include "../lle/FSFile.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEWindow.h"
#include "Class_0052aa81.h"
#include "DeleteAll.h"
#include "EECameraControl.h"
#include "EEGraphics.h"
#ifdef PORT
#include "EEMessages.h"
#endif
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

// added to a name: that it is a copy, that the condition is an object's
const U32 kNameCopy = 13002;
const U32 kNameExists = 13003;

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

bool FUN_0053db96();                                                 // a setting of whoever loads the game

template <class T>
S32 LoadAll(U32 major, U32 minor, FSFile *file, std::vector<T> &things)
{
    U32 count;
    S32 result = file->Read(count);

    things.resize(count);
    for (typename std::vector<T>::iterator at = things.begin(); at != things.end() && result == keseOK; ++at)
        result = (*at).Load(major, minor, file);
    return result;
}

template <class T>
S32 SaveAll(U32 major, U32 minor, FSFile *file, const std::vector<T> &things)
{
    U32 count = things.size();
    S32 result = file->Write(count);

    for (typename std::vector<T>::const_iterator at = things.begin(); at != things.end() && result == keseOK; ++at)
        result = (*at).Save(major, minor, file);
    return result;
}

EESMDialogMessage::EESMDialogMessage()
{
    mCameraTime = -1;
    mUnknown30 = 0;
    mUnknown34 = 0;
    mUnit = 0;
    mIsCinematic = false;
}

EESMDialogMessage::EESMDialogMessage(const EESMDialogMessage &other)
{
    mText = other.mText;
    mUnknown30 = other.mUnknown30;
    mSound = other.mSound;
    mUnknown34 = other.mUnknown34;
    mUnit = other.mUnit;
    mCameraTime = other.mCameraTime;
    mIsCinematic = other.mIsCinematic;
}

void EESMDialogMessage::operator=(const EESMDialogMessage &other)
{
    mText = other.mText;
    mUnknown30 = other.mUnknown30;
    mSound = other.mSound;
    mUnknown34 = other.mUnknown34;
    mUnit = other.mUnit;
    mCameraTime = other.mCameraTime;
    mIsCinematic = other.mIsCinematic;
}

S32 EESMDialogMessage::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    if (major <= 0 && minor <= 199) {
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

S32 EESMDialogMessage::Save(U32 major, U32 minor, FSFile *file) const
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
#ifdef PORT
    ForgetLines(false);
    ForgetLines(true);
#endif
    mUnknown234 = true;
}

EEScenarioManager::~EEScenarioManager()
{
    SPEND(29, mPreloads.size());
    for (U32 i = 0; i < mPreloads.size(); ++i) {
        EEPlayer *thePlayer = EEWorld::DAT_00918300.GetPlayer(mPreloads[i].mPlayer);
        EEPlayer *player = thePlayer;
        player->GetUpgrade(mPreloads[i].mUnitClass)->FUN_00628285(player);
        SPEND(1, mPreloads[i]);
    }
    DeleteAll(mTriggers);
    DeleteAll(mConditions);
    DeleteAll(mEffects);
    DeleteAll(mObjects);
    DeleteAll(mAreas);
    mPending.clear();
    DeleteAll(mStartEffects);
}

#ifdef PORT
// In a network game each has only the lines for its own player
static bool IsShared()
{
    return IsFixed(kFixCinematicsEndByTicks) && DAT_0091984c != NULL && DAT_0091984c->GetIsMultiplayerSession();
}

EESMObject *EEScenarioManager::FindObject(U32 id)
{
    for (U32 i = 0; i < mObjects.size(); i++)
        if (mObjects[i]->mID == id)
            return mObjects[i];
    return NULL;
}

void EEScenarioManager::AddLine(U32 player, bool isCinematic)
{
    if (player < kMostPlayers)
        mLines[player][isCinematic]++;
}

void EEScenarioManager::HasHeard(EEPlayer *player)
{
    if (player == NULL || player->mPlayerNumber >= kMostPlayers)
        return;
    U32 *lines = mLines[player->mPlayerNumber];
    U32 first = EEWorld::DAT_00918300.mUnknownba0;              // a cinematic has only its own lines spoken
    if (lines[first] > 0)
        lines[first]--;
    else if (lines[1 - first] > 0)
        lines[1 - first]--;
}

void EEScenarioManager::ForgetLines(bool isCinematic)
{
    for (U32 i = 0; i < kMostPlayers; i++)
        mLines[i][isCinematic] = 0;
}

bool EEScenarioManager::HasLines() const
{
    if (!IsShared())
        return mUnknown237 || mDialog.size() > 0;
    for (U32 i = 0; i < EEWorld::DAT_00918300.mPlayerCount && i < kMostPlayers; i++) {
        EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
        if (player != NULL && player->Slot74() && !player->mUnknown467 && mLines[i][0] + mLines[i][1] > 0)
            return true;
    }
    return false;
}
#endif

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
    std::stable_sort(mPending.begin(), mPending.end(), EESMPendingOrder());
}

FSPersistent *EEScenarioManager::CreateDefault() const
{
    return new EEScenarioManager;
}

// by name
struct EESMNameOrder {
    bool operator()(const EESMArea *left, const EESMArea *right) const { return left->mName < right->mName; }
    bool operator()(const EESMCondition *left, const EESMCondition *right) const { return left->mName < right->mName; }
    bool operator()(const EESMEffect *left, const EESMEffect *right) const { return left->mName < right->mName; }
    bool operator()(const EESMObject *left, const EESMObject *right) const { return left->mName < right->mName; }
    bool operator()(const EESMTrigger *left, const EESMTrigger *right) const { return left->mName < right->mName; }
};

// where each has gone: from its place before to the one it has now
#define FIND_PLACES(places, before, now, first)                 \
    for (i = first; i < (now).size(); i++)                      \
        for (U32 j = 0; j < (before).size(); j++)               \
            if ((before)[j] == (now)[i]) {                      \
                (places).insert(std::pair<const U32, U32>(j, i));   \
                break;                                          \
            }

// the first condition of an object
#define FIND_OBJECTS_CONDITION(place)                           \
    for (place = 0; place < mConditions.size(); place++)        \
        if (mConditions[place]->mKind == kConditionObject)      \
            break

void EEScenarioManager::FUN_0059feb8()
{
    std::vector<EESMArea *> before(mAreas);
    std::map<U32, U32> places;
    U32 i;

    std::stable_sort(mAreas.begin() + 2, mAreas.end(), EESMNameOrder());
    FIND_PLACES(places, before, mAreas, 0);
    FUN_005a2f27(places);
}

void EEScenarioManager::FUN_0059ff9d()
{
    std::vector<EESMCondition *> before(mConditions);
    std::map<U32, U32> places;
    U32 i;
    SPEND(3, mConditions.size());

    FIND_OBJECTS_CONDITION(i);
    std::stable_sort(mConditions.begin() + 1, mConditions.end() - (mConditions.size() - i), EESMNameOrder());
    FIND_PLACES(places, before, mConditions, 0);
    FUN_005a2b0d(places);
}

void EEScenarioManager::FUN_005a00ed()
{
    std::vector<EESMEffect *> before(mEffects);
    S32 i;
    std::map<U32, U32> places;

    SPEND(2, mEffects.size());
    mPending.clear();
    std::stable_sort(mEffects.begin() + 1, mEffects.end(), EESMNameOrder());
    FIND_PLACES(places, before, mEffects, 1);
    FUN_005a2c1f(places);
}

void EEScenarioManager::FUN_005a0213()
{
    std::vector<EESMObject *> before(mObjects);
    std::vector<EESMCondition *> conditionsBefore(mConditions);
    std::map<U32, U32> places;
    U32 i;

    std::stable_sort(mObjects.begin() + 1, mObjects.end(), EESMNameOrder());
    FIND_OBJECTS_CONDITION(i);
    std::stable_sort(mConditions.begin() + i, mConditions.end(), EESMNameOrder());
    FIND_PLACES(places, before, mObjects, 1);
    FUN_005a2d8d(places);
    places.clear();
    FIND_PLACES(places, conditionsBefore, mConditions, 1);
    FUN_005a2b0d(places);
    SPEND(5, mConditions.size());
}

void EEScenarioManager::FUN_005a046b()
{
    std::vector<EESMTrigger *> before(mTriggers);
    std::map<U32, U32> places;
    U32 i;

    std::stable_sort(mTriggers.begin(), mTriggers.end(), EESMNameOrder());
    FIND_PLACES(places, before, mTriggers, 0);
    FUN_005a2a1b(places);
}

EESMArea *EEScenarioManager::FUN_005a0543()
{
    UWideString name;

    sprintf(name, "<Area%d>", mLastAreaID++);
    EESMArea *area = new EESMArea;
    area->mName = name;
    area->mID = mLastAreaID;
    mAreas.push_back(area);
    return area;
}

EESMCondition *EEScenarioManager::FUN_005a05c9()
{
    std::vector<EESMCondition *> before(mConditions);
    std::map<U32, U32> places;
    UWideString name;
    U32 i;

    FIND_OBJECTS_CONDITION(i);
    sprintf(name, "<Condition%d>", mLastConditionID++);
    EESMCondition *condition = new EESMCondition;
    condition->mName = name;
    condition->mID = mLastConditionID;
    mConditions.insert(mConditions.begin() + i, condition);
    FIND_PLACES(places, before, mConditions, 0);
    FUN_005a2b0d(places);
    SPEND(4, mConditions.size());
    return condition;
}

EESMEffect *EEScenarioManager::FUN_005a0793()
{
    UWideString name;

    sprintf(name, "<Effect%d>", mLastEffectID++);
    EESMEffect *effect = new EESMEffect;
    effect->mName = name;
    effect->mID = mLastEffectID;
    mEffects.push_back(effect);
    return effect;
}

EESMObject *EEScenarioManager::FUN_005a081f()
{
    UWideString name;
    UWideString exists;

    EESMObject *object = new EESMObject;
    object->mID = ++mLastObjectID;
    mObjects.push_back(object);
    if (mObjects.size() > 1) {
        EESMCondition *condition = new EESMCondition;
        mConditions.push_back(condition);
        mLastConditionID++;
        gResource->GetString(kNameExists, exists);
        sprintf(name, "<%d:%s %s>", mLastConditionID, (const char *)object->mName, (const char *)exists);
        condition->mName = name;
        condition->mID = mLastConditionID;
        condition->mKind = kConditionObject;
        condition->mObject = mObjects.size() - 1;
    }
    return object;
}

EESMTrigger *EEScenarioManager::FUN_005a095c()
{
    UWideString name;

    sprintf(name, "<Trigger%d>", mLastTriggerID++);
    EESMTrigger *trigger = new EESMTrigger;
    trigger->mName = name;
    trigger->mID = mLastTriggerID;
    mTriggers.push_back(trigger);
    return trigger;
}

void EEScenarioManager::FUN_005a09e2(U32 area)
{
    EESMArea *moved = mAreas[area];

    if (area > 1 && area != mAreas.size() - 1) {
        mAreas[area] = mAreas[area + 1];
        mAreas[area + 1] = moved;
        FUN_005a2e70(area, area + 1);
    }
}

void EEScenarioManager::FUN_005a0a3c(U32 condition)
{
    EESMCondition *moved = mConditions[condition];
    U32 i;

    FIND_OBJECTS_CONDITION(i);
    if (condition > 0 && condition < i && condition < mConditions.size() - 1) {
        mConditions[condition] = mConditions[condition + 1];
        mConditions[condition + 1] = moved;
        FUN_005a2ac8(condition, condition + 1);
    }
}

void EEScenarioManager::FUN_005a0ad5(U32 effect)
{
    EESMEffect *moved = mEffects[effect];

    if (effect > 0 && effect != mEffects.size() - 1) {
        mEffects[effect] = mEffects[effect + 1];
        mEffects[effect + 1] = moved;
        FUN_005a2b4e(effect, effect + 1);
    }
}

void EEScenarioManager::FUN_005a0b2e(U32 object)
{
    EESMObject *moved = mObjects[object];

    if (object > 0 && object != mObjects.size() - 1) {
        mObjects[object] = mObjects[object + 1];
        mObjects[object + 1] = moved;
        for (U32 i = 1; i < mConditions.size(); i++) {
            EESMCondition *condition = mConditions[i];
            if (condition->mKind == kConditionObject && condition->mObject == object) {
                mConditions[i] = mConditions[i + 1];
                mConditions[i + 1] = condition;
                FUN_005a2ac8(i, i + 1);
                break;
            }
        }
        FUN_005a2c9e(object, object + 1);
    }
}

void EEScenarioManager::FUN_005a0c5d(U32 trigger)
{
    EESMTrigger *moved = mTriggers[trigger];

    if (trigger != mTriggers.size() - 1) {
        mTriggers[trigger] = mTriggers[trigger + 1];
        mTriggers[trigger + 1] = moved;
        FUN_005a2964(trigger, trigger + 1);
    }
}

bool EEScenarioManager::FUN_005a0cb2(U32 area)
{
    if (area >= 2) {
        EESMArea *gone = FUN_0056dfb7(area);
        mAreas.erase(mAreas.begin() + area);
        delete gone;
        FUN_005a2e70(area, (U32)-1);
        return true;
    }
    return false;
}

bool EEScenarioManager::FUN_005a0d2b(U32 condition)
{
    bool result = false;

    if (condition != 0) {
        EESMCondition *gone = FUN_0056d186(condition);
        mConditions.erase(mConditions.begin() + condition);
        delete gone;
        FUN_005a2ac8(condition, (U32)-1);
        result = true;
    }
    return result;
}

bool EEScenarioManager::FUN_005a0da1(U32 effect)
{
    bool result = false;

    if (effect != 0) {
        EESMEffect *gone = FUN_00573183(effect);
        FUN_005a0f46(effect);
        mEffects.erase(mEffects.begin() + effect);
        delete gone;
        FUN_005a2b4e(effect, (U32)-1);
        result = true;
    }
    return result;
}

bool EEScenarioManager::FUN_005a0e1f(U32 object)
{
    bool result = true;

    if (object > 0) {
        EESMObject *gone = FUN_00579460(object);
        mObjects.erase(mObjects.begin() + object);
        delete gone;
        for (U32 i = 1; i < mConditions.size(); i++)
            if (mConditions[i]->mKind == kConditionObject && mConditions[i]->mObject == object) {
                FUN_005a0d2b(i);
                break;
            }
        FUN_005a2c9e(object, (U32)-1);
    } else {
        result = false;
    }
    return result;
}

bool EEScenarioManager::FUN_005a0ed9(U32 trigger)
{
    EESMTrigger *gone = FUN_0057ed54(trigger);

    mTriggers.erase(mTriggers.begin() + trigger);
    delete gone;
    FUN_005a2964(trigger, (U32)-1);
    return true;
}

void EEScenarioManager::FUN_005a0f46(U32 effect)
{
    for (U32 i = 0; i < mPending.size(); i++)
        if (mPending[i].mEffect == effect) {
            mPending.erase(mPending.begin() + i);
            i--;
        }
}

void EEScenarioManager::FUN_005a0fbd(U32 place)
{
    mPending.erase(mPending.begin() + place);
}

// a name without the brackets that the editor gives a new one
#define DROP_BRACKETS(name)                                     \
    if ((name).GetLength() > 2 && (name)[0] == '<') {           \
        name = (const char *)_mbsninc((const unsigned char *)(const char *)(name), 1); \
        if ((name)[(int)(name).GetLength() - 1] == '>')              \
            (name).CopyString(name, (name).GetLength() - 1);    \
    }

EESMArea *EEScenarioManager::FUN_005a0ff9(U32 area)
{
    UWideString name;
    UWideString old;

    old = mAreas[area]->mName;
    DROP_BRACKETS(old);
    UWideString isCopy;
    gResource->GetString(kNameCopy, isCopy);
    sprintf(name, "<%s_%s>", (const char *)old, (const char *)isCopy);
    EESMArea *copy = new EESMArea;
    copy->FUN_005a9ffe(mAreas[area]);
    copy->mName = name;
    copy->mID = ++mLastAreaID;
    mLastAreaID++;
    mAreas.push_back(copy);
    return copy;
}

EESMCondition *EEScenarioManager::FUN_005a1144(U32 condition)
{
    std::vector<EESMCondition *> before(mConditions);
    std::map<U32, U32> places;
    UWideString name;
    UWideString old;
    U32 place;
    U32 i;
    SPEND(9, mConditions.size());

    FIND_OBJECTS_CONDITION(place);
    old = mConditions[condition]->mName;
    DROP_BRACKETS(old);
    UWideString isCopy;
    gResource->GetString(kNameCopy, isCopy);
    sprintf(name, "<%s_%s>", (const char *)old, (const char *)isCopy);
    EESMCondition *copy = new EESMCondition;
    copy->FUN_005aa733(mConditions[condition]);
    copy->mName = name;
    copy->mID = ++mLastConditionID;
    mConditions.insert(mConditions.begin() + place, copy);
    FIND_PLACES(places, before, mConditions, 0);
    FUN_005a2b0d(places);
    return copy;
}

EESMEffect *EEScenarioManager::FUN_005a1393(U32 effect)
{
    UWideString name;
    UWideString old;

    old = mEffects[effect]->mName;
    old = mEffects[effect]->mName;
    DROP_BRACKETS(old);
    UWideString isCopy;
    gResource->GetString(kNameCopy, isCopy);
    sprintf(name, "<%s_%s>", (const char *)old, (const char *)isCopy);
    EESMEffect *copy = new EESMEffect;
    copy->FUN_005ac31b(mEffects[effect]);
    copy->mName = name;
    copy->mID = ++mLastEffectID;
    mEffects.push_back(copy);
    return copy;
}

EESMObject *EEScenarioManager::FUN_005a1505(U32 object)
{
    UWideString name;
    UWideString old;
    UWideString inside;

    old = mObjects[object]->mName;
    old = mObjects[object]->mName;
    UWideString isCopy;
    gResource->GetString(kNameCopy, isCopy);
    if (old.GetLength() > 2 && old[0] == '<') {
        inside = (const char *)_mbsninc((const unsigned char *)(const char *)old, 1);
        if (inside[(int)inside.GetLength() - 1] == '>')
            old.CopyString(inside, inside.GetLength() - 1);
        sprintf(name, "<%s_%s>", (const char *)old, (const char *)isCopy);
    } else {
        sprintf(name, "%s_%s", (const char *)old, (const char *)isCopy);
    }
    EESMObject *copy = new EESMObject;
    copy->FUN_005b5bdc(mObjects[object]);
    copy->FUN_005b8f23(name);
    copy->mID = ++mLastObjectID;
    mObjects.push_back(copy);
    EESMCondition *condition = new EESMCondition;
    mConditions.push_back(condition);
    UWideString exists;
    gResource->GetString(kNameExists, exists);
    condition->mName = copy->mName + " " + exists;
    condition->mKind = kConditionObject;
    condition->mObject = mObjects.size() - 1;
    condition->mID = ++mLastConditionID;
    return copy;
}

EESMTrigger *EEScenarioManager::FUN_005a1764(U32 trigger)
{
    UWideString name;
    UWideString old;

    old = mTriggers[trigger]->mName;
    old = mTriggers[trigger]->mName;
    DROP_BRACKETS(old);
    UWideString isCopy;
    gResource->GetString(kNameCopy, isCopy);
    sprintf(name, "<%s_%s>", (const char *)old, (const char *)isCopy);
    EESMTrigger *copy = new EESMTrigger;
    copy->FUN_005b9261(mTriggers[trigger]);
    copy->mName = name;
    copy->mID = ++mLastTriggerID;
    mTriggers.push_back(copy);
    return copy;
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
            SPEND(1, mPending[i]);
            FUN_00573183(mPending[i].mEffect);
        } else if (!mPending[i].mIsDone) {
            FUN_00573183(mPending[i].mEffect);
            mPending[i].mIsDone = true;
        }
    }
    std::stable_sort(mPending.begin(), mPending.end(), EESMPendingOrder());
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
#ifdef PORT
    mFadeStart = mElapsed;
    ForgetLines(true);
#endif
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
}

void EEScenarioManager::FUN_005a1c33()
{
    EEWorld::DAT_00918300.mUnknownba0 = false;
    EEWorld::DAT_00918300.SetGameSpeed(EEWorld::DAT_00918300.mUnknownb70);
    gUIManager->mUnknown12c->FUN_0064fc01(0);
    gUIManager->mUnknown12c->mUnknown5de = false;
    gMouse->mPointer = 0;
    gMouse->mPosition = GE2DPoint((KEPT)(DAT_009197a4->GetWidth() / 2), (KEPT)(DAT_009197a4->GetHeight() / 2));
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
#ifdef PORT
    ForgetLines(false);
#endif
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
            if (!mDialog[j].mIsCinematic)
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
#ifdef PORT
    KEPT sinceTest = mSinceTest + step;
    mSinceTest = sinceTest;
#else
    mSinceTest += step;
#endif
    if (isPlaying) {
#ifdef PORT
        if (mUnknown235 && sinceTest >= DAT_008306e0)
#else
        if (mUnknown235 && mSinceTest >= DAT_008306e0)
#endif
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
                    SPEND(1, mEffects[mPending[i].mEffect]);
                    FUN_005a0fbd(i);
                }
            }
            mSinceTest = 0.0f;
            mChat.Clear();
        }
    }
#ifdef PORT
    // The picture is ready by this machine's own clock, and the game goes on with other rules from here
    if (mUnknown238 && (IsFixed(kFixCinematicsEndByTicks) ? mElapsed - mFadeStart >= 3000.0f : EERenderObject::DAT_008a7f74 == 1.0f)) {
#else
    if (mUnknown238 && EERenderObject::DAT_008a7f74 == 1.0f) {
#endif
        mUnknown238 = false;
        FUN_005a1c33();
    }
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
    SPEND(4, mEffects.size());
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
    SPEND(10, players.size());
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

// what the editor shows of an item: its name, perhaps after its ID
#define ADD_NAME(items, i)                                      \
    if (mShowsIDs)                                              \
        sprintf(id, "[%d]", (items)[i]->mID);                   \
    name = (const char *)(id + (const char *)(items)[i]->mName);    \
    names.push_back(name)

#define ADD_NAMES(items, first)                                 \
    UWideString name;                                           \
    UString id;                                                 \
    U32 count = (items).size();                                 \
    for (U32 i = first; i < count; i++) {                       \
        ADD_NAME(items, i);                                     \
    }

void EEScenarioManager::FUN_005a30c7(std::vector<UWideString> &names)
{
    ADD_NAMES(mAreas, 2);
}

void EEScenarioManager::FUN_005a3187(std::vector<UWideString> &names)
{
    ADD_NAMES(mAreas, 0);
}

void EEScenarioManager::FUN_005a3246(std::vector<UWideString> &names)
{
    UWideString name;
    UString id;
    U32 count = mConditions.size();

    for (U32 i = 0; i < count; i++) {
        if (mShowsIDs)
            sprintf(id, "[%d]", mConditions[i]->mID);
        if (mConditions[i]->mKind == kConditionObject) {
            UWideString open("<");
            mConditions[i]->mName = open + FUN_00579460(mConditions[i]->mObject)->mName + " Exists>";
        }
        name = (const char *)(id + (const char *)mConditions[i]->mName);
        names.push_back(name);
    }
}

void EEScenarioManager::FUN_005a3406(std::vector<UWideString> &names)
{
    UWideString name;
    UString id;
    U32 count = mConditions.size();

    for (U32 i = 1; i < count; i++) {
        if (mConditions[i]->mKind != kConditionObject) {
            ADD_NAME(mConditions, i);
        }
    }
}

void EEScenarioManager::FUN_005a34d6(std::vector<UWideString> &names)
{
    ADD_NAMES(mEffects, 1);
}

void EEScenarioManager::FUN_005a3599(std::vector<UWideString> &names)
{
    ADD_NAMES(mEffects, 0);
}

void EEScenarioManager::FUN_005a365b(std::vector<UWideString> &names)
{
    ADD_NAMES(mObjects, 1);
}

void EEScenarioManager::FUN_005a371b(std::vector<UWideString> &names)
{
    ADD_NAMES(mObjects, 0);
}

void EEScenarioManager::FUN_005a37da(std::vector<UWideString> &names)
{
    ADD_NAMES(mTriggers, 0);
}

void EEScenarioManager::FUN_005a3c25(U32 area)
{
    EESMArea *moved = mAreas[area];

    if (area > 2) {
        mAreas[area] = mAreas[area - 1];
        mAreas[area - 1] = moved;
        FUN_005a2e70(area, area - 1);
    }
}

void EEScenarioManager::FUN_005a3c59(U32 condition)
{
    EESMCondition *moved = mConditions[condition];

    if (condition > 1) {
        mConditions[condition] = mConditions[condition - 1];
        mConditions[condition - 1] = moved;
        FUN_005a2ac8(condition, condition - 1);
    }
}

void EEScenarioManager::FUN_005a3c8d(U32 effect)
{
    EESMEffect *moved = mEffects[effect];

    if (effect > 1) {
        mEffects[effect] = mEffects[effect - 1];
        mEffects[effect - 1] = moved;
        FUN_005a2b4e(effect, effect - 1);
    }
}

void EEScenarioManager::FUN_005a3cc1(U32 object)
{
    EESMObject *moved = mObjects[object];

    if (object > 1) {
        mObjects[object] = mObjects[object - 1];
        mObjects[object - 1] = moved;
        for (U32 i = 1; i < mConditions.size(); i++) {
            EESMCondition *condition = mConditions[i];
            if (condition->mKind == kConditionObject && condition->mObject == object) {
                mConditions[i] = mConditions[i - 1];
                mConditions[i - 1] = condition;
                FUN_005a2ac8(i, i - 1);
                break;
            }
        }
        FUN_005a2c9e(object, object - 1);
    }
}

void EEScenarioManager::FUN_005a3dc7(U32 trigger)
{
    EESMTrigger *moved = mTriggers[trigger];

    if (trigger != 0) {
        mTriggers[trigger] = mTriggers[trigger - 1];
        mTriggers[trigger - 1] = moved;
        FUN_005a2964(trigger, trigger - 1);
    }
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

#ifdef PORT
    if (mUnknown237 && IsShared())
        DAT_0091984c->ProcessGuaranteedLocalUserInput(new EEMEndDialog, kNESlotAll);
#endif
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
            EEWorld::DAT_00918300.mCamera.FUN_0051ddd7(unit, none, true, (KEPT)mDialog[i].mCameraTime,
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

    KEPT speed = DAT_00918ea8.mValues.mSideScrollSpeed;
    KEPT step = (EEWorld::DAT_00918300.mCamera.GetZoom() + 0.5f) * speed;
    KEPT x = place.GetX() - mUnknown208;
    KEPT xSize = MAGNITUDE(x);
    KEPT y = place.GetY() - mUnknown20c;
    KEPT ySize = MAGNITUDE(y);
    float stepX = xSize * step / (ySize + xSize);
    KEPT stepY = ySize * step / (ySize + xSize);
    if (stepX > MAGNITUDE((float)x))
        stepX = MAGNITUDE((float)x);
    if (place.GetX() > mUnknown208)
        stepX = -stepX;
    if (stepY > MAGNITUDE((float)y))
        stepY = MAGNITUDE((float)y);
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
    return mUnknown154.size() > 0 ? 9 : keseOK;
}
