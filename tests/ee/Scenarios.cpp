// Scenarios: what the scenario manager saves and loads, with every kind of thing in its lists.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"

#include "../../src/ee/EEScenarioManager.h"
#include "../../src/ee/EESMArea.h"
#include "../../src/ee/EESMCondition.h"
#include "../../src/ee/EESMEffect.h"
#include "../../src/ee/EESMObject.h"
#include "../../src/ee/EESMTrigger.h"
#include "../../src/lle/FSMemoryFile.h"

const S32 kMostOfAKind = 5;

static Made<EEScenarioManager> sManager, sLoaded;
static Made<EESMTrigger> sTriggers[kMostOfAKind];
static Made<EESMCondition> sConditions[kMostOfAKind];
static Made<EESMEffect> sEffects[kMostOfAKind];
static Made<EESMEffect> sStartEffects[kMostOfAKind];
static Made<EESMObject> sObjects[kMostOfAKind];
static Made<EESMArea> sAreas[kMostOfAKind];
static Made<EESMTConditionWrapper> sConditionWrappers[kMostOfAKind][kMostOfAKind];
static Made<EESMTEffectWrapper> sEffectWrappers[kMostOfAKind][kMostOfAKind];
static void *sTriggerVirtuals[0x10], *sConditionVirtuals[0x10], *sEffectVirtuals[0x10], *sObjectVirtuals[0x10],
    *sAreaVirtuals[0x10];

static void PutFile(Test &t, FSMemoryFile &file)
{
    S32 length = 0;
    file.GetPosition(length);
    t.Put(length);
    file.SetPosition(0, 0, false);
    for (S32 i = 0; i < length; i++) {
        unsigned char byte = 0;
        file.Read(byte);
        t.Put((S32)byte);
    }
}

// Small numbers everywhere: what's a flag, a kind and a place in a list
static void Fill(Test &t, void *thing, U32 size)
{
    for (U32 i = 0; i < size / 4; i++)
        ((U32 *)thing)[i] = t.Random(0, 20);
}

static void MakeText(Test &t, UWideString &text)
{
    char characters[20];
    t.RandomText(characters, 12, "abcdefgh");
    new (&text) UWideString(characters);
}

static void MakeNumbers(Test &t, std::vector<U32> &numbers)
{
    new (&numbers) std::vector<U32>;
    for (S32 i = t.Random(0, 4); i > 0; i--)
        numbers.push_back(t.Random());
}

static void MakeEffect(Test &t, EESMEffect *effect)
{
    Fill(t, effect, sizeof(EESMEffect));
    *(void ***)effect = sEffectVirtuals;
    MakeNumbers(t, effect->mObjects);
    MakeText(t, effect->mName);
    MakeText(t, effect->mUnknown28);
    MakeText(t, effect->mUnknown3c);
    MakeText(t, effect->mText);
    MakeText(t, effect->mUnknown64);
    MakeText(t, effect->mUnknown78);
    MakeText(t, effect->mUnknown8c);
    MakeText(t, effect->mSound);
    MakeText(t, effect->mObjective);
}

static void MakeThings(Test &t)
{
    S32 i;

    for (i = 0; i < kMostOfAKind; i++) {
        S32 k;
        EESMTrigger *trigger = sTriggers[i];
        Fill(t, trigger, sizeof(EESMTrigger));
        *(void ***)trigger = sTriggerVirtuals;
        MakeText(t, trigger->mName);
        MakeText(t, trigger->mUnknown18);
        new (&trigger->mConditions) std::vector<EESMTConditionWrapper *>;
        new (&trigger->mEffects) std::vector<EESMTEffectWrapper *>;
        // each says whether another follows it
        S32 count = t.Random(1, kMostOfAKind);
        for (k = 0; k < count; k++) {
            EESMTConditionWrapper *wrapper = sConditionWrappers[i][k];
            Fill(t, wrapper, sizeof(EESMTConditionWrapper));
            wrapper->mConnective = k < count - 1 ? t.Random(1, 2) : 0;
            trigger->mConditions.push_back(wrapper);
        }
        count = t.Random(1, kMostOfAKind);
        for (k = 0; k < count; k++) {
            EESMTEffectWrapper *wrapper = sEffectWrappers[i][k];
            Fill(t, wrapper, sizeof(EESMTEffectWrapper));
            wrapper->mConnective = k < count - 1 ? t.Random(1, 2) : 0;
            trigger->mEffects.push_back(wrapper);
        }

        EESMCondition *condition = sConditions[i];
        Fill(t, condition, sizeof(EESMCondition));
        *(void ***)condition = sConditionVirtuals;
        MakeText(t, condition->mName);
        MakeText(t, condition->mUnknown18);
        MakeText(t, condition->mChat);
        condition->mKind = t.Random(0, 7);
        condition->mObject = t.Random(0, 2);

        MakeEffect(t, sEffects[i]);
        MakeEffect(t, sStartEffects[i]);

        EESMObject *object = sObjects[i];
        Fill(t, object, sizeof(EESMObject));
        *(void ***)object = sObjectVirtuals;
        MakeText(t, object->mName);
        MakeNumbers(t, object->mUnits);

        EESMArea *area = sAreas[i];
        Fill(t, area, sizeof(EESMArea));
        *(void ***)area = sAreaVirtuals;
        MakeText(t, area->mName);
        MakeText(t, area->mUnknown18);
        new (&area->mUnknown44) std::vector<U2DPoint<S32> >;
    }
}

// A manager with what is always in its lists, and nothing else
static void Begin(EEScenarioManager *manager)
{
    memset(manager, 0, sizeof(EEScenarioManager));
    new (&manager->mUnknownac) UWideString;
    new (&manager->mChat) UWideString;
    new (&manager->mMedia) EESMMediaStrings;
    manager->mConditions.push_back(sConditions[0]);
    manager->mEffects.push_back(sEffects[0]);
    manager->mObjects.push_back(sObjects[0]);
    manager->mAreas.push_back(sAreas[0]);
    manager->mAreas.push_back(sAreas[1]);
}

static void __fastcall Empties(EEScenarioManager *) {}
static long __stdcall NoText(U32, UWideString &) { return 0; }

static void SaveAndLoad(Test &t)
{
    S32 (EEScenarioManager::*save)(U32, U32, FSFile *);
    S32 (EEScenarioManager::*load)(U32, U32, FSFile *);
    S32 i;

    t.Find("EEScenarioManager::Save", save);
    t.Find("EEScenarioManager::Load", load);
    Replace(t, "EEScenarioManager::FUN_0059f9a8", (void *)Empties);
    Replace(*(U32 *)0x0082319c, (void *)NoText);            // the imported UResourceFile::GetString
    sTriggerVirtuals[0x14 / 4] = t.Address("EESMTrigger::Save");
    sConditionVirtuals[0x14 / 4] = t.Address("EESMCondition::Save");
    sEffectVirtuals[0x1c / 4] = t.Address("EESMEffect::Save");
    sObjectVirtuals[0x1c / 4] = t.Address("EESMObject::Save");
    sAreaVirtuals[4 / 4] = t.Address("EESMArea::Save");
    while (t.Case(500)) {
        FSMemoryFile file, again;
        U32 major = t.OneIn(8) ? 1 : 0;
        U32 minor = t.OneIn(4) ? t.Random(0, 60) : t.Random(190, 220);
        EEScenarioManager *manager = sManager;

        MakeThings(t);
        Begin(manager);
        Begin(sLoaded);
        for (i = t.Random(0, kMostOfAKind); i > 0; i--)
            manager->mTriggers.push_back(sTriggers[i - 1]);
        for (i = t.Random(0, kMostOfAKind); i > 0; i--)
            manager->mConditions.push_back(sConditions[i - 1]);
        for (i = t.Random(0, kMostOfAKind); i > 0; i--)
            manager->mEffects.push_back(sEffects[i - 1]);
        for (i = t.Random(0, kMostOfAKind); i > 0; i--)
            manager->mObjects.push_back(sObjects[i - 1]);
        for (i = t.Random(0, kMostOfAKind); i > 0; i--)
            manager->mAreas.push_back(sAreas[i - 1]);
        for (i = t.Random(0, kMostOfAKind); i > 0; i--)
            manager->mStartEffects.push_back(sStartEffects[i - 1]);
        for (i = t.Random(0, 4); i > 0; i--) {
            EESMPendingEffect pending;
            pending.mEffect = t.Random();
            pending.mDue = t.Random();
            pending.mIsCinematic = t.OneIn(2);
            pending.mIsDone = false;
            manager->mPending.push_back(pending);
        }
        for (i = t.Random(0, 3); i > 0; i--) {
            EESMDialogMessage message;
            char text[20];
            t.RandomText(text, 12, "abcdefgh");
            message.mText = text;
            t.RandomText(text, 12, "abcdefgh");
            message.mSound = text;
            message.mUnknown30 = t.Random(0, 9);
            message.mUnknown34 = t.Random(0, 9);
            message.mUnit = t.Random();
            message.mCameraTime = t.Random(-1, 9);
            message.mIsCinematic = t.OneIn(2);
            manager->mDialog.push_back(message);
        }
        MakeText(t, manager->mChat);
        MakeText(t, manager->mUnknownac);
        MakeText(t, manager->mMedia.mHints);
        MakeText(t, manager->mMedia.mPicture);
        manager->mLastTriggerID = t.Random();
        manager->mLastConditionID = t.Random();
        manager->mLastEffectID = t.Random();
        manager->mLastObjectID = t.Random();
        manager->mLastAreaID = t.Random();
        manager->mElapsed = t.RandomFloat(0.0f, 9999.0f);
        manager->mSinceTest = t.RandomFloat(0.0f, 500.0f);
        manager->mUnknown208 = t.RandomFloat(-9.0f, 9.0f);
        manager->mUnknown20c = t.RandomFloat(-9.0f, 9.0f);
        manager->mUnknown235 = t.OneIn(2);
        manager->mShowsIDs = t.OneIn(2);

        t.Put((manager->*save)(major, minor, &file));
        PutFile(t, file);
        if (minor < 42)
            continue;           // these are written without what is always read
        file.SetPosition(0, 0, false);
        S32 result = (sLoaded->*load)(major, minor, &file);
        t.Put(result);
        if (result == keseOK) {
            t.Put((U32)sLoaded->mConditions.size());
            t.Put((U32)sLoaded->mStartEffects.size());
            t.Put((sLoaded->*save)(0, 210, &again));
            PutFile(t, again);
        }
    }
}

DIFFTEST(ScenarioSave, "EEScenarioManager::Save") { SaveAndLoad(t); }
DIFFTEST(ScenarioLoad, "EEScenarioManager::Load") { SaveAndLoad(t); }
