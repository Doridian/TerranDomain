// PIMModule: a plug-in, a DLL that exports PIMGetName, PIMGetType and
// PIMIsValid (lle's exports). The renderers, the network's and the sound's are found so.
#ifndef LLE_PIMMODULE_H
#define LLE_PIMMODULE_H

#include "../common/Platform.h"
#include "../common/StaticAssert.h"
#include "FSFileSpec.h"
#include "LLEApi.h"

class UString;

// What PIMGetType returns.
enum {
    kPluginNetwork = 'ntwk',
    kPluginRasterizer = 'rast',
    kPluginSound = ' snd'
};

class LLE_API PIMModule {
public:
    // each loads the next DLL of that type in the directory; kErrorNoMoreFiles
    // at the end. The caller unloads it. The search is the program's only one
    static S32 GetFirstModule(const FSFileSpec &directory, U32 type, PIMModule *&module)
    {
        sDirectory = directory;
        sType = type;
        return GetModule(true, module);
    }
    static S32 GetNextModule(PIMModule *&module) { return GetModule(false, module); }

    void *GetEntry(const UString &name) const { return (void *)GetProcAddress(mInstance, name); }
    const UString &GetName() const { return mGetName(); }
    U32 GetType() const { return mGetType(); }
    bool IsValid() const { return mIsValid(); }
    void Unload() { delete this; }

private:
    typedef const UString &(*GetNameFunction)();
    typedef U32 (*GetTypeFunction)();
    typedef bool (*IsValidFunction)();

    PIMModule(HINSTANCE instance, GetNameFunction getName, GetTypeFunction getType, IsValidFunction isValid);
    ~PIMModule();

    static S32 GetModule(bool isFirst, PIMModule *&module);

    GetNameFunction mGetName;
    GetTypeFunction mGetType;
    IsValidFunction mIsValid;
    HINSTANCE mInstance;

    static FSFileSpec sDirectory;
    static U32 sType;
};

ASSERT_SIZE(PIMModule, 0x10);

LLE_API S32 PIMInitialize();

#endif
