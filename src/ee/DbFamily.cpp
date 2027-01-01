#include "DbFamily.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EEWorldTable.h"

float **DAT_008d200c;
float **DAT_008d2008;
float **DAT_008d2010;
U32 DAT_008d2014;
U32 DAT_008d2018;

S32 FUN_004d5ff9(FSFileSpec &file)
{
    U32 count = 0;
    U32 read = 0;
    S32 result;

    if (DAT_008d200c != NULL || DAT_008d2008 != NULL || DAT_008d2010 != NULL)
        FUN_004d6699();
    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK && count <= kNumFamilies) {
        DAT_008d2014 = count;
        DAT_008d200c = new float *[count];
        DAT_008d2010 = new float *[count];
        DAT_008d2008 = new float *[count];
        U32 i;
        for (i = 0; i < count; i++) {
            DbFamilyRow row;
            DAT_008d200c[i] = new float[kFamilyColumns];
            DAT_008d2010[i] = new float[kFamilyColumns];
            DAT_008d2008[i] = new float[kFamilyColumns];
            result = DbReadRow(file, row, read);
            DAT_008d2018 = kFamilyColumns;
            DAT_008d200c[i][0] = row.damagePercent[0] * 0.01f;
            DAT_008d200c[i][1] = row.damagePercent[1] * 0.01f;
            DAT_008d200c[i][2] = row.damagePercent[2] * 0.01f;
            DAT_008d200c[i][3] = row.damagePercent[3] * 0.01f;
            DAT_008d200c[i][4] = row.damagePercent[4] * 0.01f;
            DAT_008d200c[i][5] = row.damagePercent[5] * 0.01f;
            DAT_008d200c[i][6] = row.damagePercent[6] * 0.01f;
            DAT_008d200c[i][7] = row.damagePercent[7] * 0.01f;
            DAT_008d200c[i][8] = row.damagePercent[8] * 0.01f;
            DAT_008d200c[i][9] = row.damagePercent[9] * 0.01f;
            DAT_008d200c[i][10] = row.damagePercent[10] * 0.01f;
            DAT_008d200c[i][11] = row.damagePercent[11] * 0.01f;
            DAT_008d200c[i][12] = row.damagePercent[12] * 0.01f;
            DAT_008d200c[i][13] = row.damagePercent[13] * 0.01f;
            DAT_008d200c[i][14] = row.damagePercent[14] * 0.01f;
            DAT_008d200c[i][15] = row.damagePercent[15] * 0.01f;
            DAT_008d200c[i][16] = row.damagePercent[16] * 0.01f;
            DAT_008d200c[i][17] = row.damagePercent[17] * 0.01f;
            DAT_008d200c[i][18] = row.damagePercent[18] * 0.01f;
            DAT_008d200c[i][19] = row.damagePercent[19] * 0.01f;
            DAT_008d200c[i][20] = row.damagePercent[20] * 0.01f;
            DAT_008d200c[i][21] = row.damagePercent[21] * 0.01f;
            DAT_008d200c[i][22] = row.damagePercent[22] * 0.01f;
            DAT_008d200c[i][23] = row.damagePercent[23] * 0.01f;
            DAT_008d200c[i][24] = row.damagePercent[24] * 0.01f;
            DAT_008d200c[i][25] = row.damagePercent[25] * 0.01f;
            DAT_008d200c[i][26] = row.damagePercent[26] * 0.01f;
            DAT_008d200c[i][27] = row.damagePercent[27] * 0.01f;
            DAT_008d200c[i][28] = row.damagePercent[28] * 0.01f;
            DAT_008d200c[i][29] = row.damagePercent[29] * 0.01f;
            DAT_008d200c[i][30] = row.damagePercent[30] * 0.01f;
            DAT_008d200c[i][31] = row.damagePercent[31] * 0.01f;
            DAT_008d200c[i][32] = row.damagePercent[32] * 0.01f;
            DAT_008d200c[i][33] = row.damagePercent[33] * 0.01f;
            DAT_008d200c[i][34] = row.damagePercent[34] * 0.01f;
            DAT_008d200c[i][35] = row.damagePercent[35] * 0.01f;
            DAT_008d200c[i][36] = row.damagePercent[36] * 0.01f;
            DAT_008d200c[i][37] = row.damagePercent[37] * 0.01f;
            DAT_008d200c[i][38] = row.damagePercent[38] * 0.01f;
            DAT_008d200c[i][39] = row.damagePercent[39] * 0.01f;
            DAT_008d200c[i][40] = row.damagePercent[40] * 0.01f;
            DAT_008d200c[i][41] = row.damagePercent[41] * 0.01f;
            DAT_008d200c[i][42] = row.damagePercent[42] * 0.01f;
            DAT_008d200c[i][43] = row.damagePercent[43] * 0.01f;
            DAT_008d200c[i][44] = row.damagePercent[44] * 0.01f;
            DAT_008d200c[i][45] = row.damagePercent[45] * 0.01f;
            DAT_008d200c[i][46] = row.damagePercent[46] * 0.01f;
            DAT_008d200c[i][47] = row.damagePercent[47] * 0.01f;
            DAT_008d200c[i][48] = row.damagePercent[48] * 0.01f;
            DAT_008d200c[i][49] = row.damagePercent[49] * 0.01f;
            DAT_008d200c[i][50] = row.damagePercent[50] * 0.01f;
            DAT_008d200c[i][51] = row.damagePercent[51] * 0.01f;
            DAT_008d200c[i][52] = row.damagePercent[52] * 0.01f;
            DAT_008d200c[i][53] = row.damagePercent[53] * 0.01f;
            DAT_008d200c[i][54] = row.damagePercent[54] * 0.01f;
            DAT_008d200c[i][55] = row.damagePercent[55] * 0.01f;
            DAT_008d200c[i][56] = row.damagePercent[56] * 0.01f;
            DAT_008d200c[i][57] = row.damagePercent[57] * 0.01f;
            DAT_008d200c[i][58] = row.damagePercent[58] * 0.01f;
            DAT_008d200c[i][59] = row.damagePercent[59] * 0.01f;
            DAT_008d200c[i][60] = row.damagePercent[60] * 0.01f;
            DAT_008d200c[i][61] = row.damagePercent[61] * 0.01f;
            DAT_008d200c[i][62] = row.damagePercent[62] * 0.01f;
            DAT_008d200c[i][63] = row.damagePercent[63] * 0.01f;
            DAT_008d200c[i][64] = row.damagePercent[64] * 0.01f;
            DAT_008d200c[i][65] = row.damagePercent[65] * 0.01f;
            DAT_008d200c[i][66] = row.damagePercent[66] * 0.01f;
            DAT_008d200c[i][67] = row.damagePercent[67] * 0.01f;
        }
        for (i = 0; i < count; i++) {
            for (U32 j = 0; j < kFamilyColumns; j++) {
#ifdef PORT
                if (IsConquest()) {
                    DAT_008d2008[i][j] = DAT_008d200c[i][j] * (float)DAT_00917bb0.GetField_0(kDamageByDifficulty);
                    DAT_008d2010[i][j] = DAT_008d200c[i][j] * (float)DAT_00917bb0.GetField_4(kDamageByDifficulty);
                    continue;
                }
#endif
                DAT_008d2008[i][j] = DAT_008d200c[i][j] * 0.714f;
                DAT_008d2010[i][j] = DAT_008d200c[i][j] * 1.4f;
            }
        }
    }
    file.Close();
    return result;
}

void FUN_004d6699()
{
    U32 i;

    if (DAT_008d200c != NULL) {
        for (i = 0; i < DAT_008d2014; i++) {
            if (DAT_008d200c[i] != NULL)
                delete[] DAT_008d200c[i];
        }
        delete[] DAT_008d200c;
    }
    if (DAT_008d2008 != NULL) {
        for (i = 0; i < DAT_008d2014; i++) {
            if (DAT_008d2008[i] != NULL)
                delete[] DAT_008d2008[i];
        }
        delete[] DAT_008d2008;
    }
    if (DAT_008d2010 != NULL) {
        for (i = 0; i < DAT_008d2014; i++) {
            if (DAT_008d2010[i] != NULL)
                delete[] DAT_008d2010[i];
        }
        delete[] DAT_008d2010;
    }
    DAT_008d200c = NULL;
    DAT_008d2008 = NULL;
    DAT_008d2010 = NULL;
    DAT_008d2018 = 0;
    DAT_008d2014 = 0;
}

static const float kNoShare = 0.0f;

KEPT EEToHitTable::FUN_004d5f2c(S32 family, EEUnitClass *target, U32 player, U32 otherPlayer)
{
    S32 targetFamily = target->mFamily;
    float share = 0.0f;

    if (target->FUN_00605664()) {
        EEPlayer *first = EEWorld::DAT_00918300.GetPlayer(player);
        EEPlayer *second = EEWorld::DAT_00918300.GetPlayer(otherPlayer);

        if (first == NULL || second == NULL)
            return kNoShare;
        S32 difficulty = EEWorld::DAT_00918300.mOptions.mDifficultyLevel;
#ifdef PORT
        if ((difficulty & kComputersPlayFair) != 0)
            difficulty = 1;                             // the same for everybody
        difficulty &= kDifficultyMask;
#endif
        bool isPerson = first->Slot74() && player != 0;
        bool isOtherPerson = second->Slot74() && otherPlayer != 0;

        if (difficulty == 1) {
            share = DAT_008d200c[targetFamily][family];
        } else if (!isPerson && !isOtherPerson) {
            share = DAT_008d200c[targetFamily][family];
        } else if (isPerson && !isOtherPerson) {
            // people do more damage to the computer in an easy game, and less in a hard one
            if (difficulty == 0)
                share = DAT_008d2010[targetFamily][family];
            else
                share = DAT_008d2008[targetFamily][family];
        } else if (!isPerson && isOtherPerson) {
            if (difficulty == 0)
                share = DAT_008d2008[targetFamily][family];
            else
                share = DAT_008d2010[targetFamily][family];
        } else {
            share = DAT_008d200c[targetFamily][family];
        }
    }
    return share;
}
