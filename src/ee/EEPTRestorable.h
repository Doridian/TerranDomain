// EEPTGeneric, EEPTRestorable, EEPTPRestorable: what makes a part of a saved game of a
// number, of an object, and of a pointer to an object (the names are RTTI's). Their
// functions are made in EEPTRestorable.cpp.
#ifndef EE_EEPTRESTORABLE_H
#define EE_EEPTRESTORABLE_H

#include "../common/Types.h"
#include "../lle/FSPersistent.h"

template <class T>
class EEPTGeneric : public FSPersistent {
public:
    EEPTGeneric(T value, S32 tagID) : FSPersistent(tagID) { mValue = value; }

    virtual void GetChecksum(ESChecksum &checksum) const;       // nothing
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual FSPersistent *CreateDefault() const;

    T mValue;                                                   // 8
};

template <class T>
class EEPTRestorable : public FSPersistent {
public:
    EEPTRestorable(const T &value, S32 tagID);

    virtual void GetChecksum(ESChecksum &checksum) const;       // nothing
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual FSPersistent *CreateDefault() const;

    T mValue;                                                   // 8
};

template <class T>
class EEPTPRestorable : public FSPersistent {
public:
    EEPTPRestorable(T *object, S32 tagID) : FSPersistent(tagID)
    {
        mObject = object;
        mOwnsObject = true;
    }

    virtual void GetChecksum(ESChecksum &checksum) const;
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEPTPRestorable();
    virtual FSPersistent *CreateDefault() const;                // with a new object

    void SetOwnsObject(bool owns) { mOwnsObject = owns; }       // (our name)

    T *mObject;                                                 // 8
    bool mOwnsObject;                                           // c deletes it
};

#endif
