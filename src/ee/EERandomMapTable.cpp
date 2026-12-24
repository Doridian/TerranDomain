#include "EERandomMapTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EERandomMapTable *> EERandomMapTable::DAT_008d1f60;

EERandomMapTable::EERandomMapTable()
    : mUnknown04(0),
      mUnknown08(0),
      mUnknown0c(0.0f),
      mUnknown10(0.0f),
      mUnknown14(0.0f),
      mUnknown18(0.0f),
      mUnknown1c(0.0f),
      mUnknown20(0.0f),
      mUnknown24(0.0f),
      mUnknown28(0.0f),
      mUnknown2c(0.0f),
      mUnknown30(0.0f),
      mUnknown34(0.0f),
      mUnknown38(0.0f),
      mUnknown3c(0.0f),
      mUnknown40(0.0f),
      mUnknown44(0.0f),
      mUnknown48(0.0f),
      mUnknown4c(0.0f),
      mUnknown50(0.0f),
      mUnknown54(0),
      mUnknown58(0),
      mUnknown5c(0)
{
}

// The file has a number before the count (docs/FORMATS.md), which this takes
// for the count.
S32 EERandomMapTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1f60.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbRandomMapRow row;
            EERandomMapTable *table = new EERandomMapTable;
            result = DbReadRow(file, row, read);
            DAT_008d1f60[i] = table;
        }
    }
    file.Close();
    return result;
}

void EERandomMapTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1f60.size(); i++)
        delete DAT_008d1f60[i];
    DAT_008d1f60.resize(0);
}
