#include "DbWeaponToHit.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

float DAT_008d2050[kWeaponKindCount][kWeaponKindCount];

S32 FUN_004d6b8b(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK && count == kWeaponKindCount) {
        for (U32 i = 0; i < count; i++) {
            DbWeaponToHitRow row;
            result = DbReadRow(file, row, read);
            DAT_008d2050[i][0] = row.percentShock * 0.01f;
            DAT_008d2050[i][1] = row.percentArrow * 0.01f;
            DAT_008d2050[i][2] = row.percentPierce * 0.01f;
            DAT_008d2050[i][3] = row.percentGun * 0.01f;
            DAT_008d2050[i][4] = row.percentLaser * 0.01f;
            DAT_008d2050[i][5] = row.percentMissile * 0.01f;
        }
    }
    file.Close();
    return result;
}
