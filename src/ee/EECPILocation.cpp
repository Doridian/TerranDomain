#include "EECPILocation.h"

#include "../lle/FSFile.h"
#include "EEAIChokePoint.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIForest.h"
#include "EEAIHill.h"
#include "EEAIPathSubSector.h"
#include "EEAIRectangleArea.h"
#include "EETown.h"
#include "EEUnit.h"
#include "EEWorld.h"

// Dead calls that use up the inliner's budget as the original's did (docs/DECOMPILING.md).
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

static const UString DAT_008cf648("EECPILocation-Data");     // its data's name

EECPILocation::EECPILocation(const U2DPoint<S32> &tile)
{
    Clear();
    mTile = tile;
}

EECPILocation::EECPILocation()
{
    Clear();
}

EECPILocation::EECPILocation(const EECPILocation &other)
{
    mArea = other.mArea;
    mKind = other.mKind;
    mTile = other.mTile;
    mPlayer = other.mPlayer;
}

bool EECPILocation::FUN_0047c537()
{
    bool result = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTile) != NULL;

    if (!result && mArea != 0) {
        EEAIArea *area = DAT_00917bc8.FUN_004111f6(mArea);

        if (area != NULL) {
            mTile = area->FUN_004115b4();
            result = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTile) != NULL;
        }
    }
    return result;
}

bool EECPILocation::FUN_0047c59b(const EECPILocation &other) const
{
    S32 distance = mTile.GetX() - other.mTile.GetX();

    if (distance < 0)
        distance = -distance;
    if (distance <= 1) {
        distance = mTile.GetY() - other.mTile.GetY();
        if (distance < 0)
            distance = -distance;
        if (distance <= 1)
            return true;
    }
    return false;
}

bool EECPILocation::FUN_0047c5c6(const EECPILocation &other) const
{
    EEAIPathSubSector *here = FUN_0044f641();
    EEAIPathSubSector *there = other.FUN_0044f641();

    if (here != NULL && there != NULL && (here == there || here->FUN_0041e7c3(there)))
        return true;
    return false;
}

S32 EECPILocation::FUN_0047c5f9(U32 major, U32 minor, FSFile &file)
{
    S32 result = mTile.Load(file);

    if (result == keseOK)
        result = file.Read(mArea);
    if (result == keseOK)
        result = file.Read(mKind);
    if (result == keseOK)
        result = file.Read(mPlayer);
    return result;
}

void EECPILocation::FUN_0047c63c()
{
    EEAIArea *area = mArea != 0 ? DAT_00917bc8.FUN_004111f6(mArea) : NULL;

    if (area != NULL)
        mTile = area->FUN_004115b4();
}

S32 EECPILocation::FUN_0047c676(U32 major, U32 minor)
{
    FUN_0047c6cc();
    return keseOK;
}

S32 EECPILocation::FUN_0047c680(U32 major, U32 minor, FSFile &file)
{
    S32 result = mTile.Save(file);

    if (result == keseOK)
        result = file.Write(mArea);
    if (result == keseOK)
        result = file.Write(mKind);
    if (result == keseOK)
        result = file.Write(mPlayer);
    return result;
}

void EECPILocation::FUN_0047c6cc()
{
    EEAIArea *area;
    EEPlayer *player;
    S32 i;
    const U2DPoint<S32> &tile = mTile;

    if ((U32)mTile.GetX() < DAT_00917bc8.mWidth && (U32)tile.GetY() < DAT_00917bc8.mHeight) {
        switch (mKind) {
        case kLocationNone:
        case kAreaContinent:
            area = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
            if (area != NULL) {
                mKind = kAreaContinent;
                mArea = area->mID;
                return;
            }
            break;
        case kAreaChokePoint:
            area = DAT_00917bc8.FUN_004257c2(tile);
            if (area != NULL) {
                mArea = area->mID;
                return;
            }
            break;
        case kAreaForest:
            area = DAT_00917bc8.FUN_00425cc3(tile);
            if (area != NULL) {
                mArea = area->mID;
                return;
            }
            break;
        case kAreaHill:
            area = DAT_00917bc8.FUN_00425d38(tile);
            if (area != NULL) {
                mArea = area->mID;
                return;
            }
            break;
        case kLocationRectangle:
            area = DAT_00917bc8.FUN_00426254(tile);
            if (area != NULL) {
                mArea = area->mID;
                return;
            }
            break;
        case kAreaTown:
            mKind = kLocationNone;
            mArea = 0;
            player = EEWorld::DAT_00918300.GetPlayer(mPlayer);
            if (player != NULL) {
                SPEND4(player->mTowns), SPEND4(player->mTowns), SPEND4(player->mTowns), SPEND4(player->mTowns);
                SPEND4(player->mTowns), SPEND4(player->mTowns);
                for (i = player->mTowns.size() - 1; i >= 0; i--)
                    if (player->GetTown(i)->mHull.FUN_0040dda4(tile)) {
                        mKind = kAreaTown;
                        mArea = player->GetTown(i)->mID;
                        return;
                    }
            }
            return;
        case kAreaPath:
            area = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
            if (area != NULL) {
                mKind = kAreaPath;
                mArea = area->mID;
                return;
            }
            break;
        case kLocationUnit:
            return;
        }
    }
    mKind = kLocationNone;
}

void EECPILocation::FUN_0047c859(EEUnit *unit)
{
    Clear();
    if (unit != NULL)
        mTile.SetXY(unit->GetTileX(), unit->GetTileY());
}

void EECPILocation::FUN_0047c879()
{
    mTile.SetXY(0, 0);
    if (mArea != 0) {
        EEAIArea *area = DAT_00917bc8.FUN_004111f6(mArea);

        if (area != NULL)
            mTile = area->FUN_004115b4();
    }
}

EECPILocation &EECPILocation::operator=(const EECPILocation &other)
{
    mArea = other.mArea;
    mKind = other.mKind;
    mTile = other.mTile;
    mPlayer = other.mPlayer;
    return *this;
}

bool EECPILocation::FUN_0044e547() const
{
    return EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTile) != NULL;
}
