#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUGUnloadTransport.h"

#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUCTransport.h"
#include "EEWorld.h"
#include "../common/Spend.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#include "UnitClassRows.h"
#endif

const UString EEUGUnloadTransport::sDataStringID("EEUGUnloadTransport-Data");

EEUGUnloadTransport::EEUGUnloadTransport(EEComplexUnit *transport, S32 x, S32 y, bool unknown1c)
    : EEUnitGoal(kGoalUnloadTransport, unknown1c), mTransport(transport), mTransportDestination(0, 0),
      mFirstCargoTile(0, 0), mUnloadTile(x, y)
{
    mTransport->Reference();
    SetUnloadRange(mTransport->mClass->mField_3a8);
    if (mTransport->FUN_0042e347() > 0)
        FUN_00615cf5();
}

EEUGUnloadTransport::~EEUGUnloadTransport()
{
    if (mTransport != NULL)
        mTransport->FUN_004fcad3();
}

void EEUGUnloadTransport::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    EEWorld::DAT_00918300.GetMap()->FUN_0051200b(mTransportDestination.GetX(), mTransportDestination.GetY(), location);
}

EEUnitGoal *EEUGUnloadTransport::FUN_0060a9cf()
{
    return new EEUGUnloadTransport(mTransport, mUnloadTile.GetX(), mUnloadTile.GetY(), GetUnknown1c());
}

void EEUGUnloadTransport::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGUnloadTransport - Transport ID #%08x\n",
            mTransport != NULL ? mTransport->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGUnloadTransport - Transport Destination (%d, %d)\n",
            mTransportDestination.GetX(), mTransportDestination.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGUnloadTransport - First Cargo Tile (%d, %d)\n", mFirstCargoTile.GetX(),
            mFirstCargoTile.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGUnloadTransport - Unload Tile (%d, %d)\n", mUnloadTile.GetX(),
            mUnloadTile.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGUnloadTransport - Unload Range Squared %6.6f\n", mUnloadRangeSquared);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGUnloadTransport::FUN_0060aa2a()
{
    float value;
    S32 sum = (mTransport != NULL ? mTransport->mUnitID : 0) + mTransportDestination.GetX() + mTransportDestination.GetY() + mFirstCargoTile.GetX() + mFirstCargoTile.GetY() + mUnloadTile.GetX() + mUnloadTile.GetY();
    value = mUnloadRangeSquared;
    sum += *(S32 *)&value;
    return sum + EEUnitGoal::FUN_0060aa2a();
}

void EEUGUnloadTransport::FUN_0060aa52(UWideString &text)
{
    UWideString line;
    text += "unloadtransport";
    sprintf(line, " (transport id %d, pointx %d pointy %d):", mTransport->mUnitID & 0xffffff, mUnloadTile.GetX(),
            mUnloadTile.GetY());
    text += line;
}

void EEUGUnloadTransport::FUN_0060aaa1(UWideString &text)
{
    UWideString line;
    sprintf(line, "UnLoad Transport\n Transport:%s  at(%d,%d):", (const char *)mTransport->mClass->mName,
            mUnloadTile.GetX(), mUnloadTile.GetY());
    text += line;
}

void EEUGUnloadTransport::FUN_0060aaf0(GE3DPoint &location)
{
    EEWorld::DAT_00918300.GetMap()->FUN_0051200b(mUnloadTile.GetX(), mUnloadTile.GetY(), location);
}

bool EEUGUnloadTransport::FUN_00615c87()
{
#ifdef PORT
    if (mTransport != NULL && mTransport->mClass->mIndex == kTeleporter)
        return true;
#endif
    return U2DPoint<S32>(mTransport->mTileX, mTransport->mTileY).FUN_0041210d(mUnloadTile) <= mUnloadRangeSquared;
}

bool EEUGUnloadTransport::FUN_00615cbc()
{
    EEUCTransport *transport = dynamic_cast<EEUCTransport *>(mTransport->GetClass());
#ifdef PORT
    if (transport == NULL)                      // a plane with paratroopers
        return CanDropParatroopers(mUnloadTile.GetX(), mUnloadTile.GetY());
#endif
    return transport->FUN_0060a15b(mTransport, mUnloadTile.GetX(), mUnloadTile.GetY());
}

void EEUGUnloadTransport::FUN_00615cf5()
{
    U2DPoint<S32> place(0, 0);
    if (FUN_00615cbc()) {
        EEUCTransport *transport = dynamic_cast<EEUCTransport *>(mTransport->GetClass());
#ifdef PORT
        if (transport == NULL) {
            mTransportDestination = mUnloadTile;
            mFirstCargoTile = mUnloadTile;
            return;
        }
#endif
        transport->FUN_00608e52(mTransport, &mUnloadTile, &mTransportDestination,
                                &mFirstCargoTile, &place);
        mUnloadTile = place;
    }
}

void EEUGUnloadTransport::FUN_0060ab08(EEComplexUnit *unit)
{
    if (unit->GetState() == kStateUnloadTransport)
        FUN_006160b2();
}

S32 EEUGUnloadTransport::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U32 id = -1;
    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK)
        result = file.Read(id);
    mTransport = (EEComplexUnit *)id;
    if (result == keseOK) {
        S32 value;
        result = file.Read(value);
        mUnloadTile.SetX(value);
        if (result == keseOK) {
            result = file.Read(value);
            mUnloadTile.SetY(value);
        }
    }
    if (major > 0 || minor > 218) {
        if (result == keseOK) {
            result = mFirstCargoTile.Load(file);
            if (result == keseOK)
                result = mTransportDestination.Load(file);
        }
    }
    return result;
}

S32 EEUGUnloadTransport::FUN_0060b3ee(U32 major, U32 minor)
{
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit((U32)mTransport);
    if (unit != NULL) {
        mTransport = unit->mComplexUnit;
        mTransport->Reference();
        SetUnloadRange(mTransport->mClass->mField_3a8);
        if (major == 0 && minor <= 218) {
            mFirstCargoTile = mUnloadTile;
            mTransportDestination = mFirstCargoTile;
        }
    } else {
        mTransport = NULL;
    }
    return keseOK;
}

void EEUGUnloadTransport::FUN_00628690(EEComplexUnit *unit)
{
    SPEND(18, kNoItems.size());
    if (mUnloadTile.GetX() != kOffTheMap && mUnloadTile.GetY() != kOffTheMap && mTransport == unit &&
        mTransport->FUN_0042e347() > 0) {
        S32 type;
        if (!mTransport->GetPlayer()->Slot74() &&
            ((type = mTransport->GetPassenger(0)->mClass->mClassType) == kClassLandCitizen ||
             type == kClassNavalCitizen)) {
            FUN_00615cf5();
            SetUnloadRange(mTransport->mClass->mField_3a8);
        }
        unit->FUN_005efcf0(kStatePrepareToMove);
        unit->mClass->FUN_0061ad41(unit);
    }
}

S32 EEUGUnloadTransport::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        S32 value = mTransport->mUnitID;
        result = file.Write((U32 &)value);
        if (result == keseOK) {
            value = mUnloadTile.GetX();
            result = file.Write(value);
            if (result == keseOK) {
                value = mUnloadTile.GetY();
                result = file.Write(value);
                if (result == keseOK) {
                    mFirstCargoTile.Save(file);
                    mTransportDestination.Save(file);
                }
            }
        }
    }
    return result;
}

void EEUGUnloadTransport::FUN_00615f99(EEComplexUnit *transport)
{
    mTransport->FUN_004fcad3();
    mTransport = transport;
    SetUnloadRange(mTransport->mClass->mField_3a8);
    mTransport->Reference();
}

bool EEUGUnloadTransport::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    EEUCTransport *transport = dynamic_cast<EEUCTransport *>(mTransport->GetClass());
    bool result;

    switch (trigger) {
    case kTriggerGoalIsUnloadTransport:
        result = mKind == kGoalUnloadTransport;
        break;
    case kTriggerContainerInRange:
        if (FUN_00615c87() && mTransport->FUN_0042e347() > 0 &&
#ifdef PORT
            (transport == NULL || transport->mIndex == kTeleporter
             || transport->FUN_006092f3(mTransport, mTransport->GetPassenger(0), &mTransportDestination,
                                                          &mFirstCargoTile, &mUnloadTile)))
#else
            transport->FUN_006092f3(mTransport, mTransport->GetPassenger(0), &mTransportDestination,
                                    &mFirstCargoTile, &mUnloadTile))
#endif
            result = true;
        else
            result = false;
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGUnloadTransport::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    if (mTransport == unit) {
        if (other->mPlayer == mTransport->mPlayer) {
            mTransport->FUN_004fcad3();
            mTransport = other;
            SetUnloadRange(mTransport->mClass->mField_3a8);
            mTransport->Reference();
        } else if (mTransport->mHitPoints > 0) {
            mTransport->FUN_005efcf0(kStateIdle);
        }
    }
}

bool EEUGUnloadTransport::FUN_004c209f(EEComplexUnit *unit)
{
    return mTransport != NULL && unit != NULL;
}

void EEUGUnloadTransport::FUN_006160b2()
{
    U32 count = mTransport->FUN_0042e347();
    EEUCTransport *transport = dynamic_cast<EEUCTransport *>(mTransport->GetClass());
#ifdef PORT
    if (transport == NULL)
        mTransport->mClass->FUN_0061e11c(mTransport);
    else
#endif
    transport->FUN_0060a2ed(mTransport, mUnloadTile.GetX(), mUnloadTile.GetY());
    if (count != mTransport->FUN_0042e347()) {
#ifdef PORT
        EESoundObject *sound = EESoundObject::FUN_00405a58(mTransport->mClass->mIndex == kTeleporter ? kTeleportSound : 388);
#else
        EESoundObject *sound = EESoundObject::FUN_00405a58(388);
#endif
        if (sound != NULL) {
            float volume;
            float pan;
            float pitch;
            mTransport->mClass->FUN_0061e737(mTransport, sound, &volume, &pan, &pitch);
            sound->FUN_004d4a69(volume, pan, pitch);
        }
    }
}
