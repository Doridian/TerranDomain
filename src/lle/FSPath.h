// FSPath: where files are looked for: in directories first, then in archives
// (lle's exports).
#ifndef LLE_FSPATH_H
#define LLE_FSPATH_H

#include "FSArchive.h"
#include "UReferenceCounter.h"

#include <set>
#include <vector>

class LLE_API FSPath : public UReferenceCounter {
public:
    FSPath();
    FSPath(const FSPath &other);

    FSPath &operator=(const FSPath &other);

    // At the end, or before the others.
    void AddArchive(const FSArchive &archive, bool atEnd);
    void AddDirectory(const FSFileSpec &directory, bool atEnd);
    S32 RemoveArchive(U32 index);
    S32 RemoveDirectory(U32 index);

    // The caller deletes the file: a FSFileSpec, or a FSMemoryFile if it's from
    // an archive. The location is the file's, or the archive's.
    S32 FindFile(const UString &name, FSFileSpec *&file, FSFileSpec &location);
    S32 FindFile(const UString &name, FSFileSpec *&file);
    S32 FindFile(const UString &name);
    S32 FindFile(const UWideString &name);
    // Always false: what it finds out is in isInArchive.
    bool GetFileArchiveStatus(const UString &name, bool &isInArchive);
    bool GetFileArchiveStatus(const UWideString &name, bool &isInArchive);
    S32 ListFiles(const UString &pattern, std::set<UString> &files);

    const FSArchive &GetArchive(U32 index) const;
    S32 GetArchive(U32 index, FSArchive &archive) const;
    U32 GetArchiveCount() const { return mArchives.size(); }
    S32 GetDirectory(U32 index, FSFileSpec &directory) const;
    U32 GetDirectoryCount() const { return mDirectories.size(); }

protected:
    virtual ~FSPath();

private:
    std::vector<FSArchive> mArchives;
    std::vector<FSFileSpec> mDirectories;
};

ASSERT_SIZE(FSPath, 0x28);

#endif
