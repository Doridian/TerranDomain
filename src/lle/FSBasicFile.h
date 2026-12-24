// FSBasicFile: a file with a name, in three parts that make the path when put
// together: the volume ("C:"), the directory ("\Data\") and the file (lle's
// exports). Abstract.
#ifndef LLE_FSBASICFILE_H
#define LLE_FSBASICFILE_H

#include "FSFile.h"
#include "UString.h"

class LLE_API FSBasicFile : public FSFile {
public:
    FSBasicFile();
    FSBasicFile(const FSBasicFile &other);
    virtual ~FSBasicFile() {}

    virtual S32 Delete();
    virtual void GetDirectory(UString &directory) const;
    virtual const UString &GetDirectory() const;
    virtual void GetFile(UString &file) const;
    virtual const UString &GetFile() const;
    virtual bool GetIsOpen() const;
    virtual void GetVolume(UString &volume) const;
    virtual const UString &GetVolume() const;
    virtual void SetDirectory(const UString &directory);
    virtual void SetFile(const UString &file);
    virtual void SetVolume(const UString &volume);

    U32 GetFileAccess() const { return mFileAccess; }
    U32 GetVersion() const;
    void SetVersion(U32 version) { mVersion = version; }

protected:
    UString mVolume;
    UString mDirectory;
    UString mFile;
    U32 mFileAccess;            // FSAccess
    U32 mVersion;
    bool mIsOpen;
};

ASSERT_SIZE(FSBasicFile, 0x40);

#endif
