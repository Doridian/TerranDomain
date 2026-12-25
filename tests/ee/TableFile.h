// A table made up by a test, for ee's loaders (tests/ee/Tables.cpp).
#ifndef EE_TABLEFILE_H
#define EE_TABLEFILE_H

#include "../difftest/Difftest.h"

#include "../../src/lle/FSFileSpec.h"

#include <stdio.h>
#include <string.h>

// Writes a file, and gives it to a loader with Spec(). Names are for the files
// of one case; the next one overwrites them.
class TableFile {
public:
    TableFile(Test &t, const char *name)
    {
        static const char *sDirectory = t.EmptyDirectory();
        sprintf(mPath, "%s%s", sDirectory, name);
        mFile = fopen(mPath, "wb");
    }

    void Add(const void *data, U32 size) { fwrite(data, 1, size, mFile); }
    void Add(U32 value) { Add(&value, sizeof(value)); }

    // the file is complete
    FSFileSpec Spec()
    {
        fclose(mFile);
        return FSFileSpec(UString(mPath));
    }

private:
    char mPath[MAX_PATH];
    FILE *mFile;
};

// Any bytes at all: the fields that matter are set afterwards. A float among
// them can be a signalling NaN, which changes when it's copied through the FPU,
// so floats are among those.
template <class Row>
void RandomRow(Test &t, Row &row)
{
    for (U32 i = 0; i < sizeof(row) / 4; i++)
        ((U32 *)&row)[i] = t.Random();
}

inline bool RandomBool(Test &t) { return t.OneIn(2); }

#endif
