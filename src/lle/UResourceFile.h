// UResourceFile: a module with string resources, such as the game's Language.dll
// (lle's exports).
#ifndef LLE_URESOURCEFILE_H
#define LLE_URESOURCEFILE_H

#include "FSFileSpec.h"
#include "UWideString.h"

class LLE_API UResourceFile {
public:
    UResourceFile(HINSTANCE module);
    UResourceFile(const FSFileSpec &file);
    virtual ~UResourceFile();

    unsigned short GetLanguage() { return mLanguage; }
    HINSTANCE GetModule() const { return mModule; }
    S32 GetString(S32 id, UWideString &string);

private:
    HINSTANCE mModule;
    unsigned short mLanguage;       // of the strings; not set for another's module
    bool mIsOwned;                  // loaded here
};

ASSERT_SIZE(UResourceFile, 0xc);

#endif
