// EEWorldTable: the numbers that tune the game, db\dbworld.dat. There's one
// table, and the code asks it for a row by its number.
#ifndef EE_EEWORLDTABLE_H
#define EE_EEWORLDTABLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "DbRows.h"

#include <vector>

class FSFileSpec;

class EEWorldTable {
public:
    EEWorldTable();
    virtual ~EEWorldTable() { mRows.clear(); }

    S32 FUN_004d6c57(FSFileSpec &file);         // reads the table
    void FUN_004d6d09();                        // empties it
    float GetField_0(U32 row) const { return mRows[row].field_0; }
    float GetField_4(U32 row) const { return mRows[row].field_4; }
    S32 GetField_10(U32 row) const { return mRows[row].field_10; }
    S32 GetField_14(U32 row) const { return mRows[row].field_14; }

    std::vector<DbWorldRow> mRows;
};

ASSERT_SIZE(EEWorldTable, 0x14);

extern EEWorldTable DAT_00917bb0;

// Rows of it (our names)
const U32 kPointsOfNewCivilization = 76;
extern float DAT_00917a64;                      // field_0 of its row 42

#endif
