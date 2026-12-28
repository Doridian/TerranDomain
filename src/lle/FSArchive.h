// FSArchive: a file with many files in it, each compressed or not (lle's
// exports). docs/FORMATS.md has the format, FAT and tags included.
#ifndef LLE_FSARCHIVE_H
#define LLE_FSARCHIVE_H

#include "FSFileSpec.h"
#include "FSMemoryFile.h"
#include "UWideString.h"

#include <map>
#include <set>
#include <vector>

class LLE_API FSArchive {
public:
    FSArchive();
    FSArchive(const FSFileSpec &file);
    virtual ~FSArchive();

    FSArchive &operator=(const FSArchive &other);       // the same file, closed

    S32 Open();
    S32 Close();

    // Writes the archive anew, with the files of a directory that match, and of
    // those in it; or with those listed.
    S32 Create(const FSFileSpec &directory, const UString &pattern, U32 level, bool recurse);
    S32 Create(const FSFileSpec &directory, std::vector<UString> &files, U32 level);

    S32 ExtractAll(const FSFileSpec &directory);
    S32 FindFile(const UString &name, FSMemoryFile *&file);     // the caller deletes it
#if defined(FSARCHIVE_FINDFILE_IMPORTED) && !defined(PORT)      // for a file of ee's that calls lle's
    S32 FindFile(const UWideString &name, FSMemoryFile *&file);
#else
    S32 FindFile(const UWideString &name, FSMemoryFile *&file)
    {
        UString copy(name);
        return FindFile(copy, file);
    }
#endif
    const FSFileSpec &GetArchiveFile() const { return mArchiveFile; }
    S32 GetTag(const UWideString &name, UWideString &value) const;
    S32 ListFiles(const UString &pattern, std::set<UString> &files, bool clear);
    S32 SetArchive(const FSFileSpec &file);
    S32 SetTag(const UWideString &name, const UWideString &value);      // an empty value removes it

private:
public:         // for the library's instances (*Instances.cpp)
    // The FAT's entry behind the name, as it is in the file.
    struct ArchivedFile {
        S32 mStart;
        S32 mEnd;               // its last byte; mStart if it's empty
        S32 mLength;
    };

private:

    typedef std::map<UString, ArchivedFile> FAT;
    typedef std::map<UWideString, UWideString> Tags;

    S32 BuildFAT(const FSFileSpec &root, const FSFileSpec &directory, const UString &pattern, U32 level, bool recurse);
    S32 BuildFAT(const FSFileSpec &directory, std::vector<UString> &files, U32 level);
    U32 ComputeCompressedFileLength(const FSFileSpec &file, U32 level);
    void ComputeFATFilename(const FSFileSpec &root, const FSFileSpec &file, UString &name);
    U32 ComputeFATSize();
    U32 ComputeTagsSize();
    void DumpFAT();
    S32 ReadFAT();
    S32 ReadFATFile(const ArchivedFile &entry, FSMemoryFile *&file);
    S32 ReadHeader();
    S32 ReadIntoMemoryFile(FSFileSpec &file, FSMemoryFile &memoryFile);
    S32 ReadTags();
    void Reset();
    void SetFATFileOffsets(U32 offset);
    S32 WriteFAT();
    S32 WriteFATFiles(const FSFileSpec &directory, U32 level);
    S32 WriteHeader();
    S32 WriteTags();

    FSFileSpec mArchiveFile;
    FAT mFAT;
    mutable Tags mTags;
    HANDLE mMapping;            // of the whole file, while it's open
    const char *mView;
};

ASSERT_SIZE(FSArchive, 0x6c);

#endif
