#include "EETerrainTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureManager.h"
#include "../lle/GETextureSet.h"
#include "Class_0052aa81.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEButtonObject.h"
#include "EECliffTerrainTable.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"

#include <string.h>
#include <windows.h>

std::vector<EETerrainTable *> EETerrainTable::DAT_008d1fd8;
std::vector<EECliffTerrainTable *> EECliffTerrainTable::DAT_008d1fc0;
static Class_004cfb95 DAT_008d1fb8;
S32 EETerrainTable::DAT_008d1fd0;
U32 EECliffTerrainTable::DAT_008d1fe8;

EETerrainTable::EETerrainTable()
{
    mField_88 = -1;
    mFirstTexture = 0;
    mTextureCount = 0;
    mField_6c = 0;
    mIndex = 0;
    mNameString = 0;
    mField_74 = 0;
    mField_78 = 0;
    mTexturesWide = 0;
    mTexturesHigh = 0;
    mField_a4 = 0;
    mField_a8 = 0;
    mField_84 = false;
    mField_86 = false;
    mField_85 = false;
    mTextures = NULL;
    mReferenceCount = 0;
    mIsLoading = false;
    mListTexture = NULL;
}

S32 EETerrainTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    U32 textures = 0;
    S32 result;

    file.Open(kfsaRead);
    DAT_008d1fd0 = -1;
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1fd8.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbTerrainRow row;
            EETerrainTable *table = new EETerrainTable;
            table->mFirstTexture = textures;
            table->mTextureName.Load(file);
            result = DbReadRow(file, row, read);
            table->mName.Copy(row.name, 0, strlen(row.name), 0, true);
            table->mIndex = row.index;
            table->mNameString = row.nameString;
            table->mField_74 = row.field_74;
            table->mField_6c = row.field_6c;
            for (U32 j = 0; j < 3; j++) {
                U32 first = row.rangeFirst[j];
                U32 last = row.rangeLast[j];
                if (first > 0 && last > 0) {
                    for (U32 object = first; object <= last; object++)
                        table->mObjects.push_back(object);
                }
            }
            table->mField_a4 = row.field_a4;
            table->mField_a8 = row.field_a8;
            table->mTexturesWide = row.texturesWide;
            table->mTexturesHigh = row.texturesHigh;
            U32 tiles = table->mTexturesWide * table->mTexturesHigh;
            table->mField_78 = row.field_78;
            table->mField_84 = row.field_84;
            table->mField_86 = row.field_86;
            table->mField_85 = row.field_85;
            table->mField_88 = row.field_88;
            table->mField_ac = row.field_ac;
            table->mColor = GEColor(row.color[0] * (float)(1.0f / 255.0f), row.color[1] * (float)(1.0f / 255.0f), row.color[2] * (float)(1.0f / 255.0f));
            table->mField_cb = row.field_cb;
            if (DAT_008d1fd0 == -1 && table->mName.GetLength() > 0 && table->mIndex != -1)
                DAT_008d1fd0 = table->mIndex;
            textures += tiles;
            DAT_008d1fd8[i] = table;
            table->mTextureCount = tiles;
        }
    }
    file.Close();
    return result;
}

void EETerrainTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1fd8.size(); i++) {
        if (DAT_008d1fd8[i] != NULL) {
            U32 textures = DAT_008d1fd8[i]->mTexturesWide * DAT_008d1fd8[i]->mTexturesHigh;
            if (DAT_008d1fd8[i]->mTextures != NULL) {
                for (U32 j = 0; j < textures; j++)
                    DAT_008d1fd8[i]->mTextures[j]->Dereference();
            }
            delete DAT_008d1fd8[i];
        }
    }
    DAT_008d1fd8.resize(0);
}

void EETerrainTable::FUN_004d5723(FSFileSpec &file)
{
    fprintf(file, "\n\n**********Terrain Table*********\n\n");
    for (U32 i = 0; i < DAT_008d1fd8.size(); i++) {
        EETerrainTable *table = FUN_004d5d21(i);
        if (table != NULL) {
            if (table->mReferenceCount > 0)
                fprintf(file, "\t%s has a media count of %d\n", (const char *)table->mName, table->mReferenceCount);
            if (table->mListTexture != NULL)
                fprintf(file, "\t%s was loaded for list box display\n", (const char *)table->mName);
        }
    }
}

void EETerrainTable::FUN_004d579a(GETerrainMesh &mesh)
{
    DAT_008d1fb8.Enter();
    if (mReferenceCount == 0) {
        mReferenceCount = 1;
        mIsLoading = true;
        DAT_008d1fb8.Leave();
        FUN_004d5934();
        DAT_008d1fb8.Enter();
        GETextureSet *textures = mesh.GetRegisteredTextureSet(mUnknown40);
        for (S32 y = 0; y < mTexturesHigh; y++) {
            for (S32 x = 0; x < mTexturesWide; x++)
                textures->SetTexture(mTexturesWide - x - 1, y, mTextures[mTexturesWide * y + x]);
        }
        mIsLoading = false;
    } else {
        mReferenceCount++;
        DAT_008d1fb8.Leave();
        while (mIsLoading == true)
            Sleep(1);
        DAT_008d1fb8.Enter();
    }
    DAT_008d1fb8.Leave();
}

GETexture *EETerrainTable::FUN_004d586f(UString &name)
{
    GETextureDescription description;

    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mMipLevelsToDrop = DAT_00918ea8.mValues.mTerrainMIPLevelsToDrop;
    description.mHasAlpha = mField_85;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mCreateMIPMaps = true;
    GETexture *texture = gTextureManager->LoadTexture(name, description);
    texture->Reference();
    texture->SetFrame(0);
    texture->SetStageAlphaMode(kStageModulate, kAllStages);
    texture->SetStageColorMode(kStageModulate, kAllStages);
    texture->SetStageMinFilterMode(kFilterLinear, kAllStages);
    texture->SetStageMagFilterMode(kFilterLinear, kAllStages);
    texture->SetStageMipMapBias(-1.0f, kAllStages);
    texture->SetStageTextureAddressingMode(kAddressingClamp, kAllStages);
    if (DAT_00918ea8.mValues.mTrilinearFilter)
        texture->SetStageMipFilterMode(kFilterBest, kAllStages);
    else
        texture->SetStageMipFilterMode(kFilterLinear, kAllStages);
    return texture;
}

#ifdef PORT
// One of its textures: the number comes before the extension, which some have in The Art of Conquest (our name)
static UString GetTextureName(const UString &texture, U32 number)
{
    UString name;
    const char *ending = strrchr((const char *)texture, '.');

    if (ending != NULL)
        sprintf(name, "%.*s_%d%s", (int)(ending - (const char *)texture), (const char *)texture, number, ending);
    else
        sprintf(name, "%s_%d", (const char *)texture, number);
    return name;
}
#endif

void EETerrainTable::FUN_004d5934()
{
    UString name;
    U32 count = mTexturesWide * mTexturesHigh;

    mTextures = new GETexture *[count];
    U32 i = 0;
    for (U32 number = count; number > 0; number--) {
        name = "";
#ifdef PORT
        name = GetTextureName(mTextureName, number);
#else
        sprintf(name, "%s_%d", (const char *)mTextureName, number);
#endif
        mTextures[i++] = FUN_004d586f(name);
    }
}

void EETerrainTable::FUN_004d5a54(GETextureSet *textures)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_008d1fb8.Enter();
    if (mReferenceCount > 0) {
        for (S32 y = 0; y < mTexturesHigh; y++) {
            for (S32 x = 0; x < mTexturesWide; x++)
                textures->SetTexture(mTexturesWide - x - 1, y, mTextures[mTexturesWide * y + x]);
        }
    }
    DAT_008d1fb8.Leave();
}

void EETerrainTable::FUN_004d59af()
{
    UString name;

    for (U32 i = 0; i < DAT_008d1fd8.size(); i++) {
        EETerrainTable *table = FUN_004d5d21(i);
        if (table != NULL) {
            name = "";
#ifdef PORT
            name = GetTextureName(table->mTextureName, 1);
#else
            sprintf(name, "%s_1", (const char *)table->mTextureName);
#endif
            table->mListTexture = table->FUN_004d586f(name);
            if (table->mObjects.size() > 0) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[table->mObjects[0]];
                if (unitClass != NULL)
                    unitClass->mButton->FUN_004cfdcd();
            }
        }
    }
}

void EETerrainTable::FUN_004d5acb(GETerrainMesh &mesh)
{
    while (mIsLoading == true)
        Sleep(1);
    DAT_008d1fb8.Enter();
    if (mReferenceCount == 1) {
        mReferenceCount = 0;
        GETextureSet *textures = mesh.GetRegisteredTextureSet(mUnknown40);
        for (S32 y = 0; y < mTexturesHigh; y++) {
            for (S32 x = 0; x < mTexturesWide; x++)
                textures->SetTexture(x, y, NULL);
        }
        U32 count = mTexturesWide * mTexturesHigh;
        for (U32 i = 0; i < count; i++) {
            mTextures[i]->Dereference();
            mTextures[i] = NULL;
        }
        delete[] mTextures;
        mTextures = NULL;
    } else if (mReferenceCount > 0) {
        mReferenceCount--;
    }
    DAT_008d1fb8.Leave();
}

void EETerrainTable::FUN_004d5b81()
{
    for (U32 i = 0; i < DAT_008d1fd8.size(); i++) {
        EETerrainTable *table = FUN_004d5d21(i);
        if (table != NULL) {
            table->mListTexture->Dereference();
            table->mListTexture = NULL;
            if (table->mObjects.size() > 0) {
                EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[table->mObjects[0]];
                if (unitClass != NULL)
                    unitClass->mButton->FUN_004d031c();
            }
        }
    }
}

EECliffTerrainTable::EECliffTerrainTable()
    : mField_6c(0), mField_70(0), mField_74(0), mField_78(false)
{
}

S32 EECliffTerrainTable::Create(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    bool found = false;
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1fc0.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbCliffTerrainRow row;
            EECliffTerrainTable *table;
            result = DbReadRow(file, row, read);
            if (row.index >= 0) {
                table = new EECliffTerrainTable;
                table->mName = row.name;
                table->mField_6c = row.field_6c;
                table->mField_70 = row.field_70;
                table->mField_78 = row.field_78;
                table->mField_74 = row.field_74;
                if (!found) {
                    DAT_008d1fe8 = i;
                    found = true;
                }
            } else {
                table = NULL;
            }
            DAT_008d1fc0[i] = table;
        }
    }
    file.Close();
    return result;
}

S32 EECliffTerrainTable::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1fc0.size(); i++)
        delete DAT_008d1fc0[i];
    DAT_008d1fc0.clear();
    return keseOK;
}
