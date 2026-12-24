#include "EEDatabase.h"

#include "../lle/FSFile.h"
#include "DbRowReader.h"

S32 EEDbObject::FUN_004d108b(FSFile *file)
{
    U32 read = 0;
    S32 result = kErrorFailed;

    if (file != NULL)
        result = DbReadRowBytes(*file, mRow, read);
    return result;
}
