#include "EECliffTerrainTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EECliffTerrainTable *> EECliffTerrainTable::DAT_008d1fc0;
U32 EECliffTerrainTable::DAT_008d1fe8;

EECliffTerrainTable::EECliffTerrainTable()
    : mField_6c(0), mField_70(0), mField_74(0), mField_78(false)
{
}

S32 EECliffTerrainTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    bool found = false;
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1fc0.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbCliffTerrainRow row;
            EECliffTerrainTable *table;
            result = DbReadRow(file, row, read);
            if (row.index >= 0) {
                table = new EECliffTerrainTable;
                table->mName = row.name;
                table->mField_6c = row.field_6c;
                table->mField_70 = row.field_70;
                table->mField_78 = row.field_78;
                table->mField_74 = row.field_74;
                if (!found) {
                    DAT_008d1fe8 = i;
                    found = true;
                }
            } else {
                table = NULL;
            }
            DAT_008d1fc0[i] = table;
        }
    }
    file.Close();
    return result;
}

S32 EECliffTerrainTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1fc0.size(); i++)
        delete DAT_008d1fc0[i];
    DAT_008d1fc0.clear();
    return keseOK;
}
