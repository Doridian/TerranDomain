// EEUnitBehavior: db\dbunitbehavior.dat.
#ifndef EE_EEUNITBEHAVIOR_H
#define EE_EEUNITBEHAVIOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;

class EEUnitBehavior {
public:
    EEUnitBehavior();
    virtual ~EEUnitBehavior();

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();

private:
    bool mField_6c;
    bool mField_71;
    bool mField_72;
    bool mField_6d;
    bool mField_6e;
    bool mField_6f;
    bool mField_70;

    static std::vector<EEUnitBehavior *> DAT_008d2040;
};

ASSERT_SIZE(EEUnitBehavior, 0xc);

#endif
