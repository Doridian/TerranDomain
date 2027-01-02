#include "EECalamityManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/GE3DPoint.h"
#include "DbRowReader.h"
#include "DbRows.h"
#include "EECCAEExtraDamage.h"
#include "EECCAreaEffect.h"
#include "EECCEarthquake.h"
#include "EECCFire.h"
#include "EECCHurricane.h"
#include "EECCLeprosy.h"
#include "EECCMorale.h"
#include "EECCPlague.h"
#include "EECCTeleport.h"
#include "EECCTimeWarp.h"
#include "EECCVolcano.h"
#include "EECalamity.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEWorld.h"
#include "RTSTile.h"
#ifdef PORT
#include "../aoc/Calamities.h"
#endif

#define EE_VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Calamities\\EECalamityManager.cpp", line, #condition)

template <>
EECalamityManager *USingleton<EECalamityManager>::sInstance = NULL;

// Deletes what a list points to and empties it: how many there were
static S32 FUN_004a92a4(std::vector<EECalamity *> &items)
{
    S32 count = 0;
    for (std::vector<EECalamity *>::iterator item = items.begin(); item != items.end(); ++item) {
        delete *item;
        count++;
    }
    items.clear();
    return count;
}

// The same for the classes
static S32 FUN_004a940a(std::vector<EECalamityClass *> &items)
{
    S32 count = 0;
    for (std::vector<EECalamityClass *>::iterator item = items.begin(); item != items.end(); ++item) {
        delete *item;
        count++;
    }
    items.clear();
    return count;
}

EECalamityManager *EECalamityManager::Instance()
{
    if (sInstance == NULL)
        sInstance = new EECalamityManager;
    return sInstance;
}

void EECalamityManager::FUN_004a8aa4()
{
    S32 theNumActiveCalamities = mCalamities.size();

    for (std::vector<EECalamity *>::iterator calamity = mCalamities.begin(); calamity != mCalamities.end(); ++calamity)
        (*calamity)->mClass->Slot08(*calamity);
    S32 theNumCalamitiesDeleted = FUN_004a92a4(mCalamities);
    EE_VERIFY(54, theNumCalamitiesDeleted == theNumActiveCalamities);
}

bool EECalamityManager::FUN_004a8df4(S32 calamity, U32 sourceID, U32 player)
{
    bool result = false;
    EEGlobalCalamityClass *calamityClass = NULL;

    if (FindCalamityClass(calamity, calamityClass)) {
        EEComplexUnit *source = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(sourceID);
        if (source != NULL) {
            EECalamity *made = calamityClass->FUN_004a943a(source);
            made->mPlayerNumber = player;
            FUN_004a9130(made);
            result = true;
        }
    }
    return result;
}

bool EECalamityManager::FUN_004a8e46(S32 calamity, U32 sourceID, S32 x, S32 y, U32 player)
{
    bool result = false;
    GE3DPoint location;
    EELocationCalamityClass *calamityClass = NULL;

    if (FindCalamityClass(calamity, calamityClass)) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
        EEComplexUnit *source = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(sourceID);
        if (tile != NULL && (source != NULL || sourceID == -1)) {
            location.SetX(x + 0.5f);
            location.SetY(y + 0.5f);
            location.SetZ(tile->mHeight);
            EECalamity *made = calamityClass->FUN_004afb29(location, source);
            made->mPlayerNumber = player;
            FUN_004a9130(made);
            result = true;
        }
    }
    return result;
}

bool EECalamityManager::FUN_004a8f05(S32 calamity, U32 sourceID, U32 targetID, U32 player)
{
    EEUnitCalamityClass *calamityClass = NULL;
    bool result = false;

    if (FindCalamityClass(calamity, calamityClass)) {
        EEUnit *target = EEWorld::DAT_00918300.GetUnit(targetID);
        EEComplexUnit *source = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(sourceID);
        if (target != NULL && (source != NULL || sourceID == -1)) {
            EECalamity *made = calamityClass->FUN_004afca6(target, source);
            made->mPlayerNumber = player;
            FUN_004a9130(made);
            result = true;
        }
    }
    return result;
}

void EECalamityManager::FUN_004a8f79(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  ************************** CALAMITY MANAGER DUMP **************************\n\n");
    for (std::vector<EECalamity *>::iterator calamity = mCalamities.begin(); calamity != mCalamities.end(); ++calamity)
        (*calamity)->FUN_004a7dd3(file);
}

void EECalamityManager::FUN_004a8fab(std::vector<EECalamity *> *&calamities)
{
    calamities = &mCalamities;
}

EECalamityClass *EECalamityManager::FUN_004a8fb7(const U32 &calamity)
{
    EECalamityClass *result = NULL;
    if (calamity < mClasses.size()) {
        const std::vector<EECalamityClass *> &classes = mClasses;
        result = classes[calamity];
    }
    return result;
}

bool EECalamityManager::FUN_004a8fe3(EECalamity *calamity, U32 &index)
{
    U32 i = 0;
    bool result = false;
    for (std::vector<EECalamity *>::iterator item = mCalamities.begin(); item != mCalamities.end(); ++item, i++) {
        if (*item == calamity) {
            result = true;
            index = i;
            break;
        }
    }
    return result;
}

EECalamityClass *EECalamityManager::FUN_004a900e(U32 index)
{
    EECalamityClass *result = NULL;
    if (index < mClasses.size()) {
        const std::vector<EECalamityClass *> &classes = mClasses;
        result = classes[index];
    }
    return result;
}

bool EECalamityManager::GetCalamityClassOffsetToSave(EECalamityClass *calamityClass, U32 &index)
{
    U32 i = 0;
    bool result = false;
    for (std::vector<EECalamityClass *>::iterator item = mClasses.begin(); item != mClasses.end(); ++item, i++) {
        if (*item == calamityClass) {
            index = i;
            result = true;
            break;
        }
    }
    return result;
}

U32 EECalamityManager::FUN_004a9085()
{
    U32 sum = 0;
    for (std::vector<EECalamity *>::iterator calamity = mCalamities.begin(); calamity != mCalamities.end(); ++calamity)
        sum += (*calamity)->FUN_004a7f6b();
    return sum;
}

// Before version 0.30 those that spread weren't saved whole: they end.
void EECalamityManager::FUN_004a90dd(U32 major, U32 minor, std::vector<EECalamity *> *calamities)
{
    FUN_004a8aa4();
    for (std::vector<EECalamity *>::iterator calamity = calamities->begin(); calamity != calamities->end();
         ++calamity) {
        if (*calamity != NULL) {
            S32 kind = (*calamity)->mClass->mClassEnum;
            if ((kind != kCalamityPlague && kind != kCalamityLeprosy && kind != kCalamityFire) || major != 0
                || minor >= 30)
                mCalamities.push_back(*calamity);
        }
    }
}

void EECalamityManager::FUN_004a9130(EECalamity *calamity)
{
    if (calamity->mClass->Slot04(calamity))
        mCalamities.push_back(calamity);
}

std::vector<EECalamity *>::iterator EECalamityManager::FUN_004a9155(std::vector<EECalamity *>::iterator calamity)
{
    (*calamity)->mClass->Slot08(*calamity);
    delete *calamity;
    return mCalamities.erase(calamity);
}

void EECalamityManager::FUN_004a920d(float milliseconds)
{
    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++)
        EEWorld::DAT_00918300.GetPlayer(i)->mUnknownb48 = false;
    for (std::vector<EECalamity *>::iterator calamity = mCalamities.begin(); calamity != mCalamities.end();) {
        if ((*calamity)->mClass->Slot38(*calamity, milliseconds) == kCalamityIsOver)
            calamity = FUN_004a9155(calamity);
        else
            ++calamity;
    }
}

S32 EECalamityManager::FUN_004a8b09(FSFile &file)
{
    U32 count = 0;
    U32 read;

    file.Open(kfsaRead);
    S32 result = file.Read(count);
    if (result == keseOK) {
        mClasses.resize(count);
        for (U32 i = 0; i < count; i++) {
            DbCalamityRow row;
            result = DbReadRow(file, row, read);
            EECalamityClass *theCalamity = NULL;
            if (row.index >= 0) {
                switch (row.classType) {
                case kCalamityEarthquake:
                    theCalamity = new EECCEarthquake;
                    EE_VERIFY(105, theCalamity);
                    break;
                case kCalamityHurricane:
                    theCalamity = new EECCHurricane;
                    EE_VERIFY(110, theCalamity);
                    break;
                case kCalamityPlague:
                    theCalamity = new EECCPlague;
                    EE_VERIFY(121, theCalamity);
                    break;
                case kCalamityLeprosy:
                    theCalamity = new EECCLeprosy;
                    EE_VERIFY(126, theCalamity);
                    break;
                case keectVolcano:
                    theCalamity = new EECCVolcano;
                    EE_VERIFY(131, theCalamity);
                    break;
                case kCalamityFire:
                    theCalamity = new EECCFire;
                    EE_VERIFY(136, theCalamity);
                    break;
                case kCalamityMorale:
                    theCalamity = new EECCMorale;
                    EE_VERIFY(147, theCalamity);
                    break;
                case kCalamityTimeWarp:
                    theCalamity = new EECCTimeWarp;
                    EE_VERIFY(152, theCalamity);
                    break;
                case kCalamityTeleport:
                    theCalamity = new EECCTeleport;
                    EE_VERIFY(157, theCalamity);
                    break;
                case kCalamityAreaEffect:
                    theCalamity = new EECCAreaEffect;
                    EE_VERIFY(162, theCalamity);
                    break;
                case kCalamityExtraDamage:
                    theCalamity = new EECCAEExtraDamage;
                    EE_VERIFY(167, theCalamity);
                    break;
#ifdef PORT
                default:
                    if (IsConquest())
                        theCalamity = MakeConquestCalamity(row.classType);
                    break;
#endif
                }
                if (theCalamity != NULL)
                    theCalamity->Slot20(row);
            }
            mClasses[i] = theCalamity;
        }
    }
    file.Close();
    return result;
}

bool EECalamityManager::FUN_004a905f(U32 calamity, S32 &target)
{
    bool result = false;
    EECalamityClass *calamityClass = FUN_004a8fb7(calamity);

    if (calamityClass != NULL) {
        target = calamityClass->Slot14();
        result = true;
    }
    return result;
}

void EECalamityManager::FUN_004a90a8(EEPlayer *player, const U32 &calamity)
{
    if (calamity < mClasses.size()) {
        EECalamityClass *calamityClass = mClasses[calamity];
        if (calamityClass != NULL)
            calamityClass->Slot28(player, false);
    }
}

void EECalamityManager::FUN_004a91da(EEPlayer *player, const U32 &calamity)
{
    if (calamity < mClasses.size()) {
        EECalamityClass *calamityClass = mClasses[calamity];
        if (calamityClass != NULL)
            calamityClass->Slot34(player);
    }
}

void EECalamityManager::FUN_004a9195(bool isNormal)
{
    S32 theNumCalamityClasses = mClasses.size();

    FUN_004a8aa4();
    S32 theNumCalamityClassesDeleted = FUN_004a940a(mClasses);
    EE_VERIFY(602, theNumCalamityClassesDeleted == theNumCalamityClasses);
}
