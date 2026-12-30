// WONAPI::CDKey: the game's CD key, for WON's lobby (from RTTI). It's a part of WON's library, which isn't
// decompiled: this is only what the game's side needs of it.
#ifndef EE_WONCDKEY_H
#define EE_WONCDKEY_H

#include "../common/Platform.h"
#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <string>

namespace WONAPI {

class RefCount {
public:
    virtual ~RefCount();

    void FUN_0041078b()                         // one who has it lets go of it
    {
        if (InterlockedDecrement(&mCount) <= 0)
            delete this;
    }

    void Reference() { InterlockedIncrement(&mCount); }         // (our name)

    S32 mCount;                                 // 4 (our name)
};

template <class T> class SmartPtr {
public:
#ifdef PORT
    SmartPtr() : mPointer(NULL) {}
#endif
    SmartPtr(const SmartPtr &other) : mPointer(Referenced(other.mPointer)) {}
    ~SmartPtr()
    {
        if (mPointer != NULL)
            mPointer->FUN_0041078b();
    }

    T *operator->() const { return mPointer; }
    static T *Referenced(T *object)             // (our name)
    {
        if (object != NULL) {
            object->Reference();
            return object;
        }
        return NULL;
    }

    T *mPointer;                                // 0 (our name)
};

class CDKey {
public:
    CDKey(const std::string &product);          // 0068ab90

    virtual void FUN_006aaae0();

    bool FUN_0068ae30(const std::string &text);         // takes what somebody typed; false if it can't be a key
    bool FUN_0068bc00(S32 root, const char *path);      // writes it to the registry
    bool FUN_0068bd70(S32 root, const char *path);      // reads it from there

    std::string mProduct;                       // 4 (this and the next: our names)
    SmartPtr<RefCount> mKey;                    // 14
    bool mUnknown18;                            // 18
};

ASSERT_SIZE(CDKey, 0x1c);

}

#endif
