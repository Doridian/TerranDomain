#include "EEE3DEnergyWall.h"

#include <vector>

#include "../common/Edition.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEDoppelgangerManager.h"
#include "../ee/EEEffectManager.h"
#include "../ee/EEGraphicEffect.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEPlayer.h"
#include "../ee/EERenderObject.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUCGate.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEWorld.h"
#include "../ee/Class_0052aa81.h"
#include "../ee/EmpireEarth.h"
#include "../ee/UnitClassRows.h"
#include "../ee/UnitFunctions.h"
#include "../lle/FSFile.h"
#include "../lle/UMath.h"

namespace {
const S32 kLookEach = 500;                          // ms
// where the four neighbours are: with those of others, every pair once (aoc:008bd800)
const S32 kColumns[] = { -1, -1, 0, 1 };
const S32 kRows[] = { 0, -1, -1, -1 };
}

EEE3DEnergyWall::EEE3DEnergyWall(EEUnit *unit, EEGraphicEffect *effect)
    : EEEffect3D(unit, effect, kEffectEnergyWall, false), mGraphic(NULL), mOpacity(0.0f), mGateOpacity(0.0f),
      mOffset(0.0f, 0.0f), mIsPlaced(false), mIsRemembered(false), mColor(1.0f, 1.0f, 1.0f), mIsGate(false),
      mNeighbours(0), mNextLook(0)
{
    Place();
    FindNeighbours();
}

EEE3DEnergyWall::EEE3DEnergyWall()
    : EEEffect3D(kEffectEnergyWall), mGraphic(NULL), mOpacity(0.0f), mGateOpacity(0.0f), mOffset(0.0f, 0.0f),
      mIsPlaced(false), mIsRemembered(false), mColor(1.0f, 1.0f, 1.0f), mIsGate(false), mNeighbours(0), mNextLook(0)
{
}

EEE3DEnergyWall::~EEE3DEnergyWall()
{
    if (mGraphic != NULL)
        mGraphic->FUN_004d343b();
}

void EEE3DEnergyWall::Place()
{
    EEComplexUnit *unit = mUnit->GetComplexUnit();
    float height = mEffect->GetField_c0();
    GE3DPoint location(0.0f, 0.0f, 0.0f);

    unit->FUN_00616b0c(location);

    GE3DPoint first = location;
    GE3DPoint last = location;
    EEUCGate *gate = dynamic_cast<EEUCGate *>(unit->mClass);
    EEComplexUnit *firstPart = gate != NULL ? gate->FUN_00602af1(unit, 0) : NULL;
    EEComplexUnit *lastPart = gate != NULL ? gate->FUN_00602af1(unit, kGateParts - 1) : NULL;

    mIsGate = firstPart != NULL && lastPart != NULL;
    if (mIsGate) {
        firstPart->FUN_00616b0c(first);
        lastPart->FUN_00616b0c(last);
    }
    first.SetZ(first.GetZ() + height);
    last.SetZ(last.GetZ() + height);
    mPoints[0] = first;
    mPoints[kEnd] = last;
    for (U32 i = 0; i < 4; i++) {
        mPoints[kFirst + i] = GE3DPoint(first.GetX() + kColumns[i], first.GetY() + kRows[i], first.GetZ());
        mPoints[kOther + i] = GE3DPoint(last.GetX() + kColumns[i], last.GetY() + kRows[i], last.GetZ());
    }
    mNextLook = 0;
    mNeighbours = 0;

    GETransformation transformation(unit->mModel.GetLocation());

    transformation.SetPosition(location);
    SetTransformation(transformation);
    mRadius = 2.828f;
    mIsPlaced = true;
}

void EEE3DEnergyWall::FindNeighbours()
{
    mNeighbours = 0;
    FindNeighbours(mPoints[0], kFirst);
    if (mIsGate)
        FindNeighbours(mPoints[kEnd], kOther);
}

void EEE3DEnergyWall::FindNeighbours(const GE3DPoint &from, U32 first)
{
    EEPlayer *player = mUnit->GetPlayer();
    S32 x = UMFloor(from.GetX());
    S32 y = UMFloor(from.GetY());

    for (U32 i = 0; i < 4; i++) {
        std::vector<EEUnit *> units;

        FUN_00636417(x + kColumns[i], y + kRows[i], units);
        for (U32 j = 0; j < units.size(); j++) {
            EEUnit *unit = units[j];

            if (unit->GetPlayer() != player || unit->mHitPoints <= 0 || unit->FUN_005f3487())
                continue;
            // of a gate only its ends
            if (unit->mClass->mIndex != kSpaceWall
                && (unit->mClass->mIndex != kSpaceGate || unit->GetComplexUnit() == NULL
                    || !((EEUCGate *)unit->mClass)->FUN_00414bea(unit->GetComplexUnit())))
                continue;

            GE3DPoint location(0.0f, 0.0f, 0.0f);

            unit->FUN_00616b0c(location);
            mNeighbours |= 1 << (first + i);
            mPoints[first + i].SetZ(location.GetZ() + mEffect->GetField_c0());
        }
    }
}

bool EEE3DEnergyWall::FUN_004fac04(RTSTile *tile)
{
    if (EEEffect3D::FUN_004fac04(tile))
        return true;
    if (!DAT_00913b60.FUN_0040e1b5(tile, mUnit, EEWorld::DAT_00918300.mOwnPlayer))
        return false;
    mIsRemembered = true;
    return true;
}

S32 EEE3DEnergyWall::FUN_004f8512(List *lists)
{
    if (!mIsPlaced)
        return keseOK;

    S32 result = EEEffect3D::FUN_004f8512(lists);

    if (result == keseOK) {
        EEComplexUnit *unit = mUnit->GetComplexUnit();
        EEPlayer *player = unit->GetPlayer();
        EEPlayer *own = EEWorld::DAT_00918300.GetOwnPlayer();
        U32 flicker;

        if (DAT_0091986c)
            FindNeighbours();
        mOpacity = mEffect->GetField_b0();
        if (mIsGate)
            mGateOpacity = mEffect->GetField_ac() + (mEffect->GetField_b0() - mEffect->GetField_ac()) * (1.0f - unit->mUnknown228);
        if (unit->mUnknown339 && unit->mUnknown33a && player != own && own->mIsEnemy[player->GetPlayerNumber()] != 0) {
            mOpacity = 0.0f;
            mGateOpacity = 0.0f;
        }
        mColor = player->mColor;
        if (DAT_0091986c) {
            flicker = FUN_004f8c62(0, 32);
        } else if (mIsRemembered) {
            flicker = 0;
            mIsRemembered = false;
        } else {
            flicker = gPhysicsThread->mTime;
        }
        mOffset.SetU((flicker & 7) * 0.14f);
        mOffset.SetV((flicker >> 2 & 7) * 0.14f);
        lists[kEffectsWithWater][mEffect->GetTexture(DAT_00918ea8.mValues.mScreenID)].push_back(this);
    }
    return result;
}

S32 EEE3DEnergyWall::Slot30()
{
    mGraphic = FUN_004f8ca7();
    return mGraphic->FUN_004d29bc();
}

S32 EEE3DEnergyWall::Slot18()
{
    GETextureCoordinate size(mEffect->GetField_b4(), mEffect->GetField_b8());
    float height = mEffect->GetField_ac();
    float alphaReference = mEffect->GetAlphaReference();
    U32 i;

    for (i = kFirst; i < kFirst + 4; i++)
        if ((mNeighbours & 1 << i) != 0)
            AddWall(mPoints[0], mPoints[i], height, mColor, mOffset, size, mOpacity, alphaReference);
    if (mIsGate) {
        AddWall(mPoints[0], mPoints[kEnd], height, mColor, mOffset, size, mGateOpacity, alphaReference);
        for (i = kOther; i < kOther + 4; i++)
            if ((mNeighbours & 1 << i) != 0)
                AddWall(mPoints[kEnd], mPoints[i], height, mColor, mOffset, size, mOpacity, alphaReference);
    }
    return keseOK;
}

// Before version 0.250 there was something else, and it is placed anew
S32 EEE3DEnergyWall::FUN_004f8d38(U32 major, U32 minor, FSFile *file)
{
    const S32 kOldPointCount = 18;
    bool isOld = major == 0 && minor < 250;
    GE3DPoint old;
    float oldValue;
    S32 i;

    S32 result = EEEffect3D::FUN_004f8d38(major, minor, file);
    mGraphic = FUN_004f8ca7();
    if (result == keseOK)
        result = mGraphic->FUN_004d29bc();
    if (isOld) {
        if (result == keseOK)
            result = old.Load(*file);
        if (result == keseOK)
            result = old.Load(*file);
        if (result == keseOK)
            result = file->Read(oldValue);
        if (result == keseOK)
            result = file->Read(mIsPlaced);
    }
    if (result == keseOK)
        result = file->Read(mIsGate);
    for (i = 0; i < (isOld ? kOldPointCount : kPointCount) && result == keseOK; i++)
        result = isOld ? old.Load(*file) : mPoints[i].Load(*file);
    if (result == keseOK)
        result = file->Read(mNeighbours);
    if (result == keseOK)
        result = file->Read(mNextLook);
    if (isOld)
        mIsPlaced = false;
    else if (result == keseOK)
        result = file->Read(mIsPlaced);
    return result;
}

S32 EEE3DEnergyWall::FUN_004f97bc(U32 major, U32 minor, FSFile *file)
{
    S32 result = EEEffect3D::FUN_004f97bc(major, minor, file);

    if (result == keseOK)
        result = file->Write(mIsGate);
    for (U32 i = 0; i < kPointCount && result == keseOK; i++)
        result = mPoints[i].Save(*file);
    if (result == keseOK)
        result = file->Write(mNeighbours);
    if (result == keseOK)
        result = file->Write(mNextLook);
    if (result == keseOK)
        result = file->Write(mIsPlaced);
    return result;
}

S32 EEE3DEnergyWall::Slot4c()
{
    if (!mIsPlaced)
        Place();
    mNextLook -= (S32)gPhysicsThread->GetTickTime();
    if (mNextLook < 1) {
        mNextLook = kLookEach;
        FindNeighbours();
    }
    return keseOK;
}

// What a wall shows from the start, kept to be ended with it
static void Show(EEComplexUnit *unit, S32 technology, U32 effect)
{
    U32 id = 0;

    if (!unit->GetPlayer()->GetTechTree()->GetIsAvailable(technology))
        return;
    EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, EEGraphicEffect::FUN_00404c83(effect), &id, 0, 0, 0);
    unit->mUnknown30c = id;
}

void ShowWallEnergy(EEComplexUnit *wall)
{
    const S32 kSpaceWall = 766;                 // dbobjects
    const S32 kSpaceWallTechnology = 15013;     // dbtechtree
    const U32 kWallEnergy = 275;                // dbgfxeffects

    if (IsConquest() && wall->mClass->mIndex == kSpaceWall)
        Show(wall, kSpaceWallTechnology, kWallEnergy);
}

void ShowGateEnergy(EEComplexUnit *gate)
{
    const S32 kPalisadeGate = 785;
    const S32 kSpaceGateTechnology = 15014;
    const U32 kGateEnergy = 274;

    if (IsConquest() && gate->mClass->mIndex != kPalisadeGate)
        Show(gate, kSpaceGateTechnology, kGateEnergy);
}
