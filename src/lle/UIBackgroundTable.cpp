#include "UIBackgroundTable.h"

#include <string.h>

#include "ErrorSystem.h"
#include "FileSystem.h"

std::vector<UIBackgroundTable *> UIBackgroundTable::sUIBackgroundArray;

// a record of the table; the fields' names are ours
struct UIDbBackground {
    char mName[100];                            // for those who edit it
    char mTextureFile[100];
    float mTop;                                 // UILayoutUtility's
    float mBottom;
    float mLeft;
    float mRight;
    float mTileWidthPercent;
    float mTileHeightPercent;
    float mOpacity;
    S32 mID;
    U32 mBackgroundID;
    U32 mFormID;
    S32 mTextureTop;                            // in the texture's pixels
    S32 mTextureLeft;
    S32 mTextureBottom;
    S32 mTextureRight;
    U32 mBackgroundType;
    U32 mTopType;
    U32 mBottomType;
    U32 mLeftType;
    U32 mRightType;
    S32 mNumCols;
    S32 mNumRows;
    S32 mDrawPriority;
    S32 mRed;                                   // to 255
    S32 mGreen;
    S32 mBlue;
    bool mVisible;
    bool mHasAlpha;
    bool mAttribute1;
    bool mAttribute2;
    bool mAttribute3;
};

UIBackgroundTable::UIBackgroundTable()
{
    mTileHeightPercent = 1.0f;
    mID = -1;
    mBackgroundID = -1;
    mTileWidthPercent = 1.0f;
    mFormID = -1;
    mOpacity = 1.0f;
    mBackgroundType = 0;
    mVisible = false;
    mAttribute1 = false;
    mAttribute2 = false;
    mAttribute3 = false;
    mDrawPriority = 1;
}

S32 UIBackgroundTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        sUIBackgroundArray.resize(count, 0);
        for (U32 i = 0; i < count; i++) {
            UIDbBackground data;
            UIBackgroundTable *background;
            result = file.Read((unsigned char *)&data, sizeof(data), read);
            if (strlen(data.mName) > 0) {
                background = new UIBackgroundTable;
                background->mID = data.mID;
                background->mBackgroundID = data.mBackgroundID;
                background->mFormID = data.mFormID;
                background->mTextureFile.Copy(data.mTextureFile, 0, strlen(data.mTextureFile), 0, true);
                background->mTextureRect = GERectangle(data.mTextureLeft, data.mTextureTop, data.mTextureRight,
                                                       data.mTextureBottom);
                background->mBackgroundType = data.mBackgroundType;
                background->mLayout.SetTop(data.mTopType, data.mTop);
                background->mLayout.SetBottom(data.mBottomType, data.mBottom);
                background->mLayout.SetLeft(data.mLeftType, data.mLeft);
                background->mLayout.SetRight(data.mRightType, data.mRight);
                background->mVisible = data.mVisible;
                background->mHasAlpha = data.mHasAlpha;
                background->mNumCols = data.mNumCols;
                background->mNumRows = data.mNumRows;
                background->mTileHeightPercent = data.mTileHeightPercent;
                background->mTileWidthPercent = data.mTileWidthPercent;
                background->mAttribute1 = data.mAttribute1;
                background->mAttribute2 = data.mAttribute2;
                background->mAttribute3 = data.mAttribute3;
                background->mOpacity = data.mOpacity;
                background->mColor = GEColor(data.mRed * (float)(1.0f / 255.0f), data.mGreen * (float)(1.0f / 255.0f),
                                             data.mBlue * (float)(1.0f / 255.0f));
                if (data.mDrawPriority <= 1)
                    background->mDrawPriority = 1;
                else
                    background->mDrawPriority = data.mDrawPriority;
            } else {
                background = 0;
            }
            sUIBackgroundArray[i] = background;
        }
    }
    file.Close();
    return result;
}

void UIBackgroundTable::DeleteAll()
{
    for (U32 i = 0; i < sUIBackgroundArray.size(); i++)
        delete sUIBackgroundArray[i];
    sUIBackgroundArray.resize(0, 0);
}
