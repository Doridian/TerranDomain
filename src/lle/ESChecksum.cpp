#include "ESChecksum.h"

bool ESChecksumEntry::Compare(const ESChecksumEntry &other, UString &difference) const
{
    bool result = false;
    if (other.mDescription != mDescription)
        sprintf(difference, "ESChecksumEntry::Compare failed, tags don't match: %s != %s\n",
                (const char *)other.mDescription, (const char *)mDescription);
    else if (other.mChecksum != mChecksum)
        sprintf(difference, "ESChecksumEntry::Compare failed, checksums don't match: %u != %u (%s)\n",
                other.mChecksum, mChecksum, (const char *)other.mDescription);
    else
        result = true;
    return result;
}

ESChecksum::ESChecksum(bool verbose)
{
    mIsVerbose = verbose;
}

void ESChecksum::AddChecksum(const UString &description, U32 checksum)
{
    ESChecksumEntry entry;
    if (mIsVerbose) {
        entry.SetDescription(description);
        entry.SetChecksum(checksum);
        mEntries.push_back(entry);
    } else {
        AddChecksum(checksum);
    }
}

// not verbose: one entry has the sum
void ESChecksum::AddChecksum(U32 checksum)
{
    ESChecksumEntry entry;
    if (mEntries.empty())
        mEntries.push_back(entry);
    ESChecksumEntry &last = mEntries.back();
    last.mChecksum += checksum;
}

bool ESChecksum::Compare(const ESChecksum &other, std::vector<UString> &differences) const
{
    std::vector<ESChecksumEntry>::const_iterator theirs = other.mEntries.begin();
    std::vector<ESChecksumEntry>::const_iterator ours = mEntries.begin();
    UString difference;
    bool result = true;
    if (GetIsVerboseMode() == other.GetIsVerboseMode()) {
        if (mEntries.size() == other.mEntries.size()) {
            for (; ours != mEntries.end(); ++ours, ++theirs) {
                if (!ours->Compare(*theirs, difference)) {
                    differences.push_back(difference);
                    result = false;
                }
            }
        } else {
            sprintf(difference, "ESChecksum::Compare(): Checksum sizes don't match!  Source size is %d and incoming size is %d.\n",
                    mEntries.size(), other.mEntries.size());
            differences.push_back(difference);
            result = false;
        }
    } else {
        sprintf(difference, "ESChecksum::Compare(): One checksum is in verbose mode, the other isn't.  Compare failed.\n");
        differences.push_back(difference);
        result = false;
    }
    return result;
}

bool ESChecksum::GetIsVerboseMode() const
{
    return mIsVerbose;
}

U32 ESChecksum::GetTotalChecksum() const
{
    U32 total = 0;
    for (std::vector<ESChecksumEntry>::const_iterator i = mEntries.begin(); i != mEntries.end(); ++i)
        total += i->mChecksum;
    return total;
}

// nothing is printed: what did it was compiled out
void ESChecksum::PrintReport() const
{
    for (std::vector<ESChecksumEntry>::const_iterator i = mEntries.begin(); i != mEntries.end(); ++i)
        ;
}
