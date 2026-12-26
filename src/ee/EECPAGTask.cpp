#include "EECPAGTask.h"

#include "../lle/FSFile.h"
#include "EEComplexUnit.h"
#include "EEWorld.h"

EECPAGTask::EECPAGTask()
{
    mUnknown24 = 0.0f;
    mTarget = NULL;
    mPlayer = NULL;
    mUnknown28 = 0;
    mUnknown2c = 0;
    mUnknown30 = false;
    mUnknown31 = false;
}

EECPAGTask::EECPAGTask(const EECPAGTask &other)
{
    mLocation = other.mLocation;
    mUnknown24 = other.mUnknown24;
    mUnknown28 = other.mUnknown28;
    mUnknown31 = other.mUnknown31;
    mUnknown2c = other.mUnknown2c;
    mUnknown30 = other.mUnknown30;
    mPlayer = other.mPlayer;
    mTarget = other.mTarget;
    if (mTarget != NULL)
        mTarget->Reference();
}

S32 EECPAGTask::FUN_0044203e(U32 major, U32 minor, FSFile &file)
{
    S32 result = mLocation.FUN_0047c5f9(major, minor, file);
    U32 id;

    id = 0;
    if (result == keseOK) {
        result = file.Read(id);
        mTarget = (EEComplexUnit *)id;          // until FUN_004420da
    }
    id = 0;
    if (result == keseOK) {
        result = file.Read(id);
        mPlayer = (EEPlayer *)id;
    }
    if (result == keseOK)
        result = file.Read(mUnknown24);
    if (result == keseOK)
        result = file.Read(mUnknown28);
    if (result == keseOK)
        result = file.Read(mUnknown2c);
    if (result == keseOK)
        result = file.Read(mUnknown30);
    if (result == keseOK)
        result = file.Read(mUnknown31);
    return result;
}

S32 EECPAGTask::FUN_004420da(U32 major, U32 minor)
{
    S32 result = mLocation.FUN_0047c676(major, minor);

    mPlayer = EEWorld::DAT_00918300.GetPlayer((U32)mPlayer);
    if ((U32)mTarget != 0xffffffff) {
        mTarget = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mTarget));
        if (mTarget != NULL)
            mTarget->Reference();
    } else {
        mTarget = NULL;
    }
    return result;
}

S32 EECPAGTask::FUN_0044213e(U32 major, U32 minor, FSFile &file)
{
    U32 id = 0xffffffff;
    S32 result = mLocation.FUN_0047c680(major, minor, file);

    id = mTarget != NULL ? mTarget->GetUnitID() : 0xffffffff;
    if (result == keseOK)
        result = file.Write(id);
    id = mPlayer != NULL ? mPlayer->GetPlayerNumber() : 0;
    if (result == keseOK)
        result = file.Write(id);
    if (result == keseOK)
        result = file.Write(mUnknown24);
    if (result == keseOK)
        result = file.Write(mUnknown28);
    if (result == keseOK)
        result = file.Write(mUnknown2c);
    if (result == keseOK)
        result = file.Write(mUnknown30);
    if (result == keseOK)
        result = file.Write(mUnknown31);
    return result;
}

EECPAGTask &EECPAGTask::operator=(const EECPAGTask &other)
{
    mLocation = other.mLocation;
    mUnknown24 = other.mUnknown24;
    mUnknown28 = other.mUnknown28;
    mUnknown31 = other.mUnknown31;
    mUnknown2c = other.mUnknown2c;
    mUnknown30 = other.mUnknown30;
    mPlayer = other.mPlayer;
    FUN_00442246(other.mTarget);
    return *this;
}

void EECPAGTask::FUN_00442246(EEComplexUnit *target)
{
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = target;
    if (mTarget != NULL)
        mTarget->Reference();
}

EECPAGTask::~EECPAGTask()
{
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = NULL;
}
