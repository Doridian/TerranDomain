// The table's loader, 004d50bb, reads a picture besides (GEBitmap): not
// written yet.
#include "EETerrainColorTable.h"

std::vector<EETerrainColorTable *> EETerrainColorTable::DAT_008d1fa8;

void EETerrainColorTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1fa8.size(); i++)
        delete DAT_008d1fa8[i];
    DAT_008d1fa8.resize(0);
}
