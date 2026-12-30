#include "EEPPatrolGroup.h"

#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "EEComplexUnit.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"

#include <algorithm>

U32 EEPPatrolGroup::DAT_00919c00;

EEPPatrolGroup::EEPPatrolGroup()
{
    mIsLoop = false;
    mID = DAT_00919c00++;
    mUnknown1d = false;
}

EEPPatrolGroup::~EEPPatrolGroup()
{
    for (U32 i = 0; i < mPoints.size(); i++) {
        EEComplexUnit *point = mPoints[i];
        point->FUN_005f0599(NULL);
        point->GetPlayer()->FUN_0055fd76(point, false);
    }
    mPoints.clear();
}

void EEPPatrolGroup::FUN_00552616(const GE2DPoint &point, U32 player)
{
    GE3DPoint location;
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile((S32)point.GetX(), (S32)point.GetY());

    if (mPoints.size() > 0 && tile->FUN_0051a037(mPoints.front())) {
        mIsLoop = true;
    } else {
        location.SetX(point.GetX());
        location.SetY(point.GetY());
        location.SetZ(tile->GetHeight());
        FUN_005526b7(location, player);
    }
}

void EEPPatrolGroup::FUN_005526b7(const GE3DPoint &point, U32 player)
{
    EEComplexUnit *last = NULL;

    if (mPoints.size() > 0)
        last = mPoints.back();
    FUN_00552947(point, player, last);
}

EEComplexUnit *EEPPatrolGroup::FUN_005526e3(S32 x, S32 y)
{
    EEComplexUnit *nearest = NULL;

    if (mPoints.size() > 0) {
        nearest = mPoints.front();
        for (std::vector<EEComplexUnit *>::iterator it = mPoints.begin() + 1; it != mPoints.end(); ++it) {
            EEComplexUnit *point = *it;
            if ((float)point->FUN_004446ae(x, y) < nearest->FUN_004446ae(x, y))
                nearest = point;
        }
    }
    return nearest;
}

EEComplexUnit *EEPPatrolGroup::FUN_0055274c(EEComplexUnit *point)
{
    EEComplexUnit *next = NULL;

    if (point == NULL) {
        if (mPoints.size() > 0)
            next = mPoints.front();
    } else if (mPoints.size() > 0) {
        U32 index = FUN_005527ca(point);
        U32 count = mPoints.size();
        if (++index < count)
            next = mPoints[index];
        else if (mIsLoop || mPoints.size() == 1)
            next = mPoints.front();
    }
    return next;
}

U32 EEPPatrolGroup::FUN_005527ca(EEComplexUnit *point)
{
    EEComplexUnit *nearest;
    std::vector<EEComplexUnit *>::iterator it = std::find(mPoints.begin(), mPoints.end(), point);

    if (it == mPoints.end()) {
        nearest = FUN_005526e3(point->GetTileX(), point->GetTileY());
        if (nearest != NULL)
            it = std::find(mPoints.begin(), mPoints.end(), nearest);
    }
    return it - mPoints.begin();
}

EEComplexUnit *EEPPatrolGroup::FUN_00552879(EEComplexUnit *point)
{
    EEComplexUnit *previous = NULL;

    if (point == NULL) {
        if (mPoints.size() > 0)
            previous = mPoints.front();
    } else if (mPoints.size() > 0) {
        U32 index = FUN_005527ca(point);
        if (index > 0)
            previous = mPoints[index - 1];
        else if (mIsLoop)
            previous = mPoints.back();
    }
    return previous;
}

void EEPPatrolGroup::FUN_005528d3(const GE2DPoint &point, U32 player, EEComplexUnit *after)
{
    GE3DPoint location;
    location.SetX(point.GetX());
    location.SetY(point.GetY());
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile((S32)location.GetX(), (S32)location.GetY());

    location.SetZ(tile->GetHeight());
    FUN_00552947(location, player, after);
}

void EEPPatrolGroup::FUN_00552947(const GE3DPoint &point, U32 player, EEComplexUnit *after)
{
    EEComplexUnit *flag = EEUnitClass::DAT_009418a0[223]->FUN_0061ed60((S32)point.GetX(), (S32)point.GetY(), player, false, NULL)->GetComplexUnit();

    std::vector<EEComplexUnit *>::iterator it;

    flag->FUN_005f0599(this);
    if (after != NULL)
        it = mPoints.begin() + FUN_005527ca(after) + 1;
    else
        it = mPoints.end();
    mPoints.insert(it, flag);
}

S32 EEPPatrolGroup::FUN_005529cd(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    U32 id = kNoUnit;
    S32 result = file.Read(mID);

    if (result == 0)
        result = file.Read(count);
    if (result == 0) {
        mPoints.clear();
        for (U32 i = 0; i < count && result == 0; i++) {
            result = file.Read(id);
            if (result == 0)
                mPoints.push_back((EEComplexUnit *)id);
        }
        if (result == 0)
            result = file.Read(mIsLoop);
    }
    return result;
}

void EEPPatrolGroup::FUN_00552a61(EEComplexUnit *unit)
{
    EEPlayer *player = unit->GetPlayer();

    std::vector<EEComplexUnit *>::iterator it = std::find(mPoints.begin(), mPoints.end(), unit);
    mPoints.erase(it);
    if (mPoints.empty())
        player->FUN_00559850(this);
}

S32 EEPPatrolGroup::FUN_00552ae1(U32 major, U32 minor)
{
    std::vector<U32> ids;
    S32 result = 0;
    U32 i;

    for (i = 0; i < mPoints.size(); i++) {
        U32 id = (U32)mPoints[i];
        ids.push_back(id);
    }
    mPoints.clear();
    for (i = 0; i < ids.size() && result == 0; i++) {
        U32 id = ids[i];
        EEComplexUnit *point = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(id));
        if (point != NULL) {
            if (point->GetPatrolGroup() != NULL && point->GetPatrolGroup() != this)
                point->FUN_005f0599(this);
            mPoints.push_back(point);
        } else {
            result = 3;
        }
    }
    return result;
}

void EEPPatrolGroup::FUN_00552bcb()
{
    DAT_00919c00 = 0;
}

S32 EEPPatrolGroup::FUN_00552bd3(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    S32 result = file.Write(mID);

    if (result == 0) {
        count = mPoints.size();
        result = file.Write(count);
        if (result == 0) {
            for (U32 i = 0; i < count && result == 0; i++) {
                U32 id = mPoints[i]->GetUnitID();
                result = file.Write(id);
            }
            if (result == 0)
                result = file.Write(mIsLoop);
        }
    }
    return result;
}

void EEPPatrolGroup::FUN_00552c5f(EEPlayer *player, bool isAdding)
{
    bool isAdded = true;

    for (U32 i = 0; i < mPoints.size() && isAdded; i++)
        isAdded = player->FUN_00554e85(mPoints[i], isAdding);
}

// Whether a flag is on a tile
class IsFlagAt {
public:
    IsFlagAt(U2DPoint<S32> tile) : mTile(tile) {}
    bool operator()(EEComplexUnit *flag) const;

private:
    U2DPoint<S32> mTile;
};

void EEPPatrolGroup::FUN_00552c98(std::vector<U2DPoint<S32> > tiles, U32 player)
{
    std::vector<EEComplexUnit *> points;
    U2DPoint<S32> at;
    U2DPoint<S32> tile;
    std::vector<EEComplexUnit *>::iterator it = mPoints.begin();
    std::vector<U2DPoint<S32> >::iterator tileIt;

    while (it != mPoints.end()) {
        EEComplexUnit *point = *it;
        at.SetXY(point->mTileX, point->mTileY);
        std::vector<U2DPoint<S32> >::iterator found = std::find(tiles.begin(), tiles.end(), at);
        if (found == tiles.end()) {
            point->FUN_005f0599(NULL);
            point->FUN_00616c31(true, false, false);
            point->GetPlayer()->FUN_0055fd76(point, false);
            it = mPoints.erase(it);
        } else {
            ++it;
        }
    }
    for (tileIt = tiles.begin(); tileIt != tiles.end(); ++tileIt) {
        tile = *tileIt;
        it = std::find_if(mPoints.begin(), mPoints.end(), IsFlagAt(tile));
        if (it == mPoints.end())
{
                GE2DPoint point;
                point.SetX((KEPT)tile.GetX());
                point.SetY((KEPT)tile.GetY());
                FUN_00552616(point, player);
            }
    }
    for (tileIt = tiles.begin(); tileIt != tiles.end(); ++tileIt) {
        tile = *tileIt;
        it = std::find_if(mPoints.begin(), mPoints.end(), IsFlagAt(tile));
        points.push_back(*it);
    }
    mPoints.clear();
    mPoints = points;
    mIsLoop = true;
}

bool IsFlagAt::operator()(EEComplexUnit *flag) const
{
    if (flag->GetTileX() == mTile.GetX() && flag->GetTileY() == mTile.GetY())
        return true;
    return false;
}
