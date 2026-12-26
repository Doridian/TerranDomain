#include "EEACenterCamera.h"

#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

void EEACenterCamera::FUN_0040164c()
{
    if (mUnitID == kNoUnit) {
        EEWorld::DAT_00918300.mCamera.FUN_0051ec85(mPoint, false, true);
        EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(EEWorld::DAT_00918300.mCamera.GetZoom());
        EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
    } else {
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit(mUnitID);
        GE3DPoint nowhere;
        nowhere.SetX(-10000.0f);
        if (unit != NULL && unit->mLink != NULL && unit->mComplexUnit->mClass->mIndex == 0x167) {
            EEWorld::DAT_00918300.mCamera.FUN_0051f2f3(0.0f);
            EEWorld::DAT_00918300.mCamera.FUN_0051ee01(3);
            EEWorld::DAT_00918300.mCamera.FUN_0051ddd7(unit->mComplexUnit, nowhere, false, 0.0f, unit->mComplexUnit,
                                                       nowhere, false, 0.0f, 0.0f, 0.0f);
            EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
            EEWorld::DAT_00918300.mCamera.FUN_0051ee75(0.0f);
            EEWorld::DAT_00918300.mCamera.FUN_0051ee01(2);
        }
    }
}

void EEACenterCamera::FUN_00401f3e(U32 x, U32 y)
{
    RTSTile *tile = EEWorld::DAT_00918300.mMap->GetTile(x, y);
    if (tile != NULL) {
        mUnitID = kNoUnit;
        mPoint.SetX((S32)x + 0.5f);
        mPoint.SetY((S32)y + 0.5f);
        mPoint.SetZ(tile->mHeight);
        gUserInterfaceThread->FUN_0066192f(this);
    }
}

void EEACenterCamera::FUN_00401fa1(EEUnit *unit)
{
    if (unit != NULL) {
        EEComplexUnit *complexUnit = unit->mComplexUnit;
        if (complexUnit != NULL) {
            if (complexUnit->mClass->mIndex == 0x167) {
                mUnitID = complexUnit->mUnitID;
            } else {
                mUnitID = kNoUnit;
                while (complexUnit->mUnknown1d8 != NULL)
                    complexUnit = complexUnit->mUnknown1d8;
                complexUnit->GetLocation().GetPosition(mPoint);
            }
        } else {
            S32 x = unit->mTileX;
            mPoint.SetX(x + 0.5f);
            S32 y = unit->mTileY;
            mPoint.SetY(y + 0.5f);
            mPoint.SetZ(unit->mTile->mHeight);
        }
        gUserInterfaceThread->FUN_0066192f(this);
    }
}
