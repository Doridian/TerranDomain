// The objects as db\dbobjects.dat has them, and what several of the tables'
// sources share ("EEDatabase.h", in the original's directory Database).
#ifndef EE_EEDATABASE_H
#define EE_EEDATABASE_H

#include "../common/StaticAssert.h"
#include "../lle/ErrorSystem.h"
#include "../lle/TSScheduler.h"
#include "../lle/UString.h"
#include "DbRows.h"

#include <vector>

class FSFile;
class FSFileSpec;

// The original's path for ESVerify, which its headers have without the drive.
#define EE_DATABASE_HEADER "\\SSSI Development\\Empire Earth\\Database\\EEDatabase.h"

// The lock of a table whose objects load their media when they're first used:
// a static of the table's, made before WinMain.
class Class_004cfb95 {
public:
    Class_004cfb95()
    {
        ES_VERIFY_AT(EE_DATABASE_HEADER, 27, TSScheduler::CreateCriticalSection(this->mLock) == keseOK);
    }
    ~Class_004cfb95() { TSScheduler::DestroyCriticalSection(mLock); }

    void Enter() { mLock->Enter(); }
    void Leave() { mLock->Leave(); }

private:
    TSCriticalSection *mLock;
};

// A row of dbobjects. EEUnitClass is made from it.
class EEDbObject {
public:
    EEDbObject() {}
    virtual ~EEDbObject() {}

    S32 FUN_004d108b(FSFile *file);     // reads the row

    DbObjectRow mRow;
    UString mUnknown7a0;                // stays empty
};

ASSERT_SIZE(EEDbObject, 0x7b0);

class EEDatabase {
public:
    EEDatabase();
    virtual ~EEDatabase();

    EEDbObject *FUN_004d07e0(U32 index);        // NULL if there's no such row
    U32 FUN_004d080b();                         // how many rows
    S32 FUN_004d0825(FSFile &file);             // reads them all
    void FUN_004d08f0();                        // deletes them

private:
    std::vector<EEDbObject *> *mObjects;
};

ASSERT_SIZE(EEDatabase, 0x8);

#endif
