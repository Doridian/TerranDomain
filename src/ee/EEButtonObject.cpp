#include "EEButtonObject.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEBitmap.h"
#include "../lle/GERasterizer.h"
#include "../lle/GERectangle.h"
#include "../lle/GESurface.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "Class_0052aa81.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EmpireEarth.h"

std::vector<EEButtonObject *> EEButtonObject::DAT_008cfa50;
static Class_004cfb95 DAT_008cfa48;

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

S32 EEButtonObject::FUN_004cfe6b()
{
    GETextureDescription description;
    S32 result = keseOK;

    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = false;
    if (DAT_00919794->GetPrimarySurface(DAT_00918ea8.mValues.mScreenID)->GetWidth() > 800)
        description.mMipLevelsToDrop = 0;
    else
        description.mMipLevelsToDrop = 1;
    description.mHasAlpha = mIndex < 50;
    mTexture = gTextureManager->LoadTexture(mFile, description);
    if (mTexture != NULL) {
        mTexture->Reference();
        mTexture->SetStageMinFilterMode(kFilterPoint, kAllStages);
        mTexture->SetStageMagFilterMode(kFilterPoint, kAllStages);
        mTexture->SetStageMipFilterMode(kFilterPoint, kAllStages);
        mTexture->SetStageMipMapBias(0.0f, kAllStages);
        mLeft = (KEPT)(mField_d4 * 41) / (KEPT)(mTexture->GetWidth() << mTexture->GetNumMipLevelsToDrop());
        mTop = (KEPT)(mField_d0 * 41) / (KEPT)(mTexture->GetHeight() << mTexture->GetNumMipLevelsToDrop());
    } else {
        result = kErrorNotFound;
    }
    return result;
}

void EEButtonObject::FUN_004cff8b(GEBitmap *bitmap, const GERectangle *rectangle, U32 screen)
{
#ifdef PORT                                     // it isn't loaded yet
    if (mTexture == NULL)
        return;
#endif
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;
    float width = (KEPT)(mTexture->GetWidth() << mTexture->GetNumMipLevelsToDrop());
    KEPT height = (KEPT)(mTexture->GetHeight() << mTexture->GetNumMipLevelsToDrop());
    float right;
    float bottom;

    if (mTexture != NULL) {
        bitmap->SetTexture(mTexture, screen);
        if (width >= 256.0f) {
            right = 40.0f / width;
            bottom = 40.0f / height;
        } else {
            right = (KEPT)(mTexture->GetWidth() - 1) / (KEPT)mTexture->GetWidth();
            bottom = (KEPT)(mTexture->GetHeight() - 1) / (KEPT)mTexture->GetHeight();
        }
        KEPT half = 1.0f / (KEPT)mTexture->GetWidth();

        leftTop.SetU(half + mLeft);
        leftTop.SetV(half + mTop);
        rightBottom.SetU(half + mLeft + right);
        rightBottom.SetV(half + mTop + bottom);
        rightTop.SetU(rightBottom.GetU());
        rightTop.SetV(leftTop.GetV());
        leftBottom.SetU(leftTop.GetU());
        leftBottom.SetV(rightBottom.GetV());
        bitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
        bitmap->SetXYScale((rectangle->GetWidth() + 1.0f) / (KEPT)mTexture->GetWidth(),
                           (rectangle->GetHeight() + 1.0f) / (KEPT)mTexture->GetHeight());
    }
}

void EEButtonObject::FUN_004d016b(GEBitmap *bitmap, const GERectangle *rectangle, U32 screen)
{
#ifdef PORT                                     // it isn't loaded yet
    if (mTexture == NULL)
        return;
#endif
    GETextureCoordinate leftTop;
    GETextureCoordinate rightTop;
    GETextureCoordinate leftBottom;
    GETextureCoordinate rightBottom;
    float width = (KEPT)(mTexture->GetWidth() << mTexture->GetNumMipLevelsToDrop());
    KEPT height = (KEPT)(mTexture->GetHeight() << mTexture->GetNumMipLevelsToDrop());
    float right;
    KEPT bottom;

    bitmap->SetTexture(mTexture, screen);
    if (width >= 256.0f) {
        right = 40.0f / width;
        bottom = 40.0f / height;
    } else {
        right = (KEPT)(mTexture->GetWidth() - 1) / (KEPT)mTexture->GetWidth();
        bottom = (KEPT)(mTexture->GetHeight() - 1) / (KEPT)mTexture->GetHeight();
    }
    leftTop.SetU(mLeft);
    leftTop.SetV(mTop);
    rightBottom.SetU(right + mLeft);
    rightBottom.SetV(bottom + mTop);
    rightTop.SetU(rightBottom.GetU());
    rightTop.SetV(leftTop.GetV());
    leftBottom.SetU(leftTop.GetU());
    leftBottom.SetV(rightBottom.GetV());
    bitmap->SetTextureCoordinates(leftTop, rightTop, leftBottom, rightBottom);
    bitmap->SetXYScale((rectangle->GetWidth() + 1.0f) / (KEPT)mTexture->GetWidth(),
                       (rectangle->GetHeight() + 1.0f) / (KEPT)mTexture->GetHeight());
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

S32 EEButtonObject::FUN_004d036e()
{
    GETextureDescription description;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    S32 result = keseOK;

    DAT_008cfa48.Enter();
    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mCreateMIPMaps = false;
    if (DAT_00919794->GetPrimarySurface(DAT_00918ea8.mValues.mScreenID)->GetWidth() > 800)
        description.mMipLevelsToDrop = 0;
    else
        description.mMipLevelsToDrop = 0;
    for (U32 i = 0; i < DAT_008cfa50.size() && result == keseOK; i++) {
        EEButtonObject *button = DAT_008cfa50[i];

        if (button != NULL && button->mReferenceCount > 0) {
            description.mHasAlpha = button->mIndex < 50;
            result = gTextureManager->ReloadTexture(button->mFile, description);
        }
    }
    DAT_008cfa48.Leave();
    return result;
}
