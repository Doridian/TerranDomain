#include "Class_0048737e.h"

#include "../lle/FSFile.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UFloat.h"
#include "EEAEManager.h"
#include "EEAreaEffect.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#include <algorithm>

const S32 kLeastRadius = 5;             // of tiles, around the middle of an area, that are looked at

// (our name) as EEComputerPlayer's sorters: the tiles nearest to one first
struct TileSorter {
    TileSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
    {
        return mFrom.DistanceToSquared(a) < mFrom.DistanceToSquared(b);
    }

    U2DPoint<S32> mFrom;
};

Class_0048737e::Class_0048737e(EEComputerPlayer *player, EEUnit *resource)
    : mDropOff(NULL)
{
    mPlayer = player;
    if (resource != NULL)
        FUN_004873f0(resource);
}

Class_0048737e::~Class_0048737e()
{
    for (U32 i = 0; i < mResources.size(); i++)
        mResources[i]->FUN_004fcad3();
    mResources.clear();
}

void Class_0048737e::FUN_004873f0(EEUnit *resource)
{
    resource->Reference();
    mResources.push_back(resource);
}

bool Class_0048737e::FUN_00487407(EEUnit *resource)
{
    bool result = false;

    if (mResources.size() > 0)
    {
        std::vector<EEUnit *>::iterator found = std::find(mResources.begin(), mResources.end(), resource);
        result = found != mResources.end();
    }
    return result;
}

void Class_0048737e::FUN_0048746d(EEUnit *building)
{
    S32 most = mPlayer->mDropOffDistance * mPlayer->mDropOffDistance;

    // granaries are not for it
    if (mDropOff == NULL && building->mPlayer == mPlayer && building->mClass->FUN_00404aee()
        && building->mClass->mIndex != 52)
        for (U32 i = 0, count = mResources.size(); i < count; i++)
            if (((EEComplexUnit *)building)->FUN_00489d06(mResources[i]) < most) {
                mDropOff = (EEComplexUnit *)building;
                building->Reference();
                break;
            }
}

S32 Class_0048737e::FUN_00488279(U32 unitClass)
{
    S32 least = 0;
    EEUnitClassUpgrade *upgrade = mPlayer->GetUpgrade(unitClass);

    for (U32 i = 0; i < 4; i++) {
        U32 effect = upgrade->GetField_2f0(i);

        if (effect > 0) {
            float radius = DAT_00917548.GetAreaEffect(effect)->GetReach();

            if (least == 0 || radius < least)
                least = URound(radius);
        }
    }
    return least;
}

void Class_0048737e::FUN_0048844c(U2DPoint<S32> &tile)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> at;
    U2DPoint<S32> center;
    U2DRectangle<S32> bounds;
    bool isFound = false;

    mResources.size(), mResources.size(), mResources.size(), mResources.size(), mResources.size(), mResources.size(), mResources.size(), mResources.size();

    if (mResources.size() > 1) {
        at.SetXY(mResources[0]->GetTileX(), mResources[0]->GetTileY());
        bounds.SetBottomRight(at);
        bounds.SetTopLeft(at);
        for (U32 i = 1, count = mResources.size(); i < count; i++) {
            at.SetXY(mResources[i]->GetTileX(), mResources[i]->GetTileY());
            bounds.Extend(at);
        }
        bounds.FUN_0045f734(center);

        S32 radius = (bounds.GetRight() - bounds.GetLeft()) / 2;

        if (radius < kLeastRadius)
            radius = kLeastRadius;
        FUN_006355cc(center.GetX(), center.GetY(), radius, true, tiles);
        std::sort(tiles.begin(), tiles.end(), TileSorter(center));
    } else if (mResources.size() > 0)
        FUN_00630de5(true, mResources[0]->GetTileX(), mResources[0]->GetTileY(), mResources[0]->GetClass()->GetField_194(), tiles, false);
    else if (mDropOff != NULL)
        FUN_00630de5(true, mDropOff->mTileX, mDropOff->mTileY, mDropOff->mClass->mField_194, tiles, false);
    for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound; ++place) {
        RTSTile *there = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(*place);

        if (there != NULL && there->mFirstUnit == NULL) {
            tile = *place;
            isFound = true;
        } else
            isFound = false;
    }
    if (!isFound && tiles.size() > 0)
        tile = *tiles.begin();
}

EEUnit *Class_0048737e::FUN_004886f2(U32 resource)
{
    EEUnit *result = NULL;

    for (U32 i = 0, count = mResources.size(); i < count && result == NULL; i++) {
        EEUnit *unit = mResources[i];

        if (unit->mResource == resource && unit->mResourceAmount > 0)
            result = unit;
    }
    return result;
}

bool Class_0048737e::FUN_0048872f(S32 x, S32 y, U32 unitClass, S32 effect)
{
    U32 player = mPlayer->mPlayerNumber;
    bool result = false;

    if (effect != 0) {
        EEUnitClass *building = EEUnitClass::DAT_009418a0[unitClass];

        if (building != NULL)
            for (S32 atX = x; atX < x + building->mField_194 && !result; atX++)
                for (S32 atY = y; atY < y + building->mField_194 && !result; atY++)
                    result = DAT_00917548.FUN_00663ca0(effect, atX, atY, player);
    }
    return result;
}

S32 Class_0048737e::FUN_004887b3(U32 major, U32 minor, FSFile &file)
{
    U32 count;
    U32 id;
    S32 result = file.Read(count);

    if (result == keseOK) {
        mResources.clear();
        for (U32 i = 0; i < count; i++) {
            result = file.Read(id);
            if (result == keseOK)
                mResources.push_back((EEUnit *)id);
        }
        if (result == keseOK) {
            result = file.Read(id);
            if (result == keseOK) {
                mDropOff = (EEComplexUnit *)id;
                if (minor >= 141)
                    result = file.Read(mIsOwn);
            }
        }
    }
    return result;
}

S32 Class_0048737e::FUN_0048884a(U32 major, U32 minor)
{
    std::vector<U32> ids;
    S32 result = keseOK;
    U32 i;

    for (i = 0; i < mResources.size(); i++)
        ids.push_back((U32 &)mResources[i]);
    mResources.clear();
    for (i = 0; i < ids.size(); i++)
        if (EEWorld::DAT_00918300.GetPlayer(0) != NULL) {
            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(ids[i]);

            if (unit != NULL && !FUN_00487407(unit))
                FUN_004873f0(unit);
        }
    if ((U32)mDropOff != kNoUnit) {
        mDropOff = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.FUN_0053b889((U32)mDropOff));
        if (mDropOff != NULL)
            mDropOff->Reference();
        else
            result = 3;
    } else
        mDropOff = NULL;
    return result;
}

bool Class_0048737e::FUN_00488949(EEUnit *resource)
{
    U2DPoint<S32> middle;
    S32 distance = mPlayer->mDropOffDistance;

    FUN_0048844c(middle);

    U2DPoint<S32> at;

    at.SetXY(resource->mTileX, resource->mTileY);
    return middle.DistanceToSquared(at) < distance * distance;
}

S32 Class_0048737e::FUN_00488993(U32 major, U32 minor, FSFile &file)
{
    U32 i = 0;
    U32 count = 0;
    S32 result;

    for (; i < mResources.size(); i++)
        if (mResources[i]->mIsValid)
            count++;
    result = file.Write(count);
    if (result == keseOK) {
        for (i = 0; i < mResources.size(); i++) {
            EEUnit *unit = mResources[i];

            if (unit->mIsValid) {
                U32 id = unit->mUnitID;

                result = file.Write(id);
            }
        }
        if (result == keseOK) {
            U32 dropOff;
            U32 id;

            if (mDropOff != NULL && mDropOff->mIsValid)
                dropOff = mDropOff->mUnitID;
            else
                dropOff = kNoUnit;
            id = dropOff;
            result = file.Write(id);
            if (result == keseOK)
                result = file.Write(mIsOwn);
        }
    }
    return result;
}

void Class_0048737e::FUN_00488a50(bool isOwn, bool)
{
    U2DPoint<S32> middle;

    mIsOwn = isOwn;
    if (isOwn)
        FUN_0048844c(middle);               // nothing uses it
}

void Class_0048737e::FUN_00488a74(EEUnit *building)
{
    if (mDropOff == building) {
        mDropOff->FUN_004fcad3();
        mDropOff = NULL;
    }
}
