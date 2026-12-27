// EECBEditableCivilization: a player's civilization while he puts it together, and what he has added since the server
// last heard of it. EECBCivilizationCreator is that of the menu, for a file (both from RTTI)
#ifndef EE_EECBEDITABLECIVILIZATION_H
#define EE_EECBEDITABLECIVILIZATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <vector>

class Class_0052198c;

class EECBEditableCivilization {
public:
    EECBEditableCivilization(Class_0052198c *civilization, unsigned char player);

    virtual bool FUN_006651d9();                        // asks the server for what's new
    virtual U32 FUN_00665265(unsigned short bonus);     // what one costs now
    virtual U32 FUN_0066529f(unsigned short bonus);     // what one brings back
    virtual bool FUN_0066535e();                        // whether it can be changed
    virtual U32 FUN_004a7482();                         // mPoints
    virtual U32 FUN_00665432();                         // the points in all
    virtual bool FUN_00665446(unsigned short bonus);    // takes one
    virtual bool FUN_00665484(unsigned short bonus);    // gives one back

    void FUN_006652de();                                // as if nothing was new
    U32 FUN_00665331(unsigned short bonus);             // how many there are of its category
    std::vector<unsigned short> FUN_00665394();         // the new ones and those before them
    bool FUN_006653fc();                                // whether anything is new
    bool FUN_0066542a();
    UWideString &FUN_0066543a();
    const std::vector<unsigned short> &FUN_0066543e();  // those before
    void FUN_00665500(const UWideString &name);

    // the fields' names are ours
    std::vector<unsigned short> mBonuses;       // 4  the new ones
    U32 mPoints;                                // 14 that are left
    Class_0052198c *mCivilization;              // 18
    UWideString mName;                          // 1c
    unsigned char mPlayer;                      // 30
};

ASSERT_SIZE(EECBEditableCivilization, 0x34);

class EECBCivilizationCreator : public EECBEditableCivilization {
public:
    EECBCivilizationCreator(Class_0052198c *civilization, bool countsUp);

    virtual bool FUN_006651d9() { return true; }
    virtual bool FUN_0066535e() { return true; }
    virtual U32 FUN_004a7482();
    virtual U32 FUN_00665432();
    virtual bool FUN_00665446(unsigned short bonus);
    virtual bool FUN_00665484(unsigned short bonus);

    bool mCountsUp;                             // 34 no limit: mPoints is what it costs (our name)
};

ASSERT_SIZE(EECBCivilizationCreator, 0x38);

#endif
