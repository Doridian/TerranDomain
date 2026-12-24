#include "PIMModule.h"

#include "ErrorSystem.h"
#include "UMath.h"
#include "UShutdown.h"
#include "UString.h"

#include <float.h>

FSFileSpec PIMModule::sDirectory;
U32 PIMModule::sType;

static bool sIsInitialized;

PIMModule::PIMModule(HINSTANCE instance, GetNameFunction getName, GetTypeFunction getType,
                     IsValidFunction isValid)
{
    mInstance = instance;
    mGetName = getName;
    mGetType = getType;
    mIsValid = isValid;
}

PIMModule::~PIMModule()
{
    FreeLibrary(mInstance);
}

S32 PIMModule::GetModule(bool isFirst, PIMModule *&module)
{
    S32 result;
    FSFileSpec file;
    UString path((U32)MAX_PATH);
    if (sDirectory.IsDirectory()) {
        bool isSearching = true;
        module = NULL;
        do {
            if (isFirst) {
                result = sDirectory.GetFirstFile("*.dll", file);
                isFirst = false;
            } else {
                result = sDirectory.GetNextFile(file);
            }
            if (result == keseOK) {
                path = file.GetVolume() + file.GetDirectory() + file.GetFile();
                HINSTANCE instance = LoadLibraryEx(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
                UMSetFloatingPointPrecision(_PC_53);        // a DLL may have changed it
                if (instance != NULL) {
                    GetNameFunction getName = (GetNameFunction)GetProcAddress(instance, "PIMGetName");
                    GetTypeFunction getType = (GetTypeFunction)GetProcAddress(instance, "PIMGetType");
                    IsValidFunction isValid = (IsValidFunction)GetProcAddress(instance, "PIMIsValid");
                    if (getName != NULL && getType != NULL && isValid != NULL && sType == getType()) {
                        module = new PIMModule(instance, getName, getType, isValid);
                        result = keseOK;
                        break;
                    }
                    FreeLibrary(instance);
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                }
            } else {
                isSearching = false;
                result = kErrorNoMoreFiles;
            }
        } while (isSearching);
    } else {
        result = kErrorFailed;
    }
    return result;
}

static void ShutdownPlugins(bool)
{
}

S32 PIMInitialize()
{
    sIsInitialized = true;
    return URegisterShutdown(ShutdownPlugins);
}
