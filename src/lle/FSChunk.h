// FSChunk: a part of a file with a version, a tag and a size in front: a
// persistent object, compressed (lle's exports). docs/FORMATS.md has the
// layout.
#ifndef LLE_FSCHUNK_H
#define LLE_FSCHUNK_H

#include "FSDebugFile.h"
#include "FSMemoryFile.h"
#include "FSPersistent.h"

class LLE_API FSChunk {
public:
    FSChunk();
    virtual ~FSChunk();

    // Text to write to, too, in place of the chunks' data alone.
    static void SetDebugFile(FSDebugFile *file);
    static void ClearDebugFile();

    bool GetChunkSize(U32 &size) const;         // false: no header read yet
    S32 LoadChunkFromFile(FSFile &file);
    S32 LoadChunkHeader(FSFile &file);
    S32 LoadPersistentFromChunk(FSPersistent *&persistent);
    S32 SaveChunkToFile(FSFile &file);
    S32 SavePersistentToChunk(U32 majorVersion, U32 minorVersion, FSPersistent *persistent);
    S32 SkipChunk(FSFile &file);

private:
    FSFile *BuildFileToUse();
    S32 SaveChunkHeader(FSFile &file);

    FSMemoryFile *mData;
    S32 mTagID;
    U32 mChunkSize;
    U32 mMajorVersion;
    U32 mMinorVersion;
    bool mIsRead;               // the data, or skipped
    bool mIsHeaderRead;
    bool mIsLoaded;

    static const UString sTagStringID;
    static const UString sMinorVersionStringID;
    static const UString sMajorVersionStringID;
    static const UString sChunkSizeStringID;
    static FSDebugFile *sDebugFile;
};

ASSERT_SIZE(FSChunk, 0x1c);

#endif
