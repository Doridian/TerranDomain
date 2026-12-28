// What a scenario's objects, areas and conditions say of a small world that is made up here,
// and what an effect changes of a unit.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EEScenarioManager.h"
#include "../../src/ee/EESMArea.h"
#include "../../src/ee/EESMCondition.h"
#include "../../src/ee/EESMEffect.h"
#include "../../src/ee/EESMObject.h"
#include "../../src/ee/EESMTrigger.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EETown.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/UnitAIWords.h"
#undef protected
#undef private

const S32 kObjects = 5;

static Made<EEScenarioManager> sScenario;
static Made<EESMObject> sObjects[kObjects];
static Made<EESMArea> sAreas[3];
static Made<EESMTrigger> sTriggers[2];

static long __stdcall NoText(U32, UWideString &) { return 0; }
static void NoTexts() { Replace(*(U32 *)0x0082319c, (void *)NoText); }      // the imported UResourceFile::GetString

// numbers that are small whole or small real ones
static void Fill(Test &t, void *thing, U32 size)
{
    for (U32 i = 0; i < size / 4; i++) {
        if (t.OneIn(3))
            ((float *)thing)[i] = t.RandomFloat(0.0f, 50.0f);
        else
            ((U32 *)thing)[i] = t.Random(0, 5) * t.Random(0, 40);
    }
}

// a unit by its number: 1 is the first of the things
static EEUnit *__fastcall UnitOf(RTSWorld *, int, U32 id)
{
    return id >= 1 && id <= kThings ? (EEUnit *)(EEComplexUnit *)sThings[id - 1] : NULL;
}

static void MakeScenario(Test &t)
{
    S32 i;

    MakeWorld(t);
    sPhysics->mRandom = URandom(t.Random(1, 100000));
    memset((EEScenarioManager *)sScenario, 0, sizeof(EEScenarioManager));
    EEWorld::DAT_00918300.mScenarioManager = sScenario;
    for (i = 0; i < kObjects; i++) {
        sObjects[i].Clear();
        sObjects[i]->mID = i;
        sScenario->mObjects.push_back(sObjects[i]);
    }
    for (i = 0; i < 3; i++) {
        sAreas[i].Clear();
        sScenario->mAreas.push_back(sAreas[i]);
    }
    for (i = 0; i < 2; i++) {
        sTriggers[i].Clear();
        sScenario->mTriggers.push_back(sTriggers[i]);
    }
}

static void PutTiles(Test &t, const std::vector<U2DPoint<S32> > &tiles)
{
    t.Put((U32)tiles.size());
    for (U32 i = 0; i < tiles.size(); i++) {
        t.Put(tiles[i].GetX());
        t.Put(tiles[i].GetY());
    }
}

// ---- objects ----

DIFFTEST(ObjectStarts, "EESMObject::EESMObject")
{
    void (EESMObject::*construct)();
    t.Find("??0EESMObject@@QAE@XZ", construct);
    NoTexts();
    while (t.Case(20)) {
        Made<EESMObject> object;
        Fill(t, object, sizeof(EESMObject));
        (object->*construct)();
        t.Put((U32)object->mUnits.size());
        t.Put(&object->mPlayers, (char *)&object->mInPercent + 1 - (char *)&object->mPlayers);
        t.Put((const char *)object->mName);
    }
}

DIFFTEST(ObjectProperty, "EESMObject::FUN_005b6fa0")
{
    S32 (EESMObject::*get)(U32, bool, EEUnit *, S32, S32);
    t.Function(get);
    while (t.Case(20000)) {
        static Made<EEUnitClass> own;
        MakeScenario(t);
        EEComplexUnit *unit = sThings[0];
        Fill(t, unit->mClass, sizeof(EEUnitClass));
        Fill(t, own, sizeof(EEUnitClass));
        Fill(t, unit->mUpgrade, sizeof(EEUnitClassUpgrade));
        unit->mUpgrade->mUnitClass = own;
        unit->mResource = t.Random(kFood, kIron);
        unit->mResourceAmount = t.Random(0, 300);
        unit->mHitPoints = t.Random(-3, 300);
        unit->mFlightTime = t.Random(0, 90000);
        unit->mUnknown284 = t.Random(0, 30);
        unit->mAmmunition = t.Random(0, 30);
        unit->mUnknown337 = RandomBool(t);
        unit->mReloadTime = t.Random(0, 3000);
        unit->mModel.mScale = t.RandomFloat(0.1f, 9.0f);
        unit->mPower = t.Random(0, 300);
        unit->mRottingAwayTime = t.Random(0, 3000);
        for (S32 i = 0; i < 3; i++)
            unit->mUnknowncc.push_back(t.Random(0, 99));
        t.Put((sObjects[0]->*get)(t.Random(0, 76), RandomBool(t), t.OneIn(50) ? NULL : unit, 0, 0));
    }
}

DIFFTEST(ObjectAmong, "EESMObject::FUN_005b8fb2")
{
    void (EESMObject::*set)(U32);
    t.Function(set);
    while (t.Case(5000)) {
        MakeScenario(t);
        for (S32 i = 0; i < kObjects; i++)
            sObjects[i]->mAmongObject = i == 0 ? 0 : t.Random(0, t.OneIn(3) ? kObjects : i - 1);
        EESMObject *object = sObjects[t.Random(1, kObjects - 1)];
        // a ring that doesn't come back to the object goes round for ever in both
        for (S32 j = 1; j < kObjects; j++) {
            if (sObjects[j] != object && sObjects[j]->mAmongObject >= (U32)j && t.OneIn(2))
                sObjects[j]->mAmongObject = object->mID;
        }
        (object->*set)(t.Random(0, kObjects));
        t.Put(object->mAmongObject);
    }
}

static bool __fastcall FindsUnits(EESMObject *object, int, bool evenIfDead)
{
    sTest->Put("finds");
    sTest->Put(object->mID);
    sTest->Put(evenIfDead);
    return object->mUnits.size() > 0;
}

static void __fastcall TilesOf(EESMArea *area, int, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put("tiles");
    for (S32 i = sTest->Random(0, 25); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(sTest->Random(0, kSize), sTest->Random(0, kSize)));
}

static void TilesBeside(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put("beside");
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(size);
    tiles.push_back(U2DPoint<S32>(x - 1, y));
    tiles.push_back(U2DPoint<S32>(x, y + size));
}

static void TilesAtCorners(bool, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put("corners");
    sTest->Put(size);
    tiles.push_back(U2DPoint<S32>(x - 1, y - 1));
    tiles.push_back(U2DPoint<S32>(x + size, y + size));
}

static void TilesAround(const GE3DPoint &middle, float radius, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put("around");
    sTest->Put(radius);
    for (S32 i = 0; i < 20; i++)
        tiles.push_back(U2DPoint<S32>((S32)middle.GetX() + i % 5 - 2, (S32)middle.GetY() + i / 5 - 2));
}

static bool HasRoom(EEPlayer *player, U32 unitClass, S32 x, S32 y, S32 width, S32 height, bool)
{
    sTest->Put(player == NULL);
    sTest->Put(unitClass);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(width);
    sTest->Put(height);
    return sTest->OneIn(4);
}

DIFFTEST(ObjectPlace, "EESMObject::FUN_005b65a5")
{
    static const U32 sKinds[] = { 1, 2, 3, 0x24, 0x41 };
    bool (EESMObject::*find)(U32, GE2DPoint &, bool);
    EEUnitClass **classes;
    t.Function(find);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    Replace(t, "EESMObject::FUN_005b5cae", (void *)FindsUnits);
    Watch(t, "EESMObject::FUN_005b5af3", "iiib:b");
    Watch(t, "EESMArea::FUN_005a9ea0", "t:b");
    Replace(t, "EESMArea::FUN_005aa1e1", (void *)TilesOf);
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitOf);
    Replace(t, "FUN_00630c3b", (void *)TilesBeside);
    Replace(t, "FUN_00631425", (void *)TilesAtCorners);
    Replace(t, "FUN_00635288", (void *)TilesAround);
    Replace(t, "FUN_0062e940", (void *)HasRoom);
    while (t.Case(3000)) {
        S32 i;
        MakeScenario(t);
        sMap->mPlayableWidth = t.Random(2, 5);
        sMap->mPlayableHeight = t.Random(2, 5);
        EESMObject *object = sObjects[1];
        object->mArea = t.Random(0, 3);
        object->mNearObject = t.Random(2, 5);
        object->mInArea = t.Random(0, 2);
        object->mIsNear = t.Random(0, 2);
        object->mDistance = t.Random(0, 2);
        EESMObject *other = sObjects[2];
        other->mUnknown7c = t.Random(0, 1);
        for (i = t.Random(0, 3); i > 0; i--)
            other->mUnits.push_back(t.Random(1, kThings + 1));
        for (i = 0; i < 3; i++) {
            sAreas[i]->mUnknown5c = t.Random(0, 2);
            sAreas[i]->mIsRectangle = i > 1;
            float left = (float)t.Random(0, 5);
            float top = (float)t.Random(0, 5);
            sAreas[i]->mRectangle = i == 0 || t.OneIn(6)
                                        ? GERectangle(kNoTile, kNoTile, kNoTile, kNoTile)
                                        : GERectangle(left, top, left + t.Random(0, 4), top + t.Random(0, 4));
            sAreas[i]->mPoint.SetXY(t.OneIn(4) ? kNoTile : 3, 3);
        }
        for (i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(0, kSize - 1);
            sThings[i]->mTileY = t.Random(0, kSize - 1);
            sUpgrades[i]->mLineOfSight = (float)t.Random(0, 2);
            sUpgrades[i]->mRange = (float)t.Random(0, 2);
        }
        U32 kind = sKinds[t.Random(0, 4)];
        sClasses[0]->mField_194 = t.Random(1, 3);
        classes[kind] = sClasses[0];
        GE2DPoint place(-1.0f, -1.0f);
        t.Put((object->*find)(kind, place, RandomBool(t)));
        t.Put(place.GetX());
        t.Put(place.GetY());
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

// ---- a unit's properties change ----

DIFFTEST(ChangesProperty, "FUN_005b8823")
{
    void (*change)(U32, bool, EEUnit *, S32, U32, bool, U32);
    static Virtuals sUnitTable, sClassTable, sPlayerTable;
    static Made<EEUnitAction> sAction;
    t.Function(change);
    sTest = &t;
    NoTexts();
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sUnitTable.Set(0x60 / 4, Watch("dies", "bbb:v"));
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(0x74 / 4, Watch("enters", "u:v"));
    sPlayerTable.Copy("EEPlayer::vftable", 50);
    sPlayerTable.Set(0xc4 / 4, Watch("one less", "ub:v"));
    Watch(t, "RTSPlayer::FUN_0055fd76", "ub:v");
    Watch(t, "EEUnit::FUN_00616f30", "i:v");
    Watch(t, "EEComplexUnit::FUN_005e88c6", "ii:b");
    Watch(t, "EEComplexUnit::FUN_004412d4", "pi:v");
    Watch(t, "EEComplexUnit::FUN_005efcf0", "i:v");
    Watch(t, "??0EEUGLoadGarrison@@QAE@PAVEEComplexUnit@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@_N@Z", "upb:h");
    Watch(t, "EEComplexUnit::FUN_005efd6d", "iib:v");
    Watch(t, "EEComplexUnit::FUN_005eff65", "bbb:v");
    while (t.Case(10000)) {
        MakeScenario(t);
        EEComplexUnit *unit = sThings[0];
        Fill(t, unit->mClass, sizeof(EEUnitClass));
        Fill(t, unit->mUpgrade, sizeof(EEUnitClassUpgrade));
        sClassTable.Give(unit->mClass);
        sPlayerTable.Give(unit->mPlayer);
        sUnitTable.Give(unit);
        unit->mClass->mClassType = t.Random(0, 3);
        unit->mClass->mIndex = 7;
        unit->mClass->mField_338 = t.Random(0, 30);
        unit->mResource = t.Random(kFood, kIron);
        unit->mResourceAmount = t.Random(0, 100);
        unit->mHitPoints = t.Random(-1, 100);
        unit->mFlightTime = t.Random(0, 90000);
        unit->mUnknown284 = t.Random(0, 30);
        unit->mAmmunition = t.Random(0, 30);
        unit->mReloadTime = t.Random(0, 100);
        unit->mModel.mScale = t.RandomFloat(0.1f, 60.0f);
        unit->mPower = t.Random(0, 100);
        unit->mRottingAwayTime = t.Random(0, 100);
        sAction->mState = kStateGatherResource;
        unit->mAction = t.OneIn(3) ? (EEUnitAction *)sAction : NULL;
        for (S32 i = 0; i < 3; i++)
            unit->mUnknowncc.push_back(t.Random(0, 99));
        unit->mComplexUnit = t.OneIn(5) ? NULL : unit;
        U32 property = t.Random(0, 21);
        bool isUnit = property >= 1 && property <= 6 || !t.OneIn(20);
        change(property, RandomBool(t), isUnit ? unit : NULL, t.Random(0, 60), t.OneIn(2) ? 0 : t.Random(60, 120),
               RandomBool(t), t.Random(0, 3));
        t.Put(unit->mResource);
        t.Put(unit->mModel.mScale);
        t.Put(&unit->mUnknowncc[0], 12);
        t.Put(sPhysics->mRandom.GetSeed());
        PutUnit(t, unit);
    }
}

// ---- areas ----

static U32 __fastcall ContinentAt(EEAIContinentManager *, int, U32 x, U32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return 0xabcd0000 | sTest->Random(0, 9);
}

static void __fastcall TilesOfContinent(EEAIContinentManager *, int, U32 number, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put(number & 0xffff);
    for (S32 i = sTest->Random(0, 9); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(i, sTest->Random(0, kSize)));
}

static void __fastcall TilesOfTown(EEAIArea *, int, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put("town");
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(i, sTest->Random(0, kSize)));
}

DIFFTEST(AreaTiles, "EESMArea::FUN_005aa1e1")
{
    void (EESMArea::*find)(std::vector<U2DPoint<S32> > &);
    static Made<EETown> towns[6];
    S32 i;
    t.Function(find);
    sTest = &t;
    Replace(t, "EEAIContinentManager::FUN_00412f4c", (void *)ContinentAt);
    Replace(t, "EEAIContinentManager::FUN_00425c0e", (void *)TilesOfContinent);
    Replace(t, "EEAIArea::FUN_004115eb", (void *)TilesOfTown);
    for (i = 0; i < 6; i++)
        new (&towns[i]->mHull) U2DConvexHull<S32>;
    while (t.Case(5000)) {
        std::vector<U2DPoint<S32> > corners;
        std::vector<U2DPoint<S32> > tiles;
        MakeScenario(t);
        for (i = 0; i < 6; i++) {
            S32 size = t.Random(3, 9);
            corners.clear();
            corners.push_back(U2DPoint<S32>(0, 0));
            corners.push_back(U2DPoint<S32>(size, 0));
            corners.push_back(U2DPoint<S32>(size, size));
            corners.push_back(U2DPoint<S32>(0, size));
            towns[i]->mHull.SetPoints(corners, true);
            if (t.OneIn(2))
                sPlayers[i / 2]->mTowns.push_back(towns[i]);
        }
        EESMArea *area = sAreas[2];
        area->mUnknown5c = t.Random(0, 3);
        area->mPoint.SetXY(t.Random(0, kSize), t.Random(0, kSize));
        float left = t.RandomFloat(-2.0f, 6.0f);
        float top = t.RandomFloat(-2.0f, 6.0f);
        area->mRectangle = GERectangle(left, top, left + t.Random(-1, 5), top + t.Random(-1, 5));
        sPhysics->mUnknown80 = t.Random(0, 9000);
        area->mUnknown60 = t.Random(0, 9000);
        if (t.OneIn(2))
            area->mUnknown44.push_back(U2DPoint<S32>(5, 6));
        if (t.OneIn(3))
            tiles.push_back(U2DPoint<S32>(8, 7));
        (area->*find)(tiles);
        PutTiles(t, tiles);
        PutTiles(t, area->mUnknown44);
        t.Put(area->mUnknown60);
    }
}

// ---- conditions ----

static S32 __fastcall PlayersOf(EEScenarioManager *, int, U32 which, std::vector<U32> *players, bool onlyOne)
{
    sTest->Put(which);
    sTest->Put(onlyOne);
    players->clear();
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        players->push_back(sTest->Random(0, 2));
    return sTest->OneIn(2) ? -1 : 0;
}

static EETechTreeNode *sNode;
static EETechTreeNode *__fastcall NodeOf(EETechTree *, int, S32 id)
{
    sTest->Put(id);
    return sNode;
}
static bool sWasResearched;
static bool __fastcall CanBeResearched(EETechTreeNode *node)
{
    sWasResearched = node->mIsResearched;
    return sTest->OneIn(2);
}

DIFFTEST(ConditionIsMet, "EESMCondition::FUN_005aa80b")
{
    bool (EESMCondition::*isMet)();
    static Made<EESMCondition> sCondition;
    static Made<EETechTree> sTrees[3];
    static Made<EETechTreeNode> sMadeNode;
    static U32 nodeVirtuals[20];
    static Made<TechData_005bd8cf> sData;
    t.Function(isMet);
    sTest = &t;
    nodeVirtuals[1] = (U32)CanBeResearched;
    Replace(t, "EEScenarioManager::FUN_005a23f6", (void *)PlayersOf);
    Replace(t, "EESMObject::FUN_005b5cae", (void *)FindsUnits);
    Replace(t, "EETechTree::FUN_004019a1", (void *)NodeOf);
    Watch(t, "EESMCondition::FUN_005aacc4", "ii:r");
    while (t.Case(20000)) {
        char text[8];
        MakeScenario(t);
        EESMCondition *condition = sCondition;
        for (U32 i = 0; i < sizeof(EESMCondition) / 4; i++)
            ((U32 *)condition)[i] = t.Random(0, 4);
        for (S32 j = 0; j < 3; j++) {
            sTrees[j].Clear();
            sTrees[j]->mCurrentEpoch = t.Random(0, 14);
            sPlayers[j]->mTechTree = sTrees[j];
            if (t.OneIn(8))
                EEWorld::DAT_00918300.mPlayers[j] = NULL;
        }
        sNode = t.OneIn(4) ? NULL : (EETechTreeNode *)sMadeNode;
        *(U32 **)(EETechTreeNode *)sMadeNode = nodeVirtuals;
        sMadeNode->mIsResearched = RandomBool(t);
        sMadeNode->mData = sData;
        sData->mMakesObject = RandomBool(t);
        condition->mKind = t.Random(0, 8);
        condition->mTech = t.Random(0, 20);
        t.RandomText(text, 3, "abAB");
        new (&condition->mChat) UWideString(text);
        t.RandomText(text, 7, "abAB");
        new (&sScenario->mChat) UWideString(text);
        condition->mIsEnabled = RandomBool(t);
        condition->mIsFired = RandomBool(t);
        condition->mTestDifficulty = RandomBool(t);
        condition->mTestTime = RandomBool(t);
        condition->mTestHour = RandomBool(t);
        condition->mWithOtherPlayers = RandomBool(t);
        condition->mRelation = t.Random(0, 1);
        condition->mTimeTo = t.Random(2, 9);
        condition->mHour = t.Random(0, 23);
        sTriggers[0]->mIsEnabled = RandomBool(t);
        sTriggers[1]->mIsFired = RandomBool(t);
        sTriggers[1]->mIsEnabled = RandomBool(t);
        condition->mTrigger = t.Random(0, 1);
        sScenario->mElapsed = t.Random(0, 9) * 1000.0f;
        EEWorld::DAT_00918300.mTimeOfDay = t.RandomFloat(0.0f, 1.0f);
        DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel = t.Random(0, 4);
        sWasResearched = false;
        t.Put((condition->*isMet)());
        t.Put(sMadeNode->mIsResearched);
        t.Put(sWasResearched);
    }
}
