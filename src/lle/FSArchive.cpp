#include "FSArchive.h"

#include "ErrorSystem.h"
#include "UDataCompression.h"

#include <string.h>

// The locals called the... are the original's, from what its checks say.
#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify(ES_SOURCE("File System\\FSArchive.cpp"), line, #condition)

typedef S32 int32;

static const U32 kMagic = 0x73736172;       // "rass"
static const U32 kMajorVersion = 1;
static const U32 kMinorVersion = 0;
static const U32 kHeaderSize = 12;

FSArchive::FSArchive()
{
    mMapping = NULL;
    mView = NULL;
}

FSArchive::FSArchive(const FSFileSpec &file)
{
    mArchiveFile = file;
    mMapping = NULL;
    mView = NULL;
}

FSArchive::~FSArchive()
{
    Close();
}

FSArchive &FSArchive::operator=(const FSArchive &other)
{
    Close();
    mArchiveFile = other.mArchiveFile;
    return *this;
}

S32 FSArchive::BuildFAT(const FSFileSpec &root, const FSFileSpec &directory, const UString &pattern, U32 level, bool recurse)
{
    S32 result;
    UString theFilename((U32)MAX_PATH);
    FSFileSpec place(directory);
    FSFileSpec file;
    std::pair<UString, ArchivedFile> theFATPair;
    ArchivedFile entry;
    entry.mStart = 0;
    entry.mEnd = 0;
    if (place.IsDirectory()) {
        result = place.GetFirstFile(pattern, file);
        while (result == keseOK) {
            if (!file.IsDirectory()) {
                entry.mLength = ComputeCompressedFileLength(file, level);
                ComputeFATFilename(root, file, theFilename);
                theFATPair.first = theFilename;
                theFATPair.first.ToLower();
                VERIFY(143, theFATPair.first.GetLength() == theFilename.GetLength());
                theFATPair.second = entry;
                mFAT.insert(theFATPair);
            }
            result = place.GetNextFile(file);
        }
        if (recurse) {
            result = place.GetFirstFile(file);
            while (result == keseOK) {
                if (file.IsDirectory())
                    BuildFAT(root, file, pattern, level, recurse);
                result = place.GetNextFile(file);
            }
        }
        result = keseOK;
    } else
        result = kErrorFailed;
    return result;
}

S32 FSArchive::BuildFAT(const FSFileSpec &directory, std::vector<UString> &files, U32 level)
{
    UString theFilename((U32)MAX_PATH);
    FSFileSpec file(directory);
    std::pair<UString, ArchivedFile> theFATPair;
    ArchivedFile entry;
    entry.mStart = 0;
    entry.mEnd = 0;
    for (U32 i = 0; i < files.size(); i++) {
        file.SetFile(files[i]);
        entry.mLength = ComputeCompressedFileLength(file, level);
        ComputeFATFilename(directory, file, theFilename);
        theFATPair.first = theFilename;
        theFATPair.first.ToLower();
        VERIFY(219, theFATPair.first.GetLength() == theFilename.GetLength());
        theFATPair.second = entry;
        mFAT.insert(theFATPair);
    }
    return keseOK;
}

S32 FSArchive::Close()
{
    Reset();
    mTags.clear();
    return keseOK;
}

U32 FSArchive::ComputeCompressedFileLength(const FSFileSpec &file, U32 level)
{
    FSFileSpec source(file);
    FSMemoryFile memoryFile;
    U32 size = 0;
    S32 theResult = memoryFile.Open(kfsaWrite);
    if (theResult == keseOK || theResult == kErrorAlreadyDone) {
        if (source.Open(kfsaRead) == keseOK) {
            if (ReadIntoMemoryFile(source, memoryFile) == keseOK) {
                theResult = memoryFile.Compress(level, size);
                VERIFY(274, theResult == keseOK);
            }
            source.Close();
        }
    }
    return size;
}

void FSArchive::ComputeFATFilename(const FSFileSpec &root, const FSFileSpec &file, UString &name)
{
    UString directory = root.GetVolume() + root.GetDirectory();
    UString theFilename = file.GetVolume() + file.GetDirectory() + file.GetFile();
    U32 theOffset = theFilename.Find(directory, 0);
    VERIFY(302, theOffset == 0);
    theOffset += directory.GetLength();
    VERIFY(304, theOffset < theFilename.GetLength());
    name.Copy(theFilename, theOffset, theFilename.GetLength() - theOffset, 0, false);
}

U32 FSArchive::ComputeFATSize()
{
    FAT::iterator theIter = mFAT.begin();
    U32 size = sizeof(U32);
    for (; theIter != mFAT.end(); ++theIter)
        size += theIter->first.GetBytesUsedToSave() + sizeof(ArchivedFile);
    return size;
}

U32 FSArchive::ComputeTagsSize()
{
    Tags::iterator theIter = mTags.begin();
    U32 size = sizeof(U32);
    for (; theIter != mTags.end(); ++theIter) {
        size += theIter->first.GetBytesUsedToSave();
        size += theIter->second.GetBytesUsedToSave();
    }
    return size;
}

S32 FSArchive::Create(const FSFileSpec &directory, const UString &pattern, U32 level, bool recurse)
{
    FSMemoryFile *theFile = NULL;
    FAT::iterator theIter;
    FAT::iterator theNextIter;
    Reset();
    DumpFAT();
    S32 result = BuildFAT(directory, directory, pattern, level, recurse);
    if (result == keseOK) {
        DumpFAT();
        SetFATFileOffsets(ComputeTagsSize() + ComputeFATSize() + kHeaderSize);
        DumpFAT();
        mArchiveFile.Delete();
        mArchiveFile.Create();
        result = mArchiveFile.Open(kfsaWrite);
        if (result == keseOK) {
            result = WriteHeader();
            if (result == keseOK) {
                result = WriteFAT();
                if (result == keseOK) {
                    result = WriteTags();
                    if (result == keseOK)
                        result = WriteFATFiles(directory, level);
                }
            }
            DumpFAT();
            Close();
            Open();
            for (theIter = mFAT.begin(); theIter != mFAT.end(); ++theIter) {
                if (theIter->second.mLength == 0) {
                    VERIFY(458, theIter->second.mEnd - theIter->second.mStart == theIter->second.mLength);
                } else {
                    VERIFY(462, theIter->second.mEnd - theIter->second.mStart + 1 == theIter->second.mLength);
                }
                theNextIter = theIter;
                ++theNextIter;
                if (theNextIter != mFAT.end()) {
                    VERIFY(468, theIter->second.mStart + theIter->second.mLength == theNextIter->second.mStart);
                    if (theIter->second.mLength == 0) {
                        VERIFY(471, theIter->second.mEnd == theNextIter->second.mStart);
                    } else {
                        VERIFY(475, theIter->second.mEnd + 1 == theNextIter->second.mStart);
                    }
                }
                ReadFATFile(theIter->second, theFile);
                VERIFY(487, theFile != NULL);
                delete theFile;
                theFile = NULL;
            }
            result = Close();
        }
    }
    return result;
}

S32 FSArchive::Create(const FSFileSpec &directory, std::vector<UString> &files, U32 level)
{
    FSMemoryFile *theFile = NULL;
    FAT::iterator theIter;
    FAT::iterator theNextIter;
    Reset();
    DumpFAT();
    S32 result = BuildFAT(directory, files, level);
    if (result == keseOK) {
        DumpFAT();
        SetFATFileOffsets(ComputeTagsSize() + ComputeFATSize() + kHeaderSize);
        DumpFAT();
        mArchiveFile.Delete();
        mArchiveFile.Create();
        result = mArchiveFile.Open(kfsaWrite);
        if (result == keseOK) {
            result = WriteHeader();
            if (result == keseOK) {
                result = WriteFAT();
                if (result == keseOK) {
                    result = WriteTags();
                    if (result == keseOK)
                        result = WriteFATFiles(directory, level);
                }
            }
            DumpFAT();
            Close();
            Open();
            for (theIter = mFAT.begin(); theIter != mFAT.end(); ++theIter) {
                if (theIter->second.mLength == 0) {
                    VERIFY(586, theIter->second.mEnd - theIter->second.mStart == theIter->second.mLength);
                } else {
                    VERIFY(590, theIter->second.mEnd - theIter->second.mStart + 1 == theIter->second.mLength);
                }
                theNextIter = theIter;
                ++theNextIter;
                if (theNextIter != mFAT.end()) {
                    VERIFY(596, theIter->second.mStart + theIter->second.mLength == theNextIter->second.mStart);
                    if (theIter->second.mLength == 0) {
                        VERIFY(599, theIter->second.mEnd == theNextIter->second.mStart);
                    } else {
                        VERIFY(603, theIter->second.mEnd + 1 == theNextIter->second.mStart);
                    }
                }
                ReadFATFile(theIter->second, theFile);
                VERIFY(615, theFile != NULL);
                delete theFile;
                theFile = NULL;
            }
            result = Close();
        }
    }
    return result;
}

void FSArchive::DumpFAT() {}

S32 FSArchive::ExtractAll(const FSFileSpec &directory)
{
    S32 result = keseOK;
    FAT::iterator theIter = mFAT.begin();
    FAT::iterator end = mFAT.end();
    while (theIter != end && result == keseOK) {
        FSMemoryFile *memoryFile;
        printf("Extracting file %s%s%s...", (const char *)directory.GetVolume(),
               (const char *)directory.GetDirectory(), (const char *)theIter->first);
        FSFileSpec place(directory.GetVolume() + directory.GetDirectory() + theIter->first);
        place.SetFile("");
        result = place.CreateDirectory();
        if (result == kErrorAlreadyDone)
            result = keseOK;
        if (result == keseOK) {
            memoryFile = NULL;
            result = ReadFATFile(theIter->second, memoryFile);
            if (result == keseOK && memoryFile != NULL) {
                FSFileSpec file(directory.GetVolume() + directory.GetDirectory() + theIter->first);
                result = file.Create();
                if (result == kErrorAlreadyDone)
                    result = keseOK;
                if (result == keseOK) {
                    U32 length;
                    result = file.Open(kfsaWrite);
                    if (result == keseOK && memoryFile->GetLength(length) == keseOK) {
                        U32 written;
                        result = file.Write(memoryFile->GetData(), length, written);
                        if (result == keseOK) {
                            if (written == length)
                                printf("success!\n");
                            else {
                                printf("extraction failed: unable to write all data to file\n");
                                result = kErrorFailed;
                            }
                        } else
                            printf("extraction failed: unable to write to file\n");
                        file.Close();
                    } else
                        printf("extraction failed: unable to open file\n");
                } else
                    printf("extraction failed: unable to create file\n");
                delete memoryFile;
                memoryFile = NULL;
            } else
                printf("extraction failed: unable to read from archive\n");
        } else
            printf("extraction faild: unable to create directory %s%s\n", (const char *)place.GetVolume(),
                   (const char *)place.GetDirectory());
        ++theIter;
    }
    return result;
}

S32 FSArchive::FindFile(const UString &name, FSMemoryFile *&file)
{
    S32 result;
    UString lowerName(name);
    lowerName.ToLower();
    FAT::iterator theIter = mFAT.find(lowerName);
    if (theIter != mFAT.end()) {
        result = ReadFATFile(theIter->second, file);
        if (file != NULL) {
            file->SetVolume(mArchiveFile.GetVolume());
            file->SetDirectory(mArchiveFile.GetDirectory() + mArchiveFile.GetFile() + "\\");
            file->SetFile(lowerName);
        }
    } else
        result = kErrorNotFound;
    return result;
}

S32 FSArchive::GetTag(const UWideString &name, UWideString &value) const
{
    S32 result;
    Tags::iterator theIter = mTags.find(name);
    if (theIter != mTags.end()) {
        value = theIter->second;
        result = keseOK;
    } else
        result = kErrorNotFound;
    return result;
}

// Never returns if there's a file in the archive: the original doesn't go on
// to the next one.
S32 FSArchive::ListFiles(const UString &pattern, std::set<UString> &files, bool clear)
{
    std::vector<UString> parts;
    FAT::iterator theIter = mFAT.begin();
    if (clear)
        files.clear();
    pattern.Tokenize("*", parts);
    while (theIter != mFAT.end()) {
        U32 offset = 0;
        for (U32 i = 0; i < parts.size(); i++) {
            if (offset >= theIter->first.GetLength())
                goto next;
            U32 found = theIter->first.Find(parts[i], offset);
            if (found >= theIter->first.GetLength())
                goto next;
            offset = found + parts[i].GetLength();
        }
        files.insert(theIter->first);
    next:;
    }
    return keseOK;
}

S32 FSArchive::Open()
{
    S32 result;
    if (!mArchiveFile.GetIsOpen()) {
        result = mArchiveFile.Open(kfsaRead);
        if (result == keseOK) {
            result = ReadHeader();
            if (result == keseOK) {
                result = ReadFAT();
                if (result == keseOK) {
                    result = ReadTags();
                    if (result == keseOK) {
                        mMapping = CreateFileMapping(mArchiveFile.GetFileHandle(), NULL, PAGE_READONLY | SEC_COMMIT, 0, 0, NULL);
                        if (mMapping != NULL) {
                            mView = (const char *)MapViewOfFile(mMapping, FILE_MAP_READ, 0, 0, 0);
                            if (mView == NULL) {
                                ESRecordNativeError(GetLastError());
                                ESGetNativeError();
                                result = kErrorNative;
                                CloseHandle(mMapping);
                                mMapping = NULL;
                            }
                        } else {
                            ESRecordNativeError(GetLastError());
                            ESGetNativeError();
                            result = kErrorNative;
                        }
                    }
                }
            }
            if (result == keseOK)
                DumpFAT();
            else
                mArchiveFile.Close();
        }
    } else
        result = kErrorAlreadyDone;
    return result;
}

S32 FSArchive::ReadFAT()
{
    FAT::iterator theIter;
    std::pair<UString, ArchivedFile> theFATPair;
    UString name;
    ArchivedFile entry;
    U32 size;
    U32 read = 0;
    S32 result = mArchiveFile.Read(size);
    if (result == keseOK) {
        while (read < size && result == keseOK) {
            result = name.Load(mArchiveFile);
            if (result == keseOK) {
                read += name.GetLength() + 5;
                result = mArchiveFile.Read(entry.mStart);
                if (result == keseOK) {
                    read += sizeof(entry.mStart);
                    result = mArchiveFile.Read(entry.mEnd);
                    if (result == keseOK) {
                        read += sizeof(entry.mEnd);
                        result = mArchiveFile.Read(entry.mLength);
                        if (result == keseOK) {
                            read += sizeof(entry.mLength);
                            theFATPair.first = name;
                            theFATPair.second = entry;
                            mFAT.insert(theFATPair);
                        }
                    }
                }
            }
        }
        if (result == keseOK) {
            for (theIter = mFAT.begin(); theIter != mFAT.end(); ++theIter)
                ((UString &)theIter->first).Compact();
        }
    }
    return result;
}

S32 FSArchive::ReadFATFile(const ArchivedFile &entry, FSMemoryFile *&file)
{
    S32 result = keseOK;
    U32 size;
    U32 written;
    char *buffer;
    const char *data = mView + entry.mStart;
    UDataCompression *compression = new UDataCompression;
    if (compression->GetIsCompressed(data, entry.mLength)) {
        compression->GetDecompressedSize(data, entry.mLength, size);
        buffer = new char[size];
        result = compression->Decompress(data, entry.mLength, buffer, size, written);
    } else {
        size = entry.mLength;
        buffer = new char[entry.mLength];
        memcpy(buffer, data, entry.mLength);
    }
    file = new FSMemoryFile((unsigned char *)buffer, size, 1000, true);
    delete compression;
    return result;
}

S32 FSArchive::ReadHeader()
{
    U32 magic;
    U32 majorVersion;
    U32 minorVersion;
    S32 result = mArchiveFile.Read(magic);
    if (result == keseOK) {
        if (magic == kMagic) {
            result = mArchiveFile.Read(majorVersion);
            if (result == keseOK) {
                if (majorVersion == kMajorVersion) {
                    result = mArchiveFile.Read(minorVersion);
                    if (result == keseOK) {
                        if (minorVersion != kMinorVersion)
                            result = kErrorFailed;
                    }
                } else
                    result = kErrorFailed;
            }
        } else
            result = kErrorFailed;
    }
    return result;
}

S32 FSArchive::ReadIntoMemoryFile(FSFileSpec &file, FSMemoryFile &memoryFile)
{
    U32 size;
    U32 read;
    U32 written;
    file.GetLength(size);
    unsigned char *data = new unsigned char[size];
    file.Read(data, size, read);
    S32 result = memoryFile.Write(data, read, written);
    delete data;
    return result;
}

S32 FSArchive::ReadTags()
{
    UWideString name;
    UWideString value;
    U32 count;
    mTags.clear();
    S32 result = mArchiveFile.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            result = name.Load(mArchiveFile);
            if (result == keseOK) {
                result = value.Load(mArchiveFile);
                if (result == keseOK)
                    result = SetTag(name, value);
            }
        }
    }
    return result;
}

void FSArchive::Reset()
{
    if (mView != NULL) {
        UnmapViewOfFile(mView);
        mView = NULL;
    }
    if (mMapping != NULL) {
        CloseHandle(mMapping);
        mMapping = NULL;
    }
    mArchiveFile.Close();
    mFAT.clear();
}

S32 FSArchive::SetArchive(const FSFileSpec &file)
{
    Close();
    mArchiveFile = file;
    return keseOK;
}

void FSArchive::SetFATFileOffsets(U32 offset)
{
    FAT::iterator theIter = mFAT.begin();
    S32 position = offset;
    for (; theIter != mFAT.end(); ++theIter) {
        theIter->second.mStart = position;
        if (theIter->second.mLength > 0)
            theIter->second.mEnd = position + theIter->second.mLength - 1;
        else
            theIter->second.mEnd = theIter->second.mStart;
        position += theIter->second.mLength;
    }
}

S32 FSArchive::SetTag(const UWideString &name, const UWideString &value)
{
    std::pair<UWideString, UWideString> tag;
    Tags::iterator theIter = mTags.find(name);
    if (theIter != mTags.end())
        mTags.erase(theIter);
    if (value.GetLength() != 0) {
        tag.first = name;
        tag.second = value;
        mTags.insert(tag);
    }
    return keseOK;
}

S32 FSArchive::WriteFAT()
{
    FAT::iterator theIter = mFAT.begin();
    U32 size = ComputeFATSize() - sizeof(U32);
    if (mArchiveFile.Write(size) == keseOK) {
        while (theIter != mFAT.end()) {
            if (theIter->first.Save(mArchiveFile) == keseOK && mArchiveFile.Write(theIter->second.mStart) == keseOK
                && mArchiveFile.Write(theIter->second.mEnd) == keseOK)
                mArchiveFile.Write(theIter->second.mLength);
            ++theIter;
        }
    }
    return keseOK;
}

S32 FSArchive::WriteFATFiles(const FSFileSpec &directory, U32 level)
{
    FAT::iterator theIter = mFAT.begin();
    FSFileSpec file(directory);
    S32 result = keseOK;
    while (theIter != mFAT.end() && result == keseOK) {
        S32 theFilePosition;
        mArchiveFile.GetPosition(theFilePosition);
        VERIFY(1441, theFilePosition == theIter->second.mStart);
        file.SetFile(theIter->first);
        FSMemoryFile *memoryFile = new FSMemoryFile;
        result = memoryFile->Open(kfsaWrite);
        if (result == keseOK || result == kErrorAlreadyDone) {
            result = file.Open(kfsaRead);
            if (result == keseOK) {
                result = ReadIntoMemoryFile(file, *memoryFile);
                if (result == keseOK) {
                    U32 theCompressedSize;
                    result = memoryFile->Compress(level, theCompressedSize);
                    if (result == keseOK) {
                        U32 theAmountWrote;
                        VERIFY(1465, (int32)theCompressedSize == theIter->second.mLength);
                        result = mArchiveFile.Write(memoryFile->GetData(), theCompressedSize, theAmountWrote);
                        VERIFY(1469, theAmountWrote == theCompressedSize);
                        mArchiveFile.GetPosition(theFilePosition);
                        if (theIter->second.mLength > 0) {
                            VERIFY(1474, theFilePosition == theIter->second.mEnd + 1);
                        } else {
                            VERIFY(1478, theFilePosition == theIter->second.mEnd);
                        }
                    }
                }
                file.Close();
            }
        }
        delete memoryFile;
        ++theIter;
    }
    return result;
}

S32 FSArchive::WriteHeader()
{
    S32 result = mArchiveFile.Write(kMagic);
    if (result == keseOK) {
        result = mArchiveFile.Write(kMajorVersion);
        if (result == keseOK)
            result = mArchiveFile.Write(kMinorVersion);
    }
    return result;
}

S32 FSArchive::WriteTags()
{
    Tags::iterator theIter = mTags.begin();
    U32 count = mTags.size();
    S32 result = mArchiveFile.Write(count);
    if (result == keseOK) {
        while (theIter != mTags.end()) {
            result = theIter->first.Save(mArchiveFile);
            if (result == keseOK)
                result = theIter->second.Save(mArchiveFile);
            ++theIter;
        }
    }
    return result;
}
