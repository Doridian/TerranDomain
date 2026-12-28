#include "URegistry.h"

#include "ErrorSystem.h"

#include <string.h>
#include <tchar.h>

#define IS_ROOT(root) \
    ((HKEY)root == HKEY_CLASSES_ROOT || (HKEY)root == HKEY_CURRENT_CONFIG || (HKEY)root == HKEY_LOCAL_MACHINE \
     || (HKEY)root == HKEY_USERS || (HKEY)root == HKEY_DYN_DATA || (HKEY)root == HKEY_CURRENT_USER)

S32 URegistry::CreateRegistryKey(S32 root, UNCHANGED UWideString &key)
{
    HKEY rootKey;
    HKEY newKey;
    DWORD disposition;
    char keyClass[100];
    S32 result = kErrorNotFound;
    keyClass[0] = '\0';
    if (IS_ROOT(root)) {
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegCreateKeyEx(rootKey, key, 0, keyClass, 0, KEY_ALL_ACCESS, 0, &newKey, &disposition) == ERROR_SUCCESS) {
                result = keseOK;
                RegCloseKey(newKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::DeleteRegistryKey(S32 root, UNCHANGED UWideString &key)
{
    HKEY rootKey;
    S32 result = kErrorNotFound;
    if (IS_ROOT(root)) {
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegDeleteKey(rootKey, key) == ERROR_SUCCESS) {
                result = keseOK;
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::DeleteRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name)
{
    S32 result = kErrorNotFound;
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS) {
                if (RegDeleteValue(openKey, name) == ERROR_SUCCESS) {
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::CreateRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, UNCHANGED UWideString &value)
{
    char data[1024];
    S32 result = kErrorNotFound;
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS) {
                _tcscpy(data, value);
                if (RegSetValueEx(openKey, name, 0, REG_SZ, (BYTE *)data, value.GetTCHARLength()) == ERROR_SUCCESS) {
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::CreateRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, S32 &value)
{
    S32 data = value;
    S32 result = kErrorNotFound;
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS) {
                if (RegSetValueEx(openKey, name, 0, REG_DWORD, (BYTE *)&data, sizeof(data)) == ERROR_SUCCESS) {
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::GetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, S32 &value)
{
    S32 result = kErrorNotFound;
    DWORD type = REG_DWORD;
    S32 data;
    DWORD size = sizeof(data);
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS) {
                if (RegQueryValueEx(openKey, name, 0, &type, (BYTE *)&data, &size) == ERROR_SUCCESS) {
                    value = data;
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::GetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, UWideString &value)
{
    char data[500];
    S32 result = kErrorNotFound;
    DWORD type = REG_NONE;
    DWORD size = sizeof(data);
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS) {
                if (RegQueryValueEx(openKey, name, 0, &type, (BYTE *)data, &size) == ERROR_SUCCESS) {
                    value = size == 0 ? "" : data;
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::SetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, UNCHANGED UWideString &value)
{
    char data[1024];
    S32 result = kErrorNotFound;
    DWORD type = REG_NONE;
    DWORD size = 500;
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS
                && RegQueryValueEx(openKey, name, 0, &type, (BYTE *)data, &size) == ERROR_SUCCESS) {
                _tcscpy(data, value);
                if (RegSetValueEx(openKey, name, 0, REG_SZ, (BYTE *)data, value.GetTCHARLength()) == ERROR_SUCCESS) {
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}

S32 URegistry::SetRegistryValue(S32 root, UNCHANGED UWideString &key, UNCHANGED UWideString &name, S32 value)
{
    S32 result = kErrorNotFound;
    DWORD type = REG_DWORD;
    S32 data;
    DWORD size = sizeof(data);
    if (IS_ROOT(root)) {
        HKEY rootKey;
        HKEY openKey;
        if (RegOpenKeyEx((HKEY)root, 0, 0, KEY_ALL_ACCESS, &rootKey) == ERROR_SUCCESS) {
            if (RegOpenKeyEx(rootKey, key, 0, KEY_ALL_ACCESS, &openKey) == ERROR_SUCCESS
                && RegQueryValueEx(openKey, name, 0, &type, (BYTE *)&data, &size) == ERROR_SUCCESS) {
                if (RegSetValueEx(openKey, name, 0, REG_DWORD, (BYTE *)&value, size) == ERROR_SUCCESS) {
                    result = keseOK;
                } else {
                    ESRecordNativeError(GetLastError());
                    ESGetNativeError();
                    result = kErrorNative;
                }
                RegCloseKey(openKey);
            } else {
                ESRecordNativeError(GetLastError());
                ESGetNativeError();
                result = kErrorNative;
            }
            RegCloseKey(rootKey);
        } else {
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
            result = kErrorNative;
        }
    }
    return result;
}
