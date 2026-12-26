// EEHerd: animals that stay together, with the place they stay at. It isn't
// decompiled yet: this is only what players need of it.
#ifndef EE_EEHERD_H
#define EE_EEHERD_H

#include "EEAIArea.h"

class EEAnimal;
class EEComplexUnit;
class EEPlayer;
class EEUnit;

class EEHerd : public EEAIArea {
public:
    EEHerd(EEPlayer *player, S32 animal, unsigned short number);
    EEHerd();
    virtual ~EEHerd();
    virtual void FUN_00411242(const std::vector<U2DPoint<S32> > &tiles);
    virtual U2DPoint<S32> FUN_004115b4();

    static bool FUN_0049e237(EEUnit *unit);                     // whether a unit is one that lives in herds
    void FUN_0049ca4a(EEComplexUnit *unit);                     // one is attacked: they hit back
    void FUN_0049dee8(EEComplexUnit *unit, bool);               // or its parents do
    bool FUN_0049c882(EEComplexUnit *unit);                     // adds one
    void FUN_0049e158(U32 time);
    S32 FUN_0049e277(U32 major, U32 minor, FSFile &file);       // loads it
    S32 FUN_0049e6df(U32 major, U32 minor);                     // after loading everything
    S32 FUN_0049ebf2(U32 major, U32 minor, FSFile &file);       // saves it
    void FUN_0049e57f(EEComplexUnit *unit);                     // one leaves it
    bool FUN_0049efdb(EEComplexUnit *unit);                     // whether one is near enough to join
    bool FUN_004a00b0(EEComplexUnit *unit);                     // whether it has it

    unsigned char mUnknown68[0xc];
    std::vector<EEComplexUnit *> mUnits;                        // 74
    unsigned char mUnknown84[0x20];
    EEAnimal *mUnknowna4;                                       // a4
    unsigned char mUnknowna8[0x14];
    S32 mAnimal;                                                // bc
    unsigned char mUnknownc0[4];
    S32 mUnknownc4;                                             // c4
    unsigned char mUnknownc8[0xc];
    U32 mUnknownd4;                                             // d4  a time
    unsigned char mUnknownd8[0x1e];
    U16 mUnknownf6;                                             // f6  its id
    unsigned char mUnknownf8;
    bool mUnknownf9;                                            // f9
    unsigned char mUnknownfa[2];
};

ASSERT_SIZE(EEHerd, 0xfc);

#endif
