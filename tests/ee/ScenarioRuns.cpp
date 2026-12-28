// A scenario as it runs: its ticks, cinematics, dialogue and the texts for translators.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EECameraControl.h"
#include "../../src/ee/EEGraphics.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EEScenarioManager.h"
#include "../../src/ee/EESMArea.h"
#include "../../src/ee/EESMCondition.h"
#include "../../src/ee/EESMEffect.h"
#include "../../src/ee/EESMObject.h"
#include "../../src/ee/EESMTrigger.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUserInterface.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/NESynchronousCommunications.h"
#include "../../src/lle/SEMixer.h"
#include "../../src/lle/SESoundManager.h"
#undef protected
#undef private

const S32 kMost = 5;

static Made<EEScenarioManager> sScenario;
static Made<EESMEffect> sEffects[kMost];
static Made<EESMTrigger> sTriggers[kMost];
static Made<EESMCondition> sConditions[kMost];
static Made<EEUIManager> sInterfaceManager;
static U32 sMainGame[0x1000 / 4];
static Made<EEUserInterface> sInterface;
static Made<EEGraphics> sGraphics;
static Made<EEMouse> sMouse;
static Made<SESoundManager> sSounds;
static Made<SEMixer> sMixer;
static Made<GEWindow> sWindow;
static Made<NESynchronousCommunications> sGame;
static Virtuals sWorldTable, sPlayerTable;

static S32 Latency(U32 milliseconds)
{
    sTest->Put(milliseconds);
    return 0;
}

static void SetPointers()
{
    sSounds->mMixer = sMixer;
    sMixer->mSetLatency = Latency;
    gUIManager = sInterfaceManager;
    gUIManager->mUnknown12c = (EEUIFMainGame *)sMainGame;
    gUserInterfaceThread = sInterface;
    gGraphicsThread = sGraphics;
    gMouse = sMouse;
    gSoundManager = sSounds;
    DAT_009197a4 = sWindow;
    DAT_0091984c = sGame;
}

static const char *const sCamera[][2] = {
    { "EECameraControl::FUN_0051cc0a", ":v" },    { "EECameraControl::FUN_0051ee45", ":v" },
    { "EECameraControl::FUN_0051ee2e", ":v" },    { "EECameraControl::FUN_0051ee01", "i:v" },
    { "EECameraControl::FUN_0051f2f3", "f:v" },   { "EECameraControl::FUN_0051e988", "lb:v" },
    { "EECameraControl::FUN_0051ec85", "lbb:v" }, { "EECameraControl::FUN_0051ea3e", "mb:v" },
    { "EECameraControl::FUN_0051eaf7", "mb:v" },  { "EECameraControl::FUN_0051ee1d", ":v" },
    { "EECameraControl::FUN_0051ee75", "f:v" },   { "EECameraControl::FUN_0051d46c", "fL:v" },
    { "EECameraControl::FUN_0051d56a", "fL:v" },  { "EECameraControl::FUN_0051d4ca", "fp:v" },
    { "EECameraControl::FUN_0051d528", "fp:v" },  { "EECameraControl::FUN_0051ddd7", "ufffbfufffbfff:v" },
};

static EEUnit *__fastcall UnitOf(RTSWorld *, int, U32 id)
{
    return id >= 1 && id <= kThings ? (EEUnit *)(EEComplexUnit *)sThings[id - 1] : NULL;
}

static void __fastcall Shows(EEUserInterface *, int, const EESMDialogMessage &message)
{
    sTest->Put("shows");
    sTest->Put((const char *)message.mText);
    sTest->Put(message.mUnit);
}

static void WatchAll(Test &t)
{
    sTest = &t;
    for (U32 i = 0; i < sizeof(sCamera) / sizeof(sCamera[0]); i++)
        Watch(t, sCamera[i][0], sCamera[i][1]);
    Replace(*(U32 *)0x00823a60, Watch("silence", ":r"));    // the imported SESoundManager::StopAllOneShotSounds
    Watch(t, "EEUserInterface::FUN_00661d82", ":v");
    Watch(t, "EEUserInterface::FUN_00661db4", "p:v");
    Replace(t, "EEUserInterface::FUN_00661b69", (void *)Shows);
    Watch(t, "EEGraphics::FUN_004ffdf2", "i:v");
    Watch(t, "EEGraphics::FUN_004ffda7", "i:v");
    Watch(t, "EEGraphics::FUN_004ffdd9", "i:v");
    Watch(t, "RTSMouse::FUN_00510dad", ":v");
    Watch(t, "EEPlayer::FUN_00554932", "i:v");
    Watch(t, "EEPlayer::FUN_0055c618", ":v");
    Watch(t, "EESelectedGroup::FUN_005f92ff", "p:v");
    Watch(t, "EEUIFMainGame::FUN_0064fc01", "i:v");
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitOf);
    sWorldTable.Copy("EEWorld::vftable", 30);
    sWorldTable.Set(0x2c / 4, Watch("speed", ":v"));
    sPlayerTable.Copy("EEPlayer::vftable", 50);
    sPlayerTable.Set(0x74 / 4, Watch("is a person", ":b"));
}

static void MakeText(Test &t, UWideString &text)
{
    char characters[8];
    t.RandomText(characters, 3, "ab");
    new (&text) UWideString(characters);
}

static void MakeRun(Test &t)
{
    S32 i;

    MakeWorld(t);
    SetPointers();
    sWorldTable.Give(&EEWorld::DAT_00918300);
    EEScenarioManager *manager = sScenario;
    memset(manager, 0, sizeof(EEScenarioManager));
    EEWorld::DAT_00918300.mScenarioManager = manager;
    EEWorld::DAT_00918300.mUnknownba0 = RandomBool(t);
    EEWorld::DAT_00918300.mGameSpeed = t.RandomFloat(0.5f, 3.0f);
    EEWorld::DAT_00918300.mUnknownb70 = t.RandomFloat(0.5f, 3.0f);
    EECameraControl &camera = EEWorld::DAT_00918300.mCamera;
    camera.mProgress = t.RandomFloat(0.0f, 1.0f);
    camera.mZoom = t.RandomFloat(0.0f, 1.0f);
    camera.mMode = t.Random(0, 3);
    for (i = 0; i < 3; i++)
        sPlayerTable.Give((EEPlayer *)sPlayers[i]);
    for (i = 0; i < kMost; i++) {
        sTriggers[i].Clear();
        sTriggers[i]->mUnknown5b = RandomBool(t);
        sTriggers[i]->mHoldSeconds = t.Random(0, 2);
        sTriggers[i]->mTrueSince = t.Random(0, 9000);
        sEffects[i].Clear();
        sEffects[i]->mID = i;
        manager->mEffects.push_back(sEffects[i]);
    }
    for (i = t.Random(0, kMost); i > 0; i--)
        manager->mTriggers.push_back(sTriggers[i - 1]);
    for (i = t.Random(0, 6); i > 0; i--) {
        EESMPendingEffect pending;
        memset(&pending, 0, sizeof(pending));
        pending.mEffect = t.Random(0, kMost - 1);
        pending.mDue = i * 700 + t.Random(0, 1500) * 2;     // never two at the same time: the order of those is open
        pending.mIsCinematic = RandomBool(t);
        pending.mIsDone = RandomBool(t);
        manager->mPending.push_back(pending);
    }
    for (i = t.Random(0, 4); i > 0; i--) {
        EESMDialogMessage message;
        MakeText(t, message.mText);
        MakeText(t, message.mSound);
        message.mUnit = t.Random(0, kThings + 1);
        message.mCameraTime = t.Random(-1, 3);
        message.mUnknown30 = 0;
        message.mUnknown34 = i;
        message.mIsCinematic = RandomBool(t);
        manager->mDialog.push_back(message);
    }
    new (&manager->mChat) UWideString("chat");
    for (i = 0; i < 3; i++) {
        ((float *)&manager->mCamera.mOffset)[i] = t.RandomFloat(-9.0f, 9.0f);
        ((float *)&manager->mCamera.mPlace)[i] = t.RandomFloat(-9.0f, 9.0f);
    }
    manager->mElapsed = (float)t.Random(0, 9000);
    manager->mCinematicStart = manager->mElapsed - t.Random(0, 3000);
    manager->mSinceTest = t.RandomFloat(0.0f, 600.0f);
    manager->mCameraMode = t.Random(0, 3);
    manager->mCameraZoom = t.RandomFloat(0.0f, 1.0f);
    manager->mUnknown235 = RandomBool(t);
    manager->mUnknown237 = RandomBool(t);
    manager->mUnknown238 = RandomBool(t);
    sGame->mIsGamePaused = t.OneIn(5);
}

static void PutRun(Test &t)
{
    EEScenarioManager *manager = sScenario;
    U32 i;

    t.Put((U32)manager->mPending.size());
    for (i = 0; i < manager->mPending.size(); i++) {
        t.Put(manager->mPending[i].mEffect);
        t.Put(manager->mPending[i].mDue);
        t.Put(manager->mPending[i].mIsCinematic);
        t.Put(manager->mPending[i].mIsDone);
    }
    t.Put((U32)manager->mDialog.size());
    for (i = 0; i < manager->mDialog.size(); i++) {
        t.Put((const char *)manager->mDialog[i].mText);
        t.Put(manager->mDialog[i].mUnit);
        t.Put(manager->mDialog[i].mUnknown34);
    }
    for (i = 0; i < kMost; i++)
        t.Put(sTriggers[i]->mTrueSince);
    t.Put((const char *)manager->mChat);
    t.Put(manager->mElapsed);
    t.Put(manager->mSinceTest);
    t.Put(manager->mCinematicStart);
    t.Put(manager->mCameraMode);
    t.Put(manager->mCameraZoom);
    t.Put(&manager->mCamera.mOffset, sizeof(GE3DPoint));
    t.Put(&manager->mCamera.mPlace, sizeof(GE3DPoint));
    t.Put(manager->mUnknown235);
    t.Put(manager->mUnknown237);
    t.Put(manager->mUnknown238);
    t.Put(EEWorld::DAT_00918300.mUnknownba0);
    t.Put(EEWorld::DAT_00918300.mUnknownb70);
    t.Put(EEWorld::DAT_00918300.mGameSpeed);
    t.Put(EEWorld::DAT_00918300.mCamera.mUnknownec);
    t.Put(gUIManager->mUnknown12c->mUnknown5de);
    t.Put(gMouse->mPointer);
    t.Put(&gMouse->mPosition, sizeof(GE2DPoint));
}

DIFFTEST(CinematicSkipped, "EEScenarioManager::FUN_005a18d0")
{
    void (EEScenarioManager::*skip)();
    t.Function(skip);
    WatchAll(t);
    while (t.Case(5000)) {
        MakeRun(t);
        EEWorld::DAT_00918300.mUnknownba0 = !t.OneIn(10);
        sScenario->mUnknown238 = t.OneIn(10);
        (sScenario->*skip)();
        PutRun(t);
    }
}

DIFFTEST(CinematicEnds, "EEScenarioManager::FUN_005a1c33")
{
    void (EEScenarioManager::*end)();
    t.Function(end);
    WatchAll(t);
    while (t.Case(500)) {
        MakeRun(t);
        sWindow->mWidth = t.Random(0, 3000);
        sWindow->mHeight = t.Random(0, 3000);
        (sScenario->*end)();
        PutRun(t);
    }
}

DIFFTEST(CinematicStarts, "EEScenarioManager::FUN_005a1cda")
{
    void (EEScenarioManager::*start)();
    t.Function(start);
    WatchAll(t);
    while (t.Case(5000)) {
        static Made<EESelectedGroup> group;
        MakeRun(t);
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(10);
        for (S32 i = 0; i < 3; i++)
            sPlayers[i]->mPredictedSelection = group;
        (sScenario->*start)();
        PutRun(t);
    }
}

static void __fastcall DoesEffect(EESMEffect *effect, int, bool isCinematic)
{
    sTest->Put("effect");
    sTest->Put(effect->mID);
    sTest->Put(isCinematic);
}

DIFFTEST(ScenarioTick, "EEScenarioManager::FUN_005a1ed2")
{
    void (EEScenarioManager::*tick)();
    float *fade;
    t.Function(tick);
    t.Find("EERenderObject::DAT_008a7f74", fade);
    WatchAll(t);
    Watch(t, "EEScenarioManager::FUN_005a45ca", ":v");
    Watch(t, "EEScenarioManager::FUN_005a4f23", ":v");
    Watch(t, "EEScenarioManager::FUN_005a1c33", ":v");
    Watch(t, "EESMTrigger::FUN_005b93b0", "f:v");
    Replace(t, "EESMEffect::FUN_005ad29b", (void *)DoesEffect);
    while (t.Case(5000)) {
        MakeRun(t);
        sPhysics->mUnknown8c = t.RandomFloat(0.0f, 0.2f);
        *fade = t.OneIn(2) ? 1.0f : 0.5f;
        for (S32 i = 0; i < 3; i++)
            sPlayers[i]->mUnknown467 = RandomBool(t);
        if (t.OneIn(4))
            EEWorld::DAT_00918300.mPlayers[t.Random(0, 2)] = NULL;
        (sScenario->*tick)();
        PutRun(t);
    }
}

DIFFTEST(NextLine, "EEScenarioManager::FUN_005a45ca")
{
    void (EEScenarioManager::*next)();
    t.Function(next);
    WatchAll(t);
    while (t.Case(5000)) {
        MakeRun(t);
        if (t.OneIn(20))
            DAT_0091984c = NULL;
        (sScenario->*next)();
        PutRun(t);
    }
}

DIFFTEST(TestModeScrolls, "EEScenarioManager::FUN_005a4f23")
{
    void (EEScenarioManager::*scroll)();
    t.Function(scroll);
    WatchAll(t);
    while (t.Case(5000)) {
        MakeRun(t);
        float reach = t.OneIn(2) ? 90.0f : 0.5f;
        float x = t.RandomFloat(0.0f, 100.0f);
        float y = t.RandomFloat(0.0f, 100.0f);
        DAT_00918ea8.mValues.mSideScrollSpeed = t.RandomFloat(0.1f, 5.0f);
        EEWorld::DAT_00918300.mUnknown5c.SetStart(GE3DPoint(x, y, 1.0f));
        sScenario->mUnknown208 = t.OneIn(3) ? x : x + t.RandomFloat(-reach, reach);
        sScenario->mUnknown20c = t.OneIn(3) ? y : y + t.RandomFloat(-reach, reach);
        (sScenario->*scroll)();
        t.Put(sScenario->mUnknown235);
    }
}

// ---- the texts ----

static void MakeTexts(Test &t, std::vector<UString> &names, std::vector<UWideString> &texts)
{
    static const char *const sFixed[] = { "2_History", "3_Instructions", "0_Hints", "1_After Math" };
    static const char *const sKinds[] = { "Effect", "Condition", "Player Name", "" };
    EEScenarioManager *manager = sScenario;
    S32 i;

    MakeWorld(t);
    memset(manager, 0, sizeof(EEScenarioManager));
    new (&manager->mMedia) EESMMediaStrings;
    for (i = 0; i < 3; i++)
        MakeText(t, sPlayers[i]->mName);
    if (t.OneIn(8))
        EEWorld::DAT_00918300.mPlayers[1] = NULL;
    for (i = 0; i < kMost; i++) {
        EESMEffect *effect = sEffects[i];
        sEffects[i].Clear();
        new (effect) EESMEffect;
        MakeText(t, effect->mName);
        effect->mID = i + 1;
        effect->mKind = t.OneIn(2) ? 4 : t.Random(1, 2);
        effect->mTextAction = t.Random(0, 4);
        effect->mObjectAction = t.OneIn(2) ? 10 : t.Random(9, 11);
        manager->mEffects.push_back(effect);
        EESMCondition *condition = sConditions[i];
        sConditions[i].Clear();
        new (condition) EESMCondition;
        MakeText(t, condition->mName);
        condition->mID = i + 1;
        condition->mKind = t.OneIn(3) ? t.Random(0, 7) : 7;
        manager->mConditions.push_back(condition);
    }
    for (i = t.Random(0, 5); i > 0; i--) {
        char label[60];
        char text[10];
        t.RandomText(text, 3, "ab");
        if (t.OneIn(5))
            strcpy(label, sFixed[t.Random(0, 3)]);
        else
            wsprintfA(label, "%d_%s:%s", t.Random(0, kMost + 1), sKinds[t.OneIn(9) ? 3 : t.Random(0, 2)], text);
        names.push_back(UString(label));
        t.RandomText(text, 8, "cdefg");
        texts.push_back(UWideString(text));
    }
}

static long __stdcall FormatOf(U32 id, UWideString &text)
{
    // the ones that begin with a number
    text = id == 10028 || id == 10054 ? "none %d %s" : id == 10056 ? "player %d" : id == 10030 || id == 10055
        ? "renamed %s %s" : id == 10027 || id == 10029 || id == 10053 ? "wrong %s" : "";
    return 0;
}

DIFFTEST(ScenarioTexts, "EEScenarioManager::FUN_005a4845")
{
    S32 (EEScenarioManager::*set)(std::vector<UString> &, U32, std::vector<UWideString> &);
    t.Function(set);
    Replace(*(U32 *)0x0082319c, (void *)FormatOf);      // the imported UResourceFile::GetString
    while (t.Case(5000)) {
        std::vector<UString> names;
        std::vector<UWideString> texts;
        MakeTexts(t, names, texts);
        EEScenarioManager *manager = sScenario;
        t.Put((manager->*set)(names, t.OneIn(5) ? 0 : 1, texts));
        t.Put((const char *)manager->mMedia.mHints);
        t.Put((const char *)manager->mMedia.mHistory);
        t.Put((const char *)manager->mMedia.mInstructions);
        t.Put((const char *)manager->mMedia.mAfterMath);
        S32 i;
        for (i = 0; i < 3; i++)
            t.Put((const char *)sPlayers[i]->mName);
        for (i = 0; i < kMost; i++) {
            t.Put((const char *)sEffects[i]->mName);
            t.Put((const char *)sEffects[i]->mText);
            t.Put((const char *)sEffects[i]->mObjective);
            t.Put((const char *)sEffects[i]->mUnknown8c);
            t.Put((const char *)sConditions[i]->mName);
            t.Put((const char *)sConditions[i]->mChat);
        }
    }
}

DIFFTEST(ScenarioTextsFit, "EEScenarioManager::FUN_005a506b")
{
    S32 (EEScenarioManager::*check)(std::vector<UString> &, U32, std::vector<UWideString> &);
    t.Function(check);
    Replace(*(U32 *)0x0082319c, (void *)FormatOf);      // the imported UResourceFile::GetString
    while (t.Case(5000)) {
        std::vector<UString> names;
        std::vector<UWideString> texts;
        MakeTexts(t, names, texts);
        EEScenarioManager *manager = sScenario;
        if (t.OneIn(3))
            manager->mUnknown154.push_back(UWideString("old"));
        t.Put((manager->*check)(names, t.OneIn(5) ? 0 : 1, texts));
        for (U32 i = 0; i < manager->mUnknown154.size(); i++)
            t.Put((const char *)manager->mUnknown154[i]);
    }
}

// ---- its end ----

DIFFTEST(ScenarioEnds, "EEScenarioManager::~EEScenarioManager")
{
    void (EEScenarioManager::*destroy)();
    t.Function(destroy);
    sTest = &t;
    Watch(t, "EEUnitClassUpgrade::FUN_00628285", "p:v");
    Watch(t, "EESMTrigger::~EESMTrigger", ":v");
    Watch(t, "EESMCondition::~EESMCondition", ":v");
    Watch(t, "EESMEffect::~EESMEffect", ":v");
    Watch(t, "EESMArea::~EESMArea", ":v");
    static void *objectVirtuals[4] = { Watch("object goes", "i:v"), 0, 0, 0 };
    while (t.Case(1000)) {
        S32 i;
        MakeWorld(t);
        EEScenarioManager *manager = sScenario;
        memset(manager, 0, sizeof(EEScenarioManager));
        new (&manager->mUnknownac) UWideString;
        new (&manager->mChat) UWideString("chat");
        new (&manager->mMedia) EESMMediaStrings;
        for (i = 0; i < 3; i++)
            for (S32 j = 0; j < kThings; j++)
                sPlayers[i]->mUpgrades.push_back(sUpgrades[j]);
        for (i = t.Random(0, 3); i > 0; i--) {
            EESMPreload preload;
            preload.mPlayer = t.Random(0, 2);
            preload.mUnitClass = t.Random(0, kThings - 1);
            manager->mPreloads.push_back(preload);
        }
        for (i = t.Random(0, 3); i > 0; i--)
            manager->mTriggers.push_back((EESMTrigger *)operator new(sizeof(EESMTrigger)));
        for (i = t.Random(0, 3); i > 0; i--)
            manager->mConditions.push_back((EESMCondition *)operator new(sizeof(EESMCondition)));
        for (i = t.Random(0, 3); i > 0; i--)
            manager->mEffects.push_back((EESMEffect *)operator new(sizeof(EESMEffect)));
        for (i = t.Random(0, 3); i > 0; i--) {
            EESMObject *object = (EESMObject *)operator new(sizeof(EESMObject));
            *(void ***)object = objectVirtuals;
            manager->mObjects.push_back(object);
        }
        for (i = t.Random(0, 3); i > 0; i--)
            manager->mAreas.push_back((EESMArea *)operator new(sizeof(EESMArea)));
        for (i = t.Random(0, 3); i > 0; i--)
            manager->mStartEffects.push_back((EESMEffect *)operator new(sizeof(EESMEffect)));
        (manager->*destroy)();
    }
}
