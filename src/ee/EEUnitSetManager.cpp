// EEUnitSetManager: which sets a kind of unit is in, db\dbunitset.dat.
#include "../lle/FSFile.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEUnitClass.h"
#include "EEUnitSet.h"

const U32 kNumFamilies = 0x39;
const U32 kNumClasses = 0x300;

EEUnitSet::EEUnitSet()
{
    FUN_0052bf71();
}

EEUnitSet::~EEUnitSet() {}

void EEUnitSet::FUN_0052beed(U32 family)
{
    if (family > 0 && family < kNumFamilies) {
        mFamilies.insert(family);
        mHasFamilies = true;
    }
}

void EEUnitSet::FUN_0052bf1a(U32 unitClass)
{
    if (unitClass != 0)
        mClasses.insert(unitClass);
}

void EEUnitSet::FUN_0052bf39(EEUnitSetFunctor *functor)
{
    bool goesOn = true;

    for (U32 i = 1; i != kNumClasses; i++) {
        if (!goesOn)
            break;
        if (FUN_0052bfa4(i))
            goesOn = (*functor)(i);
    }
}

void EEUnitSet::FUN_0052bf71()
{
    mFamilies.clear();
    mClasses.clear();
    mHasFamilies = false;
    mName = "";
    mIncluded = NULL;
    mExcluded = NULL;
    mUnknown39 = false;
}

bool EEUnitSet::FUN_0052bfa4(U32 unitClass)
{
    if (mFamilies.size() != 0 || mClasses.size() != 0) {
        bool isListed = false;
        EEUnitClass *theClass = EEUnitClass::FUN_005e7c16(unitClass);

        if (theClass != NULL) {
            bool hasFamily = mFamilies.find(theClass->mFamily) != mFamilies.end();
            bool hasClass = mClasses.find(unitClass) != mClasses.end();

            // with families, the classes are those of them that aren't in it
            isListed = mHasFamilies ? hasFamily && !hasClass : hasClass;
        }
        if (!isListed && (mIncluded == NULL || !mIncluded->FUN_0052bfa4(unitClass)))
            return false;
    }
    if (mExcluded != NULL && mExcluded->FUN_0052bfa4(unitClass))
        return false;
    return true;
}

EEUnitSetManager::~EEUnitSetManager()
{
    for (U32 i = 0; i < mSets.size(); i++)
        delete mSets[i];
}

S32 EEUnitSetManager::FUN_0052c0a3(FSFile &file)
{
    std::vector<SetLinks_0052c0a3> links;
    U32 count = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == 0) {
        for (U32 i = 0; i < count; i++) {
            DbUnitSetRow row;
            EEUnitSet *set;
            U32 read;

            memset(&row, 0, sizeof(row));
            result = DbReadRow(file, row, read);
            if (row.index > 0) {
                U32 j;

                set = new EEUnitSet;
                set->mName = UWideString(row.name);
                set->mUnknown39 = row.field_b4;
                links.push_back(SetLinks_0052c0a3(row.field_ac, row.field_b0));
                for (j = 0; j < 8; j++)
                    set->FUN_0052beed(row.families[j]);
                for (j = 0; j < 8; j++) {
                    if (row.objects[j] > 0)
                        set->FUN_0052bf1a(row.objects[j]);
                }
            } else {
                set = NULL;
                links.push_back(SetLinks_0052c0a3());
            }
            mSets.push_back(set);
        }
    }
    file.Close();
    for (U32 i = 0; i < count; i++) {
        if (links[i].mIncluded > 0 && links[i].mIncluded < (S32)mSets.size())
            mSets[i]->mIncluded = mSets[links[i].mIncluded];
        if (links[i].mExcluded > 0 && links[i].mExcluded < (S32)mSets.size())
            mSets[i]->mExcluded = mSets[links[i].mExcluded];
    }
    return result;
}

bool EEUnitSetManager::FUN_004a7618(S32 object, S32 set)
{
    return mSets[set] != NULL ? mSets[set]->FUN_0052bfa4(object) : false;
}
