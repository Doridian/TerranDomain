// EEAnimal: how a kind of wild animal behaves, db\dbanimals.dat.
#ifndef EE_EEANIMAL_H
#define EE_EEANIMAL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EEGraphicObject;
class EEUnitClass;
class FSFileSpec;

class EEAnimal {
public:
    EEAnimal();
    virtual ~EEAnimal();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static EEAnimal *FUN_004a00a2(S32 index) { return DAT_008cfa38[index]; }     // by its own index
    static EEAnimal *FUN_004cfad2(S32 object);      // by the unit class's index in dbobjects

    float GetField_c0() const { return mField_c0; }
    float GetField_c4() const { return mField_c4; }             // these are our names
    bool GetField_b9() const { return mField_b9; }
    S32 GetField_70() const { return mField_70; }
    S32 GetField_74() const { return mField_74; }
    S32 GetField_7c() const { return mField_7c; }
    S32 GetField_80() const { return mField_80; }
    S32 GetField_a0() const { return mField_a0; }
    S32 GetField_a4() const { return mField_a4; }
    S32 GetField_a8() const { return mField_a8; }
    S32 GetField_ac() const { return mField_ac; }
    S32 GetField_b0() const { return mField_b0; }
    S32 GetField_b4() const { return mField_b4; }
    S32 GetField_d0() const { return mField_d0; }
    S32 GetField_d4() const { return mField_d4; }
    S32 GetField_dc() const { return mField_dc; }
    S32 GetField_e0() const { return mField_e0; }

    void FUN_004cf1f3();                            // unloads the graphics it lists
    EEUnitClass *FUN_004cfac7();

    std::vector<S32> mField_88;                     // those of field_88 to field_94 above 0
    std::vector<EEGraphicObject *> mGraphics;       // the other three
    // times are in milliseconds, in the table in seconds
    EEGraphicObject *mGraphic;                      // field_e4's
    float mField_9c;
    float mField_d8;
    float mField_c0;
    float mField_c4;
    S32 mObject;
    S32 mIndex;
    S32 mField_70;
    S32 mField_74;
    S32 mField_7c;
    S32 mField_80;
    S32 mField_a0;
    S32 mField_a4;
    S32 mField_a8;
    S32 mField_ac;
    S32 mField_b0;
    S32 mField_b4;
    S32 mField_cc;
    S32 mField_c8;
    S32 mField_d0;
    S32 mField_d4;
    S32 mField_dc;
    S32 mField_e0;
    bool mField_bb;
    bool mField_bc;
    bool mField_bd;
    bool mField_ba;
    bool mField_b8;
    bool mField_78;
    bool mField_b9;
    bool mField_84;
    bool mField_85;
    bool mField_98;

    static std::vector<EEAnimal *> DAT_008cfa38;
};

ASSERT_SIZE(EEAnimal, 0x8c);

#endif
