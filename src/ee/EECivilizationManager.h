// EECivilizationManager: the civilizations that the game brings, and the bonuses that one can have (from RTTI)
#ifndef EE_EECIVILIZATIONMANAGER_H
#define EE_EECIVILIZATIONMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "DbRows.h"
#include "EEUnitSet.h"

#include <vector>

class EECBUIListBox;
class EEPlayer;
class EEUnitClassUpgrade;
class FSFile;
class FSFileSpec;
class UWideString;

const U32 kBonusCategoryCount = 35;             // rows of dbcivilization.dat (our name)
#ifdef PORT
const S32 kFirstPower = 38;                     // the kinds from here on are powers (aoc/Powers.h)
#define kBonusKindCount (IsConquest() ? 61 : 38)        // as below
#else
const S32 kBonusKindCount = 38;                 // from 1 on, so 37 (our name)
#endif

// What a bonus changes, from what EECivilizationManager::FUN_00669b64 does. The other kinds do nothing. The names are ours.
enum {
    kBonusAttack = 1,
    kBonusHitPoints = 2,
    kBonusReloadTime = 3,
    kBonusArmor = 4,                            // all six
    kBonusRange = 5,                            // and the line of sight
    kBonusSpeed = 6,
    kBonusFlightTime = 7,
    kBonusAreaEffect = 8,
    kBonusTime3 = 9,                            // EEUnitClassUpgrade::mTimes[5], and [4], not for fishing boats
    kBonusTime0 = 10,
    kBonusTime2 = 11,
    kBonusTime6 = 12,
    kBonusTime1 = 13,
    kBonusTime4 = 14,
    kBonusUnknown94 = 15,
    kBonusUnknowna34 = 16,                      // the player's
    kBonusFishingTime = 17,                     // mTimes[4], for fishing boats only
    kBonusRepairRate = 18,
    kBonusUnknown84 = 19,
    kBonusUnknowna3c = 20,                      // the player's
    kBonusPopulation = 21,                      // the player's
    kBonusCost = 23
};

// What's done with each bonus there is
class EECMUpgradeFunctor {
public:
    virtual bool operator()(unsigned short bonus, U32 category, U32 kind) = 0;      // false: no more
};

// Collects them all
class EECMGetUpgrades : public EECMUpgradeFunctor {
public:
    virtual bool operator()(unsigned short bonus, U32 category, U32 kind);

    std::vector<unsigned short> mBonuses;       // 4 (our name)
};

// By their place in the table
class EECMPremadeCivSorter {
public:
    virtual ~EECMPremadeCivSorter() {}

    bool operator()(const DbPremadeCivRow &left, const DbPremadeCivRow &right) const { return left.index < right.index; }
};

// Gives a player a bonus for a class of units
class EECBProcessUpgrade : public EEUnitSetFunctor {
public:
    EECBProcessUpgrade(U32 player, U32 kind, float amount);

    virtual bool operator()(U32 unitClass);

    // our names
    EEPlayer *mPlayer;                          // 4
    U32 mKind;                                  // 8
    float mAmount;                              // c
};

ASSERT_SIZE(EECBProcessUpgrade, 0x10);

// A bonus is a number: its category times 64, and its kind (FUN_00669a55)
class EECivilizationManager {
public:
    EECivilizationManager();
    virtual ~EECivilizationManager();

    void FUN_00669263(const DbCivilizationRow &row);    // one more
    S32 FUN_00669292(FSFileSpec &file);         // reads dbcivilization.dat
    S32 FUN_0066932b(FSFileSpec &file);         // reads dbpremadecivs.dat
    S32 FUN_0066952c(unsigned short bonus);     // what one of its category before it adds to its cost
    U32 FUN_00669557(unsigned short bonus, const std::vector<unsigned short> &bonuses);    // how many are of its category
    void FUN_006695b2(std::vector<DbPremadeCivRow> &civilizations);
    void FUN_006695fe(std::vector<DbPremadeCivRow> &civilizations, S32 epochsString);      // those of some epochs
    void FUN_00669654(EECBUIListBox *list);    // shows them, by their epochs
    // whether it is one of the game's, unchanged, and the string with its name
    bool FUN_0066987e(const UWideString &name, const UWideString &nameInFile, const std::vector<unsigned short> &bonuses,
                      S32 *nameString);
    bool FUN_0066994b(U32 category, S32 *nameString);
    void FUN_0066996b(EECMUpgradeFunctor &functor);     // for each bonus
    bool FUN_0066998e(U32 category, EECMUpgradeFunctor &functor);
    bool FUN_006699d1(unsigned short bonus, float *amount, float *cost);
    bool FUN_006699f0(U32 category, U32 kind, float *amount, float *cost);
    bool FUN_00669a32(U32 category, DbCivilizationRow **row);
    U32 FUN_00669a55(U32 category, unsigned char kind);
    void FUN_00669a6a(unsigned short bonus, U32 *category, U32 *kind);
    std::vector<unsigned short> FUN_00669a90();         // all bonuses
    bool FUN_00669ade(unsigned short bonus, U32 player);        // gives it to a player
    void FUN_00669b64(EEUnitClassUpgrade *upgrade, U32 kind, U32 unitClass, float amount, EEPlayer *player);

    // these are our names
    U32 FUN_0056b36e() const;                           // how many
    U32 GetCount() const { return mCivilizations.size(); }          // the same
    DbPremadeCivRow &GetCivilization(U32 index) { return mCivilizations[index]; }
    const std::vector<DbPremadeCivRow> &GetCivilizations() const { return mCivilizations; }
    const std::vector<U32> &GetEpochStrings() const { return mEpochStrings; }

    DbCivilizationRow mCategories[kBonusCategoryCount]; // 4
    std::vector<DbPremadeCivRow> mCivilizations;        // 38e4
    std::vector<U32> mEpochStrings;                     // 38f4 the different ones of them
    U32 mCategoryCount;                                 // 3904
#ifdef PORT
    U32 mPowerCategory = 0;                             // the last: its bonuses are powers, for all units
#endif
};

ASSERT_SIZE(EECivilizationManager, 0x3908);

extern EECivilizationManager DAT_00913bd8;

#endif
