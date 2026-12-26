#include "EEGraphicObject.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEModel.h"
#include "../lle/GETexture.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEOrbital.h"
#include "EESoundObject.h"
#include "EEWheel.h"

std::vector<EEGraphicObject *> EEGraphicObject::DAT_008d1d68;
Class_004cfb95 EEGraphicObject::DAT_008d1d50;
EEGraphicObject *EEGraphicObject::DAT_008d1d54;
EEGraphicObject *EEGraphicObject::DAT_008d1d58;
EEGraphicObject *EEGraphicObject::DAT_008d1d5c;
EEGraphicObject *EEGraphicObject::DAT_008d1d60;

EEGraphicObject::EEGraphicObject()
{
    U32 i;

    for (i = 0; i < kAnimationCount; i++) {
        mTextures[i] = NULL;
        mModels[i] = NULL;
        mFrameCounts[i] = 0;
        mSounds[i] = NULL;
        mOtherSounds[i] = NULL;
        mField_a0[i] = false;
        mField_8c[i] = 0;
        mFirstFrames[i] = 0;
        mLastFrames[i] = 0;
        mField_84[i] = 0;
        mField_90[i] = 0;
        mField_94[i] = 0;
        mField_88[i] = false;
        mField_78[i] = false;
        mWeaponMounts[i] = NULL;
    }
    mModelFile = NULL;
    mTextureFile = NULL;
    mOtherModelFile = NULL;
    mOtherTextureFile = NULL;
    for (i = 0; i < kAnimationCount; i++) {
        mModelFiles[i] = NULL;
        mTextureFiles[i] = NULL;
    }
    mIndex = -1;
    mField_2ac = -1;
    mField_2bc = 0.0f;
    mModel = NULL;
    mField_2a0 = 0.0f;
    mTexture = NULL;
    mOtherModel = NULL;
    mOtherTexture = NULL;
    mField_70 = 0;
    mField_74 = 0;
    mField_2a4 = 0;
    mField_298 = 0;
    mField_28c = 0;
    mReferenceCount = 0;
    mField_2b4 = 0.01f;
    mField_2c4 = 2;
    mField_2c0 = 0;
    mField_290 = false;
    mField_6c = true;
    mField_2b0 = false;
    mField_2c8 = true;
    mIsLoading = false;
}

EEGraphicObject::~EEGraphicObject()
{
    U32 i;

    if (mReferenceCount > 0) {
        mReferenceCount = 1;
        FUN_004d343b();
    }
    delete mModelFile;
    delete mTextureFile;
    delete mOtherModelFile;
    delete mOtherTextureFile;
    for (i = 0; i < kAnimationCount; i++) {
        delete mModelFiles[i];
        delete mTextureFiles[i];
    }
    for (i = 0; i < kAnimationCount; i++) {
        for (U32 j = 0; j < mPlayerColors[i].size(); j++)
            delete mPlayerColors[i][j];
    }
}

S32 EEGraphicObject::Create(FSFileSpec &file)
{
    UString name;
    U32 count = 0;
    U32 read;
    S32 result;

    file.Open(kfsaRead);
    DAT_008d1d60 = NULL;
    DAT_008d1d5c = NULL;
    DAT_008d1d58 = NULL;
    DAT_008d1d54 = NULL;
    result = file.Read(count);
    if (result == keseOK) {
        DAT_008d1d68.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbGraphicRow row;
            EEGraphicObject *graphic = new EEGraphicObject;
            DAT_008d1d68[i] = graphic;
            name.Load(file);
            name.Load(file);
            graphic->mModelFile = new UString((const char *)name);
            name.Load(file);
            graphic->mTextureFile = new UString((const char *)name);
            for (U32 j = 0; j < kAnimationCount; j++) {
                name.Load(file);
                graphic->mTextureFiles[j] = new UString((const char *)name);
                name.Load(file);
                graphic->mModelFiles[j] = new UString((const char *)name);
            }
            name.Load(file);
            graphic->mOtherModelFile = new UString((const char *)name);
            name.Load(file);
            graphic->mOtherTextureFile = new UString((const char *)name);
            result = DbReadRowBytes(file, row, read);
            FUN_004d1f6a(graphic, &row);
            if (graphic->mIndex == 0) {
                delete graphic;
                DAT_008d1d68[i] = NULL;
            }
        }
    }
    file.Close();
    return result;
}

void EEGraphicObject::DeleteAll()
{
    for (U32 i = 0; i < DAT_008d1d68.size(); i++)
        delete DAT_008d1d68[i];
    DAT_008d1d68.resize(0);
}

void EEGraphicObject::FUN_004d1f02(FSFileSpec &file)
{
    fprintf(file, "\n\n**********Graphic Object Table*********\n\n");
    for (U32 i = 0; i < DAT_008d1d68.size(); i++) {
        EEGraphicObject *graphic = DAT_008d1d68[i];
        if (graphic != NULL && graphic->mReferenceCount > 0)
            fprintf(file, "\t%s (filename) has a media count of %d\n", (const char *)*graphic->mModelFile,
                    graphic->mReferenceCount);
    }
}

void EEGraphicObject::FUN_004d1f6a(EEGraphicObject *graphic, DbGraphicRow *row)
{
    if (graphic != NULL) {
        graphic->mIndex = row->index;
        graphic->mField_2ac = row->field_2ac;
        graphic->mField_6c = row->field_6c;
        graphic->mField_70 = row->field_70;
        graphic->mField_74 = row->field_74;

        graphic->mFirstFrames[0] = row->firstFrame0;
        graphic->mLastFrames[0] = row->lastFrame0;
        graphic->mField_84[0] = row->field_84;
        graphic->mField_88[0] = row->field_88;
        graphic->mField_78[0] = row->field_78;
        graphic->mField_8c[0] = 300000;
        graphic->mSounds[0] = EESoundObject::FUN_00405a58(row->sound0);
        if (graphic->mSounds[0] != NULL)
            graphic->mField_90[0] = row->field_90;
        else
            graphic->mField_90[0] = -1;
        graphic->mOtherSounds[0] = EESoundObject::FUN_00405a58(row->otherSound0);
        if (graphic->mOtherSounds[0] != NULL)
            graphic->mField_94[0] = row->field_94;
        else
            graphic->mField_94[0] = -1;
        graphic->mField_a0[0] = row->field_a0;

        graphic->mFirstFrames[13] = row->firstFrame13;
        graphic->mLastFrames[13] = row->lastFrame13;
        graphic->mField_84[13] = row->field_ac;
        graphic->mField_88[13] = row->field_b0;
        graphic->mField_78[13] = row->field_a1;
        graphic->mField_8c[13] = row->field_b4;
        graphic->mSounds[13] = EESoundObject::FUN_00405a58(row->sound13);
        if (graphic->mSounds[13] != NULL)
            graphic->mField_90[13] = row->field_b8;
        else
            graphic->mField_90[13] = -1;
        graphic->mOtherSounds[13] = EESoundObject::FUN_00405a58(row->otherSound13);
        if (graphic->mOtherSounds[13] != NULL)
            graphic->mField_94[13] = row->field_bc;
        else
            graphic->mField_94[13] = -1;
        graphic->mField_a0[13] = row->field_c8;

        graphic->mFirstFrames[7] = row->firstFrame7;
        graphic->mLastFrames[7] = row->lastFrame7;
        graphic->mField_84[7] = row->field_d4;
        graphic->mField_88[7] = row->field_d8;
        graphic->mField_78[7] = row->field_c9;
        graphic->mField_8c[7] = row->field_dc;
        graphic->mSounds[7] = EESoundObject::FUN_00405a58(row->sound7);
        if (graphic->mSounds[7] != NULL)
            graphic->mField_90[7] = row->field_e0;
        else
            graphic->mField_90[7] = -1;
        graphic->mOtherSounds[7] = EESoundObject::FUN_00405a58(row->otherSound7);
        if (graphic->mOtherSounds[7] != NULL)
            graphic->mField_94[7] = row->field_e4;
        else
            graphic->mField_94[7] = -1;
        graphic->mField_a0[7] = row->field_f0;

        graphic->mFirstFrames[8] = row->firstFrame8;
        graphic->mLastFrames[8] = row->lastFrame8;
        graphic->mField_84[8] = row->field_fc;
        graphic->mField_88[8] = row->field_100;
        graphic->mField_78[8] = row->field_f1;
        graphic->mField_8c[8] = row->field_104;
        graphic->mSounds[8] = EESoundObject::FUN_00405a58(row->sound8);
        if (graphic->mSounds[8] != NULL)
            graphic->mField_90[8] = row->field_108;
        else
            graphic->mField_90[8] = -1;
        graphic->mOtherSounds[8] = EESoundObject::FUN_00405a58(row->otherSound8);
        if (graphic->mOtherSounds[8] != NULL)
            graphic->mField_94[8] = row->field_10c;
        else
            graphic->mField_94[8] = -1;
        graphic->mField_a0[8] = row->field_118;

        graphic->mFirstFrames[4] = row->firstFrame4;
        graphic->mLastFrames[4] = row->lastFrame4;
        graphic->mField_84[4] = row->field_124;
        graphic->mField_88[4] = row->field_128;
        graphic->mField_78[4] = row->field_119;
        graphic->mField_8c[4] = row->field_12c;
        graphic->mSounds[4] = NULL;
        graphic->mField_90[4] = -1;
        graphic->mOtherSounds[4] = NULL;
        graphic->mField_94[4] = -1;
        graphic->mField_a0[4] = row->field_130;

        graphic->mFirstFrames[5] = row->firstFrame5;
        graphic->mLastFrames[5] = row->lastFrame5;
        graphic->mField_84[5] = row->field_13c;
        graphic->mField_88[5] = row->field_140;
        graphic->mField_78[5] = row->field_131;
        graphic->mField_8c[5] = row->field_144;
        graphic->mSounds[5] = NULL;
        graphic->mField_90[5] = -1;
        graphic->mOtherSounds[5] = NULL;
        graphic->mField_94[5] = -1;
        graphic->mField_a0[5] = row->field_148;

        graphic->mFirstFrames[12] = row->firstFrame12;
        graphic->mLastFrames[12] = row->lastFrame12;
        graphic->mField_84[12] = row->field_154;
        graphic->mField_88[12] = row->field_158;
        graphic->mField_78[12] = row->field_149;
        graphic->mField_8c[12] = row->field_15c;
        graphic->mSounds[12] = EESoundObject::FUN_00405a58(row->sound12);
        if (graphic->mSounds[12] != NULL)
            graphic->mField_90[12] = row->field_160;
        else
            graphic->mField_90[12] = -1;
        graphic->mOtherSounds[12] = EESoundObject::FUN_00405a58(row->otherSound12);
        if (graphic->mOtherSounds[12] != NULL)
            graphic->mField_94[12] = row->field_164;
        else
            graphic->mField_94[12] = -1;
        graphic->mField_a0[12] = row->field_170;

        graphic->mFirstFrames[11] = row->firstFrame11;
        graphic->mLastFrames[11] = row->lastFrame11;
        graphic->mField_84[11] = row->field_17c;
        graphic->mField_88[11] = row->field_180;
        graphic->mField_78[11] = row->field_171;
        graphic->mField_8c[11] = row->field_184;
        graphic->mSounds[11] = EESoundObject::FUN_00405a58(row->sound11);
        if (graphic->mSounds[11] != NULL)
            graphic->mField_90[11] = row->field_188;
        else
            graphic->mField_90[11] = -1;
        graphic->mOtherSounds[11] = EESoundObject::FUN_00405a58(row->otherSound11);
        if (graphic->mOtherSounds[11] != NULL)
            graphic->mField_94[11] = row->field_18c;
        else
            graphic->mField_94[11] = -1;
        graphic->mField_a0[11] = row->field_198;

        graphic->mFirstFrames[9] = row->firstFrame9;
        graphic->mLastFrames[9] = row->lastFrame9;
        graphic->mField_84[9] = row->field_1a4;
        graphic->mField_88[9] = row->field_1a8;
        graphic->mField_78[9] = row->field_199;
        graphic->mField_8c[9] = row->field_1ac;
        graphic->mSounds[9] = EESoundObject::FUN_00405a58(row->sound9);
        if (graphic->mSounds[9] != NULL)
            graphic->mField_90[9] = row->field_1b0;
        else
            graphic->mField_90[9] = -1;
        graphic->mOtherSounds[9] = EESoundObject::FUN_00405a58(row->otherSound9);
        if (graphic->mOtherSounds[9] != NULL)
            graphic->mField_94[9] = row->field_1b4;
        else
            graphic->mField_94[9] = -1;
        graphic->mField_a0[9] = row->field_1c0;

        graphic->mFirstFrames[10] = row->firstFrame10;
        graphic->mLastFrames[10] = row->lastFrame10;
        graphic->mField_84[10] = row->field_1cc;
        graphic->mField_88[10] = row->field_1d0;
        graphic->mField_78[10] = row->field_1c1;
        graphic->mField_8c[10] = row->field_1d4;
        graphic->mSounds[10] = EESoundObject::FUN_00405a58(row->sound10);
        if (graphic->mSounds[10] != NULL)
            graphic->mField_90[10] = row->field_1d8;
        else
            graphic->mField_90[10] = -1;
        graphic->mOtherSounds[10] = EESoundObject::FUN_00405a58(row->otherSound10);
        if (graphic->mOtherSounds[10] != NULL)
            graphic->mField_94[10] = row->field_1dc;
        else
            graphic->mField_94[10] = -1;
        graphic->mField_a0[10] = row->field_1e8;

        graphic->mFirstFrames[6] = row->firstFrame6;
        graphic->mLastFrames[6] = row->lastFrame6;
        graphic->mField_84[6] = row->field_1f4;
        graphic->mField_88[6] = row->field_1f8;
        graphic->mField_78[6] = row->field_1e9;
        graphic->mField_8c[6] = row->field_1fc;
        graphic->mSounds[6] = EESoundObject::FUN_00405a58(row->sound6);
        if (graphic->mSounds[6] != NULL)
            graphic->mField_90[6] = row->field_200;
        else
            graphic->mField_90[6] = -1;
        graphic->mOtherSounds[6] = EESoundObject::FUN_00405a58(row->otherSound6);
        if (graphic->mOtherSounds[6] != NULL)
            graphic->mField_94[6] = row->field_204;
        else
            graphic->mField_94[6] = -1;
        graphic->mField_a0[6] = row->field_210;

        graphic->mFirstFrames[3] = row->firstFrame3;
        graphic->mLastFrames[3] = row->lastFrame3;
        graphic->mField_84[3] = row->field_21c;
        graphic->mField_88[3] = row->field_220;
        graphic->mField_78[3] = row->field_211;
        graphic->mField_8c[3] = row->field_224;
        graphic->mSounds[3] = EESoundObject::FUN_00405a58(row->sound3);
        if (graphic->mSounds[3] != NULL)
            graphic->mField_90[3] = row->field_228;
        else
            graphic->mField_90[3] = -1;
        graphic->mOtherSounds[3] = EESoundObject::FUN_00405a58(row->otherSound3);
        if (graphic->mOtherSounds[3] != NULL)
            graphic->mField_94[3] = row->field_22c;
        else
            graphic->mField_94[3] = -1;
        graphic->mField_a0[3] = row->field_238;

        graphic->mFirstFrames[1] = row->firstFrame1;
        graphic->mLastFrames[1] = row->lastFrame1;
        graphic->mField_84[1] = row->field_244;
        graphic->mField_88[1] = row->field_248;
        graphic->mField_78[1] = row->field_239;
        graphic->mField_8c[1] = row->field_24c;
        graphic->mSounds[1] = EESoundObject::FUN_00405a58(row->sound1);
        if (graphic->mSounds[1] != NULL)
            graphic->mField_90[1] = row->field_250;
        else
            graphic->mField_90[1] = -1;
        graphic->mOtherSounds[1] = EESoundObject::FUN_00405a58(row->otherSound1);
        if (graphic->mOtherSounds[1] != NULL)
            graphic->mField_94[1] = row->field_254;
        else
            graphic->mField_94[1] = -1;
        graphic->mField_a0[1] = row->field_260;

        graphic->mFirstFrames[2] = row->firstFrame2;
        graphic->mLastFrames[2] = row->lastFrame2;
        graphic->mField_84[2] = row->field_26c;
        graphic->mField_88[2] = row->field_270;
        graphic->mField_78[2] = row->field_261;
        graphic->mField_8c[2] = row->field_274;
        graphic->mSounds[2] = EESoundObject::FUN_00405a58(row->sound2);
        if (graphic->mSounds[2] != NULL)
            graphic->mField_90[2] = row->field_278;
        else
            graphic->mField_90[2] = -1;
        graphic->mOtherSounds[2] = EESoundObject::FUN_00405a58(row->otherSound2);
        if (graphic->mOtherSounds[2] != NULL)
            graphic->mField_94[2] = row->field_27c;
        else
            graphic->mField_94[2] = -1;
        graphic->mField_a0[2] = row->field_288;

        graphic->mField_28c = row->field_28c;
        graphic->mField_290 = row->field_290;
        graphic->mField_298 = row->field_298;
        graphic->mField_29c = row->field_29c;
        graphic->mField_2a4 = row->field_2a4;
        graphic->mField_2b0 = row->field_2b0;
        graphic->mField_2bc = row->field_2bc;
        graphic->mField_2b4 = row->field_2b4;
        graphic->mField_2a0 = row->field_2a0 * 0.01f;
        graphic->mField_2c0 = row->field_2c0;
        graphic->mField_2c8 = row->field_2c8;
        graphic->mField_2c4 = row->field_2c4;
        for (U32 i = 0; i < kAnimationCount; i++)
            graphic->mFrameCounts[i] = graphic->mLastFrames[i] - graphic->mFirstFrames[i] + 1;
    }
}

ModelPoints_00570597 *EEGraphicObject::FUN_004d291f(U32 animation, U32 trail)
{
    ModelPoints_00570597 *points = NULL;
    std::map<U32, ModelPointsMap *>::iterator models = mDamageTrails.find(trail);

    if (models != mDamageTrails.end()) {
        ModelPointsMap *trails = models->second;
        GEModel *model = mModels[animation];
        ModelPointsMap::iterator found = trails->find(model);
        if (found != trails->end())
            points = found->second;
    }
    return points;
}

S32 EEGraphicObject::FUN_004d2979(GEModel *model, U32 &index)
{
    S32 result = 3;
    U32 count = mTurrets.size();

    for (U32 i = 0; i < count; i++) {
        if (mTurrets[i]->mModel == model) {
            index = i;
            result = keseOK;
            break;
        }
    }
    return result;
}

void EEGraphicObject::FUN_004d33c5(const GEColor &color, U32 animation)
{
    for (U32 i = 0; i < mPlayerColors[animation].size(); i++) {
        PlayerColorMaterials_004d38ef *materials = mPlayerColors[animation][i];

        for (U32 j = 0; j < materials->mMaterials.size(); j++)
            materials->mModel->GetMaterial(materials->mMaterials[j])->SetColor(color);
    }
}

S32 EEGraphicObject::FUN_004d343b()
{
    U32 i;
    U32 j;
    std::map<U32, ModelPointsMap *>::iterator models;
    ModelPointsMap::iterator points;

    while (mIsLoading == true)
        Sleep(1);
    DAT_008d1d50.Enter();
    if (mReferenceCount == 1) {
        mReferenceCount = 0;
        if (mOtherModel != NULL) {
            mOtherModel->Dereference();
            mOtherModel = NULL;
        }
        for (i = 0; i < kAnimationCount; i++) {
            if (mTextures[i] != NULL) {
                mTextures[i]->Dereference();
                mTextures[i] = NULL;
            }
            if (mWeaponMounts[i] != NULL) {
                mWeaponMounts[i]->FUN_004d4d49();
                delete mWeaponMounts[i];
                mWeaponMounts[i] = NULL;
            }
            if (mModels[i] != NULL) {
                mModels[i]->Dereference();
                mModels[i] = NULL;
            }
        }
        for (models = mDamageTrails.begin(); models != mDamageTrails.end(); ++models) {
            ModelPointsMap *trails = models->second;
            for (points = trails->begin(); points != trails->end(); ++points) {
                points->second->FUN_004d4d49();
                delete points->second;
            }
            trails->clear();
            delete models->second;
        }
        mDamageTrails.clear();
        if (mModel != NULL) {
            mModel->Dereference();
            mModel = NULL;
        }
        if (mTexture != NULL) {
            mTexture->Dereference();
            mTexture = NULL;
        }
        if (mOtherTexture != NULL) {
            mOtherTexture->Dereference();
            mOtherTexture = NULL;
        }
        for (i = 0; i < kAnimationCount; i++) {
            if (mSounds[i] != NULL)
                mSounds[i]->FUN_004d4aee();
            if (mOtherSounds[i] != NULL)
                mOtherSounds[i]->FUN_004d4aee();
        }
        for (i = 0; i < mOrbitals.size(); i++)
            delete mOrbitals[i];
        mOrbitals.clear();
        for (i = 0; i < mTurrets.size(); i++)
            delete mTurrets[i];
        mTurrets.clear();
        for (i = 0; i < mWheels.size(); i++)
            delete mWheels[i];
        mWheels.clear();
        for (i = 0; i < kAnimationCount; i++) {
            for (j = 0; j < mPlayerColors[i].size(); j++)
                delete mPlayerColors[i][j];
            mPlayerColors[i].clear();
        }
    } else if (mReferenceCount > 1) {
        mReferenceCount--;
    }
    DAT_008d1d50.Leave();
    return keseOK;
}
