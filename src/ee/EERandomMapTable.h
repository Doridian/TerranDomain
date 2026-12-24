// EERandomMapTable: db\dbrandommap.dat, whose rows are read and dropped: every
// object stays as its constructor left it, and nothing asks for one.
#ifndef EE_EERANDOMMAPTABLE_H
#define EE_EERANDOMMAPTABLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class FSFileSpec;

class EERandomMapTable {
public:
    EERandomMapTable();
    virtual ~EERandomMapTable() {}

    static S32 Create(FSFileSpec &file);
    static void DeleteAll();

private:
    S32 mUnknown04;
    S32 mUnknown08;
    float mUnknown0c;
    float mUnknown10;
    float mUnknown14;
    float mUnknown18;
    float mUnknown1c;
    float mUnknown20;
    float mUnknown24;
    float mUnknown28;
    float mUnknown2c;
    float mUnknown30;
    float mUnknown34;
    float mUnknown38;
    float mUnknown3c;
    float mUnknown40;
    float mUnknown44;
    float mUnknown48;
    float mUnknown4c;
    float mUnknown50;
    S32 mUnknown54;
    S32 mUnknown58;
    S32 mUnknown5c;

    static std::vector<EERandomMapTable *> DAT_008d1f60;
};

ASSERT_SIZE(EERandomMapTable, 0x60);

#endif
