#include "FSPath.h"

#include "ErrorSystem.h"
#include "../common/Spend.h"

FSPath::FSPath()
{
}

FSPath::FSPath(const FSPath &other)
{
    U32 i;
    for (i = 0; i < other.mArchives.size(); i++)
        AddArchive(other.mArchives[i], true);
    for (i = 0; i < other.mDirectories.size(); i++)
        AddDirectory(other.mDirectories[i], true);
}

FSPath::~FSPath()
{
}

FSPath &FSPath::operator=(const FSPath &other)
{
    mArchives.clear();
    mDirectories.clear();
    U32 i;
    for (i = 0; i < other.mArchives.size(); i++)
        AddArchive(other.mArchives[i], true);
    for (i = 0; i < other.mDirectories.size(); i++)
        AddDirectory(other.mDirectories[i], true);
    return *this;
}

void FSPath::AddArchive(const FSArchive &archive, bool atEnd)
{
    U32 i;
    FSArchive empty;
    // the vector copies its items, handles and all, and the old ones close theirs
    for (i = 0; i < mArchives.size(); i++)
        mArchives[i].Close();
    if (atEnd) {
        mArchives.push_back(empty);
        mArchives.back() = archive;
    } else {
        if (mArchives.size() > 0)
            mArchives.insert(mArchives.begin(), empty);
        else
            mArchives.push_back(empty);
        mArchives.front() = archive;
    }
    for (i = 0; i < mArchives.size(); i++)
        mArchives[i].Open();
}

void FSPath::AddDirectory(const FSFileSpec &directory, bool atEnd)
{
    if (atEnd)
        mDirectories.push_back(directory);
    else if (mDirectories.size() > 0)
        mDirectories.insert(mDirectories.begin(), directory);
    else
        mDirectories.push_back(directory);
}

S32 FSPath::FindFile(const UString &name)
{
    FSFileSpec *file = NULL;
    S32 result = FindFile(UString(name), file);
    if (result == keseOK)
        delete file;
    return result;
}

S32 FSPath::FindFile(const UWideString &name)
{
    FSFileSpec *file = NULL;
    S32 result = FindFile(UString((const char *)name), file);
    if (result == keseOK)
        delete file;
    return result;
}

S32 FSPath::FindFile(const UString &name, FSFileSpec *&file)
{
    FSFileSpec location;
    return FindFile(name, file, location);
}

S32 FSPath::FindFile(const UString &name, FSFileSpec *&file, FSFileSpec &location)
{
    FSMemoryFile *memoryFile = NULL;
    FSFileSpec found;
    S32 result = kErrorNotFound;
    U32 i;
    if (mDirectories.size() > 0) {
        for (i = 0; i < mDirectories.size(); i++) {
            if (mDirectories[i].GetFirstFile(name, found) == keseOK) {
                file = new FSFileSpec(found);
                location = found;
                mDirectories[i].CloseSearchHandle();
                result = keseOK;
                goto done;
            }
        }
    }
    if (mArchives.size() > 0) {
        for (i = 0; i < mArchives.size(); i++) {
            if (mArchives[i].FindFile(name, memoryFile) == keseOK) {
                file = memoryFile;
                location = mArchives[i].GetArchiveFile();
                result = keseOK;
                goto done;
            }
        }
    }
done:
    return result;
}

const FSArchive &FSPath::GetArchive(U32 index) const { return mArchives[index]; }

S32 FSPath::GetArchive(U32 index, FSArchive &archive) const
{
    S32 result;
    if (index < mArchives.size()) {
        archive = mArchives[index];
        result = keseOK;
    } else
        result = kErrorOutOfRange;
    return result;
}

S32 FSPath::GetDirectory(U32 index, FSFileSpec &directory) const
{
    S32 result;
    if (index < mDirectories.size()) {
        directory = mDirectories[index];
        result = keseOK;
    } else
        result = kErrorOutOfRange;
    return result;
}

bool FSPath::GetFileArchiveStatus(const UString &name, bool &isInArchive)
{
    FSFileSpec location;
    FSFileSpec *file = NULL;
    if (FindFile(name, file, location) == keseOK) {
        isInArchive = true;
        if (file->GetVolume() == location.GetVolume() && file->GetDirectory() == location.GetDirectory()
            && file->GetFile() == location.GetFile())
            isInArchive = false;
        delete file;
    }
    return false;
}

bool FSPath::GetFileArchiveStatus(const UWideString &name, bool &isInArchive)
{
    UString copy(name);
    return GetFileArchiveStatus(copy, isInArchive);
}

S32 FSPath::ListFiles(const UString &pattern, std::set<UString> &files)
{
    UString directory((U32)MAX_PATH);
    UString path((U32)MAX_PATH);
    UString name((U32)MAX_PATH);
    FSFileSpec found;
    U32 result = keseOK;
    U32 i;
    SPEND(2, mArchives.size());
    files.clear();
    for (i = 0; i < mArchives.size(); i++)
        result = mArchives[i].ListFiles(pattern, files, false);
    for (i = 0; i < mDirectories.size(); i++) {
        directory = mDirectories[i].GetVolume() + mDirectories[i].GetDirectory();
        for (result = mDirectories[i].GetFirstFile(pattern, found); result == keseOK;
             result = mDirectories[i].GetNextFile(found)) {
            path = found.GetVolume() + found.GetDirectory() + found.GetFile();
            name.Copy(path, directory.GetLength(), path.GetLength() - directory.GetLength(), 0, false);
            files.insert(name);
        }
    }
    return result;
}

S32 FSPath::RemoveArchive(U32 index)
{
    S32 result;
    if (index < mArchives.size()) {
        mArchives[index].Close();
        mArchives.erase(mArchives.begin() + index);
        result = keseOK;
    } else
        result = kErrorOutOfRange;
    return result;
}

S32 FSPath::RemoveDirectory(U32 index)
{
    S32 result;
    if (index < mDirectories.size()) {
        mDirectories.erase(mDirectories.begin() + index);
        result = keseOK;
    } else
        result = kErrorOutOfRange;
    return result;
}
