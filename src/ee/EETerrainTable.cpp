#include "EETerrainTable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GETerrainMesh.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureSet.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEButtonObject.h"
#include "EEUnitClass.h"

#include <string.h>
#include <windows.h>

std::vector<EETerrainTable *> EETerrainTable::DAT_008d1fd8;
Class_004cfb95 EETerrainTable::DAT_008d1fb8;
S32 EETerrainTable::DAT_008d1fd0;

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
            table->mColor = GEColor(row.color[0] / 255.0f, row.color[1] / 255.0f, row.color[2] / 255.0f);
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

void EETerrainTable::FUN_004d5934()
{
    UString name;
    U32 count = mTexturesWide * mTexturesHigh;

    mTextures = new GETexture *[count];
    U32 i = 0;
    for (U32 number = count; number > 0; number--) {
        name = "";
        sprintf(name, "%s_%d", (const char *)mTextureName, number);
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
            sprintf(name, "%s_1", (const char *)table->mTextureName);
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
