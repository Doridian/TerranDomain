#include "EEButtonObject.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GETexture.h"
#include "DbRowReader.h"
#include "DbRows.h"

std::vector<EEButtonObject *> EEButtonObject::DAT_008cfa50;
Class_004cfb95 EEButtonObject::DAT_008cfa48;

EEButtonObject::EEButtonObject()
    : mTexture(NULL), mLeft(0.0f), mTop(0.0f), mReferenceCount(0)
{
    mIsLoading = false;
}

EEButtonObject::~EEButtonObject()
{
    if (mTexture != NULL)
        mTexture->Dereference();
}

S32 EEButtonObject::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008cfa50.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbButtonRow row;
            EEButtonObject *button = new EEButtonObject;
            DAT_008cfa50[i] = button;
            result = DbReadRowBytes(file, row, read);
            button->mField_d4 = row.field_d4;
            button->mField_d0 = row.field_d0;
            button->mIndex = row.index;
            button->mFile.Copy(row.file, 0, strlen(row.file), 0, true);
            button->mUILocation = row.uiLocation;
            button->mField_d8 = row.field_d8;
            if (result != keseOK)
                break;
        }
    }
    file.Close();
    return result;
}

void EEButtonObject::DeleteAll()
{
    for (U32 i = 0; i < DAT_008cfa50.size(); i++)
        delete DAT_008cfa50[i];
    DAT_008cfa50.resize(0);
}

void EEButtonObject::FUN_004cfd6e(FSFileSpec &file)
{
    fprintf(file, "\n\n**********Button Database Table*********\n\n");
    for (U32 i = 0; i < DAT_008cfa50.size(); i++) {
        EEButtonObject *button = DAT_008cfa50[i];
        if (button != NULL && button->mReferenceCount > 0)
            fprintf(file, "\t%s (filename) has a media count of %d\n", (const char *)button->mFile,
                    button->mReferenceCount);
    }
}

S32 EEButtonObject::FUN_004cfdcd()
{
    S32 result = keseOK;

    DAT_008cfa48.Enter();
    if (mReferenceCount == 0) {
        mReferenceCount = 1;
        mIsLoading = true;
        DAT_008cfa48.Leave();
        result = FUN_004cfe6b();
        if (result != keseOK) {
            DAT_008cfa48.Enter();
            mReferenceCount = 0;
            DAT_008cfa48.Leave();
        }
        DAT_008cfa48.Enter();
        mIsLoading = false;
    } else {
        mReferenceCount++;
        DAT_008cfa48.Leave();
        while (mIsLoading == true)
            Sleep(1);
        DAT_008cfa48.Enter();
    }
    DAT_008cfa48.Leave();
    return result;
}

S32 EEButtonObject::FUN_004d031c()
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_008cfa48.Enter();
    if (mReferenceCount == 1) {
        mTexture->Dereference();
        mTexture = NULL;
        mReferenceCount = 0;
    } else if (mReferenceCount > 0) {
        mReferenceCount--;
    }
    DAT_008cfa48.Leave();
    return keseOK;
}
