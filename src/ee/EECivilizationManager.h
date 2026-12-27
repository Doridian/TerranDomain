// EECivilizationManager: the civilizations that the game brings, and their bonuses (from RTTI)
#ifndef EE_EECIVILIZATIONMANAGER_H
#define EE_EECIVILIZATIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "DbRows.h"

#include <vector>

class FSFileSpec;

class EECivilizationManager {
public:
    EECivilizationManager();
    virtual ~EECivilizationManager();

    S32 FUN_00669292(FSFileSpec &file);         // reads dbpremadecivs.dat
    S32 FUN_0066932b(FSFileSpec &file);         // reads the other table

    // these are our names
    U32 FUN_0056b36e() const;                           // how many
    U32 GetCount() const { return mCivilizations.size(); }          // the same
    const DbPremadeCivRow &GetCivilization(U32 index) const { return mCivilizations[index]; }
    const std::vector<DbPremadeCivRow> &GetCivilizations() const { return mCivilizations; }

    U32 mUnknown4[0xe38];                               // 4
    std::vector<DbPremadeCivRow> mCivilizations;        // 38e4 (our name)
    std::vector<U32> mUnknown38f4;                      // 38f4
    U32 mUnknown3904;                                   // 3904
};

ASSERT_SIZE(EECivilizationManager, 0x3908);

extern EECivilizationManager DAT_00913bd8;

#endif
