#include "EEComplexDoppelganger.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "EEComplexUnit.h"
#include "EEDoppelgangerManager.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitFunctions.h"

const U32 kUnitAirport = 66;

EEComplexDoppelganger::EEComplexDoppelganger()
{
    FUN_0040659d();
}

EEComplexDoppelganger::~EEComplexDoppelganger()
{
    EEComplexDoppelganger::FUN_005f3b21();
}

void EEComplexDoppelganger::FUN_0040659d()
{
    mGraphic = NULL;
    mHitPoints = 0;
    mFrame = 0;
    mAnimation = 0;
    mScale = 0.0f;
    mTileX = kOffTheMap;
    mTileY = kOffTheMap;
    mUnknown6c = false;
}

void EEComplexDoppelganger::FUN_005f3b21()
{
    EEDoppelganger::FUN_005f3b21();
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
    FUN_0040659d();
}

void EEComplexDoppelganger::FUN_005f3b60(EEUnit *unit, EEPlayer *player, RTSTile *tile)
{
    EEUnitClass *unitClass = unit->GetClass();
    EEComplexUnit *complexUnit = unit->GetComplexUnit();
    GE3DPoint middle;

    EEDoppelganger::FUN_005f3b60(unit, player, tile);
    if (unitClass->mClassType == kClassResource)
        mHitPoints = unit->mResourceAmount | kWasFinished;
    else
        mHitPoints = unit->mHitPoints;
    if (complexUnit != NULL) {
        if (complexUnit->FUN_005f3487() == true)
            mGraphic = FUN_0062c5c3(complexUnit->GetPlayer(), unitClass);
        else
            mGraphic = unit->FUN_006178fb();
        mFrame = complexUnit->mModel.GetFrame();
        mAnimation = complexUnit->mAnimation;
        if (complexUnit->mUnknown340)
            mHitPoints |= kWasFinished;
        mLocation = complexUnit->mModel.GetLocation();
        mScale = complexUnit->mModel.GetScale();
        mUnknown6c = complexUnit->FUN_005f3487();
    } else {
        mGraphic = unit->FUN_006178fb();
        mFrame = 0;
        mAnimation = 0;
        mScale = unitClass->GetField_e8();
        mHitPoints |= kWasFinished;
        mUnknown6c = false;
        mLocation.MakeIdentity();
        mLocation.MakeIdentity();
        float half = unit->GetClass()->mField_194 * 0.5f;
        middle.SetX(unit->mTileX + half);
        middle.SetY(unit->mTileY + half);
        middle.SetZ(EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(middle.GetX(), middle.GetY()));
        mLocation.SetPosition(middle);
    }
    mTileX = unit->mTileX;
    mTileY = unit->mTileY;
    mGraphic->FUN_004d29bc();
}

void EEComplexDoppelganger::FUN_005f3b99(EEDoppelganger *other, EEPlayer *player, RTSTile *tile)
{
    EEComplexDoppelganger *from = dynamic_cast<EEComplexDoppelganger *>(other);

    EEDoppelganger::FUN_005f3b99(other, player, tile);
    mGraphic = from->mGraphic;
    mFrame = from->mFrame;
    mAnimation = from->mAnimation;
    mHitPoints = from->mHitPoints;
    mScale = from->mScale;
    mLocation = from->mLocation;
    mTileX = from->mTileX;
    mTileY = from->mTileY;
    mUnknown6c = from->mUnknown6c;
}

S32 EEComplexDoppelganger::Load(U32 majorVersion, U32 minorVersion, FSFile *file)
{
    S32 result;
    S32 graphic;

    if (majorVersion == 0 && minorVersion < 230) {
        result = EEDoppelganger::Load(majorVersion, minorVersion, file);
        if (result == keseOK) {
            mLocation.Load(*file);
            result = file->Read(graphic);
            mGraphic = (EEGraphicObject *)graphic;
            if (result == keseOK) {
                result = file->Read((S32 &)mHitPoints);
                if (result == keseOK) {
                    result = file->Read(mFrame);
                    if (result == keseOK) {
                        result = file->Read(mAnimation);
                        if (result == keseOK) {
                            result = file->Read(mScale);
                            if (result == keseOK) {
                                result = file->Read(mTileX);
                                if (result == keseOK)
                                    result = file->Read(mTileY);
                            }
                        }
                    }
                }
            }
        }
    } else {
        result = EEDoppelganger::Load(majorVersion, minorVersion, file);
        if (result == keseOK) {
            mLocation.Load(*file);
            result = file->Read(graphic);
            mGraphic = (EEGraphicObject *)graphic;
            if (result == keseOK) {
                result = file->Read((S32 &)mHitPoints);
                if (result == keseOK) {
                    result = file->Read(mFrame);
                    if (result == keseOK) {
                        result = file->Read(mAnimation);
                        if (result == keseOK) {
                            result = file->Read(mScale);
                            if (result == keseOK) {
                                result = file->Read(mTileX);
                                if (result == keseOK) {
                                    result = file->Read(mTileY);
                                    if (result == keseOK)
                                        result = file->Read(mUnknown6c);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

S32 EEComplexDoppelganger::RepairPointers(U32 majorVersion, U32 minorVersion)
{
    U32 index = (U32)mGraphic;

    mGraphic = NULL;
    if (EEDoppelganger::RepairPointers(majorVersion, minorVersion) == keseOK) {
        EEGraphicObject *graphic = EEGraphicObject::FUN_00406a4f(index);
        if (graphic != NULL && graphic->FUN_004d29bc() == keseOK) {
            mGraphic = graphic;
            mFrame = min(mFrame, mGraphic->mModel->GetFrameCount() - 1);
            DAT_00913b60.FUN_0040e2ab(this, mTileX, mTileY, mUnit->GetClass()->GetIndex() == kUnitAirport);
            return keseOK;
        }
    }
    DAT_00913b60.FUN_0040e14f(this);
    return keseOK;
}

S32 EEComplexDoppelganger::Save(U32 majorVersion, U32 minorVersion, FSFile *file)
{
    S32 result = EEDoppelganger::Save(majorVersion, minorVersion, file);

    if (result == keseOK) {
        mLocation.Save(*file);
        S32 graphic = mGraphic->mIndex;
        result = file->Write(graphic);
        if (result == keseOK) {
            result = file->Write((S32 &)mHitPoints);
            if (result == keseOK) {
                result = file->Write(mFrame);
                if (result == keseOK) {
                    result = file->Write(mAnimation);
                    if (result == keseOK) {
                        result = file->Write(mScale);
                        if (result == keseOK) {
                            result = file->Write(mTileX);
                            if (result == keseOK) {
                                result = file->Write(mTileY);
                                if (result == keseOK)
                                    result = file->Write(mUnknown6c);
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

U32 EEComplexDoppelganger::FUN_00406a76()
{
    return mAnimation;
}

EEComplexDoppelganger *EEComplexDoppelganger::FUN_00406a7a()
{
    return this;
}

bool EEComplexDoppelganger::FUN_00406a7d()
{
    return (mHitPoints & kWasFinished) > 0;
}

U32 EEComplexDoppelganger::FUN_00406a8e()
{
    return mFrame;
}

EEGraphicObject *EEComplexDoppelganger::FUN_00406a92()
{
    return mGraphic;
}

bool EEComplexDoppelganger::FUN_00406a96()
{
    return mUnknown6c;
}

void EEComplexDoppelganger::FUN_00406a9a(GETransformation &location)
{
    location = mLocation;
}

float EEComplexDoppelganger::FUN_00406aab()
{
    return mScale;
}

S32 EEComplexDoppelganger::FUN_00406aaf()
{
    return mHitPoints & ~kWasFinished;
}

S32 EEComplexDoppelganger::FUN_005a9c00()
{
    return mTileX;
}

S32 EEComplexDoppelganger::FUN_00406ab8()
{
    return mTileY;
}
