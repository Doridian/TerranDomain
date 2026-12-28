// What a technology's effects do to the numbers of a player's classes and to
// his units, on classes and units that are made up here.
#include "../difftest/Difftest.h"

#include "Replace.h"

#define private public
#define protected public
#include "../../src/ee/EEComplexUnit.h"
#include "../../src/ee/EEEvent.h"
#include "../../src/ee/EEGameVariant.h"
#include "../../src/ee/EEPlayer.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitClassUpgrade.h"
#include "../../src/ee/EEWorld.h"

const U32 kClasses = 4;
const U32 kUnits = 10;

template <class T>
class Made {
public:
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }

private:
    U32 mBytes[(sizeof(T) + 3) / 4];
};

static Made<EEPlayer> sPlayer;
static Made<EEUnitClass> sClasses[kClasses];
static Made<EEUnitClassUpgrade> sUpgrades[kClasses];
static Made<EEComplexUnit> sUnits[kUnits];
static Test *sTest;

static void Note(const char *what, void *unit)
{
    sTest->Put(what);
    sTest->Put((S32)((Made<EEComplexUnit> *)unit - sUnits));
}
static void __fastcall StopsSeeing(void *unit) { Note("stops", unit); }
static void __fastcall StartsSeeing(void *unit) { Note("starts", unit); }
static void __fastcall AreaEffects(void *unit) { Note("area", unit); }
static void __fastcall SetHitPoints(EEUnit *unit, S32, S32 hitPoints)
{
    Note("hit points", unit);
    sTest->Put(hitPoints);
    unit->mHitPoints = hitPoints;
}
static float __fastcall Share(void *, S32, S32 unitClass) { return unitClass * 0.07f; }
static void InSet(S32 set, std::vector<EEUnitClass *> &classes)
{
    for (U32 i = 0; i < kClasses; i++) {
        if (set >> i & 1)
            classes.push_back(sClasses[i]);
    }
}

DIFFTEST(EventAttribute, "FUN_005ba67e")
{
    static void *sVirtuals[0x80];
    static U32 sVariant[0x40];
    S32 (*change)(DbEffectRow *, U32, EEPlayer *);
    std::vector<EEGameVariant *> *variants;
    EEUnitClass **classes;
    t.Function(change);
    t.Find("EEGameVariant::DAT_008cf528", variants);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    sVirtuals[0xc / 4] = (void *)StartsSeeing;
    sVirtuals[0x24 / 4] = (void *)StopsSeeing;
    Replace(t, "EEComplexUnit::FUN_005f17af", (void *)AreaEffects);
    Replace(t, "EEUnit::FUN_00616f30", (void *)SetHitPoints);
    Replace(t, "EEGameVariant::FUN_0040f834", (void *)Share);
    Replace(t, "EEUnitClass::FUN_00620f1e", (void *)InSet);
    new (variants) std::vector<EEGameVariant *>;
    variants->push_back((EEGameVariant *)sVariant);
    while (t.Case(40000)) {
        EEWorld &world = EEWorld::DAT_00918300;
        DbEffectRow effect;
        U32 i, j;

        memset(&world, 0, sizeof(world));
        EEWorld::DAT_00918300.mOptions.mGameVariant = 0;
        world.mUnknownb98 = t.OneIn(5);
        world.mPlayers[2] = sPlayer;
        sPlayer.Clear();
        sPlayer->mPlayerNumber = 2;
        new (&sPlayer->mUpgrades) std::vector<EEUnitClassUpgrade *>;
        new (&sPlayer->mWaiting) std::vector<RTSUnit *>;
        for (i = 0; i < kClasses; i++) {
            sClasses[i].Clear();
            U32 *numbers = (U32 *)(EEUnitClass *)sClasses[i];

            classes[i] = sClasses[i];
            sClasses[i]->mIndex = i;
            sClasses[i]->mRange = t.RandomFloat(0.0f, 20.0f);
            sClasses[i]->mAreaEffect = t.RandomFloat(0.0f, 5.0f);
            sClasses[i]->mLineOfSight = t.RandomFloat(0.0f, 20.0f);
            sClasses[i]->mSpeed = t.RandomFloat(0.1f, 5.0f);
            sClasses[i]->mReloadTime = t.Random(0, 4000);
            sClasses[i]->mAttack = t.Random(0, 100);
            sClasses[i]->mFlightTime = t.Random(0, 90000);
            sClasses[i]->mLeadership = t.Random(0, 50);
            sClasses[i]->mHitPoints = t.Random(0, 900);
            sClasses[i]->mField_38c = t.Random(0, 50);
            for (j = 0; j < 6; j++)
                sClasses[i]->mArmor[j] = t.Random(0, 40);
            for (j = 0; j < 7; j++)
                sClasses[i]->mTimes[j] = t.Random(0, 9000);
            sUpgrades[i].Clear();
            numbers = (U32 *)(EEUnitClassUpgrade *)sUpgrades[i];
            for (j = 0x84 / 4; j < 0xfc / 4; j++)
                *(float *)&numbers[j] = t.RandomFloat(0.1f, 30.0f);
            for (j = 0xfc / 4; j < 0x154 / 4; j++)
                numbers[j] = t.OneIn(8) ? 0 : t.Random(0, 900);
            sUpgrades[i]->mUnitClass = sClasses[i];
            sPlayer->mUpgrades.push_back(sUpgrades[i]);
        }
        EEComplexUnit *last = NULL;
        for (i = 0; i < kUnits; i++) {
            sUnits[i].Clear();
            *(void ***)(EEComplexUnit *)sUnits[i] = sVirtuals;
            sUnits[i]->mClass = sClasses[t.Random(0, kClasses - 1)];
            sUnits[i]->mComplexUnit = t.OneIn(5) ? NULL : (EEComplexUnit *)sUnits[i];
            sUnits[i]->mHitPoints = t.OneIn(5) ? 0 : t.Random(-3, 900);
            sUnits[i]->mFlightTime = t.OneIn(5) ? 0 : t.Random(-3, 90000);
            sUnits[i]->mUnknown340 = !t.OneIn(4);
            if (t.OneIn(3)) {
                sPlayer->mWaiting.push_back(sUnits[i]);
            } else {
                sUnits[i]->mNext = last;
                last = sUnits[i];
            }
        }
        sPlayer->mFirstUnit = last;
        memset(&effect, 0, sizeof(effect));
        effect.attribute = t.Random(1, 43);
        effect.object = t.OneIn(3) ? -1 : t.Random(0, kClasses - 1);
        effect.unitSet = t.OneIn(5) ? -1 : t.Random(0, 15);
        effect.behavior = t.Random(0, 99);
        switch (t.Random(0, 3)) {
        case 0:
            effect.add = t.RandomFloat(-20.0f, 50.0f);
            break;
        case 1:
            effect.multiply = t.RandomFloat(-0.5f, 1.5f);
            break;
        case 2:
            effect.set = t.RandomFloat(0.0f, 100.0f);
            break;
        }
        t.Put(change(&effect, 2, t.OneIn(2) ? NULL : (EEPlayer *)sPlayer));
        for (i = 0; i < kClasses; i++) {
            U32 *numbers = (U32 *)(EEUnitClassUpgrade *)sUpgrades[i];

            for (j = 0x84 / 4; j < 0x164 / 4; j++)
                t.Put(numbers[j]);
        }
        for (i = 0; i < kUnits; i++) {
            t.Put(sUnits[i]->mHitPoints);
            t.Put(sUnits[i]->mFlightTime);
        }
        t.Put(sPlayer->mUnknowna38);
        t.Put(sPlayer->mUnknownb20);
        t.Put(sPlayer->mUnknownb40);
    }
}
