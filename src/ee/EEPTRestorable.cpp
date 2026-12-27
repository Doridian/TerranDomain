// A piece of "Empire Earth.cpp": the parts of a saved game, and what the compiler made of
// their templates. That comes after WinMain, where the original's file isn't optimised any
// more. (What counts for a template is how the file ends.)
#include "EEPTRestorable.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/FSPersistentList.h"
#include "../lle/GE3DPoint.h"
#include "../lle/UShutdown.h"
#include "EEEffectManager.h"
#include "EEMap.h"
#include "EEPCalamityHelper.h"
#include "EEPChecksum.h"
#include "EEPMultiplayerHelper.h"
#include "EEPPlayerHelper.h"
#include "EEPWorldHelper.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\Empire Earth.cpp", line, #condition)

// What a saved game's parts are made with, by their tags. The first is for a list that can
// be printed
void FUN_00534b1f()
{
    S32 theResult = keseOK;
    std::vector<EETeam> teams;

    FSPersistentList::Instance()->RegisterPersistent(new EEPChecksum(true));
    FSPersistentList::Instance()->RegisterPersistent(new EEPTGeneric<U32>(0, 2));
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEMap>(NULL, 4));
    teams.size();                               // less is inline then, as in the original (docs/GAMECODE.md)
    FSPersistentList::Instance()->RegisterPersistent(new EEPTRestorable<GE3DPoint>(GE3DPoint(), 3));
    FSPersistentList::Instance()->RegisterPersistent(new EEPPlayerHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEScenarioManager>(NULL, 6));
    FSPersistentList::Instance()->RegisterPersistent(new EEPWorldHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPMultiplayerHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEEffectManager>(NULL, 10));
    FSPersistentList::Instance()->RegisterPersistent(new EEPCalamityHelper);
    FSPersistentList::Instance()->RegisterPersistent(new EEPTPRestorable<EEEnvironmentManager>(NULL, 12));
    theResult = URegisterShutdown(FSPersistentList::Shutdown);
    VERIFY(0x79b, theResult == keseOK);
}

#pragma optimize("g", off)

template <class T>
FSPersistent *EEPTGeneric<T>::CreateDefault() const
{
    return new EEPTGeneric<T>(0, GetTagID());
}

template <class T>
void EEPTGeneric<T>::GetChecksum(ESChecksum &checksum) const
{
}

template <class T>
S32 EEPTGeneric<T>::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    U32 read = 0;
#ifdef PORT
    result = file->Read(mValue);
    read = sizeof(mValue);
#else
    result = file->Read((unsigned char *)&mValue, sizeof(mValue), read);
#endif
    if (result == keseOK && read != sizeof(mValue))
        result = 14;
    return result;
}

template <class T>
S32 EEPTGeneric<T>::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    U32 written = 0;
#ifdef PORT
    result = file->Write(mValue);
    written = sizeof(mValue);
#else
    result = file->Write((const unsigned char *)&mValue, sizeof(mValue), written);
#endif
    if (result == keseOK && written != sizeof(mValue))
        result = 14;
    return result;
}

template <class T>
EEPTRestorable<T>::EEPTRestorable(const T &value, S32 tagID) : FSPersistent(tagID)
{
    mValue = value;
}

template <class T>
FSPersistent *EEPTRestorable<T>::CreateDefault() const
{
    return new EEPTRestorable<T>(T(), GetTagID());
}

template <class T>
void EEPTRestorable<T>::GetChecksum(ESChecksum &checksum) const
{
}

template <class T>
S32 EEPTRestorable<T>::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    result = mValue.Load(*file);
    return result;
}

template <class T>
S32 EEPTRestorable<T>::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    result = mValue.Save(*file);
    return result;
}

template <class T>
EEPTPRestorable<T>::~EEPTPRestorable()
{
    if (mOwnsObject) {
        delete mObject;
        mObject = NULL;
    }
}

template <class T>
FSPersistent *EEPTPRestorable<T>::CreateDefault() const
{
    return new EEPTPRestorable<T>(new T, GetTagID());
}

template <class T>
void EEPTPRestorable<T>::GetChecksum(ESChecksum &checksum) const
{
    mObject->GetChecksum(checksum);
}

template <class T>
S32 EEPTPRestorable<T>::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    result = mObject->Load(major, minor, file);
    return result;
}

template <class T>
S32 EEPTPRestorable<T>::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = keseOK;
    result = mObject->Save(major, minor, file);
    return result;
}

template class EEPTGeneric<U32>;
template class EEPTPRestorable<EEMap>;
template class EEPTRestorable<GE3DPoint>;
template class EEPTPRestorable<EEScenarioManager>;
template class EEPTPRestorable<EEEffectManager>;
template class EEPTPRestorable<EEEnvironmentManager>;
