// FSFile: what everything that is saved reads from and writes to (lle's
// exports). Abstract. Nothing swaps bytes: a file is little-endian, and a bool
// is one byte.
#ifndef LLE_FSFILE_H
#define LLE_FSFILE_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class UString;

// How a file is opened.
enum FSAccess {
    kfsaRead = 1,
    kfsaWrite = 2,
    kFSAppend = 4               // this name is ours
};

// Where SetPosition counts from: always from there into the file.
enum FSOrigin {
    kFSFromStart = 0,
    kFSFromEnd = 1,
    kFSFromCurrent = 2
};

class LLE_API FSFile {
public:
    FSFile() {}
    virtual ~FSFile() {}

    virtual S32 Create() = 0;
    virtual S32 Close() = 0;
    virtual S32 Copy(const UString &destination, bool failIfExists, bool keepReadOnly) = 0;
    virtual S32 Delete() = 0;
    // VC6 lays overloads out last to first
    virtual void GetDirectory(UString &directory) const = 0;
    virtual const UString &GetDirectory() const = 0;
    virtual void GetFile(UString &file) const = 0;
    virtual const UString &GetFile() const = 0;
    virtual bool GetIsOpen() const = 0;
    virtual void GetVolume(UString &volume) const = 0;
    virtual const UString &GetVolume() const = 0;
    virtual S32 Open(U32 mode) = 0;
    virtual void PopIndentHint() {}
    virtual void PushIndentHint() {}
    virtual S32 Read(unsigned char *data, U32 size, U32 &read) = 0;
    virtual S32 Read(char *data, U32 size, U32 &read) = 0;
    virtual S32 Read(U32 &value) = 0;
    virtual S32 Read(S32 &value) = 0;
    virtual S32 Read(unsigned short &value) = 0;
    virtual S32 Read(short &value) = 0;
    virtual S32 Read(unsigned char &value) = 0;
    virtual S32 Read(signed char &value) = 0;
    virtual S32 Read(float &value) = 0;
    virtual S32 Read(double &value) = 0;
    virtual S32 Read(bool &value) = 0;
    virtual void SetDirectory(const UString &directory) = 0;
    virtual void SetFile(const UString &file) = 0;
    virtual void SetVolume(const UString &volume) = 0;
    virtual S32 Write(const unsigned char *data, U32 size, U32 &written) = 0;
    virtual S32 Write(const char *data, U32 size, U32 &written) = 0;
    virtual S32 Write(const U32 &value) = 0;
    virtual S32 Write(const S32 &value) = 0;
    virtual S32 Write(const unsigned short &value) = 0;
    virtual S32 Write(const short &value) = 0;
    virtual S32 Write(const unsigned char &value) = 0;
    virtual S32 Write(const signed char &value) = 0;
    virtual S32 Write(const float &value) = 0;
    virtual S32 Write(const double &value) = 0;
    virtual S32 Write(const bool &value) = 0;
};

ASSERT_SIZE(FSFile, 4);

#endif
