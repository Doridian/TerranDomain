#include "EEDoppelganger.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "EEDoppelgangerManager.h"
#include "EEGraphicObject.h"
#include "EEPlayer.h"
#include "EETile.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"

EEDoppelganger::EEDoppelganger()
{
    FUN_005f3b15();
}

EEDoppelganger::~EEDoppelganger()
{
    EEDoppelganger::FUN_005f3b21();
}

void EEDoppelganger::FUN_005f3b15()
{
    mUnit = NULL;
    mPlayer = NULL;
    mTile = NULL;
}

void EEDoppelganger::FUN_005f3b21()
{
    if (mUnit != NULL) {
        if (!Slot30())
            mUnit->GetUpgrade()->mGraphic->FUN_004d343b();
        mUnit->FUN_004fcad3();
    }
    FUN_005f3b15();
}

bool EEDoppelganger::FUN_005f3b52() const
{
    return mUnit->mIsValid;
}

RTSPlayer *EEDoppelganger::FUN_005f3b59() const
{
    return mUnit->mPlayer;
}

void EEDoppelganger::FUN_005f3b60(EEUnit *unit, EEPlayer *player, RTSTile *tile)
{
    mPlayer = player;
    mUnit = unit;
    if (!Slot30())
        mUnit->GetUpgrade()->mGraphic->FUN_004d29bc();
    mUnit->Reference();
    mTile = tile;
}

void EEDoppelganger::FUN_005f3b99(EEDoppelganger *other, EEPlayer *player, RTSTile *tile)
{
    mPlayer = player;
    other->mUnit->Reference();
    mUnit = other->mUnit;
    mTile = other->mTile;
    if (!Slot30())
        mUnit->GetUpgrade()->mGraphic->FUN_004d29bc();
}

// The tile comes from who loads it, RTSTile.
S32 EEDoppelganger::Load(U32 majorVersion, U32 minorVersion, FSFile *file)
{
    U32 unitID;
    S32 player;
    S32 result;

    file->Read(unitID);
    mUnit = (EEUnit *)unitID;
    result = file->Read(player);
    mPlayer = (EEPlayer *)player;
    return result;
}

S32 EEDoppelganger::RepairPointers(U32 majorVersion, U32 minorVersion)
{
    S32 result = keseOK;
    U32 number = (U32)mPlayer;
    EEUnit *unit = EEWorld::DAT_00918300.GetUnit((U32)mUnit);
    EEPlayer *player;

    if (unit != NULL) {
        mUnit = unit;
        mUnit->Reference();
    } else {
        mUnit = NULL;
        result = kErrorFailed;
    }
    player = EEWorld::DAT_00918300.GetPlayer(number);
    if (player != NULL) {
        mPlayer = player;
    } else {
        mPlayer = NULL;
        result = kErrorFailed;
    }
    if (result == kErrorFailed) {
        if (!Slot30()) {
            result = keseOK;
            if (mUnit != NULL)
                mUnit->GetUpgrade()->mGraphic->FUN_004d29bc();
            DAT_00913b60.FUN_0040e14f(this);
        }
    } else if (!Slot30()) {
        ((EETile *)mTile)->FUN_00516bb1(this);
        mUnit->GetUpgrade()->mGraphic->FUN_004d29bc();
    }
    return result;
}

S32 EEDoppelganger::Save(U32 majorVersion, U32 minorVersion, FSFile *file)
{
    bool isComplex = Slot30();
    S32 result = keseOK;

    if (FUN_005f3b52() == true) {
        result = file->Write(isComplex);
        if (result == keseOK) {
            result = file->Write(mUnit->GetUnitID());
            if (result == keseOK)
                result = file->Write(mPlayer->GetPlayerNumber());
        }
    }
    return result;
}

EEGraphicObject *EEDoppelganger::FUN_00406a92()
{
    return ((EEPlayer *)FUN_005f3b59())->GetUpgrade(mUnit->GetClass()->GetIndex())->mGraphic;
}

float EEDoppelganger::FUN_00406aab()
{
    return mUnit->GetClass()->mField_e8;
}

S32 EEDoppelganger::FUN_00406aaf()
{
    return -1;
}

S32 EEDoppelganger::FUN_005a9c00()
{
    return kOffTheMap;
}

S32 EEDoppelganger::FUN_00406ab8()
{
    return kOffTheMap;
}
