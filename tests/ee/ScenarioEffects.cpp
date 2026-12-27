// What a scenario's effects do, on a small world that is made up here. What they call only
// notes that it was called and with what; groups of units are the test's own.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEAIContinent.h"
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEAIRectangleArea.h"
#include "../../src/ee/EEAirTrafficControl.h"
#include "../../src/ee/EECPCombatManager.h"
#include "../../src/ee/EECPCombatStrategy.h"
#include "../../src/ee/EECPIntelligence.h"
#include "../../src/ee/EECalamityClass.h"
#include "../../src/ee/EECalamityManager.h"
#include "../../src/ee/EECameraControl.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EEGraphicEffect.h"
#include "../../src/ee/EEGraphics.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EEPPatrolGroup.h"
#include "../../src/ee/EEScenarioManager.h"
#include "../../src/ee/EESMArea.h"
#include "../../src/ee/EESMEffect.h"
#include "../../src/ee/EESMObject.h"
#include "../../src/ee/EESMTrigger.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EESoundObject.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EETown.h"
#include "../../src/ee/EEUGLoadGarrison.h"
#include "../../src/ee/EEUGLoadTransport.h"
#include "../../src/ee/EEUGPatrol.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/EEUserInterface.h"
#include "../../src/ee/EEWUnitsOffMapInfo.h"
#include "../../src/ee/UnitAIWords.h"
#include "../../src/ee/UnitClassRows.h"
#undef protected
#undef private

const S32 kObjects = 4;
const S32 kAreas = 4;

static Made<EEScenarioManager> sScenario;
static Made<EESMEffect> sEffect;
static Made<EESMObject> sObjects[kObjects];
static Made<EESMArea> sAreas[kAreas];
static Made<EESMTrigger> sTrigger;
static Made<EETechTree> sTrees[3];
static Made<EETechTreeNode> sTechs[4];
static Made<TechData_005bd8cf> sData[4];
static Made<EEUnitAction> sActions[kThings];
static Made<EEUIManager> sInterfaceManager;
static Made<EEUserInterface> sInterface;
static Made<EEGraphics> sGraphics;
static Virtuals sWorldTable, sPlayerTable, sClassTable, sTransportTable, sUnitTable, sNodeTable, sTreeTable;

static long __stdcall NoText(U32, UWideString &) { return 0; }
static void NoTexts() { Replace(*(U32 *)0x0082319c, (void *)NoText); }      // the imported UResourceFile::GetString

// a unit by its number: 1 is the first of the things
static EEUnit *__fastcall UnitOf(RTSWorld *, int, U32 id)
{
    return id >= 1 && id <= kThings ? (EEUnit *)(EEComplexUnit *)sThings[id - 1] : NULL;
}

static bool __fastcall FindsUnits(EESMObject *object, int, bool evenIfDead)
{
    sTest->Put("finds");
    sTest->Put(object->mID);
    sTest->Put(evenIfDead);
    return object->mUnits.size() > 0;
}

static S32 __fastcall PlayersOf(EEScenarioManager *, int, U32 which, std::vector<U32> *players, bool onlyOne)
{
    sTest->Put(which);
    sTest->Put(onlyOne);
    players->clear();
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        players->push_back(sTest->Random(0, 2));
    return 0;
}

static void __fastcall TilesOf(EESMArea *, int, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put("tiles");
    tiles.clear();
    for (S32 i = sTest->Random(1, 5); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(sTest->Random(0, kSize), sTest->Random(0, kSize)));
}

static EETechTreeNode *__fastcall NodeOf(EETechTree *, int, S32 id)
{
    sTest->Put(id);
    return sTechs[id & 3];
}

static void __fastcall AllTechnologies(EETechTree *, int, std::vector<S32> *ids)
{
    sTest->Put("technologies");
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        ids->push_back(sTest->Random(0, 9));
}

// in the place of the function with that name in a copy of the original's table
static void SetBy(Virtuals &table, const char *name, void *by)
{
    U32 address = (U32)Original(name);
    for (U32 i = 0; i < 0x100; i++) {
        if (table.mAll[i + 1] == address)
            table.mAll[i + 1] = (U32)by;
    }
}

static void Common(Test &t)
{
    sTest = &t;
    NoTexts();
    Replace(t, "EESMObject::FUN_005b5cae", (void *)FindsUnits);
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitOf);
    Replace(t, "EEScenarioManager::FUN_005a23f6", (void *)PlayersOf);
    Replace(t, "EESMArea::FUN_005aa1e1", (void *)TilesOf);
    Replace(t, "EETechTree::FUN_004019a1", (void *)NodeOf);
    sWorldTable.Copy("EEWorld::vftable", 30);
    sWorldTable.Set(0x2c / 4, Watch("speed", ":v"));
    sPlayerTable.Copy("EEPlayer::vftable", 60);
    sClassTable.Copy("EEUCBuilding::vftable", 70);
    sClassTable.Set(0x74 / 4, Watch("enters", "u:v"));
    sClassTable.Set(0x54 / 4, Watch("is a building", ":b"));
    sTransportTable.Copy("EEUCHelicopterTransport::vftable", 70);
    sTransportTable.Set(0x74 / 4, Watch("transport enters", "u:v"));
    sTransportTable.Set(0x54 / 4, Watch("is a building", ":b"));
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sNodeTable.Copy("EETechTreeNode::vftable", 8);
    sNodeTable.Set(4 / 4, Watch("can be researched", ":b"));
    sTreeTable.Copy("EETechTree::vftable", 20);
}

static void Make(Test &t)
{
    S32 i;

    sPhysics.Clear();
    MakeWorld(t);
    EEWorld::DAT_00918300.mGameSpeed = 1.0f;
    sPhysics->mRandom = URandom(t.Random(1, 100000));
    gUIManager = sInterfaceManager;
    gUserInterfaceThread = sInterface;
    gGraphicsThread = sGraphics;
    sWorldTable.Give(&EEWorld::DAT_00918300);
    memset((EEScenarioManager *)sScenario, 0, sizeof(EEScenarioManager));
    EEWorld::DAT_00918300.mScenarioManager = sScenario;
    for (i = 0; i < 4; i++) {
        sTechs[i].Clear();
        sData[i].Clear();
        sNodeTable.Give((EETechTreeNode *)sTechs[i]);
        sTechs[i]->mData = sData[i];
        sData[i]->mField_cc = t.Random(1, 3);
        sData[i]->mMakesObject = RandomBool(t);
        sData[i]->mObject = t.Random(0, 9);
        sData[i]->mKind = t.Random(0, 9);
    }
    for (i = 0; i < 3; i++) {
        sPlayerTable.Give((EEPlayer *)sPlayers[i]);
        sTrees[i].Clear();
        sTreeTable.Give((EETechTree *)sTrees[i]);
        sTrees[i]->mStartEpoch = t.Random(0, 5);
        sTrees[i]->mEndEpoch = t.Random(5, 13);
        sPlayers[i]->mTechTree = sTrees[i];
        for (S32 j = 0; j < 60; j++)
            sPlayers[i]->mUpgrades.push_back(sUpgrades[(i + j) % kThings]);
    }
    for (i = 0; i < kObjects; i++) {
        sObjects[i].Clear();
        sObjects[i]->mID = i;
        for (S32 j = t.OneIn(8) ? 0 : t.Random(1, 6); j > 0; j--)
            sObjects[i]->mUnits.push_back(t.Random(1, t.OneIn(5) ? kThings + 1 : kThings));
        sScenario->mObjects.push_back(sObjects[i]);
    }
    // off the map, anywhere, and two that are somewhere
    for (i = 0; i < kAreas; i++) {
        sAreas[i].Clear();
        new (sAreas[i]) EESMArea;
        sAreas[i]->mID = i;
        if (i == 0) {
            sAreas[i]->mRectangle = GERectangle(-10000.0f, -10000.0f, -10000.0f, -10000.0f);
            sAreas[i]->mPoint.SetXY(-10000, -10000);
        } else if (i == 1) {
            sAreas[i]->mRectangle = GERectangle(0.0f, 0.0f, 0.0f, 0.0f);
            sAreas[i]->mPoint.SetXY(-10000, -10000);
        } else {
            sAreas[i]->mIsRectangle = true;
            sAreas[i]->mRectangle = GERectangle(1.0f, 1.0f, i * 2.0f, 5.0f);
            sAreas[i]->mPoint.SetXY(2, i);
        }
        sScenario->mAreas.push_back(sAreas[i]);
    }
    sTrigger.Clear();
    sScenario->mTriggers.push_back(sTrigger);
    for (i = 0; i < kThings; i++) {
        static const S32 sStates[] = { 0, kStateIdle, kStateIdle, kStateIdle, kStateGatherResource, kStateDead,
                                       kStateUnitRotting };
        EEComplexUnit *unit = sThings[i];
        sUnitTable.Give(unit);
        ((U32 *)unit)[1] = 1000;                // references
        unit->mUnitID = i + 1;
        sActions[i]->mState = sStates[t.Random(0, 6)];
        unit->mAction = sActions[i];
        unit->mUnknown33b = !t.OneIn(5);
        unit->mUnknown335 = RandomBool(t);
        unit->mTileX = t.OneIn(9) ? -10000 : t.Random(0, kSize - 1);
        unit->mTileY = t.Random(0, kSize - 1);
        unit->mHitPoints = t.OneIn(9) ? 0 : t.Random(1, 9);
        unit->mFlightTime = t.Random(0, 1);
        sUpgrades[i]->mHitPoints = t.Random(1, 9);
        sUpgrades[i]->mFlightTime = t.Random(0, 9);
        bool isTransport = t.OneIn(4);
        if (isTransport)
            sTransportTable.Give((EEUnitClass *)sClasses[i]);
        else
            sClassTable.Give((EEUnitClass *)sClasses[i]);
        sClasses[i]->mClassType = isTransport ? (S32)kClassHelicopterTransport
                                 : t.OneIn(4) ? (S32)kClassAirplane : t.Random(0, 9);
        sClasses[i]->mTerrain = t.Random(0, 15);
        sClasses[i]->mField_338 = t.Random(0, 1);
        sClasses[i]->mField_344 = t.Random(0, 1);
        sClasses[i]->mAmmunition = t.Random(0, 9);
        sClasses[i]->mUnknown619 = RandomBool(t);
        sClasses[i]->mField_248 = t.Random(0, 3);
        sClasses[i]->mIndex = t.Random(0, 50);
    }
    // small numbers everywhere, and no texts
    EESMEffect *effect = sEffect;
    sEffect.Clear();
    new (effect) EESMEffect;
    for (U32 *number = &effect->mUnknownc8; number < &effect->mID; number++)
        *number = t.Random(0, 3);
    effect->mID = 77;
    for (bool *flag = &effect->mUnknown188; flag <= &effect->mUnknown193; flag++)
        *flag = RandomBool(t);
}

// ---- a property ----

DIFFTEST(EffectProperty, "EESMEffect::FUN_005b1b4c")
{
    void (EESMEffect::*change)();
    t.Function(change);
    Common(t);
    Watch(t, "FUN_005b8823", "_ibuiibi:v");
    Watch(t, "FUN_005b80ff", "_ibppii:v");
    Watch(t, "EESMObject::FUN_005b636a", ":r");
    while (t.Case(10000)) {
        Make(t);
        EESMEffect *effect = sEffect;
        for (S32 i = 0; i < kThings; i++)
            sThings[i]->mPlayer = sPlayers[t.Random(0, 2)];
        effect->mUnknown154 = t.OneIn(5) ? t.Random(0, kThings) : -1;
        effect->mUnknown150 = t.OneIn(5) ? t.Random(0, 9) : 0;
        effect->mUnknown11c = t.OneIn(5) ? -1 : t.Random(0, 2);
        effect->mUnknown148 = t.Random(0, 41);
        effect->mObject = t.Random(0, kObjects);
        effect->mUnknown108 = t.Random(0, 2);
        if (effect->mObject < kObjects) {
            EESMObject *object = sObjects[effect->mObject];
            object->mUnknown80 = t.OneIn(3);
            if (t.OneIn(3))
                (&object->mInArea)[t.Random(0, 5)] = 1;
            if (t.OneIn(8))
                object->mAmongObject = 1;
        }
        (effect->*change)();
    }
}

// ---- the camera ----

static void __fastcall AddsWaypoint(EECameraControl *, int, const EECameraWaypoint &waypoint)
{
    sTest->Put("waypoint");
    sTest->Put(&waypoint.mOffset, sizeof(GE3DPoint));
    sTest->Put(&waypoint.mPlace, sizeof(GE3DPoint));
    sTest->Put(waypoint.mIsAtOnce);
    sTest->Put(waypoint.mWait);
    sTest->Put(waypoint.mSpeed);
}

DIFFTEST(EffectCamera, "EESMEffect::FUN_005b007c")
{
    void (EESMEffect::*look)();
    t.Function(look);
    Common(t);
    Watch(t, "EECameraControl::FUN_0051cc0a", ":v");
    Replace(t, "EECameraControl::FUN_0051cc26", (void *)AddsWaypoint);
    Watch(t, "EECameraControl::FUN_0051d890", "uL:v");
    Watch(t, "EECameraControl::FUN_0051d95f", "up:v");
    Watch(t, "EECameraControl::FUN_0051db3b", ":v");
    Watch(t, "EECameraControl::FUN_0051ddd7", "ufffbfufffbfff:v");
    Watch(t, "EECameraControl::FUN_0051ee01", "i:v");
    Watch(t, "EECameraControl::FUN_0051f2f3", "f:v");
    while (t.Case(10000)) {
        Make(t);
        EESMEffect *effect = sEffect;
        S32 i;
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mHeight = t.RandomFloat(0.0f, 3.0f);
        effect->mObject124 = t.Random(0, kObjects);
        effect->mObject17c = t.OneIn(2) ? effect->mObject124 : t.Random(0, kObjects);
        effect->mArea120 = t.Random(0, kAreas - 1);
        effect->mArea178 = t.Random(0, kAreas - 1);
        effect->mUnknown114 = t.Random(0, 9);
        effect->mUnknown118 = t.OneIn(3) ? 0 : t.Random(1, 100);
        bool isWay = t.OneIn(3);
        for (i = 0; i < kThings && isWay; i++)
            sClasses[i]->mIndex = 359;
        (effect->*look)();
        t.Put(EEWorld::DAT_00918300.mCamera.mUnknownec);
    }
}

// ---- which one it is ----

static void __fastcall Says(EEScenarioManager *, int, const EESMDialogMessage &message)
{
    sTest->Put("says");
    sTest->Put((const char *)message.mText);
    sTest->Put((const char *)message.mSound);
    sTest->Put(message.mUnknown30);
    sTest->Put(message.mUnknown34);
    sTest->Put(message.mIsCinematic);
    if (message.mUnknown30 != 0) {
        sTest->Put(message.mUnit);
        sTest->Put(message.mCameraTime);
    }
}

static void PlaysFile(const UString &name, U32 flags, U32 *sample, U32 *instance, bool isOneShot)
{
    sTest->Put((const char *)name);
    sTest->Put(flags);
    sTest->Put(isOneShot);
    *sample = 5;
    *instance = sTest->OneIn(3) ? -1 : 6;
}

static bool __fastcall CastOn(EECalamityManager *, int, U32 calamity, S32 &target)
{
    sTest->Put("cast on");
    sTest->Put(calamity);
    target = sTest->Random(0, 4);
    return !sTest->OneIn(5);
}

static S32 __fastcall OnTiles(EEEffectManager *, int, const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *, S32 *)
{
    sTest->Put("on tiles");
    sTest->Put((U32)tiles.size());
    return 0;
}

static Made<EEGraphicEffect> sGraphicEffect;
static EEGraphicEffect *GraphicOf(S32 id)
{
    sTest->Put(id);
    return sTest->OneIn(8) ? NULL : (EEGraphicEffect *)sGraphicEffect;
}

static Made<EESoundObject> sSound;
static EESoundObject *SoundOf(S32 id)
{
    sTest->Put(id);
    return sTest->OneIn(3) ? NULL : (EESoundObject *)sSound;
}

// The world's constructor calls this, too, before our side's turn
static bool sIsRunning;
static void __fastcall SunAt(EEWorld *, int, float timeOfDay)
{
    if (sIsRunning) {
        sTest->Put("sun");
        sTest->Put(timeOfDay);
    }
}

DIFFTEST(EffectDone, "EESMEffect::FUN_005ad29b")
{
    static const char *const sOwn[] = {
        "EESMEffect::FUN_005acd49", "EESMEffect::FUN_005b1f5b", "EESMEffect::FUN_005b32cb", "EESMEffect::FUN_005b1826",
        "EESMEffect::FUN_005acc11", "EESMEffect::FUN_005b1b4c", "EESMEffect::FUN_005ac64e", "EESMEffect::FUN_005aee9a",
        "EESMEffect::FUN_005b007c", "EESMEffect::FUN_005b16ef", "EESMEffect::FUN_005b0581", "EESMEffect::FUN_005b152a"
    };
    static const S32 sGraphicKinds[] = { 0x2a, 0x3d, 0x21, 0x26, 0x16, 0x14, 0x2d, 1, 2 };
    static Made<EEComputerPlayer> sComputer;
    static Made<EEMiniMap> sMiniMap;
    static Virtuals sCalamityTable;
    static U32 *calamity[1];
    void (EESMEffect::*act)(bool);
    U32 i;

    t.Function(act);
    Common(t);
    for (i = 0; i < sizeof(sOwn) / sizeof(sOwn[0]); i++)
        Watch(t, sOwn[i], ":v");
    Watch(t, "EESMEffect::FUN_005af0bb", "b:v");
    Watch(t, "EESMEffect::FUN_005af26f", "b:v");
    Watch(t, "EESMEffect::FUN_005ac7f5", "iiii:v");
    Watch(t, "EESMEffect::FUN_005ab55d", ":v");
    Watch(t, "EESMEffect::FUN_005ab8be", ":v");
    Watch(t, "EESMEffect::FUN_005ac03f", ":v");
    Watch(t, "EEPlayer::FUN_0055bcea", "i:v");
    Watch(t, "EEWorld::FUN_0052e2b7", "bi:v");
    Watch(t, "EEWorld::FUN_0052d5d7", "iii:v");
    Replace(t, "EEWorld::FUN_00531292", (void *)SunAt);
    Watch(t, "EEComputerPlayer::FUN_0043f3e7", "b:v");
    Watch(t, "EEGraphics::FUN_004ffda7", "i:v");
    Watch(t, "EEGraphics::FUN_004ffdc0", "i:v");
    Watch(t, "EETechTree::FUN_005bc8f6", "ii:v");
    Watch(t, "EETechTreeNode::FUN_005bf31e", ":v");
    Watch(t, "EETechTreeNode::FUN_005bf3b3", "bb:v");
    Watch(t, "EETechTreeNode::FUN_005bf4c8", "bb:v");
    Watch(t, "EETechTreeNode::FUN_005bf041", ":b");
    Watch(t, "EEPlayer::FUN_00558cb6", "ii:v");
    Watch(t, "EEScenarioManager::FUN_0059fe04", "p:v");
    Watch(t, "EEMiniMap::FUN_005150f2", ":v");
    Watch(t, "Class_0052198c::FUN_00521b3f", "i:v");
    Watch(0x00667a8a, "button", "_b:v");
    Watch(0x0062f0e8, "makes", "_ppi:v");
    Watch(t, "EESoundObject::FUN_004d4a51", ":v");
    Replace(t, "EESoundObject::FUN_00405a58", (void *)SoundOf);
    Watch(t, "EEPPlayerEventList::FUN_0055eda6", "tipib:v");
    Replace(t, "FUN_00534d85", (void *)PlaysFile);
    Replace(*(U32 *)0x00823718, Watch("registers", "ii:r"));    // the imported SESoundManager::RegisterOneShotSound
    Watch(t, "EEUISCIFormManager::FUN_005d6904", "_:g");
    Watch(t, "EEUISCIFormManager::FUN_005d6cfe", "b:v");
    Replace(t, "EEScenarioManager::FUN_0059fdf2", (void *)Says);
    Watch(t, "EEUIManager::FUN_0065c6a9", "piipb:v");
    Watch(t, "EEUserInterface::FUN_00661e91", "pppii:r");
    Watch(t, "EECalamityManager::Instance", "_:g");
    Watch(t, "EECalamityManager::FUN_004a8fb7", "p:o");
    Replace(t, "EECalamityManager::FUN_004a905f", (void *)CastOn);
    Watch(t, "EECalamityManager::FUN_004a8df4", "iii:v");
    Watch(t, "EECalamityManager::FUN_004a8e46", "iiiii:v");
    Watch(t, "EECalamityManager::FUN_004a8f05", "iiii:v");
    Replace(t, "EEGraphicEffect::FUN_00404c83", (void *)GraphicOf);
    Watch(t, "EEGraphicEffect::FUN_004d15a2", "b:v");
    Watch(t, "EEGraphicEffect::FUN_004d164b", ":v");
    Watch(t, "EEEffectManager::FUN_004fae07", "upiiii:v");
    Watch(t, "EEEffectManager::FUN_004fb4df", "uupp:v");
    Watch(t, "EEEffectManager::FUN_004fb842", "lpp:v");
    Replace(t, "EEEffectManager::FUN_004fbd2a", (void *)OnTiles);
    Watch(t, "EEScenarioManager::FUN_005a1cda", ":v");
    Watch(t, "EEScenarioManager::FUN_005a18d0", ":v");
    Watch(t, "EEScenarioManager::FUN_005a437b", "pb:v");
    Watch(t, "EEEnvironmentManager::FUN_005244a9", "b:v");
    SetBy(sTreeTable, "EETechTree::FUN_005bc3de", Watch("obsolete", "i:v"));
    SetBy(sTreeTable, "EETechTree::FUN_005bc4b6", Watch("again", "i:v"));
    sCalamityTable.Fill(Watch("can be cast", "uliibu:r"));
    calamity[0] = (U32 *)&sCalamityTable;
    sCalamityTable.Give((void **)calamity);
    sOthers[0] = NULL;
    sOthers[1] = sOthers[2] = calamity;
    sIsRunning = true;
    while (t.Case(20000)) {
        Make(t);
        sGiven = sGraphics;
        DAT_009428a8 = sMiniMap;
        EEWorld::DAT_00918300.mEnvironment = t.OneIn(4) ? NULL : (EEEnvironmentManager *)(EEGraphics *)sGraphics;
        EEWorld::DAT_00918300.mUnknownba0 = RandomBool(t);
        sScenario->mUnknown237 = RandomBool(t);
        new (&sScenario->mMedia) EESMMediaStrings;
        sScenario->mMedia.mHints = "hint";
        sScenario->mMedia.mHistory = "past";
        for (i = 0; i < 3; i++) {
            sPlayers[i]->mComputerPlayer = t.OneIn(2) ? (EEComputerPlayer *)sComputer : NULL;
            sPlayers[i]->mUnknown467 = t.OneIn(3);
        }
        for (i = 0; i < kThings; i++) {
            // what has a flare is on the map, or in something that is
            sThings[i]->mUnknown1d8 = t.OneIn(4) ? (EEComplexUnit *)sThings[t.Random(0, kThings - 1)] : NULL;
            sThings[i]->mComplexUnit = sThings[i];
        }
        EESMEffect *effect = sEffect;
        effect->mKind = t.Random(0, 7);
        effect->mObjectAction = t.Random(0, 13);
        effect->mPlayerAction = t.Random(0, 12);
        effect->mTriggerAction = t.Random(0, 4);
        effect->mTextAction = t.Random(0, 4);
        effect->mWorldAction = t.Random(0, 7);
        effect->mComputerAction = t.Random(1, 7);
        effect->mObject = t.Random(0, kObjects - 1);
        effect->mObject130 = t.Random(0, kObjects);
        effect->mArea12c = t.Random(0, kAreas);
        effect->mObject17c = t.Random(0, kObjects - 1);
        // the flare doesn't ask whether its unit is still there
        if (sObjects[effect->mObject17c]->mUnits.size() > 0)
            sObjects[effect->mObject17c]->mUnits[0] = t.Random(1, kThings);
        effect->mArea178 = t.Random(0, kAreas - 1);
        effect->mTrigger = 0;
        effect->mTech = t.Random(0, 30);
        effect->mUnknown128 = t.Random(0, 9);
        effect->mUnknown134 = t.Random(0, 30);
        effect->mText = "text";
        effect->mSound = "sound";
        effect->mObjective = "goal";
        sGraphicEffect->mField_6c = sGraphicKinds[t.Random(0, 8)];
        (effect->*act)(RandomBool(t));
        t.Put(sTrigger->mIsEnabled);
        t.Put(sTrigger->mIsFired);
        t.Put(sTrigger->mTrueSince);
        t.Put(sPhysics->mUnknowne0);
        t.Put(EEWorld::DAT_00918300.mGameSpeed);
        for (i = 0; i < 4; i++) {
            t.Put(sTechs[i]->mEpoch);
            t.Put(sTechs[i]->mToEpoch);
            t.Put(sTechs[i]->mUnknown1f);
        }
        for (i = 0; i < 3; i++)
            t.Put(sPlayers[i]->mUnknown465);
        t.Put((const char *)sScenario->mMedia.mHints);
        t.Put((const char *)sScenario->mMedia.mHistory);
        t.Put((const char *)sScenario->mMedia.mInstructions);
        t.Put(sPhysics->mRandom.GetSeed());
    }
    sIsRunning = false;
}

// ---- a computer player's soldiers ----

static Made<EEComputerPlayer> sComputers[3];
static Made<EECPCombatManager> sSoldiers[3];
static Made<EETown> sTown[2];
static Made<EEAIContinent> sContinents[3];
static Made<EEAIRectangleArea> sRectangles[3];

static void PutPlayer(EEPlayer *player)
{
    S32 i;
    for (i = 0; i < 3 && (EEPlayer *)(EEComputerPlayer *)sComputers[i] != player; i++)
        ;
    sTest->Put(player == NULL ? -1 : i);
}

static EEPlayer *__fastcall AnyEnemy(EECPIntelligence *intelligence, int, EEPlayer *player)
{
    sTest->Put("enemy");
    sTest->Put((U32)intelligence);
    PutPlayer(player);
    return sTest->OneIn(3) ? NULL : (EEPlayer *)(EEComputerPlayer *)sComputers[sTest->Random(0, 2)];
}

static void PutOrder(const EECPAGTask &task, const EECPCombatStrategy &strategy, const std::vector<U32> &units)
{
    Test &t = *sTest;
    U32 i;

    t.Put(&task.mLocation.mTile, 20);
    PutThing(t, task.mTarget);
    PutPlayer(task.mPlayer);
    t.Put(task.mUnknown24);
    t.Put(task.mUnknown28);
    t.Put(task.mUnknown2c);
    t.Put(task.mUnknown30);
    t.Put(task.mUnknown31);
    t.Put(strategy.mSize);
    t.Put(strategy.mLeft);
    t.Put(strategy.mKind);
    t.Put(strategy.mUsesFavorites);
    for (i = 0; i < strategy.mRequirements.size(); i++)
        t.Put(&strategy.mRequirements.begin()[i].mUnknown4, sizeof(EECPUnitRequirement) - 4);
    for (i = 0; i < units.size(); i++)
        t.Put(units.begin()[i]);
}

static bool __fastcall IsPossible(EECPCombatManager *, int, const EECPAGTask &task, const EECPCombatStrategy &strategy,
                                  const std::vector<U32> &units)
{
    sTest->Put("possible");
    PutOrder(task, strategy, units);
    return !sTest->OneIn(3);
}

static EECPAttackGroup *__fastcall NewGroup(EECPAttackCommander *commander, int, const EECPAGTask &task,
                                            const EECPCombatStrategy &strategy, const std::vector<U32> &units)
{
    sTest->Put("new group");
    sTest->Put((U32)commander);
    PutOrder(task, strategy, units);
    return NULL;
}

static void __fastcall AnyTile(EECPILocation *place)
{
    sTest->Put("any tile");
    place->mTile.SetXY(sTest->Random(0, 5), sTest->Random(0, 5));
}

static U32 __fastcall LargestContinent(EEAIContinentManager *, int, unsigned char kind)
{
    sTest->Put("largest");
    sTest->Put(kind);
    return sTest->Random(0, 2);
}

static EEAIContinent *__fastcall ContinentAt(const EEAIContinentManager *, int, U32 x, U32 y)
{
    sTest->Put("continent");
    sTest->Put(x);
    sTest->Put(y);
    return sTest->OneIn(3) ? NULL : (EEAIContinent *)sContinents[1];
}

static void ComputerOrders(Test &t)
{
    static Virtuals sComputerTable;
    EEAIContinentManager *continents;
    EEUnitClass **classes;
    void (EESMEffect::*act)();
    S32 i;

    t.Function(act);
    t.Find("DAT_00917bc8", continents);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    Common(t);
    sComputerTable.Copy("EEComputerPlayer::vftable", 60);
    Replace(t, "EECPIntelligence::FUN_0047d99a", (void *)AnyEnemy);
    Replace(t, "EECPCombatManager::FUN_0047067a", (void *)IsPossible);
    Replace(t, "EECPAttackCommander::FUN_0045106c", (void *)NewGroup);
    Replace(t, "EECPILocation::FUN_0047c879", (void *)AnyTile);
    Replace(t, "EEAIContinentManager::FUN_00425db0", (void *)LargestContinent);
    Replace(t, "EEAIContinentManager::FUN_0041c537", (void *)ContinentAt);
    Watch(t, "EECPCombatManager::FUN_004707d8", "u:b");
    Watch(t, "EECPCombatManager::FUN_004706de", "iib:b");
    Watch(t, "EECPCombatManager::FUN_0046f289", "ii:v");
    Watch(t, "EECPCombatManager::FUN_0046f3a6", "ii:v");
    Watch(t, "EECPCombatManager::FUN_004716f9", "ib:b");
    Watch(t, "EECPCombatManager::FUN_004718ba", "ib:b");
    while (t.Case(20000)) {
        Make(t);
        if (t.OneIn(50))
            EEWorld::DAT_00918300.mScenarioManager = NULL;
        for (i = 0; i < 2; i++) {
            sTown[i].Clear();
            sTown[i]->mID = 50 + i;
        }
        continents->mContinents.clear();
        continents->mRectangleAreas.clear();
        for (i = 0; i < 3; i++) {
            sContinents[i].Clear();
            sContinents[i]->mID = 60 + i;
            continents->mContinents.push_back(t.OneIn(3) ? NULL : (EEAIContinent *)sContinents[i]);
            sRectangles[i].Clear();
            sRectangles[i]->mID = 70 + i;
            sRectangles[i]->mUnknown78 = t.Random(0, 5);
            if (!t.OneIn(3))
                continents->mRectangleAreas.push_back(t.OneIn(3) ? NULL : (EEAIRectangleArea *)sRectangles[i]);
            sComputers[i].Clear();
            // one is no computer player
            if (t.OneIn(5))
                sPlayerTable.Give((EEPlayer *)(EEComputerPlayer *)sComputers[i]);
            else
                sComputerTable.Give((EEPlayer *)(EEComputerPlayer *)sComputers[i]);
            sComputers[i]->mPlayerNumber = i;
            sComputers[i]->mCombatManager = sSoldiers[i];
            // only numbers, to see whom it asks
            sSoldiers[i]->mAttackCommander = (EECPAttackCommander *)(10 + i);
            sSoldiers[i]->mIntelligence = (EECPIntelligence *)(20 + i);
            sComputers[i]->mFavoriteLand = 20 + i;
            for (S32 j = t.Random(0, 2); j > 0; j--)
                sComputers[i]->mTowns.push_back(sTown[t.Random(0, 1)]);
            for (S32 k = 0; k < 3; k++)
                sComputers[i]->mIsEnemy[k] = t.Random(0, 1);
            EEWorld::DAT_00918300.mPlayers[i] = sComputers[i];
        }
        for (i = 0; i < kThings; i++) {
            sThings[i]->mPlayer = sComputers[t.Random(0, 2)];
            sThings[i]->mComplexUnit = t.OneIn(6) ? NULL : (EEComplexUnit *)sThings[i];
            sThings[i]->mUnknown341 = RandomBool(t);
            sThings[i]->mUnknown1d8 = t.OneIn(3) ? (EEComplexUnit *)sThings[t.Random(0, kThings - 1)] : NULL;
            sClasses[i]->mField_318 = !t.OneIn(3);
            if (sThings[i]->mTileX < 0)
                sThings[i]->mTileX = 0;
        }
        for (i = 0; i < 6; i++)
            classes[i] = i == 3 ? NULL : (EEUnitClass *)sClasses[i % kThings];
        for (i = 0; i < kObjects; i++) {
            static const U32 sTypes[] = { 0, 0, 0, 1, 14, 15, 70, 71, 112, 113 };
            if (t.OneIn(3))
                sObjects[i]->mUnits.clear();
            sObjects[i]->mType = sTypes[t.Random(0, 9)];
            sObjects[i]->mDbObject = t.Random(0, 5);
            sObjects[i]->mCountFrom = t.Random(0, 3);
            sObjects[i]->mCountTo = t.Random(0, 3);
        }
        if (t.OneIn(3))
            sAreas[2]->mPoint.SetXY(t.Random(-1, 1), t.Random(-1, 1));
        EESMEffect *effect = sEffect;
        effect->mArea120 = t.Random(0, kAreas);
        effect->mObject124 = t.Random(0, kObjects);
        for (i = t.Random(0, 4); i > 0; i--)
            effect->mObjects.push_back(t.Random(0, kObjects));
        (effect->*act)();
        for (i = 0; i < kThings; i++) {
            t.Put(sThings[i]->mUnknown341);
            t.Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);     // references
        }
        t.Put(sPhysics->mRandom.GetSeed());
        for (i = 0; i < 6; i++)
            classes[i] = NULL;
    }
}

DIFFTEST(EffectComputerDefends, "EESMEffect::FUN_005ab55d") { ComputerOrders(t); }
DIFFTEST(EffectComputerAttacks, "EESMEffect::FUN_005ab8be") { ComputerOrders(t); }
DIFFTEST(EffectComputerTarget, "EESMEffect::FUN_005ac03f") { ComputerOrders(t); }

// ---- orders ----

static Virtuals sGroupTable, sGarrisonTable, sLoadTable, sPlainGoalTable, sUnitCalamityTable, sTileCalamityTable;

static EEActiveGroup *__fastcall MakesGroup(EEActiveGroup *group, int, EEPlayer *player)
{
    sTest->Put("group");
    sTest->Put(player->mPlayerNumber);
    memset(group, 0, sizeof(EEActiveGroup));
    sGroupTable.Give(group);
    ((U32 *)group)[1] = 1000;                   // references
    return group;
}

static void __fastcall Joins(EEActiveGroup *group, int, EEComplexUnit *unit, bool isLeaving)
{
    sTest->Put("joins");
    PutThing(*sTest, unit);
    sTest->Put(isLeaving);
    group->mUnits.push_back(unit);
}

static void __fastcall Empties(EEActiveGroup *group)
{
    sTest->Put("empties");
    sTest->Put(group->mUnknown6c);
    group->mUnits.clear();
}

// those that can't go anywhere drop out
static void __fastcall DropsSome(EEActiveGroup *group)
{
    sTest->Put("drops some");
    if (group->mUnits.size() > 0 && sTest->OneIn(3))
        group->mUnits.pop_back();
}

static void PutLoaded(EEComplexUnit *container, std::vector<EEComplexUnit *> &units, bool isOrder)
{
    PutThing(*sTest, container);
    for (U32 i = 0; i < units.size(); i++)
        PutThing(*sTest, units[i]);
    sTest->Put(isOrder);
}

static EEUGLoadGarrison *__fastcall MakesGarrison(EEUGLoadGarrison *goal, int, EEComplexUnit *container,
                                                  std::vector<EEComplexUnit *> &units, bool isOrder)
{
    sTest->Put("garrison");
    PutLoaded(container, units, isOrder);
    memset(goal, 0, sizeof(EEUGLoadGarrison));
    sGarrisonTable.Give(goal);
    goal->mIsValid = !sTest->OneIn(3);
    return goal;
}

static EEUGLoadTransport *__fastcall MakesLoad(EEUGLoadTransport *goal, int, EEComplexUnit *container,
                                               std::vector<EEComplexUnit *> &units, bool isOrder)
{
    sTest->Put("load");
    PutLoaded(container, units, isOrder);
    memset(goal, 0, sizeof(EEUGLoadTransport));
    sLoadTable.Give(goal);
    goal->mLoadableUnitRendezvousTile.SetXY(sTest->Random(0, 8), sTest->Random(0, 8));
    return goal;
}

static void __fastcall LoadsMore(EEUGLoadContainer *, int, std::vector<EEComplexUnit *> &units)
{
    sTest->Put("loads more");
    PutLoaded(NULL, units, false);
}

static Made<EEPPatrolGroup> sRoute;
static EEUGPatrol *__fastcall MakesPatrol(EEUGPatrol *goal, int, bool isOrder)
{
    sTest->Put("patrol");
    sTest->Put(isOrder);
    memset(goal, 0, sizeof(EEUGPatrol));
    sPlainGoalTable.Give(goal);
    goal->mPatrolGroup = sRoute;
    return goal;
}

// some fit into the transport, some don't
static void __fastcall Fits(EEUnitClass *, int, std::vector<EEComplexUnit *> *units, EEComplexUnit *transport,
                            std::vector<EEComplexUnit *> *others)
{
    sTest->Put("fits");
    PutLoaded(transport, *units, false);
    others->clear();
    while (units->size() > 0 && sTest->OneIn(2)) {
        others->push_back(units->back());
        units->pop_back();
    }
}

static void WatchOrders(Test &t)
{
    Common(t);
    sGroupTable.Copy("EEActiveGroup::vftable", 30);
    SetBy(sGroupTable, "EEActiveGroup::FUN_005db455", (void *)Joins);
    Replace(t, "EEActiveGroup::EEActiveGroup", (void *)MakesGroup);
    Replace(t, "EEActiveGroup::FUN_005dd2aa", (void *)Empties);
    Replace(t, "EEActiveGroup::FUN_005dee09", (void *)DropsSome);
    Watch(t, "EEActiveGroup::FUN_005dd436", "pb:v");
    Watch(t, "EEActiveGroup::FUN_005dd463", ":v");
    Watch(t, "EEActiveGroup::FUN_005de545", "uii:v");
    Watch(t, "EEActiveGroup::FUN_005deb70", "ii:v");
    Watch(t, "EEComplexUnit::FUN_005e8a3b", "@u:v");
    Watch(t, "EEComplexUnit::FUN_005e9664", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005eae25", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005efcf0", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005f01cf", "@b:v");
    Watch(t, "EEComplexUnit::FUN_005f05bd", "@pbi:v");
    Watch(t, "EEComplexUnit::FUN_004412d4", "@pi:v");
    Watch(t, "EEUnit::FUN_00616255", "@uiibb:b");
    Watch(t, "EEPlayer::FUN_005553de", "u:v");
    Watch(t, "EEPlayer::FUN_005545c9", "p:v");
    Watch(t, "EEPPatrolGroup::FUN_00552616", "xi:v");
    Watch(t, "EEUnitClassUpgrade::FUN_006278b7", "i:n");
    Watch(t, "EETechTreeNode::FUN_005befcb", "i:b");
    Watch(t, "EECalamityManager::Instance", "_:g");
    Watch(t, "EECalamityManager::FUN_004a8fb7", "p:o");
    Replace(t, "EETechTree::FUN_005bbad8", (void *)AllTechnologies);
    Watch(t, "??0EEUGLocation@@QAE@ABVGE2DPoint@@_N11M1E@Z", "xbbbfbb:h");
    Watch(t, "??0EEUGCastCalamity@@QAE@PAVEEComplexUnit@@PAVEEUnit@@JJJ_N@Z", "uuiiib:h");
    Replace(t, "??0EEUGPatrol@@QAE@_N@Z", (void *)MakesPatrol);
    void *goals = Watch("the goal's", ":n");
    for (U32 i = 1; i < 0x100; i++)
        sMade[i] = (U32)goals;
    sMade[0] = (U32)Watch("goal goes", "i:v");
    sPlainGoalTable.Fill((void *)sMade[1]);
    sPlainGoalTable.Set(0, (void *)sMade[0]);
    sGarrisonTable.Copy("EEUGLoadGarrison::vftable", 39);
    sLoadTable.Copy("EEUGLoadTransport::vftable", 39);
    sGarrisonTable.Set(4, goals);               // its copy
    sLoadTable.Set(4, goals);
    sGarrisonTable.Set(0, (void *)sMade[0]);
    sLoadTable.Set(0, (void *)sMade[0]);
    sUnitCalamityTable.Copy("EECCFire::vftable", 20);
    sTileCalamityTable.Copy("EECCAreaEffect::vftable", 20);
    sUnitCalamityTable.Set(0x4c / 4, Watch("may cast", "uu:b"));
    sTileCalamityTable.Set(0x4c / 4, Watch("may cast there", "uii:b"));
}

static U32 *sUnitCalamity[1], *sTileCalamity[1];

static void MakeOrders(Test &t)
{
    Make(t);
    sUnitCalamityTable.Give((void **)sUnitCalamity);
    sTileCalamityTable.Give((void **)sTileCalamity);
    sOthers[0] = NULL;
    sOthers[1] = sUnitCalamity;
    sOthers[2] = sTileCalamity;
    sEffect->mObject = t.Random(1, 2);
    sEffect->mObject168 = t.Random(2, 3);
    sEffect->mUnknown160 = t.Random(0, 9);
}

DIFFTEST(OrderOnObject, "EESMEffect::FUN_005b1f5b")
{
    static const S32 sTargets[] = { 5, 7, 35, 41, 42, 52, 366, 698 };
    static Made<EEUGLoadGarrison> sGarrison;
    static Made<EEUGLoadTransport> sLoad;
    void (EESMEffect::*order)();
    t.Function(order);
    WatchOrders(t);
    Watch(t, "EEGroup::FUN_005f65b7", "i:u");
    Watch(t, "EEGoalQueueContainer::FUN_005f5b43", "i:v");
    Watch(0x0053bb1d, "sound", "_pp:v");
    Watch(0x00630e07, "can heal", "_uu:b");
    Replace(t, "??0EEUGLoadGarrison@@QAE@PAVEEComplexUnit@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@_N@Z", (void *)MakesGarrison);
    Replace(t, "??0EEUGLoadTransport@@QAE@PAVEEComplexUnit@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@_N@Z", (void *)MakesLoad);
    Replace(t, "EEUGLoadContainer::FUN_00613277", (void *)LoadsMore);
    Watch(t, "??0EEUGAttackUnit@@QAE@PAVEEComplexUnit@@PAVEEUnit@@_N@Z", "uub:h");
    Watch(t, "??0EEUGGather@@QAE@PAVEEUnit@@PAVEEComplexUnit@@_N@Z", "uub:h");
    Watch(t, "??0EEUGHealUnit@@QAE@PAVEEComplexUnit@@_N@Z", "ub:h");
    Watch(t, "??0EEUGPatrol@@QAE@PAVEEPPatrolGroup@@PAVEEComplexUnit@@_N@Z", "pub:h");
    SetBy(sTransportTable, "EEUCTransport::FUN_0060a1fe", (void *)Fits);
    while (t.Case(20000)) {
        S32 i;
        MakeOrders(t);
        sGiven = sGraphics;
        sGarrisonTable.Give((EEUGLoadGarrison *)sGarrison);
        sLoadTable.Give((EEUGLoadTransport *)sLoad);
        sGarrison->mKind = kGoalLoadGarrison;
        sGarrison->mIsValid = RandomBool(t);
        sLoad->mKind = kGoalLoadTransport;
        sLoad->mLoadableUnitRendezvousTile.SetXY(3, 4);
        for (i = 0; i < kThings; i++) {
            sThings[i]->mPlayer = sPlayers[t.OneIn(4) ? 2 : 1];
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUnknown1d8 = t.OneIn(5) ? (EEComplexUnit *)sThings[t.Random(0, kThings - 1)] : NULL;
            if (t.OneIn(5))
                sThings[i]->mTile = NULL;
            sClasses[i]->mIndex = sTargets[t.Random(0, 7)];
        }
        (sEffect->*order)();
        for (i = 0; i < kThings; i++) {
            t.Put(sThings[i]->mFlightTime);
            t.Put(sThings[i]->mAmmunition);
            t.Put(sThings[i]->mUnknown334);
            t.Put(sThings[i]->mUnknown335);
        }
    }
}

// somewhere for a unit that comes onto the map, or off it, or nowhere
static bool __fastcall PlaceOf(EESMObject *object, int, U32 unitClass, GE2DPoint &place, bool triesOutside)
{
    sTest->Put("place of");
    sTest->Put(object->mInArea);
    sTest->Put(object->mIsNear);
    sTest->Put(object->mArea);
    sTest->Put(unitClass);
    sTest->Put(place.GetX());
    sTest->Put(place.GetY());
    sTest->Put(triesOutside);
    if (sTest->OneIn(4))
        return false;
    place.SetX(sTest->OneIn(5) ? -10000.0f : (float)sTest->Random(0, kSize));
    place.SetY((float)sTest->Random(0, kSize - 1));
    return true;
}

static EEWUnitsOffMapInfo *sOffMap;
static EEWUnitsOffMapInfo *__fastcall OffMapOf(EEPlayer *, int, EEUnit *unit)
{
    sTest->Put("off the map");
    PutThing(*sTest, unit);
    return sTest->OneIn(3) ? NULL : sOffMap;
}

DIFFTEST(OrderToPlace, "EESMEffect::FUN_005b32cb")
{
    static const S32 sKinds[] = { kAirport, kAircraftCarrier1, kAircraftCarrier2, 7 };
    static Made<EEWUnitsOffMapInfo> sInfo;
    static Made<EEAirTrafficControl> sControl;
    static Made<EESelectedGroup> sSelection;
    static Virtuals sSelectionTable;
    void (EESMEffect::*order)();
    t.Function(order);
    WatchOrders(t);
    sOffMap = sInfo;
    Replace(t, "EESMObject::FUN_005b65a5", (void *)PlaceOf);
    Replace(t, "EEPlayer::FUN_005570af", (void *)OffMapOf);
    Watch(t, "EEComplexUnit::FUN_005ef8a8", "@:v");
    Watch(t, "EEComplexUnit::FUN_005f043b", "@mb:v");
    Watch(t, "EEComplexUnit::FUN_005ef068", "@im:n");
    Watch(t, "EEAirTrafficControl::FUN_005428b2", "u:v");
    Watch(t, "EEAirTrafficControl::FUN_00543a92", "u:v");
    Watch(t, "EEUserInterface::FUN_00662165", ":v");
    Watch(t, "EEMap::FUN_0051216a", "m:f");
    Watch(t, "EEMap::FUN_00512257", "m:f");
    Watch(t, "EEWorld::FUN_0053066a", ":v");
    Watch(t, "EEUGUnloadTransport::FUN_00615cbc", ":b");
    Watch(t, "??0EEUGUnloadTransport@@QAE@PAVEEComplexUnit@@JJ_N@Z", "uiib:h");
    Watch(t, "??0EEUGLocation@@QAE@MMM_N00M0E@Z", "fffbbbfbb:h");
    sSelectionTable.Fill(Watch("is selected", "u:b"));
    sSelectionTable.Give((EESelectedGroup *)sSelection);
    while (t.Case(20000)) {
        S32 i;
        MakeOrders(t);
        sGiven = sGraphics;
        sEffect->mArea164 = t.OneIn(3) ? t.Random(0, 1) : t.Random(0, kAreas);
        sInfo->mUnknown14 = 0;
        for (i = 0; i < 3; i++) {
            sPlayers[i]->mSelection = sSelection;
            sPlayers[i]->mAirTrafficControls[0] = sControl;
        }
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mHeight = t.RandomFloat(0.0f, 3.0f);
        for (i = 0; i < kThings; i++) {
            EEComplexUnit *unit = sThings[i];
            GETransformation where;
            where.MakeIdentity();
            where.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
            where.SetX(t.RandomFloat(0.0f, 9.0f));
            where.SetY(t.RandomFloat(0.0f, 9.0f));
            where.SetZ(t.RandomFloat(0.0f, 3.0f));
            unit->mModel.SetLocation(where);
            unit->mPlayer = sPlayers[t.OneIn(4) ? 2 : 1];
            unit->mComplexUnit = t.OneIn(9) ? NULL : unit;
            unit->mUnknown1d8 = t.OneIn(5) ? (EEComplexUnit *)sThings[t.Random(0, kThings - 1)] : NULL;
            unit->mUnknown1d0 = i + 1 < kThings && t.OneIn(3) ? (EEComplexUnit *)sThings[i + 1] : NULL;
            unit->mUnknown1d4 = t.OneIn(5) ? unit : NULL;
            unit->mUnknowndc.SetXY(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f));
            if (t.OneIn(3))
                unit->mTileX = -10000;
            if (t.OneIn(2))
                unit->mUnknown6c.push_back(unit);
            sClasses[i]->mIndex = sKinds[t.Random(0, 3)];
            sClasses[i]->mField_194 = t.Random(1, 3);
            sClasses[i]->mField_1c8 = RandomBool(t);
            sClasses[i]->mField_1c9 = RandomBool(t);
            sClasses[i]->mField_1d4 = t.RandomFloat(1.0f, 5.0f);
        }
        (sEffect->*order)();
        t.Put(sInfo->mUnknown14);
        t.Put(sObjects[1]->mArea);
        t.Put(sObjects[1]->mInArea);
        t.Put(sObjects[2]->mIsNear);
        t.Put(sPhysics->mRandom.GetSeed());
        for (i = 0; i < kThings; i++) {
            t.Put(&sThings[i]->mModel.GetLocation(), sizeof(GETransformation));
            t.Put(&sThings[i]->mUnknown124, sizeof(GE3DPoint));
            t.Put(&sThings[i]->mUnknowndc, sizeof(sThings[i]->mUnknowndc));
            t.Put(sThings[i]->mUnknown334);
            t.Put(sThings[i]->mUnknown335);
        }
    }
}
