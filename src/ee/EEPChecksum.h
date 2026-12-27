// EEPChecksum: the sum of the world's state, as a saved game has it: the first of its
// parts (from RTTI). Nothing compares it after loading.
#ifndef EE_EEPCHECKSUM_H
#define EE_EEPCHECKSUM_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/ESChecksum.h"
#include "../lle/FSPersistent.h"

class EEPChecksum : public ESChecksum, public FSPersistent {
public:
    EEPChecksum(bool verbose);

    virtual void GetChecksum(ESChecksum &checksum) const;
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEPChecksum() {}
    virtual FSPersistent *CreateDefault() const;
};

ASSERT_SIZE(EEPChecksum, 0x20);

#endif
