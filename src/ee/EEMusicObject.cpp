#include "EEMusicObject.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FileSystem.h"
#include "../lle/GEPolygon.h"
#include "../lle/SEConductor.h"
#include "../lle/TMTimer.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EmpireEarth.h"

std::vector<EEMusicObject *> EEMusicObject::DAT_008d1e78[kMusicKindCount];
std::vector<EEMusicObject *> EEMusicObject::DAT_008d1d90[kMusicKindCount];
URandomIntegers EEMusicObject::DAT_008d1d80;
static Class_004cfb95 DAT_008d1d78;

S32 EEMusicObject::FUN_004d3e81(DbMusicRow &row)
{
    FSFileSpec directory;
    FSFileSpec file;
    S32 result;

    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "Data\\Music\\");
    result = directory.GetFirstFile("New Music.txt", file);
    if (result == keseOK) {
        result = file.FOpen("r");
        if (result == keseOK) {
            char name[256];
            FILE *stream = file;
            fscanf(stream, "%s\n", name);
            sprintf(row.file, "%s", name);
            fscanf(stream, "%f\n", &row.field_a0);
            fscanf(stream, "%f\n", &row.field_a4);
            fscanf(stream, "%f\n", &row.field_a8);
            fscanf(stream, "%f\n", &row.field_ac);
            row.field_b5 = true;
            row.field_b6 = true;
            row.field_b7 = true;
            row.field_b8 = true;
            row.field_b9 = true;
            row.field_ba = true;
            row.field_bb = true;
            row.field_bc = true;
            row.field_bd = true;
            row.field_be = true;
            row.field_bf = true;
            row.field_c0 = true;
            row.field_c1 = true;
            row.field_c2 = true;
            result = file.Close();
        }
    }
    return result;
}

EEMusicObject::EEMusicObject(DbMusicRow &row)
{
    mFile = row.file;
    mFile += ".sgt";
    mField_a4 = row.field_a4;
    mField_a0 = row.field_a0;
    mField_a8 = row.field_a8;
    mField_ac = row.field_ac;
    mKinds[0] = row.field_b5;
    mKinds[1] = row.field_b6;
    mKinds[2] = row.field_b7;
    mKinds[3] = row.field_b8;
    mKinds[4] = row.field_b9;
    mKinds[5] = row.field_ba;
    mKinds[6] = row.field_bb;
    mKinds[7] = row.field_bc;
    mKinds[8] = row.field_bd;
    mKinds[9] = row.field_be;
    mKinds[10] = row.field_bf;
    mKinds[11] = row.field_c0;
    mKinds[12] = row.field_c1;
    mKinds[13] = row.field_c2;
#ifdef PORT
    mKinds[14] = row.field_c2;                      // its table has no column for it
#endif
    mScore = -1;
    mScoreReferenceCount = 0;
    mIsLoading = false;
}

EEMusicObject::~EEMusicObject()
{
}

S32 EEMusicObject::Create(FSFileSpec &file)
{
    DbMusicRow row;
    S32 result;
    U32 j;

    file.Open(kfsaRead);
    U32 count = 0;
    U32 read = 0;
    DAT_008d1d80.SetSeed(TMGetTime());
    result = FUN_004d3e81(row);
    if (result != keseOK) {
        result = file.Read(count);
        if (result == keseOK) {
            for (U32 i = 0; i < count; i++) {
                result = DbReadRow(file, row, read);
                EEMusicObject *music = new EEMusicObject(row);
                for (j = 0; j < kMusicKindCount; j++) {
                    if (music->mKinds[j]) {
                        DAT_008d1e78[j].push_back(music);
                        music->Reference();
                    }
                }
                music->Dereference();
            }
        }
    } else {
        EEMusicObject *music = new EEMusicObject(row);
        for (U32 k = 0; k < kMusicKindCount; k++) {
            if (music->mKinds[k]) {
                DAT_008d1e78[k].push_back(music);
                music->Reference();
            }
        }
        music->Dereference();
    }
    file.Close();
    return result;
}

void EEMusicObject::DeleteAll()
{
    for (U32 i = 0; i < kMusicKindCount; i++) {
        U32 count = DAT_008d1e78[i].size();
        for (U32 j = 0; j < count; j++)
            DAT_008d1e78[i][j]->Dereference();
        DAT_008d1e78[i].clear();
        DAT_008d1d90[i].clear();
    }
}

EEMusicObject *EEMusicObject::FUN_004d42fa(U32 kind)
{
    std::vector<EEMusicObject *> rest;
    std::vector<EEMusicObject *> &next = DAT_008d1d90[kind];
    EEMusicObject *music;

    if (next.size() == 0 && DAT_008d1e78[kind].size() > 0) {
        for (U32 i = 0; i < DAT_008d1e78[kind].size(); i++)
            rest.push_back(DAT_008d1e78[kind][i]);
        while (rest.size() > 0) {
            S32 drawn = DAT_008d1d80.Generate(0, rest.size() - 1);
            next.push_back(rest[drawn]);
            rest.erase(rest.begin() + drawn);
        }
    }
    if (next.size() > 0) {
        music = next.back();
        next.pop_back();
    } else {
        music = NULL;
    }
    return music;
}

S32 EEMusicObject::FUN_004d4435()
{
    SEConductor *conductor = DAT_00919844;
    S32 result = keseOK;
    S32 score;

    DAT_008d1d78.Enter();
    if (mScoreReferenceCount == 0) {
        mScoreReferenceCount = 1;
        mIsLoading = true;
        DAT_008d1d78.Leave();
        result = conductor->LoadScore(mFile, score);
        if (result == keseOK) {
            mScore = score;
        } else {
            DAT_008d1d78.Enter();
            mScoreReferenceCount = 0;
            DAT_008d1d78.Leave();
        }
        DAT_008d1d78.Enter();
        mIsLoading = false;
    } else {
        mScoreReferenceCount++;
        DAT_008d1d78.Leave();
        while (mIsLoading == true)
            Sleep(1);
        DAT_008d1d78.Enter();
    }
    DAT_008d1d78.Leave();
    return result;
}

S32 EEMusicObject::FUN_004d44f9()
{
    SEConductor *conductor = DAT_00919844;
    S32 result = keseOK;

    while (mIsLoading == true)
        Sleep(1);
    DAT_008d1d78.Enter();
    if (mScoreReferenceCount == 1) {
        result = conductor->UnloadScore(mScore);
        if (result != 5) {
            mScoreReferenceCount = 0;
            mScore = -1;
        }
    } else if (mScoreReferenceCount > 1) {
        mScoreReferenceCount--;
    }
    DAT_008d1d78.Leave();
    return result;
}
