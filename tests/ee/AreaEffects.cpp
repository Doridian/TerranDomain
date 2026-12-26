// Area effects: which stay in a unit's list, where they are, and whom they reach.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/ee/EEAEManager.h"
#include "../../src/ee/EEAEMoraleFromBuildings.h"
#include "../../src/ee/EEUnitAreaEffectList.h"
#include "../../src/ee/RTSRegionTable.h"

static Test *sTest;

// --- effects of the test's own ------------------------------------------------

const S32 kEffects = 6;
static void *sVirtuals[0x4c / 4];
static Made<EEAreaEffectTemplate> sTemplates[kEffects];
static Made<EEAreaEffect> sEffects[kEffects];

static S32 IndexOf(EEAreaEffect *effect)
{
    for (S32 i = 0; i < kEffects; i++)
        if ((EEAreaEffect *)sEffects[i] == effect)
            return i;
    return -1;
}

static S32 UnitIndex(EEComplexUnit *unit)
{
    for (S32 i = 0; i < kThings; i++)
        if ((EEComplexUnit *)sThings[i] == unit)
            return i;
    return -1;
}

static void Note(const char *what, EEAreaEffect *effect, S32 value)
{
    sTest->Put(what);
    sTest->Put(IndexOf(effect));
    sTest->Put(value);
}

static U32 __fastcall Strength(EEAreaEffect *effect) { return effect->mTemplate->mField_8c; }
static bool __fastcall Against(EEAreaEffect *effect) { return effect->mTemplate->mField_b4; }
static void __fastcall Affect(EEAreaEffect *effect, S32, EEComplexUnit *unit) { Note("affects", effect, UnitIndex(unit)); }
static void __fastcall Show(EEAreaEffect *effect, S32, EEComplexUnit *unit) { Note("shows", effect, UnitIndex(unit)); }
static bool __fastcall Reaches(EEAreaEffect *effect, S32, S32 player, EEComplexUnit *unit, const GE2DPoint &at)
{
    Note("asked", effect, UnitIndex(unit));
    sTest->Put(player);
    sTest->Put(at.GetX());
    return ((UnitIndex(unit) + IndexOf(effect)) & 3) != 0;
}

static void MakeEffects(Test &t)
{
    sTest = &t;
    sVirtuals[4 / 4] = (void *)Affect;
    sVirtuals[8 / 4] = (void *)Reaches;
    sVirtuals[0xc / 4] = (void *)Show;
    sVirtuals[0x18 / 4] = (void *)Strength;
    sVirtuals[0x20 / 4] = (void *)Against;
    for (S32 i = 0; i < kEffects; i++) {
        sTemplates[i].Clear();
        sTemplates[i]->mKind = t.Random(1, 8);
        sTemplates[i]->mShape = t.Random(0, 2);
        sTemplates[i]->mRelation = t.Random(1, 4);
        sTemplates[i]->mRadius = t.RandomFloat(0.0f, 6.0f);
        sTemplates[i]->mField_8c = t.Random(-1, 3);
        sTemplates[i]->mField_b4 = RandomBool(t);
        sEffects[i].Clear();
        *(void ***)(EEAreaEffect *)sEffects[i] = sVirtuals;
        sEffects[i]->mReferenceCount = 100;
        sEffects[i]->mTemplate = sTemplates[i];
        sEffects[i]->mPlayer = t.Random(0, 2);
        sEffects[i]->mLocation.SetX(t.RandomFloat(0.0f, 9.0f));
        sEffects[i]->mLocation.SetY(t.RandomFloat(0.0f, 9.0f));
    }
}

static void PutList(Test &t, UReferenceContainer<EEAreaEffect *> &list)
{
    t.Put((U32)list.mItems.size());
    for (U32 i = 0; i < list.mItems.size(); i++)
        t.Put(IndexOf(list.mItems[i]));
}

static void PutReferences(Test &t)
{
    for (S32 i = 0; i < kEffects; i++)
        t.Put(sEffects[i]->mReferenceCount);
}

// --- the tests ----------------------------------------------------------------

DIFFTEST(AreaEffectTemplateConstruct, "EEAreaEffectTemplate::EEAreaEffectTemplate")
{
    void (EEAreaEffectTemplate::*construct)();
    t.Function(construct);
    while (t.Case(1)) {
        Made<EEAreaEffectTemplate> made;
        memset(&made, 0xcd, sizeof(made));
        (made->*construct)();
        t.Put((char *)&made + 4, sizeof(EEAreaEffectTemplate) - 4);     // but for its vtable
    }
}

DIFFTEST(AreaEffectListAddStronger, "EEUnitAreaEffectList::FUN_00664e0b")
{
    void (EEUnitAreaEffectList::*add)(EEAreaEffect *);
    t.Function(add);
    while (t.Case(3000)) {
        EEUnitAreaEffectList list;
        MakeEffects(t);
        for (S32 i = 0; i < kEffects; i++) {
            (list.*add)(sEffects[t.OneIn(8) ? 0 : i]);
            PutList(t, list);
            PutReferences(t);
        }
    }
}

DIFFTEST(HouseInSquare, "HousesInSquare::FUN_0066457a")
{
    bool (HousesInSquare::*isIn)(EEComplexUnit *) const;
    t.Function(isIn);
    while (t.Case(5000)) {
        U2DRectangle<S32> area;
        MakeWorld(t);
        area.SetLeft(t.Random(0, 5));
        area.SetTop(t.Random(0, 5));
        area.SetRight(area.GetLeft() + t.Random(0, 4));
        area.SetBottom(area.GetTop() + t.Random(0, 4));
        HousesInSquare houses(area, NULL);
        for (S32 i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(0, kSize - 1);
            sThings[i]->mTileY = t.Random(0, kSize - 1);
            t.Put((houses.*isIn)(sThings[i]));
        }
    }
}

DIFFTEST(HouseInCircle, "HousesInCircle::FUN_0066478e")
{
    bool (HousesInCircle::*isIn)(EEComplexUnit *) const;
    t.Function(isIn);
    while (t.Case(5000)) {
        MakeWorld(t);
        U2DPoint<S32> center;
        center.SetXY(t.Random(0, 8), t.Random(0, 8));
        HousesInCircle houses(center, NULL, (float)t.Random(0, 30));
        for (S32 i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(0, kSize - 1);
            sThings[i]->mTileY = t.Random(0, kSize - 1);
            t.Put((houses.*isIn)(sThings[i]));
        }
    }
}

DIFFTEST(PlaceInAreaEffect, "EEAEManager::FUN_00663bc8")
{
    bool (EEAEManager::*isIn)(S32, float, float, U32, bool, UReferenceContainer<EEAreaEffect *> *);
    static Made<EEAEManager> sManager;
    t.Function(isIn);
    while (t.Case(10000)) {
        UReferenceContainer<EEAreaEffect *> active, but;
        S32 i;

        MakeWorld(t);
        MakeEffects(t);
        for (i = 0; i < kEffects; i++) {
            sTemplates[i]->mKind = t.Random(1, 2);
            if (!t.OneIn(5))
                active.Add(sEffects[i]);
            if (t.OneIn(4))
                but.Add(sEffects[i]);
        }
        // the manager's own list is this one for the time of the call
        memcpy(&sManager->mActive, &active, sizeof(active));
        S32 kind = t.Random(1, 2);
        float x = t.RandomFloat(0.0f, 9.0f);
        float y = t.RandomFloat(0.0f, 9.0f);
        U32 player = t.Random(0, 2);
        bool isAgainst = RandomBool(t);
        t.Put((sManager->*isIn)(kind, x, y, player, isAgainst, t.OneIn(3) ? NULL : &but));
    }
}

DIFFTEST(AreaEffectsToUnits, "EEAEManager::FUN_006637b3")
{
    void (EEAEManager::*give)(float, const GE2DPoint &, U32, EEUnitAreaEffectList &, EEComplexUnit *);
    static Made<EEAEManager> sManager;
    static Made<RTSRegionTable<EEComplexUnit *> > sTable;
    t.Function(give);
    while (t.Case(3000)) {
        RTSRegion<EEComplexUnit *> regions[9];
        S32 i;

        MakeWorld(t);
        MakeEffects(t);
        sTable->mRegions = regions;
        sTable->mTilesPerRegion = 3;
        sTable->mTilesInRegion = 9;
        sTable->mWidth = 3;
        sTable->mHeight = 3;
        sMap->mUnitRegions = sTable;
        for (i = 0; i < kThings; i++) {
            sThings[i]->mUnitID = 100 - i;
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mTileX = t.Random(0, kSize - 1);
            sThings[i]->mTileY = t.Random(0, kSize - 1);
            S32 region = sThings[i]->mTileX / 3 * 3 + sThings[i]->mTileY / 3;
            regions[region].mUnits.push_back(sThings[i]);
            if (t.OneIn(3))                                     // one that is in two
                regions[t.Random(0, 8)].mUnits.push_back(sThings[i]);
            new (&sThings[i]->mUnknownf8) EEUnitAreaEffectList;
        }
        {
            EEUnitAreaEffectList effects;
            GE2DPoint at;
            for (i = 0; i < kEffects; i++) {
                if (t.OneIn(2))
                    sTemplates[i]->mKind = kAreaEffectHealing;
                if (t.OneIn(2))
                    effects.Add(sEffects[i]);
            }
            at.SetX(t.RandomFloat(0.0f, 9.0f));
            at.SetY(t.RandomFloat(0.0f, 9.0f));
            float reach = t.RandomFloat(0.0f, 5.0f);
            U32 player = t.Random(0, 2);
            (sManager->*give)(reach, at, player, effects, sThings[t.Random(0, kThings - 1)]);
        }
        for (i = 0; i < kThings; i++) {
            PutList(t, sThings[i]->mUnknownf8);
            sThings[i]->mUnknownf8.~EEUnitAreaEffectList();
        }
        PutReferences(t);
    }
}
