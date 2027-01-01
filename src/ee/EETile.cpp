// EETile: the game's part of a tile of the map (docs/MAP.md).
#include "EETile.h"

#include "../lle/FSFile.h"
#include "EEDoppelgangerManager.h"
#include "EEMap.h"
#include "EEUnit.h"

#include <algorithm>

UMemoryPool<EETUnitList> EETile::DAT_00913038;

EETile::~EETile()
{
    FUN_00519f9e();
}

void EETile::FUN_00516bb1(EEDoppelganger *doppelganger)
{
    mDoppelgangers.push_back(doppelganger);
}

RTSTUnitList *EETile::FUN_00516bc1(RTSUnit *unit, RTSTUnitList *next)
{
    EETUnitList *result = DAT_00913038.New();
    unit->Reference();
    result->mUnit = unit;
    result->mNext = next;
    return result;
}

void EETile::FUN_00516bdf()
{
    DAT_00913038.DumpStats(false);
    DAT_00913038.Clear();
}

void EETile::FUN_00519e6a(RTSTUnitList *unit)
{
    unit->mUnit->FUN_004fcad3();
    unit->mUnit = NULL;
    unit->mNext = NULL;
    DAT_00913038.Delete((EETUnitList *)unit);
}

U32 EETile::FUN_00519e7b(U32 playerCount)
{
    U32 result = 0;
    for (U32 i = 0; i < FUN_00404c70(); i++)
        result += GetDoppelganger(i)->GetUnit()->GetUnitID();
    return RTSTile::FUN_00519e7b(playerCount) + result;
}

S32 EETile::FUN_00519eb8(U32 major, U32 minor, FSFile *file, U32 playerCount)
{
    U32 count;
    RTSTile::FUN_00519eb8(major, minor, file, playerCount);
    S32 result = file->Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            EEDoppelganger *doppelganger = DAT_00913b60.FUN_0040dff9(major, minor, file);
            if (doppelganger != NULL)
                doppelganger->mTile = this;
        }
    }
    return result;
}

void EETile::FUN_00519ef5(FILE *file, U32 playerCount)
{
    for (U32 i = 0; i < FUN_00404c70(); i++)
        fprintf(file, "Doppelganger %d has unit id of %d\n", i, GetDoppelganger(i)->GetUnit()->GetUnitID());
    RTSTile::FUN_00519ef5(file, playerCount);
}

void EETile::FUN_00516d09(EEDoppelganger *doppelganger)
{
    std::vector<EEDoppelganger *>::iterator at = std::find(mDoppelgangers.begin(), mDoppelgangers.end(), doppelganger);
    if (at != mDoppelgangers.end())
        mDoppelgangers.erase(at);
}

S32 EETile::FUN_00519ff7(FSFile *file, U32 playerCount)
{
    std::vector<EEDoppelganger *> saved;            // each is saved once, by its own tile
    U32 i;
    S32 result = RTSTile::FUN_00519ff7(file, playerCount);
    if (result == keseOK) {
        for (i = 0; i < mDoppelgangers.size(); i++) {
            if (mDoppelgangers[i]->FUN_005f3b52() && (mDoppelgangers[i]->FUN_00406a72() == NULL || mDoppelgangers[i]->FUN_00406a72() == this))
                saved.push_back(((const EETile *)this)->mDoppelgangers[i]);
        }
        result = file->Write((U32)saved.size());
        if (result == keseOK) {
            for (i = 0; i < saved.size() && result == keseOK; i++)
                result = saved[i]->Save(0, 0, file);
        }
    }
    return result;
}

void EETile::FUN_0051a04e(U32 terrainType, const U2DPoint<S32> &at, RTSMap *map)
{
    EEMap *ours = dynamic_cast<EEMap *>(map);
    GETerrainMesh &mesh = ours->GetTerrainMesh();
    U32 result = terrainType;
#ifdef PORT
    mesh.SetIsSpace(at.GetX(), at.GetY(), terrainType == kTerrainSpace);
    if (terrainType == kTerrainSpace) {
        mTerrainType = terrainType;
        return;
    }
#endif
    if (mHeight < 0.0f) {
        if (GetHeight() < -(RTSMap::DAT_009130e4 * 0.75f)) {
            result = kTerrainDeepWater;
        } else {
            S32 land = 0;
            if (mesh.GetIsValidPoint(at.GetX(), at.GetY()))
                    land = UMFloor(mesh.GetZ(at.GetX(), at.GetY()) >= 0.0f ? 1 : 0);
            if (mesh.GetIsValidPoint(at.GetX() + 1, at.GetY()))
                    land += UMFloor(mesh.GetZ(at.GetX() + 1, at.GetY()) >= 0.0f ? 1 : 0);
            if (mesh.GetIsValidPoint(at.GetX(), at.GetY() + 1))
                    land += UMFloor(mesh.GetZ(at.GetX(), at.GetY() + 1) >= 0.0f ? 1 : 0);
            if (mesh.GetIsValidPoint(at.GetX() + 1, at.GetY() + 1))
                    land += UMFloor(mesh.GetZ(at.GetX() + 1, at.GetY() + 1) >= 0.0f ? 1 : 0);
            if (land < 3)
                result = kTerrainShallowWater;
        }
    }
    mTerrainType = result;
}

bool EETile::FUN_005170af(U32 itemsPerChunk, U32 maximumChunks)
{
    return DAT_00913038.SetSize(itemsPerChunk, maximumChunks, 1);
}
