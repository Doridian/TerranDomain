#include "EEGroup.h"

#include "../lle/FSFile.h"
#include "../lle/GERectangle.h"
#include "EEAIContinentManager.h"
#include "EEAIPathSubSector.h"
#include "EEAutoPathRequest.h"
#include "EEComplexUnit.h"
#include "EEFormation.h"
#include "EEGroupPathRequest.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEWorld.h"

UString EEGroup::DAT_00941478("EEGroup-NumSelectedUnitsStringID");
UString EEGroup::DAT_00941460("EEGroup-UnitIDStringID");

EEGroup::EEGroup(EEPlayer *player)
{
    mPlayer = player;
    mFormation = EEFormation::FUN_004d7cfc(kFormationShortLine);
    mUnknown38 = 0;
}

EEGroup::~EEGroup()
{
    std::map<S32, EEGroupPathRequest *>::iterator request;

    for (request = mRequests.begin(); request != mRequests.end(); ++request) {
        DAT_00917d00.FUN_004a351e(request->second->mRequest);
        delete request->second;
    }
    if (mFormation != NULL)
        mFormation->Dereference();
}

EEGroup &EEGroup::operator=(const EEGroup &other)
{
    std::vector<EEComplexUnit *>::iterator unit;

    for (unit = mUnits.begin(); unit != mUnits.end(); ++unit)
        (*unit)->FUN_004fcad3();
    mCounts = other.mCounts;
    mUnits = other.mUnits;
    mUnknown38 = other.mUnknown38;
    for (unit = mUnits.begin(); unit != mUnits.end(); ++unit)
        (*unit)->Reference();
    return *this;
}

void EEGroup::FUN_005f62fd(EEComplexUnit *unit)
{
    U32 unitClass = unit->mClass->mIndex;

    mUnits.push_back(unit);
    unit->Reference();
    mUnknown38 |= unit->mClass->mUnknown4dc;
    std::map<U32, U32>::iterator count = mCounts.find(unitClass);
    if (count != mCounts.end())
        count->second++;
    else
        mCounts.insert(std::map<U32, U32>::value_type(unitClass, 1));
}

void EEGroup::FUN_005f6377(GERectangle &rectangle)
{
    bool isFound = false;
    GE2DPoint point;

    for (U32 i = 0; i < FUN_0055d82a(); i++) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        point.SetX(unit->mModel.GetLocation().GetX());
        point.SetY(unit->mModel.GetLocation().GetY());
        if (unit->mTile != NULL && unit->mTileX != kOffTheMap) {
            if (isFound) {
                rectangle.Extend(point);
            } else {
                isFound = true;
                rectangle.SetBottomRight(point);
                rectangle.SetTopLeft(point);
            }
        }
    }
}

void EEGroup::FUN_005f6409(S32 request)
{
    std::map<S32, EEGroupPathRequest *>::iterator at = mRequests.find(request);
    if (at != mRequests.end()) {
        EEGroupPathRequest *found = at->second;
        found->FUN_005f6180();
        mRequests.erase(at);
        delete found;
    }
}

Passable_0061e60c EEGroup::FUN_005f6454() const
{
    Passable_0061e60c all;
    Passable_0061e60c one;

    all.SetAll();
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        one.Clear();
        mUnits[i]->mClass->FUN_0061e60c(mUnits[i], one);
        all.FUN_0044e4ba(one);
    }
    return all;
}

bool EEGroup::FUN_005f6507(EEComplexUnit *unit) const
{
    return std::find(mUnits.begin(), mUnits.end(), unit) != mUnits.end();
}

void EEGroup::FUN_005f652a(EEGroup *other)
{
    U32 count = other->FUN_0055d82a();

    FUN_005f6dfc();
    FUN_005f707b(other->mFormation);
    mUnits.reserve(count);
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = other->FUN_0055d81b(i);
        if (unit->mIsValid && unit->mTileX != kOffTheMap && unit->mTileY != kOffTheMap)
            FUN_005f62fd(unit);
    }
}

EEComplexUnit *EEGroup::FUN_005f658e(S32 classType) const
{
    EEComplexUnit *found = NULL;

    for (std::vector<EEComplexUnit *>::const_iterator unit = mUnits.begin(); unit != mUnits.end(); ++unit) {
        if ((*unit)->mClass->mClassType == classType) {
            found = *unit;
            break;
        }
    }
    return found;
}

EEComplexUnit *EEGroup::FUN_005f65b7(U32 flags) const
{
    EEComplexUnit *found = NULL;

    if ((mUnknown38 & flags) > 0) {
        for (std::vector<EEComplexUnit *>::const_iterator unit = mUnits.begin(); unit != mUnits.end(); ++unit) {
            if (((*unit)->mClass->mUnknown4dc & flags) > 0) {
                found = *unit;
                break;
            }
        }
    } else {
        found = NULL;
    }
    return found;
}

S32 EEGroup::FUN_005f65eb(S32 classType) const
{
    S32 count = 0;

    for (std::vector<EEComplexUnit *>::const_iterator unit = mUnits.begin(); unit != mUnits.end(); ++unit) {
        if ((*unit)->mClass->mClassType == classType)
            count++;
    }
    return count;
}

bool EEGroup::FUN_005f6615(EEComplexUnit *unit)
{
    return FUN_005f6627(unit) != NULL;
}

EEGroupPathRequest *EEGroup::FUN_005f6627(EEComplexUnit *unit)
{
    EEGroupPathRequest *found = NULL;

    std::map<S32, EEGroupPathRequest *>::iterator request;

    for (request = mRequests.begin(); request != mRequests.end(); ++request) {
        S32 id = unit->mUnitID;
        const EEGroupPathRequest *one = request->second;
        if (std::find(one->mUnits.begin(), one->mUnits.end(), id) != one->mUnits.end()) {
            found = request->second;
            break;
        }
    }
    return found;
}

S32 EEGroup::FUN_005f667d(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 kind;
    U32 count;

    file.Read(kind);
    if (kind != kFormationCount) {
        EEFormation *formation = EEFormation::FUN_004d7cfc((EEFormationKind)kind);
        if (formation != NULL) {
            if (mFormation != NULL)
                mFormation->Dereference();
            mFormation = formation;
        }
    }
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            U32 id;
            result = file.Read(id);
            mUnits.push_back((EEComplexUnit *)id);
        }
    }
    return result;
}

void EEGroup::FUN_005f670a(const U2DPoint<S32> &from, const U2DPoint<S32> &to, const EEGroupPart &part)
{
    std::vector<S32> units;

    if (part.mUnits.size() != 0) {
        for (S32 i = part.mUnits.size() - 1; i >= 0; i--)
            units.push_back(part.GetUnit(i)->mUnitID);
        S32 player = mPlayer->mPlayerNumber;
        EEAutoPathRequest *way = DAT_00917d00.FUN_004a15e7(player, from, to, part.mPassable, true, -1, 0, 0);
        EEGroupPathRequest *request = new EEGroupPathRequest(way, units, 0);
        way->Dereference();
        if (way != NULL && way->mIsDone) {
            FUN_005f6809(request);
            delete request;
        } else {
            mRequests.insert(std::pair<S32, EEGroupPathRequest *>(way->mID, request));
        }
    }
}

void EEGroup::FUN_005f6809(EEGroupPathRequest *request)
{
    std::vector<EEFormationSlot> slots;
    GE3DPoint location;
    std::vector<GE3DPoint> way;
    GE3DPoint before;
    std::vector<EEComplexUnit *> units;
    std::vector<std::vector<GE3DPoint> > ways;
    std::vector<GE3DPoint> none;
    U2DPoint<S32> tile;
    EEComplexUnit *unit;
    S32 i;

    for (i = request->mUnits.size() - 1; i >= 0; i--) {
        S32 id = request->mUnits[i];
        unit = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(id));
        if (unit != NULL && unit->mHitPoints > 0 && !unit->mUnknown33b && unit->mTile != NULL && FUN_005f6507(unit)) {
            units.push_back(unit);
            ways.push_back(std::vector<GE3DPoint>());
        }
    }
    if (mFormation != NULL)
        before = mFormation->mLocation;
    if (request->mRequest != NULL && request->mRequest->mWay.size() > 1 && units.size() != 0) {
        for (S32 step = 1; step < (S32)request->mRequest->mWay.size() - 1; step++) {
            const U2DPoint<S32> &at = request->mRequest->mWay[step];
            U2DPoint<S32> center = DAT_00917bc8.FUN_0042c52f(at.GetX(), at.GetY())->mCenter;
            way.push_back(GE3DPoint(center.GetX() + 0.5f, center.GetY() + 0.5f, 0.0f));
        }
        for (S32 point = 0; point < (S32)way.size(); point++) {
            location = way[point];
            slots.clear();
            if (mFormation != NULL && point < (S32)way.size()) {
                mFormation->SetLocation(location);
                mFormation->FUN_004d7235(units, slots);
            }
            if (slots.empty())
                slots.push_back(EEFormationSlot(location, NULL, 0.0f));
            unsigned short area = DAT_00917bc8.FUN_005f84d8(
                U2DPoint<S32>(UMFloor(location.GetX()), UMFloor(location.GetY())));
            for (S32 j = ways.size() - 1; j >= 0; j--) {
                tile.SetXY(UMFloor(slots.back().mLocation.GetX()), UMFloor(slots.back().mLocation.GetY()));
                if (DAT_00917bc8.IsOnMap(tile.GetX(), tile.GetY())) {
                    if (DAT_00917bc8.FUN_005f84d8(tile) == area)
                        ways[j].push_back(slots.back().mLocation);
                    else
                        ways[j].push_back(location);
                } else {
                    ways[j].push_back(location);
                }
                if (slots.size() > 1)
                    slots.pop_back();
            }
        }
        for (i = units.size() - 1; i >= 0; i--)
            units[i]->FUN_005edf6b(ways[i]);
    } else {
        for (i = units.size() - 1; i >= 0; i--)
            units[i]->FUN_005edf6b(none);
    }
    if (mFormation != NULL)
        mFormation->SetLocation(before);
}

void EEGroup::FUN_005f6dca()
{
    U32 count;

    mUnknown38 = 0;
    count = FUN_0055d82a();
    for (U32 i = 0; i < count; i++)
        mUnknown38 |= FUN_0055d81b(i)->mClass->mUnknown4dc;
}

void EEGroup::FUN_005f6dfc()
{
    while (mUnits.size() > 0) {
        mUnits.front()->FUN_004fcad3();
        mUnits.erase(mUnits.begin());
    }
    mUnknown38 = 0;
    mCounts.clear();
}

void EEGroup::FUN_005f6e52(S32 request)
{
    std::map<S32, EEGroupPathRequest *>::iterator at = mRequests.find(request);
    if (at != mRequests.end()) {
        at->second->FUN_005f6180();
        EEGroupPathRequest *found = at->second;
        mRequests.erase(at);
        delete found;
    }
}

void EEGroup::FUN_005f6e9e(EEComplexUnit *unit)
{
    for (std::vector<EEComplexUnit *>::iterator at = mUnits.begin(); at != mUnits.end(); ++at) {
        if (*at == unit) {
            FUN_005f6ec9(at - mUnits.begin());
            break;
        }
    }
}

void EEGroup::FUN_005f6ec9(S32 index)
{
    S32 unitClass = EEGroup::FUN_0055d81b(index)->mClass->mIndex;
    std::map<U32, U32>::iterator count;
    count = mCounts.find(unitClass);

    mUnits[index]->FUN_004fcad3();
    mUnits.erase(mUnits.begin() + index);
    count->second--;
    if (count->second == 0) {
        mCounts.erase(count);
        FUN_005f6dca();
    }
}

S32 EEGroup::FUN_005f6f62(U32 major, U32 minor)
{
    std::vector<U32> ids;

    for (std::vector<EEComplexUnit *>::iterator id = mUnits.begin(); id != mUnits.end(); ++id)
        ids.push_back((U32)*id);
    mUnits.clear();
    for (U32 i = 0; i < ids.size(); i++) {
        EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(ids[i]);
        if (unit != NULL && unit->GetComplexUnit() != NULL)
            FUN_005f62fd(unit->GetComplexUnit());
    }
    return keseOK;
}

S32 EEGroup::FUN_005f6fea(U32 major, U32 minor, FSFile &file) const
{
    S32 result;
    U32 kind = kFormationCount;
    U32 count = mUnits.size();

    if (mFormation != NULL)
        kind = mFormation->mKind;
    result = file.Write(kind);
    if (result == keseOK) {
        result = file.Write(count);
        if (result == keseOK) {
            for (U32 i = 0; i < count && result == keseOK; i++) {
                U32 id = mUnits[i]->mUnitID;
                result = file.Write(id);
            }
        }
    }
    return result;
}

void EEGroup::FUN_005f707b(EEFormation *formation)
{
    if (formation != mFormation) {
        if (mFormation != NULL)
            mFormation->Dereference();
        mFormation = formation;
        if (mFormation != NULL)
            mFormation->Reference();
    }
}

void EEGroup::FUN_005f70a3(std::vector<EEComplexUnit *> &units, std::vector<EEGroupPart *> &parts, S32 distance,
                           bool isNear)
{
    typedef std::map<unsigned short, std::vector<EEComplexUnit *> > AreaMap;

    AreaMap fliers;
    AreaMap submarines;
    AreaMap::iterator at;
    Passable_0061e60c passable;
    U2DPoint<S32> center;
    EEGroupPart *part = NULL;
    S32 i;
    EEComplexUnit *unit;
    unsigned short area;
    bool isNew;
    S32 j;

    if (isNear)
        distance *= distance;
    for (i = units.size() - 1; i >= 0; i--) {
        unit = units[i];
        area = DAT_00917bc8.FUN_0041e111(unit);
        if (unit->mClass->Slot54()) {
            at = fliers.find(area);
            if (at == fliers.end()) {
                std::pair<AreaMap::iterator, bool> added = fliers.insert(
                    std::make_pair(area, std::vector<EEComplexUnit *>()));
                if (added.first != fliers.end())
                    added.first->second.push_back(unit);
            } else {
                at->second.push_back(unit);
            }
        } else if ((unit->mClass->mTerrain & 1) != 0) {
            at = submarines.find(area);
            if (at != submarines.end()) {
                at->second.push_back(unit);
            } else {
                std::pair<AreaMap::iterator, bool> added = submarines.insert(
                    std::make_pair(area, std::vector<EEComplexUnit *>()));
                if (added.first != fliers.end())
                    added.first->second.push_back(unit);
            }
        } else {
            isNew = true;
            unit->mClass->FUN_0061e60c(unit, passable);
            for (j = parts.size() - 1; j >= 0; j--) {
                if (parts[j]->mPassable.IsSame(passable)) {
                    if (isNear && distance > 0) {
                        parts[j]->mTiles.FUN_0045f734(center);
                        if (parts[j]->mTiles.FUN_0040ddc6(unit->GetTilePoint())
                            || center.DistanceToSquared(unit->GetTilePoint()) <= distance
                            || parts[j]->mTiles.FUN_005f82b4(unit->GetTilePoint())
                                       .DistanceToSquared(unit->GetTilePoint()) <= distance)
                            isNew = false;
                    } else {
                        isNew = false;
                    }
                    if (!isNew) {
                        parts[j]->mUnits.push_back(unit);
                        parts[j]->mTiles.Extend(unit->GetTilePoint());
                        break;
                    }
                }
            }
            if (isNew == true) {
                part = new EEGroupPart;
                part->mUnits.push_back(unit);
                part->mPassable = passable;
                part->mKind = EEGroupPart::kPassable;
                part->mTiles.SetTopLeft(unit->GetTilePoint());
                part->mTiles.SetBottomRight(unit->GetTilePoint());
                parts.push_back(part);
            }
        }
    }
    for (at = fliers.begin(); at != fliers.end(); ++at) {
        part = new EEGroupPart;
        part->mUnits = at->second;
        part->mKind = EEGroupPart::kFliers;
        part->mArea = at->first;
        parts.push_back(part);
    }
    for (at = submarines.begin(); at != submarines.end(); ++at) {
        part = new EEGroupPart;
        part->mUnits = at->second;
        part->mKind = EEGroupPart::kSubmarines;
        part->mArea = at->first;
        parts.push_back(part);
    }
}

void EEGroup::FUN_005f7699()
{
    std::map<S32, EEGroupPathRequest *>::iterator at;

    for (at = mRequests.begin(); at != mRequests.end();) {
        EEGroupPathRequest *request = at->second;
        if (!request->mRequest->mIsDone) {
            ++at;
        } else {
            at = mRequests.erase(at);
            FUN_005f6809(request);
            delete request;
        }
    }
}
