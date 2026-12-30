#include "UResourceFile.h"

#include "ErrorSystem.h"
#include "UMath.h"

LLE_API unsigned short UGetOSLanguage();

// The first language of the first string table. The API's callbacks return a
// BOOL: these are declared to return a bool, and leave the rest of the register.
#ifdef PORT
typedef BOOL CallbackResult;
#else
typedef bool CallbackResult;
#endif

static CallbackResult __cdecl GetFirstLanguage(HMODULE, LPCSTR, LPCSTR, WORD language, SPTR parameter)
{
    *(unsigned short *)parameter = language;
    return false;
}

static CallbackResult __cdecl GetFirstTable(HMODULE module, LPCSTR type, LPSTR name, SPTR parameter)
{
    if (!EnumResourceLanguages(module, RT_STRING, name, (ENUMRESLANGPROC)GetFirstLanguage, parameter)) {
        *(unsigned short *)parameter = UGetOSLanguage();
        ESRecordNativeError(GetLastError());
    }
    return true;
}

UResourceFile::UResourceFile(const FSFileSpec &file)
{
    FSFileSpec module(file);
    UString path((U32)MAX_PATH);
    path = module.GetVolume() + module.GetDirectory() + module.GetFile();
    mIsOwned = true;
    mModule = LoadLibrary(path);
    if (mModule == NULL) {
        // the arguments of a message that isn't there
        (const char *)(file.GetVolume() + file.GetDirectory() + file.GetFile()), GetLastError();
    }
    if (!EnumResourceNames(mModule, RT_STRING, (ENUMRESNAMEPROC)GetFirstTable, (SPTR)&mLanguage)) {
        mLanguage = UGetOSLanguage();
        ESRecordNativeError(GetLastError());
    }
    // loading a DLL may have changed it
    UMSetFloatingPointPrecision(0x10000);
}

UResourceFile::UResourceFile(HINSTANCE module)
{
    mIsOwned = false;
    mModule = module;
}

UResourceFile::~UResourceFile()
{
    if (mIsOwned)
        FreeLibrary(mModule);
}

S32 UResourceFile::GetString(S32 id, UWideString &string)
{
    S32 result;
    char text[4500];
    if (LoadString(mModule, id, text, sizeof(text)) > 0) {
        string = text;
        result = keseOK;
    } else {
        ESRecordNativeError(GetLastError());
        result = kErrorNative;
    }
    return result;
}
