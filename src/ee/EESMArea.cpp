// "Scenario Manager\EESMArea.cpp" by the order of .text; the name is the class's.
#define U2DPOINT_INLINE     // its constructor is inline here
#include "EESMArea.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETown.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

const U32 kTilesAge = 3000;             // for how many ticks the tiles found are kept (our name)

EESMArea::EESMArea()
{
    mName = "";
    mIsRectangle = false;
    mIsPoint = false;
    mUnknown5c = 0;
    mID = 0;
    mUnknown54.Y() = mUnknown54.X() = kNoTile;
    mUnknown60 = 0;
}

EESMArea::~EESMArea()
{
}

bool EESMArea::FUN_005a9e1d(EEUnit *unit)
{
    bool result = false;
    U2DPoint<S32> tile(unit->GetTileX(), unit->GetTileY());

    if (unit != NULL) {
        if (FUN_005aa1aa()) {
            if (unit->GetTileX() == kNoTile)
                result = true;
        } else if (FUN_005aa1bf()) {
            EEComplexUnit *complexUnit = unit->mComplexUnit;
            if (complexUnit != NULL)
                result = complexUnit->mUnknowndc.GetX() == tile.GetX() && complexUnit->mUnknowndc.GetY() == tile.GetY();
            else
                result = true;
        } else {
            result = FUN_005a9ea0(tile);
        }
    }
    return result;
}

bool EESMArea::FUN_005a9ea0(const U2DPoint<S32> &tile)
{
    std::vector<EETown *> towns;
    GE2DPoint point;
    bool result = false;
    EETown *town;

    switch (mUnknown5c) {
    case 0:
        point.SetX((float)tile.GetX());
        point.SetY((float)tile.GetY());
        result = mRectangle.Contains(point);
        break;
    case 1:
        if (tile.GetX() >= 0 && tile.GetY() >= 0) {
            U16 continent = DAT_00917bc8.FUN_00412f4c(mPoint.GetX(), mPoint.GetY());
            if (DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY()) == continent)
                result = true;
        }
        break;
    case 2: {
        S32 i;
        for (i = EEWorld::DAT_00918300.mPlayerCount - 1; i > 0; i--) {
            EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
            for (S32 j = player->FUN_0040dcce() - 1; j >= 0; j--) {
                town = player->GetTown(j);
                if (town->mHull.FUN_0040dda4(mPoint))
                    towns.push_back(town);
            }
        }
        for (i = towns.size() - 1; i >= 0 && !result; i--) {
            town = towns.begin()[i];
            result = town->mHull.FUN_0040dda4(tile);
        }
        break;
    }
    }
    SPEND(1, towns.size());
    return result;
}

void EESMArea::FUN_005a9ffe(const EESMArea *other)
{
    mName = other->mName;
    mUnknown18 = other->mUnknown18;
    mRectangle = other->mRectangle;
    mIsRectangle = other->mIsRectangle;
    mPoint = other->mPoint;
    mIsPoint = other->mIsPoint;
    mUnknown5c = other->mUnknown5c;
    mID = other->mID;
}

void EESMArea::FUN_005aa061(U2DPoint<S32> &middle)
{
    U2DPoint<S32> tile;
    GE2DPoint point;
    bool isFound = false;

    if (mUnknown54.GetX() != kNoTile) {
        middle = mUnknown54;
    } else {
        if (mUnknown5c == 0) {
            mRectangle.GetCenter(point);
            mUnknown54.SetXY((S32)point.GetX(), (S32)point.GetY());
        } else if (mUnknown5c == 1) {
            U16 continent = DAT_00917bc8.FUN_00412f4c(mPoint.GetX(), mPoint.GetY());
            DAT_00917bc8.FUN_00425be4(continent, tile);
            mUnknown54 = tile;
        } else {
            for (S32 i = EEWorld::DAT_00918300.mPlayerCount - 1; i > 0 && !isFound; i--) {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
                for (S32 j = player->FUN_0040dcce() - 1; j >= 0 && !isFound; j--) {
                    EETown *town = player->GetTown(j);
                    if (town->mHull.FUN_0040dda4(mPoint)) {
                        mUnknown54 = town->mHull.GetCenter();
                        isFound = true;
                    }
                }
            }
            if (!isFound)
                mUnknown54 = mPoint;
        }
        middle = mUnknown54;
    }
}

bool EESMArea::FUN_005aa1aa() const
{
    if (mPoint.GetX() == kNoTile || mPoint.GetY() == kNoTile)
        return true;
    return false;
}

bool EESMArea::FUN_005aa1bf() const
{
    if ((float)mPoint.GetX() < 0.0f || (float)mPoint.GetY() < 0.0f)
        return true;
    return false;
}

void EESMArea::FUN_005aa1e1(std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<EETown *> towns;
    EETown *town;

    if (!(mUnknown44.size() > 0) || gPhysicsThread->mUnknown80 - mUnknown60 >= kTilesAge) {
        mUnknown60 = gPhysicsThread->mUnknown80;
        switch (mUnknown5c) {
        case 0: {
            for (S32 x = (S32)mRectangle.GetLeft(); (float)x <= mRectangle.GetRight(); x++) {
                for (S32 y = (S32)mRectangle.GetTop(); (float)y <= mRectangle.GetBottom(); y++) {
                    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y) != NULL)
                        mUnknown44.push_back(U2DPoint<S32>(x, y));
                }
            }
            break;
        }
        case 1:
            DAT_00917bc8.FUN_00425c0e(DAT_00917bc8.FUN_00412f4c(mPoint.GetX(), mPoint.GetY()), mUnknown44);
            break;
        case 2: {
            S32 i;
            for (i = EEWorld::DAT_00918300.mPlayerCount - 1; i > 0; i--) {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(i);
                for (S32 j = player->FUN_0040dcce(); --j >= 0;) {
                    town = player->GetTown(j);
                    if (town->mHull.FUN_0040dda4(mPoint))
                        towns.push_back(town);
                }
            }
            for (i = towns.size() - 1; i >= 0; i--) {
                town = towns[i];
                town->FUN_004115eb(mUnknown44);
            }
            if (mUnknown44.size() == 0)
                mUnknown44.push_back(mPoint);
            break;
        }
        }
        tiles = mUnknown44;
    } else {
        tiles = mUnknown44;
        mUnknown60 = gPhysicsThread->mUnknown80;
    }
}

S32 EESMArea::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    float x, y, right, bottom;

    result = mName.Load(*file);
    if (result == keseOK)
        result = mUnknown18.Load(*file);
    if (result == keseOK) {
        x = (float)mPoint.GetX();
        result = file->Read(x);
    }
    if (result == keseOK) {
        y = (float)mPoint.GetY();
        result = file->Read(y);
    }
    if (result == keseOK) {
        mPoint.SetXY((S32)x, (S32)y);
        result = file->Read(x);
    }
    if (result == keseOK)
        result = file->Read(y);
    if (result == keseOK)
        result = file->Read(right);
    if (result == keseOK)
        result = file->Read(bottom);
    if (result == keseOK) {
        mRectangle.SetLeft(x);
        mRectangle.SetTop(y);
        mRectangle.SetRight(right);
        mRectangle.SetBottom(bottom);
        result = file->Read(mIsRectangle);
    }
    if (result == keseOK)
        result = file->Read(mIsPoint);
    if (result == keseOK)
        result = file->Read(mUnknown5c);
    if (result == keseOK)
        result = file->Read(mUnknown60);
    if (result == keseOK)
        result = file->Read(mID);
    return result;
}

S32 EESMArea::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    float x, y, right, bottom;

    result = mName.Save(*file);
    if (result == keseOK)
        result = mUnknown18.Save(*file);
    if (result == keseOK) {
        x = (float)mPoint.GetX();
        result = file->Write(x);
    }
    if (result == keseOK) {
        y = (float)mPoint.GetY();
        result = file->Write(y);
    }
    if (result == keseOK) {
        x = mRectangle.GetLeft();
        result = file->Write(x);
    }
    if (result == keseOK) {
        y = mRectangle.GetTop();
        result = file->Write(y);
    }
    if (result == keseOK) {
        right = mRectangle.GetRight();
        result = file->Write(right);
    }
    if (result == keseOK) {
        bottom = mRectangle.GetBottom();
        result = file->Write(bottom);
    }
    if (result == keseOK)
        result = file->Write(mIsRectangle);
    if (result == keseOK)
        result = file->Write(mIsPoint);
    if (result == keseOK)
        result = file->Write(mUnknown5c);
    if (result == keseOK)
        result = file->Write(mUnknown60);
    if (result == keseOK)
        result = file->Write(mID);
    return result;
}
