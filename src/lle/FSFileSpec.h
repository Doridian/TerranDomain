// FSFileSpec: a file or a directory of the operating system (lle's exports).
#ifndef LLE_FSFILESPEC_H
#define LLE_FSFILESPEC_H

#include "../common/Platform.h"
#include "FSBasicFile.h"

#include <stdio.h>

class LLE_API FSFileSpec : public FSBasicFile {
public:
    FSFileSpec();                       // the directory the game started in
    FSFileSpec(const FSFileSpec &other);
    FSFileSpec(const UString &path);
    virtual ~FSFileSpec();

    FSFileSpec &operator=(const FSFileSpec &other);
    bool operator<(FSFileSpec &other);  // older
    operator FILE *() const { return mStream; }

    virtual S32 Create();
    virtual S32 Close();
    virtual S32 Copy(const UString &destination, bool failIfExists, bool keepReadOnly);
    virtual S32 CreateDirectory();
    virtual S32 DeleteDirectory();
    virtual S32 FOpen(char *mode);
    virtual S32 GetFirstFile(FSFileSpec &file) { return GetFirstFile("*.*", file); }
    virtual S32 GetFirstFile(const UString &pattern, FSFileSpec &file);
    virtual bool GetIsOpen() const { return mIsOpen; }
    virtual S32 GetLength(U32 &length) const;
    virtual S32 GetNextFile(FSFileSpec &file);
    virtual void GetParentDirectory(FSFileSpec &parent) const;
    virtual S32 GetPosition(S32 &position) const;
    virtual bool IsDirectory() const;
    virtual S32 Lock();
    virtual S32 Open(U32 access);
    virtual S32 Read(unsigned char *data, U32 size, U32 &read);
    virtual S32 Read(char *data, U32 size, U32 &read) { return Read((unsigned char *)data, size, read); }
    virtual S32 Read(U32 &value);
    virtual S32 Read(S32 &value);
    virtual S32 Read(unsigned short &value);
    virtual S32 Read(short &value);
    virtual S32 Read(unsigned char &value);
    virtual S32 Read(signed char &value);
    virtual S32 Read(float &value);
    virtual S32 Read(double &value);
    virtual S32 Read(bool &value);
    virtual S32 SetLength(U32 &length, bool);
    virtual S32 SetPosition(S32 offset, U32 origin, bool);
    virtual S32 Unlock();
    virtual S32 Write(const unsigned char *data, U32 size, U32 &written);
    virtual S32 Write(const char *data, U32 size, U32 &written) { return Write((const unsigned char *)data, size, written); }
    virtual S32 Write(const U32 &value);
    virtual S32 Write(const S32 &value);
    virtual S32 Write(const unsigned short &value);
    virtual S32 Write(const short &value);
    virtual S32 Write(const unsigned char &value);
    virtual S32 Write(const signed char &value);
    virtual S32 Write(const float &value);
    virtual S32 Write(const double &value);
    virtual S32 Write(const bool &value);

    void CloseSearchHandle() { FindClose(mFileHandle); mFileHandle = NULL; }
    HANDLE GetFileHandle() const { return mFileHandle; }
    S32 GetLengthFromClosedFile(U32 &length);

protected:
    HANDLE mFileHandle;         // the open file's, or the search's in a directory
    FILE *mStream;              // FOpen's
};

ASSERT_SIZE(FSFileSpec, 0x48);

#endif
