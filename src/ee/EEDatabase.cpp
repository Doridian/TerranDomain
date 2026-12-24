#include "EEDatabase.h"

#include "../lle/FSFile.h"
#include "DbRowReader.h"

EEDatabase::EEDatabase()
{
    mObjects = NULL;
}

EEDatabase::~EEDatabase()
{
    FUN_004d08f0();
}

EEDbObject *EEDatabase::FUN_004d07e0(U32 index)
{
    if (mObjects != NULL && index < mObjects->size())
        return (*mObjects)[index];
    return NULL;
}

U32 EEDatabase::FUN_004d080b()
{
    if (mObjects != NULL)
        return mObjects->size();
    return 0;
}

S32 EEDatabase::FUN_004d0825(FSFile &file)
{
    U32 count = 0;
    S32 result;

    if (mObjects != NULL)
        FUN_004d08f0();
    mObjects = new std::vector<EEDbObject *>;
    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        mObjects->resize(count);
        for (U32 i = 0; i < count; i++) {
            EEDbObject *object = new EEDbObject;
            result = object->FUN_004d108b(&file);
            if (result != keseOK)
                break;
            (*mObjects)[i] = object;
        }
    }
    file.Close();
    return result;
}

void EEDatabase::FUN_004d08f0()
{
    if (mObjects != NULL) {
        for (U32 i = 0; i != mObjects->size(); i++)
            delete (*mObjects)[i];
        delete mObjects;
        mObjects = NULL;
    }
}
