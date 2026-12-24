// FSPersistentList: an object of each persistent class, by its tag (lle's
// exports). There is one list, made when it's first asked for.
#ifndef LLE_FSPERSISTENTLIST_H
#define LLE_FSPERSISTENTLIST_H

#include "FSPersistent.h"
#include "TSLockable.h"

#include <map>

class LLE_API FSPersistentList : public TSLockable {
public:
    static FSPersistentList *Instance();
    static void Shutdown(bool);

    virtual ~FSPersistentList();

    FSPersistent *CreateDefaultPersistent(S32 tagID);       // NULL: no such class
    S32 RegisterPersistent(FSPersistent *persistent);       // takes it

private:
    FSPersistentList();

    typedef std::map<S32, FSPersistent *> PersistentMap;

    PersistentMap mPersistents;

    static TSLockable sCreateSingletonLock;
    static FSPersistentList *sSingleton;
};

ASSERT_SIZE(FSPersistentList, 0x14);

#endif
