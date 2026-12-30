// Reads archives with the engine's own FSArchive and says what is in them (tools/port_check.py compares it
// with what tools/ssa.py reads):
//
//   archives GAME [ARCHIVE...]     GAME is the directory of an install, an archive a path in it as the game
//                                  writes it (Data\data.ssa); without any, every one that is there
//
// A line for each member, between tabs: the archive, the name, the size, the CRC-32.
#include "../platform/Platform.h"

#include "../../src/lle/ErrorSystem.h"
// for its directory: ListFiles never comes back, as in the original (docs/BUGS.md)
#define private public
#include "../../src/lle/FSArchive.h"
#undef private
#include "../../src/lle/FileSystem.h"

static U32 Checksum(const unsigned char *data, U32 size)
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

static void FindArchives(FSFileSpec directory, std::vector<UString> &archives)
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

static bool Read(const UString &path)
{
    FSFileSpec file(path);
    FSArchive archive(file);
    S32 result = archive.Open();
    if (result != keseOK) {
        fprintf(stderr, "archives: %s: error %d\n", (const char *)path, result);
        return false;
    }
    bool isGood = true;
    for (FSArchive::FAT::iterator at = archive.mFAT.begin(); at != archive.mFAT.end(); ++at) {
        const UString *name = &at->first;
        FSMemoryFile *member = NULL;
        U32 size = 0;
        U32 read = 0;
        if (archive.FindFile(*name, member) != keseOK || member->Open(kfsaRead) != keseOK || member->GetLength(size) != keseOK) {
            fprintf(stderr, "archives: %s: %s can't be read\n", (const char *)path, (const char *)*name);
            isGood = false;
            continue;
        }
        std::vector<unsigned char> data(size + 1);
        if (size != 0 && (member->Read(&data[0], size, read) != keseOK || read != size)) {
            fprintf(stderr, "archives: %s: %s: %u bytes of %u\n", (const char *)path, (const char *)*name, read, size);
            isGood = false;
        }
        printf("%s\t%s\t%u\t%08x\n", (const char *)path, (const char *)*name, size, Checksum(&data[0], size));
        delete member;
    }
    return isGood;
}

int main(int count, char **arguments)
{
    if (count < 2) {
        fprintf(stderr, "archives GAME [ARCHIVE...]\n");
        return 2;
    }
    PlatformMount('C', arguments[1], false);
    ESInitialize(NULL);
    FSInitialize("");
    std::vector<UString> archives;
    for (int i = 2; i < count; i++)
        archives.push_back(UString("C:\\") + arguments[i]);
    if (count == 2)
        FindArchives(FSFileSpec(), archives);
    bool isGood = !archives.empty();
    for (size_t i = 0; i < archives.size(); i++)
        isGood = Read(archives[i]) && isGood;
    return isGood ? 0 : 1;
}
