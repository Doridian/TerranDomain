#include "EEStartingResources.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EEStartingResources *> EEStartingResources::DAT_008d1f90;

EEStartingResources::EEStartingResources()
{
    for (U32 i = 0; i < 5; i++)
        mResources[i] = 0;
}

EEStartingResources::~EEStartingResources() {}

S32 EEStartingResources::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            DbStartingResourcesRow row;
            EEStartingResources *resources;
            result = DbReadRow(file, row, read);
            if (row.index >= 0) {
                resources = new EEStartingResources;
                resources->mResources[1] = row.wood;
                resources->mResources[0] = row.food;
                resources->mResources[2] = row.stone;
                resources->mResources[4] = row.iron;
                resources->mResources[3] = row.gold;
                resources->mNameString = row.nameString;
            } else {
                resources = NULL;
            }
            if (resources != NULL)
                DAT_008d1f90.push_back(resources);
        }
    }
    file.Close();
    return result;
}

void EEStartingResources::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1f90.size(); i++) {
        delete DAT_008d1f90[i];
        DAT_008d1f90[i] = NULL;
    }
    DAT_008d1f90.clear();
}
