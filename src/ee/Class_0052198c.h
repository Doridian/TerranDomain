// Class_0052198c: a player's civilization: its name and what it has bought.
// Its own name isn't known: it has no virtual functions, and nothing says it.
#ifndef EE_CLASS_0052198C_H
#define EE_CLASS_0052198C_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <vector>

class EEPlayer;
class FSFile;

class Class_0052198c {
public:
    Class_0052198c();

    U32 FUN_005219e8(S32 cost, S32 costIncrease, U32 count);        // what the next bonus of a category costs
    bool FUN_005219f8(unsigned short bonus, U32 *cost, const std::vector<unsigned short> *bought);  // whether it can be paid
    bool FUN_00521a57(const std::vector<unsigned short> &bonuses);  // whether each of them can be
    U32 FUN_00521acb(unsigned short bonus);     // what it costs as the first of its category
    bool FUN_00521b09() const;
    S32 FUN_00521b0d(unsigned short bonus);     // what each one of its category before it adds
    U32 FUN_00521b1e(unsigned short bonus, const std::vector<unsigned short> *bought);  // how many those are, NULL for its own
    bool FUN_00521b3b() const;
    void FUN_00521b3f(U32 points);              // more of them, given by a scenario
    S32 FUN_00521b50(U32 major, U32 minor, FSFile &file);       // loads it
    bool FUN_00521c4b(unsigned short bonus, U32 player, bool isBought); // buys one, or only gives the player what it does
    void FUN_00521c9c(const std::vector<unsigned short> &bonuses, U32 player, bool isBought);
    void FUN_00521cd2();
    S32 FUN_00521d1a(EEPlayer *player, U32 major, U32 minor);   // after loading everything
    S32 FUN_00521da5(EEPlayer *player, U32 major, U32 minor);   // gives the player what was left for later
    S32 FUN_00521df2(FSFile &file);             // saves it
    void FUN_00521e9d(U32 points);              // those that are left
    void FUN_00521ea7(U32 points);              // both
    void FUN_00521eb4(const UWideString &name);

    // the same code as other getters, which the linker folds
    const std::vector<unsigned short> &FUN_00672f8e() const;
    U32 FUN_004aab0a() const;                   // mPoints
    U32 FUN_004a9a9e() const;                   // mAllPoints

    UWideString GetName() const { return mName; }   // (our name)

    // the fields' names are ours
    std::vector<unsigned short> mBonuses;       // 0   what it has bought (EECivilizationManager::FUN_00669a55)
    std::vector<unsigned short> mLater;         // 10  what has to wait until the player is loaded: the population's
    UWideString mName;                          // 20
    U32 mPoints;                                // 34  that are left
    U32 mAllPoints;                             // 38
    bool mUnknown3c;                            // 3c  no scenario has given it points
    bool mIsUnchosen;                           // 3d  nobody has given it a name or bonuses

    // names of what is saved, used by none
    static UString DAT_009132e8;
    static UString DAT_009132d0;
    static UString DAT_009132c0;
    static UString DAT_009132b0;
    static UString DAT_009132a0;
    static UString DAT_00913290;
};

ASSERT_SIZE(Class_0052198c, 0x40);

#endif
