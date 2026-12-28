// URegistry: keys and values of the Windows registry (lle's exports).
#ifndef LLE_UREGISTRY_H
#define LLE_UREGISTRY_H

#include "LLEApi.h"
#include "UWideString.h"

// A root is one of Windows' HKEY_... as a number; with another one nothing is
// done and the result is kErrorNotFound.
class LLE_API URegistry {
public:
    URegistry() {}
    virtual ~URegistry() {}

    S32 CreateRegistryKey(S32 root, UNCHANGED UWideString &key);
    S32 CreateRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, UNCHANGED UWideString &value);
    S32 CreateRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, S32 &value);
    S32 DeleteRegistryKey(S32 root, UNCHANGED UWideString &key);
    S32 DeleteRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name);
    S32 GetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, S32 &value);
    S32 GetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, UWideString &value);
    // the value has to be there
    S32 SetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, UNCHANGED UWideString &value);
    S32 SetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, S32 value);
};

#endif
