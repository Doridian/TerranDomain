// Reads archives with the engine's own FSArchive and says what is in them (tools/port.py compares it
// with what tools/ssa.py reads):
//
//   archives GAME [ARCHIVE...]     GAME is the directory of an install, an archive a path in it as the game
//                                  writes it (Data\data.ssa); without any, every one that is there
//
// A line for each member, between tabs: the archive, the name, the size, the CRC-32.
#include "Archives.h"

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
