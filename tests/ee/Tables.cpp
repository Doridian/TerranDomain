// The loaders of the rule tables, with tables made up here.
#include "TableFile.h"

#define private public
#include "../../src/ee/DbCPBehavior.h"
#include "../../src/ee/DbFamily.h"
#include "../../src/ee/DbRows.h"
#include "../../src/ee/EEAnimal.h"
#include "../../src/ee/EEEvent.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEUCUpgradeTable.h"

typedef S32 (*Loader)(FSFileSpec &);

void SetUp()
{
}

// --- animals

enum { kGraphicCount = 6 };

static void PutAnimal(Test &t, const EEAnimal *animal, const std::vector<EEGraphicObject *> &graphics)
{
    U32 i;
    U32 j;

    t.Put(animal->mField_88.size());
    for (i = 0; i < animal->mField_88.size(); i++)
        t.Put(animal->mField_88[i]);
    t.Put(animal->mGraphics.size());
    for (i = 0; i < animal->mGraphics.size(); i++) {
        for (j = 0; j < graphics.size() && graphics[j] != animal->mGraphics[i]; j++)
            ;
        t.Put(j);
    }
    for (j = 0; j < graphics.size() && graphics[j] != animal->mGraphic; j++)
        ;
    t.Put(animal->mGraphic == NULL ? 100 : j);
    // the rest is numbers
    t.Put(&animal->mField_9c, sizeof(*animal) - offsetof(EEAnimal, mField_9c));
}

DIFFTEST(AnimalCreate, "EEAnimal::Create")
{
    Loader create;
    void (*deleteAll)();
    std::vector<EEAnimal *> *animals;
    std::vector<EEGraphicObject *> *graphics;
    t.Function(create);
    t.Find("EEAnimal::DeleteAll", deleteAll);
    t.Find("EEAnimal::DAT_008cfa38", animals);
    t.Find("EEGraphicObject::DAT_008d1d68", graphics);

    // graphics that are loaded already, so that a reference only counts
    static char sGraphics[kGraphicCount][sizeof(EEGraphicObject)];
    memset(sGraphics, 0, sizeof(sGraphics));
    U32 i;
    for (i = 0; i < kGraphicCount; i++) {
        EEGraphicObject *graphic = (EEGraphicObject *)sGraphics[i];
        graphic->mReferenceCount = 100000;
        graphics->push_back(i == 3 ? NULL : graphic);
    }

    while (t.Case(200)) {
        TableFile file(t, "animals.dat");
        U32 count = t.Random(0, 12);
        file.Add(count);
        for (i = 0; i < count; i++) {
            DbAnimalRow row;
            RandomRow(t, row);
            row.field_9c = t.RandomFloat();
            row.field_c0 = t.RandomFloat();
            row.field_c4 = t.RandomFloat();
            row.field_d8 = t.RandomFloat();
            row.field_88 = t.Random(-1, 2);
            row.field_8c = t.Random(-1, 2);
            row.field_90 = t.Random(-1, 2);
            row.field_94 = t.Random(-1, 2);
            // also -1 for none, and too high
            row.field_e4 = t.Random(-1, kGraphicCount);
            row.field_e8 = t.Random(-1, kGraphicCount);
            row.field_ec = t.Random(-1, kGraphicCount);
            row.field_f0 = t.Random(-1, kGraphicCount);
            file.Add(&row, sizeof(row));
        }
        // it empties the table first
        t.Put(create(file.Spec()));
        t.Put(animals->size());
        for (i = 0; i < animals->size(); i++)
            PutAnimal(t, (*animals)[i], *graphics);
        for (i = 0; i < kGraphicCount; i++)
            t.Put(((EEGraphicObject *)sGraphics[i])->mReferenceCount);
        if (t.OneIn(3)) {
            deleteAll();
            for (i = 0; i < kGraphicCount; i++)
                t.Put(((EEGraphicObject *)sGraphics[i])->mReferenceCount);
        }
    }
}

// --- the computer player's behaviours

DIFFTEST(CPBehavior, "FUN_004d070e")
{
    Loader load;
    DbCPBehaviorRow *rows;
    t.Function(load);
    t.Find("DAT_008cfa80", rows);
    while (t.Case(300)) {
        TableFile file(t, "behavior.dat");
        U32 count = t.Random(0, 20);
        file.Add(count);
        for (U32 i = 0; i < count; i++) {
            DbCPBehaviorRow row;
            RandomRow(t, row);
            row.index = t.OneIn(4) ? 48 : t.Random(-2, kCPBehaviorCount - 1);
            row.c = t.OneIn(2) ? t.RandomFloat() : t.RandomFloat(-10.0f, 10.0f);
            file.Add(&row, sizeof(row));
        }
        t.Put(load(file.Spec()));
        t.Put(rows, kCPBehaviorCount * sizeof(*rows));
    }
}

// --- upgrades

DIFFTEST(UpgradeCreate, "EEUCUpgradeTable::Create")
{
    Loader create;
    void (*deleteAll)();
    std::vector<EEUCUpgradeTable *> *tables;
    t.Function(create);
    t.Find("EEUCUpgradeTable::DeleteAll", deleteAll);
    t.Find("EEUCUpgradeTable::DAT_008d2028", tables);
    while (t.Case(300)) {
        U32 i;
        TableFile file(t, "upgrade.dat");
        U32 count = t.Random(0, 12);
        file.Add(count);
        for (i = 0; i < count; i++) {
            DbUpgradeRow row;
            RandomRow(t, row);
            for (float *value = &row.stepAttack; value <= &row.costTransport; value++)
                *value = t.RandomFloat();
            row.index = t.Random(-1, 5);
            *(unsigned char *)&row.field_ec = (unsigned char)t.Random(0, 2);
            file.Add(&row, sizeof(row));
        }
        t.Put(create(file.Spec()));
        t.Put(tables->size());
        for (i = 0; i < tables->size(); i++) {
            EEUCUpgradeTable *table = (*tables)[i];
            t.Put(table != NULL);
            if (table != NULL)
                t.Put(&table->mUpgrades, sizeof(*table) - offsetof(EEUCUpgradeTable, mUpgrades));
        }
        deleteAll();
    }
}

// --- events

DIFFTEST(EventCreate, "EEEvent::Create")
{
    void (*create)(FSFileSpec &, FSFileSpec &);
    EEEvent *events;
    DbEffectRow *effects;
    t.Function(create);
    t.Find("EEEvent::DAT_0093b1b8", events);
    t.Find("DAT_00919e70", effects);
    while (t.Case(8)) {
        U32 i;
        U32 j;
        TableFile effectFile(t, "effects.dat");
        for (i = 0; i < kEffectCount; i++) {
            DbEffectRow row;
            RandomRow(t, row);
            effectFile.Add(&row, sizeof(row));
        }
        TableFile eventFile(t, "events.dat");
        for (i = 0; i < kEventCount; i++) {
            DbEventRow row;
            RandomRow(t, row);
            U32 count = t.OneIn(3) ? 0 : t.Random(1, 9);
            eventFile.Add(&row, sizeof(row));
            eventFile.Add(count);
            for (j = 0; j < count; j++)
                eventFile.Add(t.Random());
        }
        create(eventFile.Spec(), effectFile.Spec());
        t.Put(effects, kEffectCount * sizeof(*effects));
        for (i = 0; i < kEventCount; i++) {
            t.Put(events[i].mValue);
            t.Put(events[i].mEffectCount);
            t.Put(events[i].mEffects != NULL);
            if (events[i].mEffects != NULL)
                t.Put(events[i].mEffects, events[i].mEffectCount * sizeof(U32));
            operator delete(events[i].mEffects);
        }
    }
}

DIFFTEST(EffectOnFloat, "FUN_005b9e98")
{
    double (*amount)(float, float, DbEffectRow *);
    t.Function(amount);
    while (t.Case(10000)) {
        DbEffectRow row;
        float base = t.RandomFloat(-1000.0f, 1000.0f);
        float now = t.RandomFloat(-1000.0f, 1000.0f);
        row.add = t.OneIn(2) ? 0.0f : t.RandomFloat(-10.0f, 10.0f);
        row.multiply = t.OneIn(2) ? 0.0f : t.RandomFloat(-10.0f, 10.0f);
        row.set = t.OneIn(2) ? 0.0f : t.RandomFloat(-10.0f, 10.0f);
        t.Put(amount(base, now, &row));
    }
}

DIFFTEST(EffectOnInteger, "FUN_005b9ee6")
{
    S32 (*amount)(S32, S32, DbEffectRow *);
    t.Function(amount);
    while (t.Case(10000)) {
        DbEffectRow row;
        S32 base = t.Random(-100000, 100000);
        S32 now = t.Random(-100000, 100000);
        row.add = t.OneIn(2) ? 0.0f : t.RandomFloat(-10.0f, 10.0f);
        row.multiply = t.OneIn(2) ? 0.0f : t.RandomFloat(-10.0f, 10.0f);
        row.set = t.OneIn(2) ? 0.0f : t.RandomFloat(-10.0f, 10.0f);
        t.Put(amount(base, now, &row));
    }
}

// --- families

static void PutFamilies(Test &t, float **table, U32 rows)
{
    t.Put(table != NULL);
    for (U32 i = 0; table != NULL && i < rows; i++)
        t.Put(table[i], kFamilyColumns * sizeof(float));
}

DIFFTEST(Families, "FUN_004d5ff9")
{
    Loader load;
    float ***tables[3];
    U32 *rows;
    U32 *columns;
    t.Function(load);
    t.Find("DAT_008d200c", tables[0]);
    t.Find("DAT_008d2008", tables[1]);
    t.Find("DAT_008d2010", tables[2]);
    t.Find("DAT_008d2014", rows);
    t.Find("DAT_008d2018", columns);
    while (t.Case(100)) {
        U32 i;
        TableFile file(t, "family.dat");
        U32 count = t.OneIn(5) ? kMaxFamilies + t.Random(0, 1) : t.Random(0, 10);
        file.Add(count);
        for (i = 0; i < count; i++) {
            DbFamilyRow row;
            RandomRow(t, row);
            for (U32 j = 0; j < kFamilyColumns; j++)
                row.damagePercent[j] = t.OneIn(20) ? (S32)t.Random() : t.Random(0, 300);
            file.Add(&row, sizeof(row));
        }
        t.Put(load(file.Spec()));
        t.Put(*rows);
        t.Put(*columns);
        for (i = 0; i < 3; i++)
            PutFamilies(t, *tables[i], *rows);
    }
}
