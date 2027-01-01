// FSMemoryFile: a file in memory that grows as it's written (lle's exports). It
// owns its data.
#ifndef LLE_FSMEMORYFILE_H
#define LLE_FSMEMORYFILE_H

#include "ErrorSystem.h"
#include "FSFileSpec.h"

class LLE_API FSMemoryFile : public FSFileSpec {
public:
    FSMemoryFile(U32 increment = 1000, bool doubles = true, U32 count = 1);
    FSMemoryFile(unsigned char *data, U32 size, U32 increment, bool doubles);
    virtual ~FSMemoryFile();

    virtual S32 Create() { return mData != NULL ? keseOK : kErrorFailed; }
    virtual S32 Close();
    virtual S32 Copy(const UString &destination, bool failIfExists, bool keepReadOnly);
    virtual S32 Delete();
    virtual S32 DeleteDirectory() { return kErrorFailed; }
    virtual S32 FOpen(char *mode);      // writes it to a temporary file for that
    virtual S32 GetFirstFile(FSFileSpec &) { return kErrorFailed; }
    virtual S32 GetFirstFile(const UString &, FSFileSpec &) { return kErrorFailed; }
    virtual bool GetIsOpen() const { return true; }
    virtual S32 GetLength(U32 &length) const;
    virtual S32 GetNextFile(FSFileSpec &) { return kErrorFailed; }
    virtual void GetParentDirectory(FSFileSpec &) const {}
    virtual S32 GetPosition(S32 &position) const;
    virtual bool IsDirectory() const { return false; }
    virtual S32 Lock() { return kErrorFailed; }
    virtual S32 Open(U32 access);
    virtual S32 Read(unsigned char *data, U32 size, U32 &read);
    virtual S32 Read(char *data, U32 size, U32 &read);
    virtual S32 Read(U32 &value);
    virtual S32 Read(S32 &value);
    virtual S32 Read(unsigned short &value);
    virtual S32 Read(short &value);
    virtual S32 Read(unsigned char &value);
    virtual S32 Read(signed char &value);
    virtual S32 Read(float &value);
    virtual S32 Read(double &value);
    virtual S32 Read(bool &value);
    virtual S32 SetLength(U32 &, bool) { return kErrorFailed; }
    virtual S32 SetPosition(S32 offset, U32 origin, bool);
    virtual S32 Unlock() { return kErrorFailed; }
    virtual S32 Write(const unsigned char *data, U32 size, U32 &written);
    virtual S32 Write(const char *data, U32 size, U32 &written);
    virtual S32 Write(const U32 &value);
    virtual S32 Write(const S32 &value);
    virtual S32 Write(const unsigned short &value);
    virtual S32 Write(const short &value);
    virtual S32 Write(const unsigned char &value);
    virtual S32 Write(const signed char &value);
    virtual S32 Write(const float &value);
    virtual S32 Write(const double &value);
    virtual S32 Write(const bool &value);
    virtual void CloseSearchHandle() {}

    S32 Compact();                      // gives back what it doesn't use, and rewinds
    S32 Compress(U32 level, U32 &size);
    S32 Decompress(U32 &size);
    const unsigned char *GetData() const { return mData; }
    void GetTemporaryFileName(UString &name) { name = mTemporaryFileName; }

    // With the size in front, or without it.
    S32 Load(FSFile &file);
    S32 Load(FSFile &file, U32 size);
    S32 Save(FSFile &file);
    S32 Save(FSFile &file, U32 size);

#ifdef PORT
    // Whether anything has asked for more than there is. Much of what loads a
    // saved game doesn't look at each result (docs/BUGS.md)
    bool HasReadPastEnd() const { return mHasReadPastEnd; }
#endif

protected:
    void ClearData()
    {
        if (mData != NULL)
            delete[] mData;
        mData = NULL;
    }
    void IncreaseFileSize(U32 increment);

private:
    UString mTemporaryFileName;         // FOpen's
    unsigned char *mData;
    unsigned char *mStart;              // the same as mData
    unsigned char *mEnd;                // of what's written
    unsigned char *mAllocatedEnd;
    unsigned char *mPosition;
    U32 mAllocatedSize;
    U32 mIncrement;
    bool mDoubles;                      // grows by its size, not by mIncrement
#ifdef PORT
    bool mHasReadPastEnd = false;
#endif
};

ASSERT_SIZE(FSMemoryFile, 0x78);

#endif
