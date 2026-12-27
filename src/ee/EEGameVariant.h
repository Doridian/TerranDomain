// EEGameVariant: a kind of game to choose for one's own, db\dbgamevariant.dat.
#ifndef EE_EEGAMEVARIANT_H
#define EE_EEGAMEVARIANT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;

extern U32 DAT_009187f8;                        // the one that's played

class EEGameVariant {
public:
    EEGameVariant();
    virtual ~EEGameVariant();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static U32 FUN_00525763() { return DAT_008cf528.size(); }
    static EEGameVariant *Get(U32 index) { return DAT_008cf528[index]; }
    float FUN_0040f834(S32 unitClass) const;    // what a class's hit points are more by, 0 without
    float GetField_c0() const { return mField_c0; }
    float GetField_bc() const { return mField_bc; }
    float GetField_c4() const { return mField_c4; }
    float GetField_d0() const { return mField_d0; }
    float GetField_d4() const { return mField_d4; }
    float GetField_d8() const { return mField_d8; }
    S32 GetField_cc() const { return mField_cc; }
    bool GetField_10c() const { return mField_10c; }
    S32 GetField_dc() const { return mField_dc; }
    float GetField_e0() const { return mField_e0; }
    S32 GetField_c8() const { return mField_c8; }
    static float GetShare(U32 unitClass) { return Get(DAT_009187f8)->FUN_0040f834(unitClass); }    // (our name)

private:
    float mField_6c;
    float mField_74;
    float mField_7c;
    float mField_84;
    float mField_8c;
    float mField_94;
    float mField_9c;
    float mField_a4;
    float mField_ac;
    float mField_b4;
    float mField_bc;
    float mField_c0;                    // epochs cost so many times as much
    float mField_c4;
    float mField_d0;                    // and the first after the start
    float mField_d4;                    // the second
    float mField_d8;                    // what's of the set mField_dc
    float mField_e0;
    S32 mField_70;
    S32 mField_78;
    S32 mField_80;
    S32 mField_88;
    S32 mField_90;
    S32 mField_98;
    S32 mField_a0;
    S32 mField_a8;
    S32 mField_b0;
    S32 mField_b8;
    S32 mIndex;
    S32 mField_c8;
    S32 mField_cc;                      // the string with its name
    S32 mField_dc;
    bool mField_10c;                    // whether it can be chosen

    static std::vector<EEGameVariant *> DAT_008cf528;
};

ASSERT_SIZE(EEGameVariant, 0x84);



#endif
