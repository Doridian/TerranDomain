#include "EEPCalamityHelper.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "EECalamity.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEContagionManager.h"
#include "EEPlayer.h"
#include "EEWorld.h"

#define EE_VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Persistent\\EEPCalamityHelper.cpp", line, #condition)

EEPCalamityHelper::EEPCalamityHelper() : FSPersistent(11), mUnknown8(NULL)
{
    mUnknownc = new EEContagionManager;
}

EEPCalamityHelper::~EEPCalamityHelper()
{
    FUN_0053d082();
    FUN_0053d0a2();
}

void EEPCalamityHelper::FUN_0053d082()
{
    delete mUnknown8;
    mUnknown8 = NULL;
}

void EEPCalamityHelper::FUN_0053d0a2()
{
    delete mUnknownc;
    mUnknownc = NULL;
}

void EEPCalamityHelper::FUN_0053d0b9()
{
    FUN_0053d082();
    FUN_0053d0a2();
    mUnknownc = new EEContagionManager;
}

EEPCalamityHelper &EEPCalamityHelper::operator=(const EEPCalamityHelper &other)
{
    if (mUnknown8 != other.mUnknown8) {
        FUN_0053d082();
        mUnknown8 = new std::vector<EECalamity *>;
        if (other.mUnknown8 != NULL)
            *mUnknown8 = *other.mUnknown8;
    }
    if (mUnknownc != other.mUnknownc) {
        FUN_0053d0a2();
        mUnknownc = new EEContagionManager;
        if (other.mUnknownc != NULL)
            *mUnknownc = *other.mUnknownc;
    }
    return *this;
}

FSPersistent *EEPCalamityHelper::CreateDefault() const
{
    return new EEPCalamityHelper;
}

S32 EEPCalamityHelper::Load(U32 major, U32 minor, FSFile *file)
{
    EECalamity *calamity = NULL;
    S32 count = 0;

    FUN_0053d082();
    if (mUnknown8 == NULL)
        mUnknown8 = new std::vector<EECalamity *>;
    file->Read(count);
    for (S32 i = 0; i < count; i++) {
        calamity = new EECalamity;
        calamity->Load(major, minor, file);
        mUnknown8->push_back(calamity);
    }
    return mUnknownc->Load(major, minor, file);
}

S32 EEPCalamityHelper::RepairPointers(U32 major, U32 minor)
{
    S32 result = keseOK;

    if (mUnknown8 != NULL) {
        for (std::vector<EECalamity *>::iterator i = mUnknown8->begin(); i != mUnknown8->end(); ++i) {
            EECalamity *calamity = *i;
            S32 error = keseOK;
            if (calamity->mClass == NULL)
                error = 3;
            U32 id = calamity->mOriginatingUnitID;
            EEComplexUnit *unit = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(id);
            calamity->FUN_004a850f(unit);
            if (unit == NULL) {
                if (id == -1)
                    calamity->mClass->Slot28(EEWorld::DAT_00918300.GetPlayer(0), false);
                else
                    error = 9;
            } else
                calamity->mClass->Slot28(unit->GetPlayer(), false);
            if (calamity->mHasTargetUnit) {
                EEComplexUnit *target = (EEComplexUnit *)EEWorld::DAT_00918300.FUN_0053b889(calamity->mTargetUnitID);
                calamity->FUN_004a8577(target);
                if (target == NULL)
                    error = 3;
            }
            if (error == keseOK)
                calamity->FUN_004a84ff();
            else {
                delete calamity;
                *i = NULL;
            }
        }
        result = mUnknownc->FUN_004af67a(mUnknown8);
    }
    return result;
}

S32 EEPCalamityHelper::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    EEComplexUnit *target = NULL;
    U32 theCurrentClassOffset = 0;
    S32 count = 0;
    std::vector<EECalamity *> *theTempActiveCalamities;

    EECalamityManager::Instance()->FUN_004a8fab(theTempActiveCalamities);
    EE_VERIFY(330, theTempActiveCalamities);
    if (theTempActiveCalamities != NULL) {
        count = theTempActiveCalamities->size();
        file->Write(count);
        for (std::vector<EECalamity *>::iterator i = theTempActiveCalamities->begin();
             i != theTempActiveCalamities->end(); ++i) {
            EECalamity *calamity = *i;
            EECalamityClass *theCurrentCalamityClass = calamity->mClass;
            EE_VERIFY(345, EECalamityManager::Instance()->GetCalamityClassOffsetToSave(theCurrentCalamityClass, theCurrentClassOffset));
            calamity->mTargetUnitID = calamity->FUN_004a8058(target) ? target->GetUnitID() : -1;
            (*i)->Save(major, minor, file);
        }
        result = EEWorld::DAT_00918300.FUN_0052e5ed()->Save(major, minor, file);
    }
    return result;
}
