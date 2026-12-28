// All unit classes from the rows of dbobjects: which class each kind of row makes, with
// which physics, and what they get of each other. The base's constructor is replaced on
// both sides; those of the classes above it run.
#include "Watch.h"

#include <typeinfo>

#include "../../src/ee/EEDatabase.h"
#include "../../src/ee/EEPhysicsModel.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/FSPath.h"
#include "../../src/lle/UResourceFile.h"

const S32 kRows = 40;

static Made<EEDbObject> sRows[kRows];
static U32 sFile[2];
static Virtuals sFileFunctions;
static EEUnitClass **sAllClasses;

static void Tell(S32 what, S32 first, S32 second)
{
    sTest->Put(what);
    sTest->Put(first);
    sTest->Put(second);
}
static S32 RowNumber(void *row) { return (S32)((Made<EEDbObject> *)row - sRows); }

static void *__fastcall DeleteFile_(void *file, void *, U32 flags)
{
    Tell(1, file == sFile, flags);
    return file;
}
static S32 __fastcall FindFile_(FSPath *, void *, const UString &name, FSFileSpec *&file)
{
    sTest->Put((const char *)name);
    file = (FSFileSpec *)sFile;
    return keseOK;
}
static S32 __fastcall ReadRows(EEDatabase *, void *, FSFile &file)
{
    Tell(2, (void *)&file == sFile, 0);
    return keseOK;
}
static U32 __fastcall CountRows(EEDatabase *) { return kRows; }
static EEDbObject *__fastcall RowAt(EEDatabase *, void *, U32 index) { return sRows[index]; }
static void __fastcall DeleteRows(EEDatabase *) { Tell(3, 0, 0); }
static EEUnitClass *__fastcall MakeBase(EEUnitClass *made, void *, S32 isComplex, DbObjectRow &row, EEPhysicsModel *model)
{
    memset(made, 0, sizeof(*made));
    ((U32 *)made)[1] = 1;               // references
    made->mIndex = row.index;
    made->mClassType = row.classType;
    made->mNameString = row.index * 7 % 31;
    Tell(4, isComplex, row.index);
    sTest->Put((U32)model);
    return made;
}
static void __fastcall AddClass(EEUnitClass *unitClass)
{
    sTest->Put(5);
    if (unitClass == NULL)
        return;
    sTest->Put(typeid(*unitClass).name());
    sTest->Put(unitClass->mIndex);
    unitClass->Reference();
    sAllClasses[unitClass->mIndex] = unitClass;
}
static void __cdecl Add(EEUnitClass *unitClass) { AddClass(unitClass); }
static bool __fastcall IsInSet(EEUnitSetManager *, void *, S32 unitClass, S32 set)
{
    Tell(6, unitClass, set);
    return sTest->OneIn(2);
}
static S32 __fastcall NameOf(UResourceFile *, void *, S32 id, UWideString &text)
{
    char name[] = { (char)('a' + id % 26), (char)('a' + id / 26), 0 };

    text = name;
    return keseOK;
}
static S32 IndexOf(const EEUnitClass *unitClass) { return unitClass == NULL ? -1 : (S32)unitClass->mIndex; }

DIFFTEST(UnitClassesMade, "EEUnitClass::FUN_0062188d")
{
    void (*make)();
    EEPhysicsModel **models;
    std::vector<U32> *sorted;
    S32 i;
    HMODULE engine = GetModuleHandle("Low-Level Engine.dll");

    t.Function(make);
    t.Find("EEUnitClass::DAT_009418a0", sAllClasses);
    t.Find("EEPhysicsModel::DAT_00919bd0", models);
    t.Find("EEUnitClass::DAT_00941890", sorted);
    sTest = &t;
    Replace((U32)GetProcAddress(engine, "?FindFile@FSPath@@QAEJABVUString@@AAPAVFSFileSpec@@@Z"), (void *)FindFile_);
    Replace((U32)GetProcAddress(engine, "?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z"), (void *)NameOf);
    Replace(t, "EEDatabase::FUN_004d0825", (void *)ReadRows);
    Replace(t, "EEDatabase::FUN_004d080b", (void *)CountRows);
    Replace(t, "EEDatabase::FUN_004d07e0", (void *)RowAt);
    Replace(t, "EEDatabase::FUN_004d08f0", (void *)DeleteRows);
    Replace(t, "??0EEUnitClass@@QAE@JAAUDbObjectRow@@PAVEEPhysicsModel@@@Z", (void *)MakeBase);
    Replace(t, "EEUnitClass::FUN_0062251a", (void *)Add);
    Replace(t, "EEUnitSetManager::FUN_004a7618", (void *)IsInSet);
    sFileFunctions.Fill((void *)DeleteFile_);
    sFileFunctions.Give(&sFile);
    for (i = 0; i < kPhysicsModelCount; i++)
        models[i] = (EEPhysicsModel *)(100 + i);
    while (t.Case(200)) {
        for (i = 0; i < (S32)kUnitClassCount; i++)
            sAllClasses[i] = (EEUnitClass *)sClasses[0];        // it empties the table
        for (i = 0; i < kRows; i++) {
            DbObjectRow &row = sRows[i]->mRow;

            sRows[i].Clear();
            row.index = t.OneIn(12) ? -1 : i;
            row.inGame = !t.OneIn(8);
            row.classType = t.Random(-1, kClassTypeCount);
        }
        for (i = 0; i < kRows; i++) {                           // others' numbers, of those that are made
            DbObjectRow &row = sRows[i]->mRow;
            S32 *others[] = { &row.field_dc, &row.field_324, &row.field_328, &row.field_384 };

            for (S32 j = 0; j < 4; j++) {
                S32 other = t.Random(-1, kRows - 1);
                const DbObjectRow &its = sRows[other < 0 ? 0 : other]->mRow;

                if (other <= 0 || (its.inGame && its.index != -1 && its.classType >= 0 && its.classType < kClassTypeCount))
                    *others[j] = other;
            }
        }
        sorted->clear();
        for (i = 0; i < kRows; i++) {
            const DbObjectRow &row = sRows[i]->mRow;

            if (row.inGame && row.index != -1 && row.classType >= 0 && row.classType < kClassTypeCount)
                sorted->push_back(i);
        }
        make();
        for (i = 0; i < (S32)sorted->size(); i++)
            t.Put((*sorted)[i]);
        for (i = 0; i < (S32)kUnitClassCount; i++) {
            const EEUnitClass *unitClass = sAllClasses[i];

            t.Put(unitClass != NULL);
            if (unitClass == NULL)
                continue;
            t.Put(((U32 *)unitClass)[1]);
            t.Put(IndexOf(unitClass->mField_dc));
            t.Put(IndexOf(unitClass->mField_324));
            t.Put(IndexOf(unitClass->mField_328));
            t.Put(IndexOf(unitClass->mField_384));
            t.Put(unitClass->mIsInSet9);
            t.Put(unitClass->mIsInSet38);
            t.Put(unitClass->mIsInSet6e);
            t.Put(unitClass->mIsInSet71);
            t.Put(unitClass->mIsInSet81);
            t.Put(unitClass->mIsInSet8a);
            t.Put(unitClass->mIsInSet86);
        }
        for (i = 0; i < (S32)kUnitClassCount; i++)
            sAllClasses[i] = NULL;
    }
}
