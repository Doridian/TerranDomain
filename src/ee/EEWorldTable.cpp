#include "EEWorldTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "EEGameState.h"

EEWorldTable::EEWorldTable()
{
    FUN_004d6d09();
}

S32 EEWorldTable::FUN_004d6c57(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;
    DbWorldRow row;

    file.Open(kfsaRead);
    result = file.Read(count);
    mRows.resize(count, row);
    for (U32 i = 0; i < count && result == keseOK; i++) {
        result = DbReadRow(file, row, read);
        mRows[i] = row;
    }
    file.Close();
    DAT_00917588.mGameSpeed = DAT_00917bb0.GetField_0(42);
    return result;
}

void EEWorldTable::FUN_004d6d09()
{
    mRows.clear();
}
