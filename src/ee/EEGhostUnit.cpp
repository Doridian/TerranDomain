#include "EEGhostUnit.h"

#include "../aoc/SpacePlaces.h"

#include "../lle/ErrorSystem.h"
#include "../lle/ESChecksum.h"
#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEViewport.h"
#include "../lle/TSLocks.h"
#include "../lle/UShutdown.h"
#include "../lle/UString.h"
#include "EEAEManager.h"
#include "EEComplexUnit.h"
#include "EEDataPreLoading.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEUCBuilding.h"
#include "EEUCGate.h"
#include "EEUnitPicker.h"
#include "EEUnitSet.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitClassRows.h"
#ifdef PORT
#include "../aoc/Farms.h"
#endif
#include "UnitFunctions.h"

bool DAT_00941444;

enum {
    kUnitDock = 36,
    kUnitGranary = 52,
    kUnitNavyYard = 65,
    kUnitAirportRunway = 240,
    kUnitVolcano = 366,
    kUnitGranaryImproved = 698
};

enum {
    kTerrain1 = 1,
    kTerrain9 = 9,
    kTerrain10 = 10
};

EEGhostUnit::EEGhostUnit(U32 unitClass, EEPlayer *player, bool isLoaded)
{
    FUN_005f459c();
    mClass = EEUnitClass::DAT_009418a0[unitClass];
    mPlayer = player;
    if (DAT_0091986c) {
        mPlayer->FUN_0055cd84(unitClass);
        mPlayer->FUN_00558cb6(unitClass, 0x7f);
    } else if (!isLoaded) {
        gDataPreLoadingThread->FUN_004ceebe(player->GetPlayerNumber(), unitClass);
    }
    mIsLoaded = isLoaded;
}

EEGhostUnit::~EEGhostUnit()
{
    if (!mIsLoaded) {
        if (!DAT_0091986c && UShutdownInProgress() != true)
            gDataPreLoadingThread->FUN_004ceef4(mPlayer->GetPlayerNumber(), mClass->GetIndex());
        else
            mPlayer->FUN_0055c0a2(mClass->GetIndex());
    }
}

void EEGhostUnit::FUN_005f3e48()
{
    GE3DPoint location(mLocation);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 unitClass = mClass->GetIndex();
    KEPT half = FUN_005f4c8b();
    S32 shores = 0;
    bool canBeThere = true;
    KEPT x = mTileX;
    S32 left = x - half;
    float y = mTileY;
    S32 bottom = y - half;
    S32 right = x + half;
    S32 top = y + half;

    for (S32 i = left; i <= right; i++) {
        for (S32 j = bottom; j <= top; j++) {
            RTSTile *tile = map->GetTile(i, j);
            if (tile != NULL && tile->mTerrainType != kTerrain1 && tile->mTerrainType != kTerrain10)
                mHeights[i - left][j - bottom] = map->mTerrainMesh.GetZ(i, j);
            else
                mHeights[i - left][j - bottom] = 0.0f;
            if (i != left && j != bottom && i != right && j != top) {
                bool isFree = tile != NULL ? FUN_00638d4f(mPlayer, unitClass, location, i, j, false, false) : false;
                mIsFree[i - left - 1][j - bottom - 1] = isFree;
                if (!isFree)
                    canBeThere = false;
            } else if (tile != NULL && tile->mTerrainType != kTerrain1 && tile->mTerrainType != kTerrain10
                       && tile->mTerrainType != kTerrain9) {
                shores++;
            }
        }
    }
    if (shores < 3) {
        for (S32 i = left + 1; i < right; i++) {
            for (S32 j = bottom + 1; j < top; j++)
                mIsFree[i - left - 1][j - bottom - 1] = false;
        }
    }
    mCanBeThere = canBeThere && shores >= 3;
}

#ifdef PORT
// The same for The Art of Conquest's buildings at the edge of space: aoc:0060370a
void EEGhostUnit::CheckAtSpace()
{
    GE3DPoint location(mLocation);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 unitClass = mClass->GetIndex();
    bool isDock = unitClass == kSpaceDock;
    KEPT half = FUN_005f4c8b();
    S32 left = mTileX - half;
    S32 bottom = mTileY - half;
    S32 right = mTileX + half;
    S32 top = mTileY + half;
    S32 beside = 0;
    bool canBeThere = !isDock || CanSpaceDockStand(mTileX, mTileY, mPlayer);

    for (S32 i = left; i <= right; i++)
        for (S32 j = bottom; j <= top; j++) {
            RTSTile *tile = map->GetTile(i, j);
            bool isOver = tile != NULL && !tile->GetIsFlat() && tile->mTerrainType != kTerrainSpace;
            mHeights[i - left][j - bottom] = isOver ? map->mTerrainMesh.GetZ(i, j) : 0.0f;
            if (i == left || j == bottom || i == right || j == top) {
                beside += tile != NULL && IsGround(tile->mTerrainType);
            } else if (!isDock) {
                bool isFree = tile != NULL && FUN_00638d4f(mPlayer, unitClass, location, i, j, false, false);
                mIsFree[i - left - 1][j - bottom - 1] = isFree;
                canBeThere = canBeThere && isFree;
            }
        }
    bool isBeside = isDock || beside >= 2;
    for (S32 i = left + 1; i < right; i++)
        for (S32 j = bottom + 1; j < top; j++)
            if (isDock || !isBeside)
                mIsFree[i - left - 1][j - bottom - 1] = isDock && canBeThere;
    mCanBeThere = canBeThere && isBeside;
    if (mCanBeThere)
        mLocation.SetOrientationYPR(isDock ? SpaceDockYaw(mTileX, mTileY) : YawOfSide(SideTowardsSpace(mTileX, mTileY)), 0.0f,
                                    0.0f);
}
#endif

void EEGhostUnit::FUN_005f4064()
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    KEPT half = FUN_005f4c8b();
    KEPT x = mTileX;
    S32 left = x - half;
    float y = mTileY;
    S32 bottom = y - half;
    S32 right = x + half;
    S32 top = y + half;
    RTSTile *tile;

    mCanBeThere = false;
    tile = map->GetTile(mTileX - 1, mTileY - 1);
    if (tile != NULL) {
        for (RTSTileUnit *link = tile->mFirstUnit; link != NULL && !mCanBeThere; link = link->mNext) {
            EEUnit *unit = (EEUnit *)link->mUnit;
            if (unit != NULL && DAT_00917570.FUN_004a7618(unit->GetClass()->GetIndex(), mUnitSet))
                mCanBeThere = true;
        }
    }
    for (S32 i = left + 1; i < right; i++) {
        for (S32 j = bottom + 1; j < top; j++)
            mIsFree[i - left - 1][j - bottom - 1] = mCanBeThere;
    }
}

void EEGhostUnit::FUN_005f4189()
{
    GE3DPoint location(mLocation);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 unitClass = mClass->GetIndex();
    bool canBeThere = true;
    S32 size;
    S32 left;
    S32 bottom;

    if (mClass->GetClassType() == kClassMiningBuilding) {
        FUN_005f4064();
    } else if (unitClass == kUnitDock || unitClass == kUnitNavyYard) {
        FUN_005f3e48();
#ifdef PORT
    } else if (IsBuiltAtSpace(unitClass)) {
        CheckAtSpace();
#endif
    } else if (unitClass == kUnitVolcano) {
        FUN_005f436f();
    } else {
        size = 1;
        if (mClass->mField_194 <= size) {
            left = mTileX;
            bottom = mTileY;
        } else {
            size = mClass->mField_194;
            S32 half = size * 0.5f;
            left = mTileX - half;
            bottom = mTileY - half;
        }
        for (S32 i = left; i <= left + size; i++) {
            for (S32 j = bottom; j <= bottom + size; j++) {
                RTSTile *tile = map->GetTile(i, j);
                bool isFree;
                if (tile != NULL) {
                    isFree = FUN_00638d4f(mPlayer, unitClass, location, i, j, false, false);
                    if (tile->mTerrainType != kTerrain1 && tile->mTerrainType != kTerrain10)
                        mHeights[i - left][j - bottom] = map->mTerrainMesh.GetZ(i, j);
                    else
                        mHeights[i - left][j - bottom] = 0.0f;
                } else {
                    isFree = false;
                    mHeights[i - left][j - bottom] = 0.0f;
                }
                mIsFree[i - left][j - bottom] = isFree;
                if (i < left + size && j < bottom + size && !isFree)
                    canBeThere = false;
            }
        }
        mCanBeThere = canBeThere;
    }
}

void EEGhostUnit::FUN_005f436f()
{
    GE3DPoint location(mLocation);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 unitClass = mClass->GetIndex();
    bool canBeThere = true;
    S32 size = 1;
    S32 left;
    S32 bottom;

    if (mClass->mField_194 <= size) {
        left = mTileX;
        bottom = mTileY;
    } else {
        size = mClass->mField_194;
        S32 half = size * 0.5f;
        left = mTileX - half;
        bottom = mTileY - half;
    }
    for (S32 i = left; i <= left + size; i++) {
        for (S32 j = bottom; j <= bottom + size; j++) {
            RTSTile *tile = map->GetTile(i, j);
            bool isFree;
            if (tile != NULL) {
                isFree = FUN_0063932e(mPlayer, unitClass, tile);
                if (tile->GetIsFlat())
                    mHeights[i - left][j - bottom] = 0.0f;
                else
                    mHeights[i - left][j - bottom] = map->mTerrainMesh.GetZ(i, j);
                if (isFree) {
                    isFree = !map->IsOnEdge(i, j);
                    if (isFree)
                        isFree = !DAT_00917548.FUN_00663cba(3, i, j, mPlayer->GetPlayerNumber());
                }
            } else {
                isFree = false;
                mHeights[i - left][j - bottom] = 0.0f;
            }
            mIsFree[i - left][j - bottom] = isFree;
            if (i < left + size && j < bottom + size && !isFree)
                canBeThere = false;
        }
    }
    mCanBeThere = canBeThere;
}

void EEGhostUnit::FUN_005f459c()
{
    mLocation.SetPosition(0.0f, 0.0f, 0.0f);
    mCanBeThere = false;
    mPlayer = NULL;
    mTileX = 0;
    mTileY = 0;
    mClass = NULL;
    mFrame = 0;
    mAnimation = 0;
    mIsLoaded = false;
    memset(mIsFree, 0, sizeof(mIsFree));
    memset(mHeights, 0, sizeof(mHeights));
}

void FUN_005f4608(const GE2DPoint &, U32 index, EEPlayer *player, float angle, bool isAlone)
{
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[index];
    EEUnitClass *runway = EEUnitClass::DAT_009418a0[kUnitAirportRunway];
#ifdef PORT
    EEUnitClass *farm = EEUnitClass::DAT_009418a0[GetFarmClass(player)];
#else
    EEUnitClass *farm = EEUnitClass::DAT_009418a0[kUnitFarm];
#endif
    EEGhostUnit *ghost;
    S32 i;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    EEWorld::DAT_00918300.FUN_0052e1ad();
    ghost = new EEGhostUnit(unitClass->GetIndex(), player, false);
    ghost->mLocation.SetOrientationYPR(unitClass->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
    EEWorld::DAT_00918300.FUN_0052d062(ghost);
    if (index == kUnitAirport) {
        for (i = 0; i < 3; i++) {
            ghost = new EEGhostUnit(runway->GetIndex(), player, false);
            ghost->mLocation.SetOrientationYPR(runway->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
            EEWorld::DAT_00918300.FUN_0052d062(ghost);
        }
    }
    if ((unitClass->GetIndex() == kUnitGranaryImproved || unitClass->GetIndex() == kUnitGranary) && !isAlone) {
        S32 count = max(unitClass->mField_194, 3) * max(unitClass->mField_194, 3) - 1;
        for (i = 1; i <= count; i++) {
            ghost = new EEGhostUnit(farm->GetIndex(), player, false);
            ghost->mLocation.SetOrientationYPR(farm->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
#ifdef PORT
            if (farm->GetIndex() == kRoboticFarm) {
                bool isCorner;
                float yaw = GetFarmYaw(i <= 4 ? i - 1 : i, isCorner);

                if (isCorner)
                    ghost->FUN_005f4db7(kAnimationFarmCorner);
                ghost->mLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
            }
#endif
            EEWorld::DAT_00918300.FUN_0052d062(ghost);
        }
    }
    if (unitClass->GetClassType() == kClassMiningBuilding)
        ghost->mUnitSet = unitClass->mField_348;
    DAT_00941444 = false;
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void FUN_005f47f4(float angle, EEUnitClass *unitClass, EEPlayer *player)
{
    EEUCGate *gate = dynamic_cast<EEUCGate *>(unitClass);
    GETransformation location(false);
    EEGhostUnit *ghost;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    EEWorld::DAT_00918300.FUN_0052e1ad();
    ghost = new EEGhostUnit(gate->GetIndex(), player, true);
    ghost->mLocation.SetOrientationYPR(gate->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
    location = ghost->mLocation;
    ghost->FUN_005f4db7(FUN_006029ef(location, 2, 0));
    ghost->mLocation = location;
    EEWorld::DAT_00918300.FUN_0052d062(ghost);
    ghost = new EEGhostUnit(gate->GetIndex(), player, true);
    ghost->mLocation.SetOrientationYPR(gate->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
    location = ghost->mLocation;
    ghost->FUN_005f4db7(FUN_006029ef(location, 2, 2));
    ghost->mLocation = location;
    EEWorld::DAT_00918300.FUN_0052d062(ghost);
    ghost = new EEGhostUnit(gate->GetIndex(), player, true);
    ghost->mLocation.SetOrientationYPR(gate->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
    location = ghost->mLocation;
    ghost->FUN_005f4db7(FUN_006029ef(location, 2, 4));
    ghost->mLocation = location;
    EEWorld::DAT_00918300.FUN_0052d062(ghost);
    DAT_00941444 = false;
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void FUN_005f4a1c(std::vector<U2DPoint<S32> > &tiles, std::vector<S32> &models, S32 technology, EEPlayer *player, float angle)
{
    EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[player->GetTechTree()->FUN_004019a1(technology)->mData->mObject];

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    EEWorld::DAT_00918300.FUN_0052e1ad();
    for (U32 i = 0; i < tiles.size(); i++) {
        S32 x = tiles[i].GetX();
        S32 y = tiles[i].GetY();
        EEGhostUnit *ghost = new EEGhostUnit(unitClass->GetIndex(), player, true);
        ghost->mLocation.SetOrientationYPR(unitClass->mMaxAngularVelocity == 0.0f ? 0.0f : angle, 0.0f, 0.0f);
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
        S32 steepness = EEWorld::DAT_00918300.GetMap()->FUN_00517c10(x, y);
        FUN_006383e9(ghost, models[i], steepness);
        ghost->mTileX = x;
        ghost->mTileY = y;
        EEWorld::DAT_00918300.FUN_0052d062(ghost);
        if (tile == NULL)
            ghost->mCanBeThere = false;
        else
            ghost->FUN_005f4189();
        GE2DPoint middle(x + 0.5f, y + 0.5f);
        KEPT z;
        if (tile == NULL
            || (z = EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(middle.GetX(), middle.GetY())) < 0.0f)
            z = 0.0f;
        ghost->mLocation.SetPosition(middle.GetX(), middle.GetY(), z);
    }
    DAT_00941444 = true;
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void EEGhostUnit::GetChecksum(ESChecksum &checksum) const
{
    UString text;

    sprintf(text, "The Ghost Unit Player Number was: %d", mPlayer->GetPlayerNumber());
    checksum.AddChecksum(text, 0);
    sprintf(text, "The Object Type was %s", (const char *)mClass->mName);
    checksum.AddChecksum(text, 1);
}

KEPT EEGhostUnit::FUN_005f4c8b() const
{
    S32 size = mClass->mField_194;
    float result;

    if (size <= 1)
        result = 1.0f;
    else if (size & 1)
        result = UMCeil(size * 0.5f);
    else
        {
        result = size * 0.5f;
        result += 0.5f;
    }
    return result;
}

S32 EEGhostUnit::Load(U32 majorVersion, U32 minorVersion, FSFile *file)
{
    U32 number;
    S32 result = file->Read(number);

    mClass = (EEUnitClass *)number;
    if (result == keseOK) {
        result = file->Read(number);
        mPlayer = (EEPlayer *)number;
    }
    return result;
}

void FUN_005f4d1c(EEGhostUnit *ghost, U32 index)
{
    U2DPoint<S32> place;
    U2DPoint<S32> granary;

    granary.SetXY(ghost->mTileX, ghost->mTileY);
    FUN_00636c0e(granary, index, place);
    ghost->mTileX = place.GetX();
    ghost->mTileY = place.GetY();
}

S32 EEGhostUnit::Save(U32 majorVersion, U32 minorVersion, FSFile *file)
{
    S32 result = file->Write(mClass->GetIndex());

    if (result == keseOK)
        result = file->Write(mPlayer->GetPlayerNumber());
    return result;
}

void EEGhostUnit::FUN_005f4db7(S32 animation)
{
    mFrame = FUN_00506208()->mFirstFrames[animation];
    mAnimation = animation;
}

void FUN_005f4dda(const GE2DPoint &mouse)
{
    GE3DPoint location;
    std::vector<U2DPoint<S32> > tiles;
    S32 direction = 0;
    RTSTile *tile;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    if (DAT_00919470.GetViewRectangle().Contains(mouse) && EEWorld::DAT_00918300.FUN_004dd727() > 0) {
        DAT_00941444 = true;
        EEWorld::DAT_00918300.mUnknown9c0[0];
        bool isOnMap = FUN_0066326e(mouse, tile, location, true);
        S32 x = location.GetX();
        S32 y = location.GetY();
        for (U32 i = 0; i < EEWorld::DAT_00918300.FUN_004dd727(); i++) {
            EEGhostUnit *ghost = EEWorld::DAT_00918300.GetGhost(i);
            ghost->FUN_00506208();
            ghost->mTileX = x;
            ghost->mTileY = y;
            if (ghost->mClass->GetIndex() == kUnitAirport) {
                EEUCBuilding *airport = dynamic_cast<EEUCBuilding *>(EEUnitClass::FUN_005e7c16(kUnitAirport));
                direction = airport->FUN_00600e64(x - airport->GetField_194() / 2, y - airport->GetField_194() / 2);
                switch (direction) {
                case 0:
                    ghost->mLocation.SetOrientationYPR(0.0f, 0.0f, 0.0f);
                    break;
                case 1:
                    ghost->mLocation.SetOrientationYPR(3.1415927f, 0.0f, 0.0f);
                    break;
                case 2:
                    ghost->mLocation.SetOrientationYPR(-1.5707964f, 0.0f, 0.0f);
                    break;
                case 3:
                    ghost->mLocation.SetOrientationYPR(1.5707964f, 0.0f, 0.0f);
                    break;
                }
            } else if (ghost->mClass->GetIndex() == kUnitAirportRunway) {
                KEPT distance = ghost->mClass->mField_194 * i;
                switch (direction) {
                case 0:
                    ghost->mTileY = y + (S32)distance;
                    break;
                case 1:
                    ghost->mTileY = y - (S32)distance;
                    break;
                case 2:
                    ghost->mTileX = x + (S32)distance;
                    break;
                case 3:
                    ghost->mTileX = x - (S32)distance;
                    break;
                }
            } else if (IS_FARM(ghost->mClass->GetIndex()) && EEWorld::DAT_00918300.FUN_004dd727() != 1) {
                FUN_005f4d1c(ghost, i);
            }
            if ((ghost->mClass->mField_194 > 1 || ghost->mClass->Slot54()
                 || ghost->mClass->GetIndex() != kUnitPathPoint && ghost->mClass->mIsComplex != 1)
                && isOnMap) {
                if (ghost->mClass->mField_194 & 1) {
                    location.SetX(ghost->mTileX + 0.5f);
                    location.SetY(ghost->mTileY + 0.5f);
                } else {
                    location.SetX(ghost->mTileX);
                    location.SetY(ghost->mTileY);
                }
                if (EEWorld::DAT_00918300.GetMap()->GetTile(ghost->mTileX, ghost->mTileY) != NULL) {
                    location.SetZ(EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(location.GetX(), location.GetY()));
                    if (location.GetZ() < 0.0f)
                        location.SetZ(0.0f);
                }
            }
            ghost->mLocation.SetPosition(location);
            if (isOnMap) {
                if (ghost->mClass->GetIndex() != kUnitAirportRunway) {
                    ghost->FUN_005f4189();
                } else {
#ifdef PORT
                    U32 j = i - 1;              // the original asks all pictures, not only this airport's

                    while (j > 0 && EEWorld::DAT_00918300.GetGhost(j)->mClass->GetIndex() != kUnitAirport)
                        j--;
                    for (; j < i; j++) {
#else
                    for (U32 j = 0; j < i; j++) {
#endif
                        ghost->mCanBeThere = true;
                        if (!EEWorld::DAT_00918300.mUnknown9c0[j]->mCanBeThere)
                            ghost->mCanBeThere = false;
                        if (ghost->mCanBeThere)
                            ghost->FUN_005f4189();
                    }
                }
                if (!ghost->mCanBeThere && ghost->mClass->GetIndex() == kUnitAirportRunway) {
                    for (U32 j = 0; j < i; j++)
                        EEWorld::DAT_00918300.mUnknown9c0[j]->mCanBeThere = false;
                }
            } else {
                ghost->mCanBeThere = false;
            }
            ghost->mClass->FUN_0060839e(location, (U32 *)&ghost->mTileX, (U32 *)&ghost->mTileY);
            if (EEWorld::DAT_00918300.GetMap()->GetTile(ghost->mTileX, ghost->mTileY) == NULL)
                ghost->mCanBeThere = false;
        }
    } else {
        DAT_00941444 = false;
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

void FUN_005f5224(const GE2DPoint &mouse, S32 &direction)
{
    std::vector<U2DPoint<S32> > tiles;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isBlocked = true;
    S32 x;
    S32 y;
    RTSTile *tile;

    EEWorld::DAT_00918300.mUnknownb18->Enter();
    if (!DAT_00919470.GetViewRectangle().Contains(mouse)) {
        DAT_00941444 = false;
    } else {
        DAT_00941444 = true;
        EEUnit *under = EEUnitPicker::DAT_009125d8.FUN_0050ec37(mouse, 0);
        if (under != NULL && under->GetClass()->mIsInSet9) {
            x = under->GetTileX();
            y = under->GetTileY();
        } else {
            FUN_0066322b(mouse, tile, x, y, true);
        }
        if (under != NULL)
            under->FUN_004fcad3();
        EEGhostUnit *first = EEWorld::DAT_00918300.GetGhost(0);
        EEGhostUnit *middle = EEWorld::DAT_00918300.GetGhost(1);
        EEGhostUnit *last = EEWorld::DAT_00918300.GetGhost(2);
        tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y);
        if (tile != NULL) {
            RTSTileUnit *link = tile->mFirstUnit;
            if (link != NULL) {
                EEUnit *unit = (EEUnit *)link->mUnit;
                while (unit != NULL && !unit->GetClass()->mIsInSet9 && link != NULL) {
                    link = link->mNext;
                    if (link != NULL)
                        unit = (EEUnit *)link->mUnit;
                }
                if (unit != NULL && unit->GetClass()->mIsInSet9 && unit->GetComplexUnit() != NULL
                    && unit->GetComplexUnit()->mUnknown33d) {
                    isBlocked = false;
                    direction = unit->GetComplexUnit()->mUnknown270;
                }
            }
            GETransformation location(false);
            {
                U2DPoint<S32> center;
                center.SetXY(x, y);
                FUN_00602b38(center, direction, tiles);
            }

            {
                GE2DPoint at;
                KEPT z;
                S32 left;
                S32 bottom;

                location = middle->mLocation;
                middle->FUN_005f4db7(FUN_006029ef(location, direction, 2));
                middle->mLocation = location;
                middle->mTileX = tiles[2].GetX();
                middle->mTileY = tiles[2].GetY();
                at.SetXY(middle->mTileX + 0.5f, middle->mTileY + 0.5f);
                if (tile != NULL && !tile->GetIsFlat())
                    z = map->GetTerrainMesh().GetMeshZ(at.GetX(), at.GetY());
                else
                    z = 0.0f;
                middle->mLocation.SetPosition(at.GetX(), at.GetY(), z);
                left = middle->mTileX;
                bottom = middle->mTileY;
                for (S32 i = left; i <= left + 1; i++) {
                    for (S32 j = bottom; j <= bottom + 1; j++) {
                        tile = map->FUN_004039ac(i, j);
                        if (tile != NULL) {
                            if (tile->GetIsFlat())
                                middle->mHeights[i - left][j - bottom] = 0.0f;
                            else
                                middle->mHeights[i - left][j - bottom] = map->GetTerrainMesh().GetZ(i, j);
                        }
                    }
                }
                if (!isBlocked)
                    middle->mCanBeThere = true;
                else
                    middle->mCanBeThere = false;
                middle->mIsFree[0][0] = middle->mCanBeThere;
            }
            {
                GE2DPoint at;
                KEPT z;
                S32 left;
                S32 bottom;

                location = first->mLocation;
                first->FUN_005f4db7(FUN_006029ef(location, direction, 0));
                first->mLocation = location;
                first->mTileX = tiles[0].GetX();
                first->mTileY = tiles[0].GetY();
                tile = EEWorld::DAT_00918300.GetMap()->GetTile(first->mTileX, first->mTileY);
                at.SetXY(first->mTileX + 0.5f, first->mTileY + 0.5f);
                if (tile != NULL && !tile->GetIsFlat())
                    z = map->GetTerrainMesh().GetMeshZ(at.GetX(), at.GetY());
                else
                    z = 0.0f;
                first->mLocation.SetPosition(at.GetX(), at.GetY(), z);
                left = first->mTileX;
                bottom = first->mTileY;
                for (S32 i = left; i <= left + 1; i++) {
                    for (S32 j = bottom; j <= bottom + 1; j++) {
                        tile = map->GetTile(i, j);
                        if (tile != NULL) {
                            if (tile->GetIsFlat())
                                first->mHeights[i - left][j - bottom] = 0.0f;
                            else
                                first->mHeights[i - left][j - bottom] = map->GetTerrainMesh().GetZ(i, j);
                        }
                    }
                }
                if (!isBlocked)
                    first->mCanBeThere = true;
                else
                    first->mCanBeThere = false;
                first->mIsFree[0][0] = first->mCanBeThere;
            }
            {
                GE2DPoint at;
                KEPT z;
                S32 left;
                S32 bottom;

                location = last->mLocation;
                last->FUN_005f4db7(FUN_006029ef(location, direction, 4));
                last->mLocation = location;
                last->mTileX = tiles[4].GetX();
                last->mTileY = tiles[4].GetY();
                tile = EEWorld::DAT_00918300.GetMap()->GetTile(last->mTileX, last->mTileY);
                at.SetXY(last->mTileX + 0.5f, last->mTileY + 0.5f);
                if (tile != NULL && !tile->GetIsFlat())
                    z = map->GetTerrainMesh().GetMeshZ(at.GetX(), at.GetY());
                else
                    z = 0.0f;
                last->mLocation.SetPosition(at.GetX(), at.GetY(), z);
                left = last->mTileX;
                bottom = last->mTileY;
                for (S32 i = left; i <= left + 1; i++) {
                    for (S32 j = bottom; j <= bottom + 1; j++) {
                        tile = map->GetTile(i, j);
                        if (tile != NULL) {
                            if (tile->GetIsFlat())
                                last->mHeights[i - left][j - bottom] = 0.0f;
                            else
                                last->mHeights[i - left][j - bottom] = map->GetTerrainMesh().GetZ(i, j);
                        }
                    }
                }
                if (!isBlocked)
                    last->mCanBeThere = true;
                else
                    last->mCanBeThere = false;
                last->mIsFree[0][0] = last->mCanBeThere;
            }
        }
    }
    EEWorld::DAT_00918300.mUnknownb18->Leave();
}

EEGraphicObject *EEGhostUnit::FUN_00506208() const
{
    return mPlayer->mUpgrades[mClass->GetIndex()]->mGraphic;
}

KEPT EEGhostUnit::FUN_00506227() const
{
    return mPlayer->mUpgrades[mClass->GetIndex()]->mField_e8;
}
