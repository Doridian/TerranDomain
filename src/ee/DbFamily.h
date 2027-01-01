// db\dbfamily.dat: how much of its damage a unit of one family does to one of
// another. Three tables, [attacker's family][target's family]: the file's, a
// weaker and a stronger one. ee:4d5f2c, not written yet, picks one by a setting
// of the game and by the two players.
#ifndef EE_DBFAMILY_H
#define EE_DBFAMILY_H

#include "../common/Edition.h"
#include "../common/Types.h"

class FSFileSpec;

const U32 kFamilyColumns = 68;
#ifndef PORT
const U32 kNumFamilies = 57;
#endif

extern float **DAT_008d200c;        // the file's
extern float **DAT_008d2008;        // 0.714 of it
extern float **DAT_008d2010;        // 1.4 of it
extern U32 DAT_008d2014;            // the rows
extern U32 DAT_008d2018;            // the columns

class EEUnitClass;

// Ask for it here, not by the tables. Its name is from the RTTI (0082c920).
class EEToHitTable {
public:
    virtual ~EEToHitTable() {}

    // how much of its damage a family does to a unit class, between two players
    KEPT FUN_004d5f2c(S32 family, EEUnitClass *target, U32 player, U32 otherPlayer);
};

extern EEToHitTable DAT_00917de0;

S32 FUN_004d5ff9(FSFileSpec &file);     // loads it
void FUN_004d6699();                    // and lets go of it

#endif
