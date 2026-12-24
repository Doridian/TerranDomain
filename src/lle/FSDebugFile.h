// FSDebugFile: writes what is saved to a text file, each value with its name,
// and passes it on to another file (lle's exports). It reads such a text, too.
#ifndef LLE_FSDEBUGFILE_H
#define LLE_FSDEBUGFILE_H

#include "ErrorSystem.h"
#include "FSBasicFile.h"

#include <stdio.h>

class LLE_API FSDebugFile : public FSBasicFile {
public:
    FSDebugFile(FSFile *delegate);
    virtual ~FSDebugFile();

    virtual S32 Create() { return keseOK; }
    virtual S32 Close();
    virtual S32 Copy(const UString &destination, bool failIfExists, bool keepReadOnly);
    virtual S32 Open(U32 access);
    virtual void PopIndentHint();
    virtual void PushIndentHint();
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
    virtual bool IsDirectory() const;

    // The value with its name: in the text, and without it in the other file.
    S32 ReadInfo(UString &name, U32 &value);
    S32 ReadInfo(UString &name, S32 &value);
    S32 ReadInfo(UString &name, unsigned short &value);
    S32 ReadInfo(UString &name, short &value);
    S32 ReadInfo(UString &name, unsigned char &value);
    S32 ReadInfo(UString &name, signed char &value);
    S32 ReadInfo(UString &name, float &value);
    S32 ReadInfo(UString &name, double &value);
    S32 ReadInfo(UString &name, bool &value);
    S32 WriteInfo(const UString &name, const U32 &value);
    S32 WriteInfo(const UString &name, const S32 &value);
    S32 WriteInfo(const UString &name, const unsigned short &value);
    S32 WriteInfo(const UString &name, const short &value);
    S32 WriteInfo(const UString &name, const unsigned char &value);
    S32 WriteInfo(const UString &name, const signed char &value);
    S32 WriteInfo(const UString &name, const float &value);
    S32 WriteInfo(const UString &name, const double &value);
    S32 WriteInfo(const UString &name, const bool &value);
    void SetDelegate(FSFile *delegate);

private:
    S32 ReadText(unsigned char *data, U32 size, U32 &read);
    S32 ReadText(char *data, U32 size, U32 &read);
    S32 ReadText(U32 &value);
    S32 ReadText(S32 &value);
    S32 ReadText(unsigned short &value);
    S32 ReadText(short &value);
    S32 ReadText(unsigned char &value);
    S32 ReadText(signed char &value);
    S32 ReadText(float &value);
    S32 ReadText(double &value);
    S32 ReadText(bool &value);
    S32 WriteText(const unsigned char *data, U32 size, U32 &written);
    S32 WriteText(const char *data, U32 size, U32 &written) { return WriteText((const unsigned char *)data, size, written); }
    S32 WriteText(const U32 &value);
    S32 WriteText(const S32 &value);
    S32 WriteText(const unsigned short &value);
    S32 WriteText(const short &value);
    S32 WriteText(const unsigned char &value);
    S32 WriteText(const signed char &value);
    S32 WriteText(const float &value);
    S32 WriteText(const double &value);
    S32 WriteText(const bool &value);
    S32 ReadPossibleInfoString(UString &name);
    S32 ReadPossibleEOL();
    S32 WritePossibleInfoString(const UString &name);
    S32 WritePossibleEOL();

    FSFile *mDelegate;
    FILE *mStream;
    bool mWritesText;
    bool mReadsText;
    UString mIndent;
};

ASSERT_SIZE(FSDebugFile, 0x5c);

#endif
