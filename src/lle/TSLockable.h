// TSLockable: a base for what several threads read and write (lle's exports).
#ifndef LLE_TSLOCKABLE_H
#define LLE_TSLOCKABLE_H

#include "../common/StaticAssert.h"
#include "ErrorSystem.h"
#include "LLEApi.h"
#include "TSScheduler.h"

class LLE_API TSLockable {
public:
    TSLockable()
    {
        ES_VERIFY_AT("\\SSSI Development\\Low-Level Engine\\Thread System\\TSLockable.h", 30,
                     TSScheduler::CreateReadWriteLock(this->mLock) == keseOK);
    }
    virtual ~TSLockable() { TSScheduler::DestroyReadWriteLock(mLock); }

    void ReadLock() const { mLock->ReadLock(); }
    void ReadUnlock() const { mLock->ReadUnlock(); }
    void WriteLock() { mLock->WriteLock(); }
    void WriteUnlock() { mLock->WriteUnlock(); }

private:
    TSReadWriteLock *mLock;
};

ASSERT_SIZE(TSLockable, 0x8);

#endif
