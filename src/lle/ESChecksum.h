// ESChecksum: what a machine's state sums up to, to find where two of them
// went apart (lle's exports). Either one sum, or in verbose mode a list of
// named ones.
#ifndef LLE_ESCHECKSUM_H
#define LLE_ESCHECKSUM_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "UString.h"

#include <vector>

class LLE_API ESChecksumEntry {
public:
    ESChecksumEntry() { mChecksum = 0; }

    const UString &GetDescription() const { return mDescription; }
    void SetDescription(const UString &description) { mDescription = description; }
    U32 GetChecksum() const { return mChecksum; }
    void SetChecksum(U32 checksum) { mChecksum = checksum; }

private:
    friend class ESChecksum;

    bool Compare(const ESChecksumEntry &other, UString &difference) const;

    UString mDescription;
    U32 mChecksum;
};

class LLE_API ESChecksum {
public:
    ESChecksum(bool verbose = true);
    virtual ~ESChecksum() {}

    void AddChecksum(const UString &name, U32 checksum);
    bool Compare(const ESChecksum &other, std::vector<UString> &differences) const;
    bool GetIsVerboseMode() const;
    U32 GetTotalChecksum() const;
    void PrintReport() const;

protected:
    void AddChecksum(U32 checksum);

    // private in the original's names or not, ee reads both
protected:
    std::vector<ESChecksumEntry> mEntries;
    bool mIsVerbose;
};

ASSERT_SIZE(ESChecksumEntry, 0x14);
ASSERT_SIZE(ESChecksum, 0x18);

#endif
