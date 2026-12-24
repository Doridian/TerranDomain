#include "FSPersistentList.h"

TSLockable FSPersistentList::sCreateSingletonLock;
FSPersistentList *FSPersistentList::sSingleton = NULL;

FSPersistentList::FSPersistentList()
{
}

FSPersistentList::~FSPersistentList()
{
    PersistentMap::iterator item;
    for (item = mPersistents.begin(); item != mPersistents.end(); ++item)
        delete item->second;
    mPersistents.clear();
}

FSPersistent *FSPersistentList::CreateDefaultPersistent(S32 tagID)
{
    FSPersistent *result = NULL;
    PersistentMap::iterator item;
    for (item = mPersistents.begin(); item != mPersistents.end(); ++item) {
        if (item->second->GetTagID() == tagID) {
            result = item->second->CreateDefault();
            break;
        }
    }
    return result;
}

void FSPersistentList::Shutdown(bool)
{
    sCreateSingletonLock.WriteLock();
    if (sSingleton != NULL) {
        delete sSingleton;
        sSingleton = NULL;
    }
    sCreateSingletonLock.WriteUnlock();
}

FSPersistentList *FSPersistentList::Instance()
{
    if (sSingleton == NULL) {
        sCreateSingletonLock.WriteLock();
        if (sSingleton == NULL)
            sSingleton = new FSPersistentList;
        sCreateSingletonLock.WriteUnlock();
    }
    return sSingleton;
}

S32 FSPersistentList::RegisterPersistent(FSPersistent *persistent)
{
    S32 result = keseOK;
    S32 tagID = persistent->GetTagID();
    WriteLock();
    PersistentMap::iterator found = mPersistents.find(tagID);
    if (found == mPersistents.end())
        mPersistents.insert(PersistentMap::value_type(tagID, persistent));
    else {
        delete persistent;
        result = kErrorAlreadyDone;
    }
    WriteUnlock();
    return result;
}
