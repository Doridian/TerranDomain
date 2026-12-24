#include "EETerrainTypeTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EETerrainTypeTable *> EETerrainTypeTable::DAT_008d1ff8;

EETerrainTypeTable::EETerrainTypeTable()
{
    mIndex = 0;
    mField_6c = 0;
    mField_70 = 0;
    mNameString = 0;
    mField_78 = 0;
    mField_7c = false;
}

S32 EETerrainTypeTable::Create(FSFileSpec &file)
{
    S32 result;

    file.Open(kfsaRead);
    U32 count = 0;
    U32 read = 0;
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1ff8.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbTerrainTypeRow row;
            EETerrainTypeTable *table = new EETerrainTypeTable;
            result = DbReadRow(file, row, read);
            table->mIndex = row.index;
            table->mField_6c = row.field_6c;
            table->mField_70 = row.field_70;
            table->mNameString = row.nameString;
            table->mField_78 = row.field_78;
            table->mField_7c = row.field_7c;
            DAT_008d1ff8[i] = table;
        }
    }
    file.Close();
    return result;
}

void EETerrainTypeTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1ff8.size(); i++)
        delete DAT_008d1ff8[i];
    DAT_008d1ff8.resize(0);
}
