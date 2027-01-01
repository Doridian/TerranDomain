// EEGraphicEffect: something to see and hear for a while, an explosion say,
// db\dbgfxeffects.dat. It has a graphic of its own or one at random of a set,
// and up to three other effects with it.
#ifndef EE_EEGRAPHICEFFECT_H
#define EE_EEGRAPHICEFFECT_H

#include "../common/Edition.h"
#include "../common/StaticAssert.h"
#include "../lle/UReferenceCounter.h"
#include "EEGraphicObject.h"

#include <set>
#include <vector>

class FSFileSpec;
struct DbGfxEffectRow;

#ifdef PORT
const U32 kGraphicSetRoom = 72;                 // kGraphicSetCount is in Edition.h
#else
const U32 kGraphicSetCount = 70;
const U32 kGraphicSetRoom = kGraphicSetCount;
#endif

class EEGraphicEffect : public UReferenceCounter {
public:
    EEGraphicEffect(DbGfxEffectRow &row);
    virtual ~EEGraphicEffect();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();
    static void FUN_004d1488(FSFileSpec &file);     // writes which were used without their graphic
    static void FUN_004d1559();                     // sorts the graphics into their sets
    static EEGraphicEffect *FUN_00404c83(U32 index)
    {
        return index < DAT_008d1d40.size() ? DAT_008d1d40[index] : NULL;
    }
    static U32 FUN_00575d89() { return DAT_008d1d40.size(); }

    EEGraphicObject *FUN_004d1516();                // its graphic, or one of its set
    void FUN_004d15a2(bool used);                   // references its graphics, and the other effects'
    void FUN_004d164b();                            // and lets go of them

public:
    // the table's index until all of it is there
    union Other {
        U32 mIndex;
        EEGraphicEffect *mEffect;
    };

    void FUN_004d16d8();                            // notes it if its graphic isn't there

    KEPT GetField_b0() const { return mField_b0; }
    KEPT GetField_7c() const { return mField_7c; }
    KEPT GetField_78() const { return mField_78; }
    KEPT GetField_80() const { return mField_80; }
    KEPT GetField_ac() const { return mField_ac; }
    KEPT GetField_b4() const { return mField_b4; }
    KEPT GetField_b8() const { return mField_b8; }
    KEPT GetField_bc() const { return mField_bc; }
    KEPT GetField_c0() const { return mField_c0; }
    KEPT GetField_c4() const { return mField_c4; }
    KEPT GetField_c8() const { return mField_c8; }
    KEPT GetField_cc() const { return mField_cc; }
    KEPT GetField_d0() const { return mField_d0; }
    KEPT GetField_d4() const { return mField_d4; }
    KEPT GetField_d8() const { return mField_d8; }
    EEGraphicEffect *GetField_9c() const { return mField_9c.mEffect; }
    EEGraphicEffect *GetField_a0() const { return mField_a0.mEffect; }
    U32 GetField_84() const { return mField_84; }
    U32 GetField_88() const { return mField_88; }
    U32 GetField_8c() const { return mField_8c; }
    S32 GetField_90() const { return mField_90; }
    U32 GetField_6c() const { return mField_6c; }
    U32 GetField_e4() const { return mField_e4; }
    S32 GetField_94() const { return mField_94; }
    U32 GetField_98() const { return mField_98; }
    U32 GetField_70() const { return mField_70; }
    // of its graphic, if it has one of its own (our names)
    GETexture *GetTexture(U32 screen) const { return mGraphic != NULL ? mGraphic->mTextures[screen] : NULL; }
    KEPT GetAlphaReference() const { return mGraphic != NULL ? mGraphic->mField_2a0 : 0.0f; }

    EEGraphicObject *mGraphic;                      // NULL for one of the set
    Other mField_9c;
    Other mField_a0;
    Other mField_a4;
    float mField_7c;
    float mField_78;
    float mField_80;
    float mField_ac;
    float mField_b0;
    float mField_b4;
    float mField_b8;
    float mField_bc;
    float mField_c0;
    float mField_c4;
    float mField_c8;
    float mField_cc;
    float mField_d0;
    float mField_d4;
    float mField_d8;
    S32 mField_6c;                                  // which set of graphics
    S32 mField_70;
    S32 GetIndex() const { return mIndex; }         // (our name)

    S32 mIndex;
    S32 mField_90;
    S32 mField_94;
    S32 mField_98;
    S32 mField_84;
    S32 mField_88;
    S32 mField_8c;
    S32 mNameString;                                // a string of Language.dll
    U32 mUseCount;
    S32 mField_e4;
    bool mField_dc;
    bool mField_dd;
    bool mField_e0;
    bool mField_de;
    bool mField_df;

    static std::vector<EEGraphicEffect *> DAT_008d1d40;     // NULL for a deleted row
    static std::vector<EEGraphicObject *> DAT_008d18d8[kGraphicSetRoom];      // by EEGraphicObject's mField_2ac
    static std::set<U32> DAT_008d18c8;                      // the indices of those noted
};

ASSERT_SIZE(EEGraphicEffect, 0x8c);

#endif
