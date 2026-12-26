// EECPAttackFormation: how a part of a computer player's attack group stands.
// The name is its RTTI's. It isn't decompiled yet: this is what the part needs.
#ifndef EE_EECPATTACKFORMATION_H
#define EE_EECPATTACKFORMATION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EECPAttackSubGroup;
class EECPILocation;

class EECPAttackFormation {
public:
    EECPAttackFormation(EECPAttackSubGroup *group);
    virtual ~EECPAttackFormation();
    virtual void FUN_00451db0();
    virtual void FUN_0045206d();
    virtual void FUN_00452c88(const EECPILocation &place, float facing);    // sends its units there
    virtual void FUN_00452d16();

    unsigned char mUnknown4[0x10];              // 4    a vector
    EECPAttackSubGroup *mGroup;                 // 14
    bool mUnknown18;                            // 18
};

ASSERT_SIZE(EECPAttackFormation, 0x1c);

#endif
