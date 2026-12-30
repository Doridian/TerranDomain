#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/FSArchive.h"
#include "../../src/lle/FSMemoryFile.h"
#include "../../src/lle/FSPath.h"
#include "../../src/lle/FSPersistentList.h"

#include <stdio.h>

// for what's protected
struct Inside : public FSFileSpec {
    static bool IsOpen(const FSFileSpec &file) { return ((const Inside &)file).mIsOpen; }
};

static void PutFile(Test &t, const FSFileSpec &file)
{
    t.Put((const char *)file.GetVolume());
    t.Put((const char *)file.GetDirectory());
    t.Put((const char *)file.GetFile());
    t.Put(file.GetFileAccess());
    t.Put(Inside::IsOpen(file));
    t.Put(file.GetFileHandle() == 0);
    t.Put((FILE *)file == 0);
}

static void PutArchive(Test &t, FSArchive &archive)
{
    PutFile(t, archive.mArchiveFile);
    t.Put((U32)(UPTR)archive.mMapping);
    t.Put((U32)(UPTR)archive.mView);
    t.PutOwn(&archive.mFAT, 2);    // its empty objects: bytes that nothing sets, but copied
    t.Put(archive.mFAT.size());
    FSArchive::FAT::iterator file;
    for (file = archive.mFAT.begin(); file != archive.mFAT.end(); ++file) {
        t.Put((const char *)file->first);
        t.Put(&file->second, sizeof(file->second));
    }
    t.PutOwn(&archive.mTags, 2);
    t.Put(archive.mTags.size());
    FSArchive::Tags::iterator tag;
    for (tag = archive.mTags.begin(); tag != archive.mTags.end(); ++tag) {
        t.Put((const char *)tag->first);
        t.Put((const char *)tag->second);
    }
}

DIFFTEST(ArchiveCopy, "??0FSArchive@@QAE@ABV0@@Z")
{
    void (FSArchive::*copy)(const FSArchive &);
    void (FSArchive::*construct)(const FSFileSpec &);
    void (FSArchive::*destroy)();
    t.Function(copy);
    t.Find("??0FSArchive@@QAE@ABVFSFileSpec@@@Z", construct);
    t.Find("FSArchive::~FSArchive", destroy);
    while (t.Case(1000)) {
        char name[32];
        FSArchive *archive = (FSArchive *)operator new(sizeof(FSArchive));
        FSArchive *copied = (FSArchive *)operator new(sizeof(FSArchive));
        UString place("C:\\some\\where.ssa");
        FSFileSpec file(place);
        (archive->*construct)(file);
        S32 i;
        for (i = t.Random(0, 30); i > 0; i--) {
            FSArchive::ArchivedFile entry = { t.Random(), t.Random(), t.Random() };
            t.RandomText(name, 3, "abc\\");
            archive->mFAT[UString(name)] = entry;
        }
        for (i = t.Random(0, 10); i > 0; i--) {
            t.RandomText(name, 2, "xyz");
            UWideString value(name);
            t.RandomText(name, 20);
            archive->mTags[value] = UWideString(name);
        }
        // the handle and the view go along, and both would close them
        archive->mMapping = (HANDLE)t.Random();
        archive->mView = (const char *)t.Random();
        (copied->*copy)(*archive);
        PutArchive(t, *archive);
        PutArchive(t, *copied);
        archive->mMapping = copied->mMapping = 0;
        archive->mView = copied->mView = 0;
        (archive->*destroy)();
        PutArchive(t, *copied);
        (copied->*destroy)();
        operator delete(archive);
        operator delete(copied);
    }
}

static void PutList(Test &t, FSPersistentList &list)
{
    t.PutOwn(&list.mPersistents, 2);       // see PutArchive
    t.Put(list.mPersistents.size());
    FSPersistentList::PersistentMap::iterator item;
    for (item = list.mPersistents.begin(); item != list.mPersistents.end(); ++item) {
        t.Put(item->first);
        t.Put((U32)(UPTR)item->second);
    }
}

DIFFTEST(PersistentListCopy, "??0FSPersistentList@@QAE@ABV0@@Z")
{
    void (FSPersistentList::*copy)(const FSPersistentList &);
    void (FSPersistentList::*construct)();
    void (FSPersistentList::*destroy)();
    t.Function(copy);
    t.Find("??0FSPersistentList@@AAE@XZ", construct);
    t.Find("FSPersistentList::~FSPersistentList", destroy);
    while (t.Case(1000)) {
        FSPersistentList *list = (FSPersistentList *)operator new(sizeof(FSPersistentList));
        FSPersistentList *copied = (FSPersistentList *)operator new(sizeof(FSPersistentList));
        (list->*construct)();
        for (S32 i = t.Random(0, 30); i > 0; i--) {
            S32 id = t.OneIn(5) ? t.Random() : t.Random(-10, 10);
            list->mPersistents[id] = (FSPersistent *)t.Random();
        }
        (copied->*copy)(*list);
        PutList(t, *list);
        PutList(t, *copied);
        // the lock is shared, too, and there are no such objects to delete
        t.Put(copied->mLock == list->mLock);
        copied->mLock = 0;
        list->mPersistents.clear();
        copied->mPersistents.clear();
        (list->*destroy)();
        (copied->*destroy)();
        operator delete(list);
        operator delete(copied);
    }
}

DIFFTEST(Decompress, "FSMemoryFile::Decompress")
{
    S32 (FSMemoryFile::*decompress)(U32 &);
    S32 (FSMemoryFile::*compress)(U32, U32 &);
    void (FSMemoryFile::*construct)(U32, bool, U32);
    void (FSMemoryFile::*destroy)();
    t.Function(decompress);
    t.Find("FSMemoryFile::Compress", compress);
    t.Find("??0FSMemoryFile@@QAE@K_NK@Z", construct);
    t.Find("FSMemoryFile::~FSMemoryFile", destroy);
    while (t.Case(1000)) {
        char data[3000];
        S32 length = t.Random(0, t.OneIn(3) ? 3000 : 100);
        S32 letters = t.OneIn(5) ? 256 : t.Random(1, 6);
        S32 i;
        for (i = 0; i < length; i++)
            data[i] = (char)(t.Random(0, letters - 1) + (letters < 256 ? 'a' : 0));
        FSMemoryFile *file = (FSMemoryFile *)operator new(sizeof(FSMemoryFile));
        U32 room = t.Random(1, 1000);
        bool doubles = t.OneIn(2);
        (file->*construct)(room, doubles, 1);
        U32 size = 0;
        U32 written;
        file->Write(data, length, written);
        if (!t.OneIn(8))
            t.Put((file->*compress)(1024 << t.Random(0, 2), size));
        S32 used = file->mEnd - file->mStart;
        if (used > 12 && file->mData[0] == 'P' && t.OneIn(3)) {
            // another size than it has, or something wrong in it
            if (t.OneIn(2))
                *(U32 *)(file->mData + 4) = t.Random(0, length + 50);
            else {
                S32 wrong = t.Random(t.OneIn(5) ? 0 : 12, used - 1);
                file->mData[wrong] ^= 1 << t.Random(0, 7);
            }
            if (*(U32 *)(file->mData + 4) > 10000)
                *(U32 *)(file->mData + 4) = length;
        }
        size = 1235;
        t.Put((file->*decompress)(size));
        t.Put(size);
        t.Put(file->mStart == file->mData);
        t.Put(file->mPosition - file->mData);
        t.Put(file->mEnd - file->mData);
        t.Put(file->mAllocatedEnd - file->mData);
        t.Put(file->mAllocatedSize);
        t.Put(file->mIncrement);
        t.Put(file->mDoubles);
        t.Put(Inside::IsOpen(*file));
        t.Put(file->mData, file->mEnd - file->mData);
        (file->*destroy)();
        operator delete(file);
    }
}

static void WriteFile(Test &t, const char *directory, const char *name)
{
    char path[MAX_PATH];
    sprintf(path, "%s%s", directory, name);
    FILE *file = fopen(path, "wb");
    fprintf(file, "%lu some text, some text and some text", t.Random());
    fclose(file);
}

DIFFTEST(PathListFiles, "FSPath::ListFiles")
{
    static const char *const kNames[] = { "a.txt", "b.txt", "c.dat", "long name.txt", "d", "B2.TXT" };
    S32 (FSPath::*listFiles)(const UString &, std::set<UString> &);
    void (FSPath::*construct)();
    void (FSPath::*destroy)();
    void (FSPath::*addDirectory)(const FSFileSpec &, bool);
    void (FSPath::*addArchive)(const FSArchive &, bool);
    t.Function(listFiles);
    t.Find("??0FSPath@@QAE@XZ", construct);
    t.Find("FSPath::~FSPath", destroy);
    t.Find("FSPath::AddDirectory", addDirectory);
    t.Find("FSPath::AddArchive", addArchive);
    while (t.Case(40)) {
        char root[MAX_PATH];
        char part[MAX_PATH];
        char inner[MAX_PATH];
        strcpy(root, t.EmptyDirectory());
        FSPath *path = (FSPath *)operator new(sizeof(FSPath));
        (path->*construct)();
        for (S32 i = t.Random(0, 3); i > 0; i--) {
            sprintf(part, "%sdirectory%ld\\", root, i);
            CreateDirectory(part, 0);
            for (int j = 0; j < sizeof(kNames) / sizeof(*kNames); j++) {
                if (t.OneIn(2))
                    WriteFile(t, part, kNames[j]);
            }
            sprintf(inner, "%sinner\\", part);
            if (t.OneIn(2)) {
                CreateDirectory(inner, 0);
                WriteFile(t, inner, "in it.txt");
            }
            UString name(part);
            FSFileSpec directory(name);
            if (t.OneIn(3)) {
                // without a file in it: with one the original never comes back
                // (docs/BUGS.md)
                sprintf(inner, "%sarchive%ld.ssa", root, i);
                name = inner;
                FSFileSpec file(name);
                FSArchive archive(file);
                t.Put(archive.Create(directory, UString("none.*"), 1024, true));
                archive.Close();
                (path->*addArchive)(archive, t.OneIn(2));
            }
            if (!t.OneIn(5))
                (path->*addDirectory)(directory, t.OneIn(2));
        }
        std::set<UString> files;
        if (t.OneIn(2))
            files.insert(UString("before"));
        t.Put((path->*listFiles)(UString(t.OneIn(2) ? "*.*" : t.OneIn(2) ? "*.txt" : "none.*"), files));
        t.Put(files.size());
        std::set<UString>::iterator file;
        for (file = files.begin(); file != files.end(); ++file)
            t.Put((const char *)*file);
        (path->*destroy)();
        operator delete(path);
    }
    t.EmptyDirectory();
}
