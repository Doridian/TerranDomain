#include "EESoundObject.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/SESoundManager.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EmpireEarth.h"

std::vector<EESoundObject *> EESoundObject::DAT_008d1f78;
static Class_004cfb95 DAT_008d1f70;

EESoundObject::EESoundObject()
    : mField_7c(0.0f)
{
    mSound = 0;
    mField_6c = 0;
    mField_70 = 0;
    mField_74 = 0;
    mReferenceCount = 0;
    mField_78 = false;
    mIsLoading = false;
}

EESoundObject::~EESoundObject()
{
    if (mReferenceCount > 0) {
        mReferenceCount = 1;
        FUN_004d4aee();
    }
}

S32 EESoundObject::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1f78.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbSoundRow row;
            EESoundObject *sound = new EESoundObject;
            sound->mFile.Load(file);
            result = DbReadRow(file, row, read);
            sound->mField_6c = row.field_6c;
            sound->mField_70 = row.field_70;
            sound->mField_74 = row.field_74;
            sound->mField_78 = row.field_78;
            sound->mField_7c = row.field_7c * (float)(1.0f / 100.0f);
            DAT_008d1f78[i] = sound;
        }
    }
    file.Close();
    return result;
}

void EESoundObject::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1f78.size(); i++)
        delete DAT_008d1f78[i];
    DAT_008d1f78.resize(0);
}

void EESoundObject::FUN_004aef7f(float volume)
{
    mField_7c = volume;
}

void EESoundObject::FUN_004d4947(FSFileSpec &file)
{
    fprintf(file, "\n\n**********Sound Object Table*********\n\n");
    for (U32 i = 0; i < DAT_008d1f78.size(); i++) {
        EESoundObject *sound = DAT_008d1f78[i];
        if (sound != NULL && sound->mReferenceCount > 0)
            fprintf(file, "\t%s has a media count of %d\n", (const char *)sound->mFile, sound->mReferenceCount);
    }
}

S32 EESoundObject::FUN_004d49a6()
{
    DAT_008d1f70.Enter();
    S32 result = keseOK;
    if (mReferenceCount == 0) {
        mReferenceCount = 1;
        mIsLoading = true;
        DAT_008d1f70.Leave();
        if (mFile.GetLength() > 0) {
            mSound = gSoundManager->Load(mFile, mField_70, mField_6c);
            result = mSound != -1 ? keseOK : kErrorFailed;
        } else {
            result = kErrorFailed;
        }
        DAT_008d1f70.Enter();
        mIsLoading = false;
    } else {
        mReferenceCount++;
        DAT_008d1f70.Leave();
        while (mIsLoading == true)
            Sleep(1);
        DAT_008d1f70.Enter();
    }
    DAT_008d1f70.Leave();
    return result;
}

S32 EESoundObject::FUN_004d4a69(float a, float b, float c)
{
    S32 result = keseOK;

    if (mFile.GetLength() > 0) {
        mSound = gSoundManager->Load(mFile, mField_70, mField_6c);
        if (mSound == -1)
            result = kErrorFailed;
    } else {
        result = kErrorFailed;
    }
    if (result == keseOK) {
        U32 instance = gSoundManager->Play(mSound, a, b, c, false, NULL);
        if (instance != -1) {
            gSoundManager->RegisterOneShotSound(mSound, instance);
        } else {
            result = kErrorFailed;
            gSoundManager->Unload(mSound);
        }
    }
    return result;
}

void EESoundObject::FUN_004d4aee()
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_008d1f70.Enter();
    if (mReferenceCount == 1) {
        mReferenceCount = 0;
        gSoundManager->Unload(mSound);
        mSound = 0;
    } else if (mReferenceCount > 1) {
        mReferenceCount--;
    }
    DAT_008d1f70.Leave();
}

void EESoundObject::FUN_004d4a51()
{
    FUN_004d4a69(1.0f, 0.0f, 1.0f);
}
