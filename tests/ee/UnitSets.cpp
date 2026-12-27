// The sets of units: a made-up table is read, and each class is looked for in each of its sets.
#include "Replace.h"

#include <string.h>

#define private public
#include "../../src/ee/DbRows.h"
#include "../../src/ee/EEUnitClass.h"
#include "../../src/ee/EEUnitSet.h"
#undef private
#include "../../src/lle/FSMemoryFile.h"

const S32 kSets = 12;
const U32 kClasses = 24;                // few, so that they are in many sets
const S32 kFamilies = 0x3b;             // two more than there are

static S32 SetIndex(EEUnitSetManager *manager, EEUnitSet *set)
{
    for (U32 i = 0; i < manager->mSets.size(); i++) {
        if (set != NULL && manager->mSets[i] == set)
            return i;
    }
    return set == NULL ? -1 : -2;
}

typedef S32 (EEUnitSetManager::*ReadSets)(FSFile &);
typedef bool (EEUnitSet::*AskSet)(U32);

static void AskSets(Test &t, ReadSets read, AskSet isInIt)
{
    EEUnitClass **classes;
    static U32 sClasses[kClasses][sizeof(EEUnitClass) / 4 + 1];
    static U32 sManager[sizeof(EEUnitSetManager) / 4];
    t.Find("EEUnitClass::DAT_009418a0", classes);

    while (t.Case(1500)) {
        FSMemoryFile file(0x1000, true, 0x1000);
        EEUnitSetManager *manager = (EEUnitSetManager *)sManager;
        S32 count = t.Random(0, kSets);
        S32 length = 0;
        U32 i;

        memset(sManager, 0, sizeof(sManager));
        for (i = 0; i < kClasses; i++) {
            ((EEUnitClass *)sClasses[i])->mFamily = t.Random(1, 6);
            classes[i] = t.OneIn(6) ? NULL : (EEUnitClass *)sClasses[i];
        }
        if (t.OneIn(12))
            count = 0;                  // a file without even the number of rows
        else
            file.Write((U32)count);
        for (S32 row = 0; row < count; row++) {
            DbUnitSetRow data;
            S32 j;
            bool hasFamilies = t.OneIn(2);
            bool hasClasses = t.OneIn(2);
            U32 written;

            memset(&data, 0, sizeof(data));
            sprintf(data.name, "set %d", (int)row);
            data.index = t.OneIn(6) ? t.Random(-1, 0) : row + 1;
            for (j = 0; j < 8; j++) {
                data.families[j] = !hasFamilies || t.OneIn(3) ? t.Random(-1, 0) : t.OneIn(8) ? t.Random(7, kFamilies)
                                                                                           : t.Random(1, 6);
                data.objects[j] = !hasClasses || t.OneIn(3) ? t.Random(-1, 0) : t.Random(1, kClasses - 1);
            }
            // only sets before it, so that none is in itself
            data.field_ac = t.OneIn(2) ? t.Random(-1, 0) : t.OneIn(4) ? count + t.Random(0, 2) : t.Random(0, row);
            data.field_b0 = t.OneIn(2) ? t.Random(-1, 0) : t.OneIn(4) ? count + t.Random(0, 2) : t.Random(0, row);
            if (data.field_ac == row)
                data.field_ac = 0;
            if (data.field_b0 == row)
                data.field_b0 = 0;
            data.field_b4 = t.OneIn(2);
            file.Write((unsigned char *)&data, sizeof(data), written);
        }
        file.GetPosition(length);
        file.SetPosition(0, 0, false);
        t.Put((manager->*read)(file));
        t.Put((S32)manager->mSets.size());
        for (i = 0; i < manager->mSets.size(); i++) {
            EEUnitSet *set = manager->mSets[i];

            t.Put(set == NULL);
            if (set == NULL)
                continue;
            t.Put((S32)set->mFamilies.size());
            t.Put((S32)set->mClasses.size());
            t.Put(set->mHasFamilies);
            t.Put(set->mUnknown39);
            t.Put((S32)set->mName.GetLength());
            t.Put(SetIndex(manager, set->mIncluded));
            t.Put(SetIndex(manager, set->mExcluded));
            for (U32 unitClass = 1; unitClass < kClasses; unitClass++)
                t.Put((set->*isInIt)(unitClass));
        }
    }
    for (U32 i = 0; i < kClasses; i++)
        classes[i] = NULL;
}

DIFFTEST(UnitSets, "EEUnitSetManager::FUN_0052c0a3")
{
    ReadSets read;
    AskSet isInIt;
    t.Function(read);
    t.Find("EEUnitSet::FUN_0052bfa4", isInIt);
    AskSets(t, read, isInIt);
}

DIFFTEST(InUnitSet, "EEUnitSet::FUN_0052bfa4", "EEUnitSet::FUN_0052bf1a")
{
    ReadSets read;
    AskSet isInIt;
    t.Function(isInIt);
    t.Find("EEUnitSetManager::FUN_0052c0a3", read);
    AskSets(t, read, isInIt);
}
