#include "EEPChecksum.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"

// Labels for a file that's text; nothing uses them any more, nor those of the other parts
UString EEPChecksum::DAT_009198b8("EEPChecksum-NumChecksums");
UString EEPChecksum::DAT_009198a0("EEPChecksum-Checksum");
UString EEPChecksum::DAT_00919890("EEPChecksum-VerboseMode");

EEPChecksum::EEPChecksum(bool verbose) : ESChecksum(verbose), FSPersistent(1)
{
}

FSPersistent *EEPChecksum::CreateDefault() const
{
    return new EEPChecksum(true);
}

void EEPChecksum::GetChecksum(ESChecksum &checksum) const
{
    U32 total = GetTotalChecksum();
    UString name("EEPChecksum");
    checksum.AddChecksum(name, total);
}

S32 EEPChecksum::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    S32 count = 0;
    UString description;
    ESChecksumEntry entry;

    mEntries.clear();
    result = file->Read(mIsVerbose);
    if (result == keseOK) {
        result = file->Read(count);
        if (result == keseOK) {
            for (S32 i = 0; i < count && result == keseOK; i++) {
                result = description.Load(*file);
                if (result == keseOK) {
                    U32 checksum;
                    entry.SetDescription(description);
                    result = file->Read(checksum);
                    if (result == keseOK) {
                        entry.SetChecksum(checksum);
                        mEntries.push_back(entry);
                    }
                }
            }
        }
    }
    return result;
}

S32 EEPChecksum::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    std::vector<ESChecksumEntry>::const_iterator i = mEntries.begin();

    result = file->Write(mIsVerbose);
    if (result == keseOK) {
        S32 count = mEntries.size();
        result = file->Write(count);
    }
    if (result == keseOK) {
        for (; i != mEntries.end() && result == keseOK; ++i) {
            result = i->GetDescription().Save(*file);
            if (result == keseOK) {
                U32 checksum = i->GetChecksum();
                result = file->Write(checksum);
            }
        }
    }
    return result;
}
