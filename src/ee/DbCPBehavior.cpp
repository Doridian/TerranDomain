#include "DbCPBehavior.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"

DbCPBehaviorRow DAT_008cfa80[kCPBehaviorCount];

S32 FUN_004d070e(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;
    DbCPBehaviorRow row;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            result = DbReadRow(file, row, read);
            if (row.index > 0) {
                DAT_008cfa80[row.index] = row;
                if (row.index == 48)
                    DAT_008cfa80[48].c *= DAT_008cfa80[48].c;
            }
        }
    }
    file.Close();
    return result;
}
