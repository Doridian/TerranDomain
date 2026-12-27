#include "EEColorTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EEColorTable *> EEColorTable::DAT_008cfa70;
GEColor EEColorTable::DAT_008cfa60;

S32 EEColorTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008cfa70.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbColorTableRow row;
            EEColorTable *table = new EEColorTable;
            result = DbReadRow(file, row, read);
            table->mColor04.SetRed(row.field_6c[0]);
            table->mColor04.SetGreen(row.field_6c[1]);
            table->mColor04.SetBlue(row.field_6c[2]);
            table->mColor10.SetRed(row.field_78[0]);
            table->mColor10.SetGreen(row.field_78[1]);
            table->mColor10.SetBlue(row.field_78[2]);
            table->mColor1c.SetRed(row.field_78[0] * 0.6f);
            table->mColor1c.SetGreen(row.field_78[1] * 0.6f);
            table->mColor1c.SetBlue(row.field_78[2] * 0.6f);
            table->mColor28.SetRed(row.field_84[0]);
            table->mColor28.SetGreen(row.field_84[1]);
            table->mColor28.SetBlue(row.field_84[2]);
            DAT_008cfa70[i] = table;
        }
    }
    file.Close();
    return result;
}

void EEColorTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008cfa70.size(); i++)
        delete DAT_008cfa70[i];
    DAT_008cfa70.resize(0);
}

U32 EEColorTable::FUN_004d063f(const GEColor &color)
{
    U32 found = 0;
    for (U32 i = 0; i < DAT_008cfa70.size(); i++) {
        if (DAT_008cfa70[i]->mColor04 == color) {
            found = i;
            break;
        }
    }
    return found;
}

const GEColor &EEColorTable::FUN_00526b85(U32 index)
{
    return index < DAT_008cfa70.size() ? DAT_008cfa70[index]->mColor04 : DAT_008cfa60;
}
