// What the programs that read the player's archives have in common.
#ifndef TD_ARCHIVES_H
#define TD_ARCHIVES_H

#include "../platform/Platform.h"

#include "../../src/lle/ErrorSystem.h"
// for its directory: ListFiles never comes back, as in the original (docs/BUGS.md)
#define private public
#include "../../src/lle/FSArchive.h"
#undef private
#include "../../src/lle/FileSystem.h"

inline U32 Checksum(const unsigned char *data, U32 size)
{
    static U32 sTable[256];
    if (sTable[1] == 0) {
        for (U32 i = 0; i < 256; i++) {
            U32 value = i;
            for (int bit = 0; bit < 8; bit++)
                value = value & 1 ? value >> 1 ^ 0xedb88320 : value >> 1;
            sTable[i] = value;
        }
    }
    U32 sum = 0xffffffff;
    for (U32 i = 0; i < size; i++)
        sum = sTable[(sum ^ data[i]) & 0xff] ^ sum >> 8;
    return ~sum;
}

inline void FindArchives(FSFileSpec directory, std::vector<UString> &archives)
{
    FSFileSpec file;
    for (S32 result = directory.GetFirstFile(file); result == keseOK; result = directory.GetNextFile(file)) {
        UString name = file.GetFile();
        name.ToLower();
        if (file.IsDirectory())
            FindArchives(file, archives);
        else if (name.GetLength() > 4 && strcmp((const char *)name + name.GetLength() - 4, ".ssa") == 0)
            archives.push_back(file.GetVolume() + file.GetDirectory() + file.GetFile());
    }
}

// calls read(name, member) for each member whose name ends so
template <class READ> bool ReadMembers(const UString &path, const char *ending, READ read)
{
    FSFileSpec file(path);
    FSArchive archive(file);
    if (archive.Open() != keseOK)
        return false;
    bool isGood = true;
    for (FSArchive::FAT::iterator at = archive.mFAT.begin(); at != archive.mFAT.end(); ++at) {
        UString name = at->first;
        FSMemoryFile *member = NULL;
        name.ToLower();
        if (name.GetLength() < strlen(ending) || strcmp((const char *)name + name.GetLength() - strlen(ending), ending) != 0)
            continue;
        if (archive.FindFile(at->first, member) != keseOK || member->Open(kfsaRead) != keseOK || !read(at->first, *member)) {
            fprintf(stderr, "%s: %s can't be read\n", (const char *)path, (const char *)at->first);
            isGood = false;
        }
        delete member;
    }
    return isGood;
}

#endif
