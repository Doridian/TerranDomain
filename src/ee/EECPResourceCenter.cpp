#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EECPResourceCenter.h"

#include "../lle/FSFile.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UFloat.h"
#include "../lle/UString.h"
#include "EEAEManager.h"
#include "EEAIContinentManager.h"
#include "EEAEMoraleFromBuildings.h"
#include "EEAreaEffect.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EETechTree.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "TileTests.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"

#include <algorithm>

// (our name) the tiles nearest to one first
struct NearestTileSorter {
    NearestTileSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const;     // ee:00487344

    U2DPoint<S32> mFrom;
};

// never used
const UString EECPResourceCenter::DAT_008cf680("EECPResourceCenter-Data");

const S32 kLeastRadius = 5;             // of tiles, around the middle of an area, that are looked at

// The kinds of area effect that these buildings have (our names)
enum { kEffectHospital = 1, kEffectTemple = 3, kEffectUniversity = 4, kEffectHouses = 5 };

const S32 kTilesTried = 3;              // of those around a resource, this one and what's behind it
const S32 kSpaceAround = 5;             // how much further than the drop-off a military building may stand

// (our name) a player's houses in a rectangle
struct IsHouse {
    IsHouse(EEComputerPlayer *player, const U2DRectangle<S32> &area) : mPlayer(player), mArea(area) {}
    bool operator()(EEUnit *unit) const;

    EEComputerPlayer *mPlayer;
    U2DRectangle<S32> mArea;
};

// (our name) and those of them that are still being built
struct IsUnfinishedHouse {
    IsUnfinishedHouse(EEComputerPlayer *player, const U2DRectangle<S32> &area) : mPlayer(player), mArea(area) {}
    bool operator()(EEComplexUnit *unit) const;

    EEComputerPlayer *mPlayer;
    U2DRectangle<S32> mArea;
};

// (our name) the units whose tile is one of some
struct IsOnTiles {
    IsOnTiles(const std::vector<U2DPoint<S32> > &tiles) : mTiles(tiles) {}
    bool operator()(EEUnit *unit);

    std::vector<U2DPoint<S32> > mTiles;
};

// (our name) the resources that no area effect of a kind reaches first
struct EffectSorter {
    EffectSorter(S32 effect, U32 player) : mEffect(effect), mPlayer(player) {}
    bool operator()(EEUnit *a, EEUnit *b) const;

    S32 mEffect;
    U32 mPlayer;
};

bool IsHouse::operator()(EEUnit *unit) const                                        // ee:00488d11
{
    return unit->mPlayer == mPlayer && unit->mClass->mIndex == kHouse && unit->mHitPoints > 0
        && mArea.FUN_0040ddc6(unit->GetTilePoint());
}

bool IsUnfinishedHouse::operator()(EEComplexUnit *unit) const                       // ee:00489051
{
    return unit->mPlayer == mPlayer && unit->mClass->mIndex == kHouse && !unit->mUnknown340 && unit->mHitPoints > 0
        && mArea.FUN_0040ddc6(unit->GetTilePoint());
}

bool IsOnTiles::operator()(EEUnit *unit)                                            // ee:00488d8c
{
    std::vector<U2DPoint<S32> >::iterator found = std::find(mTiles.begin(), mTiles.end(), unit->GetTilePoint());

    return found != mTiles.end();
}

bool EffectSorter::operator()(EEUnit *a, EEUnit *b) const                           // ee:004896af
{
    U32 first = 0;
    U32 second = 0;

    if (DAT_00917548.FUN_00663ca0(mEffect, a->GetTileX(), a->GetTileY(), mPlayer))
        first = 1;
    if (DAT_00917548.FUN_00663ca0(mEffect, b->GetTileX(), b->GetTileY(), mPlayer))
        second = 1;
    return first < second;
}

EECPResourceCenter::EECPResourceCenter(EEComputerPlayer *player, EEUnit *resource)
    : mDropOff(NULL)
{
    mPlayer = player;
#ifdef PORT
    mIsOwn = false;                         // the original leaves it as it was (docs/BUGS.md)
#endif
    if (resource != NULL)
        FUN_004873f0(resource);
}

EECPResourceCenter::~EECPResourceCenter()
{
    for (U32 i = 0; i < mResources.size(); i++)
        mResources[i]->FUN_004fcad3();
    mResources.clear();
}

void EECPResourceCenter::FUN_004873f0(EEUnit *resource)
{
    resource->Reference();
    mResources.push_back(resource);
}

bool EECPResourceCenter::FUN_00487407(EEUnit *resource)
{
    bool result = false;

    if (mResources.size() > 0) {
        std::vector<EEUnit *>::iterator found = std::find(mResources.begin(), mResources.end(), resource);

        result = found != mResources.end();
    }
    return result;
}

void EECPResourceCenter::FUN_0048746d(EEUnit *building)
{
    S32 most = mPlayer->mDropOffDistance * mPlayer->mDropOffDistance;

    // granaries don't count
    if (mDropOff == NULL && building->mPlayer == mPlayer && building->mClass->FUN_00404aee()
        && building->mClass->mIndex != kGranary)
        for (U32 i = 0, count = mResources.size(); i < count; i++)
            if (((EEComplexUnit *)building)->FUN_00489d06(mResources[i]) < most) {
                mDropOff = (EEComplexUnit *)building;
                building->Reference();
                break;
            }
}

bool EECPResourceCenter::FUN_004874f6(U32 unitClass, U2DPoint<S32> &tile)
{
    std::vector<EEComplexUnit *> houses;
    U2DRectangle<S32> area;
    U2DPoint<S32> at;
    U2DPoint<S32> other;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> buildings;
    U2DPoint<S32> center;
    bool isFound = false;
    EECPBuildManager *build = mPlayer->mCivilization->mBuild;
    S32 distance = mPlayer->mDropOffDistance;
    S32 size = EEUnitClass::DAT_009418a0[unitClass]->mField_194;
    S32 otherEffect = 0;
    S32 otherClass = 0;
    S32 radius = 0;
    U32 i;
    U32 count;

#ifdef PORT
    if ((unitClass == mPlayer->mCivilization->FUN_0046d2b1() || unitClass == kPriestTower) && mDropOff != NULL) {
#else
    if (unitClass == mPlayer->mCivilization->FUN_0046d2b1() && mDropOff != NULL) {
#endif
        // a guard tower: near gold or iron, on the side of the drop-off, away from the others
        float range = mPlayer->GetUpgrade(unitClass)->GetRange();
        KEPT apart = mPlayer->mUnknownc70 * range;

        apart *= apart;
        U16 continent = DAT_00917bc8.FUN_00425f9f(mDropOff->GetTilePoint(), 2);
        for (i = 0, count = mResources.size(); i < count && !isFound; i++) {
            EEUnit *resource = mResources[i];

            if (resource->mResource == kGold || resource->mResource == kIron)
                for (S32 d = 2; d < URound(range) && !isFound; d++) {
                    FUN_00633338(resource->mTileX, resource->mTileY, d, tiles);
                    center.SetX(mDropOff->mClass->mField_194 / 2 + mDropOff->mTileX);
                    center.SetY(mDropOff->mClass->mField_194 / 2 + mDropOff->mTileY);
                    std::sort(tiles.begin(), tiles.end(), NearestTileSorter(center));
                    for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin() + (tiles.size() > kTilesTried ? kTilesTried : 0);
                         place != tiles.end() && !isFound; ++place)
                        if (!build->FUN_00465508((*place).GetX(), (*place).GetY(), apart)) {
#ifdef PORT
                            isFound = build->FUN_004686e0(continent, unitClass, *place, size, true, true, &center);
#else
                            isFound = build->FUN_004686e0(continent, unitClass, *place, size, true, true);
#endif
                            if (isFound)
                                tile = *place;
                        }
                }
        }
    } else {
        switch (unitClass) {
        case kSettlement: {
            FUN_0048844c(center);
            U16 continent = DAT_00917bc8.FUN_00425f9f(center, 2);
            for (S32 d = 2; d < distance && !isFound; d++) {
                FUN_00633338(center.GetX(), center.GetY(), d, tiles);
                for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound; ++place) {
#ifdef PORT
                    isFound = build->FUN_004686e0(continent, kSettlement, *place, size, true, true, &center);
#else
                    isFound = build->FUN_004686e0(continent, kSettlement, *place, size, true, true);
#endif
                    if (isFound)
                        tile = *place;
                }
            }
            break;
        }
        case kHouse: {
            // around the drop-off, for its morale
            U16 continent;

            if (mResources.size() > 0)
                continent = DAT_00917bc8.FUN_00425f9f(mResources[0]->FUN_00409823(), 2);
            else
                continent = DAT_00917bc8.FUN_00425f9f(mDropOff->FUN_00409823(), 2);

#ifdef PORT
            center = mDropOff->GetTilePoint();
#endif
            EEUnitAreaEffectList &effects = mDropOff->mUnknowne4;
            S32 inner = mDropOff->mClass->mField_194;
            S32 x = mDropOff->mTileX + inner / 2;
            S32 y = mDropOff->mTileY + inner / 2;

            for (std::vector<EEAreaEffect *>::iterator item = effects.begin();
                 item != effects.end(); ++item) {
                EEAEMoraleFromBuildings *morale = dynamic_cast<EEAEMoraleFromBuildings *>(*item);

                if (morale != NULL) {
                    radius = URound(morale->FUN_0066497b());
                    break;
                }
            }
            if (FUN_004882ec() > 0.0f) {
                // there are some: in a row with one of them
                area.SetTop(y - radius);
                area.SetLeft(x - radius);
                area.SetBottom(y + radius - 1);
                area.SetRight(x + radius - 1);
                FUN_00488b73(area, houses, IsHouse(mPlayer, area), true);
                for (i = 0, count = houses.size(); i < count; i++) {
                    EEComplexUnit *house = houses[i];

                    at.SetXY(house->GetTileX() - size, house->GetTileY());
                    if (FUN_0048872f(at.GetX(), at.GetY(), kHouse, kEffectHouses))
                        tiles.push_back(at);
                    at.SetXY(house->GetTileX() + size, house->GetTileY());
                    if (FUN_0048872f(at.GetX(), at.GetY(), kHouse, kEffectHouses))
                        tiles.push_back(at);
                    at.SetXY(house->GetTileX(), house->GetTileY() - size);
                    if (FUN_0048872f(at.GetX(), at.GetY(), kHouse, kEffectHouses))
                        tiles.push_back(at);
                    at.SetXY(house->GetTileX(), house->GetTileY() + size);
                    if (FUN_0048872f(at.GetX(), at.GetY(), kHouse, kEffectHouses))
                        tiles.push_back(at);
                }
            }
            if (tiles.size() > 0) {
                std::vector<U2DPoint<S32> >::iterator first = tiles.begin();
                std::vector<U2DPoint<S32> >::iterator last = tiles.end();

                FUN_0042f21c(first, last);
            }
            for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound; ++place) {
                U2DPoint<S32> there = *place;

                isFound = build->FUN_004686e0(continent, kHouse, *place, size, false, true);
                if (isFound) {
                    // and not too near to a resource
                    for (i = 0, count = mResources.size(); i < count && isFound; i++) {
                        EEUnit *resource = mResources[i];
                        S32 itsSize = resource->mClass->mField_194;
                        float half = itsSize * 0.5f;

                        other.SetXY(URound(resource->mTileX + half), URound(resource->mTileY + half));
                        half = size * 0.5f;
                        at.SetXY(URound(there.GetX() + half), URound(there.GetY() + half));
                        isFound = at.FUN_00489d4c(other) >= itsSize + 2;
                    }
                    if (isFound)
                        tile = *place;
                }
            }
            if (!isFound)
                for (S32 d = radius - 2; d > inner && !isFound; d--) {
                    FUN_00633338(x, y, d, tiles);
                    for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound; ++place) {
#ifdef PORT
                        isFound = build->FUN_004686e0(continent, kHouse, *place, size, false, true, &center);
#else
                        isFound = build->FUN_004686e0(continent, kHouse, *place, size, false, true);
#endif
                        if (isFound) {
                            for (i = 0, count = mResources.size(); i < count && isFound; i++) {
                                EEUnit *resource = mResources[i];
                                S32 itsSize = resource->mClass->mField_194;
                                float half = itsSize * 0.5f;

                                other.SetXY(URound(resource->mTileX + half), URound(resource->mTileY + half));
                                half = size * 0.5f;
                                at.SetXY(URound((*place).GetX() + half), URound((*place).GetY() + half));
                                isFound = at.FUN_00489d4c(other) >= itsSize + 2;
                            }
                            if (isFound)
                                tile = *place;
                        }
                    }
                }
            break;
        }
        case kBarracks:
        case kArcheryRange:
        case kSiegeFactory:
        case kStable:
        case kMissileBase:
        case kTankFactory:
        case kCyberFactory:
        case kCyberLaboratory:
#ifdef PORT
        case kMissileBaseOfPower:
#endif
            // from the outside
            if (mDropOff != NULL) {
                if (mResources.empty())
                    center = build->mStart;
                else
                    FUN_0048844c(center);
                U16 continent = DAT_00917bc8.FUN_00425f9f(center, 2);
                if (center.GetX() != kOffTheMap && center.GetY() != kOffTheMap)
                    for (S32 d = distance + kSpaceAround; d > 1 && !isFound; d--) {
                        FUN_00633338(center.GetX(), center.GetY(), d, tiles);
                        for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound; ++place) {
#ifdef PORT
                            isFound = build->FUN_004686e0(continent, unitClass, *place, size, true, true, &center);
#else
                            isFound = build->FUN_004686e0(continent, unitClass, *place, size, true, true);
#endif
                            if (isFound)
                                tile = *place;
                        }
                    }
            }
            break;
        case kTemple:
        case kUniversity:
        case kHospital: {
            // next to a resource that none of its kind reaches
            FUN_0048844c(center);
            U16 continent = DAT_00917bc8.FUN_00425f9f(center, 2);

            S32 effect;

            if (unitClass == kHospital)
                effect = kEffectHospital;
            else if (unitClass == kTemple) {
                effect = kEffectTemple;
                otherEffect = kEffectUniversity;
                otherClass = kUniversity;
            } else {
                effect = kEffectUniversity;
                otherEffect = kEffectTemple;
                otherClass = kTemple;
            }
            FUN_006363cd(unitClass, mPlayer->mPlayerNumber, buildings);
            FUN_006363cd(otherClass, mPlayer->mPlayerNumber, buildings);
            {
                std::vector<EEUnit *>::iterator building = buildings.begin();

                while (building != buildings.end())
                    if ((*building)->mLink == NULL || (*building)->mComplexUnit->mUnknown340)
                        building = buildings.erase(building);
                    else
                        ++building;
            }

            S32 reach = FUN_00488279(unitClass);

            if (unitClass == kHospital)
                reach *= 3;
            FUN_006355cc(center.GetX(), center.GetY(), reach, true, tiles);

            // one at a time
            std::vector<EEUnit *>::iterator found = std::find_if(buildings.begin(), buildings.end(), IsOnTiles(tiles));

            if (found == buildings.end()) {
                std::sort(mResources.begin(), mResources.end(), EffectSorter(effect, mPlayer->GetPlayerNumber()));
                for (i = 0, count = mResources.size(); i < count && !isFound; i++) {
                    EEUnit *resource = mResources[i];
                    S32 x = resource->GetTileX();
                    S32 y = resource->GetTileY();
                    S32 itsSize = resource->GetClass()->GetField_194();
                    bool isReached = false;
                    bool isOtherReached = false;

                    for (S32 d = 0; d < reach && !isFound && !isReached && !isOtherReached; d++) {
                        FUN_00630b90(x - d - size, y - d - size, itsSize + size + d * 2, itsSize + size + d * 2, tiles);

                        std::vector<U2DPoint<S32> >::iterator last = tiles.end();
                        std::vector<U2DPoint<S32> >::iterator first = tiles.begin();

                        FUN_0042f21c(first, last);
                        for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound && !isReached && !isOtherReached;
                             ++place) {
                            isReached = FUN_0048872f((*place).GetX(), (*place).GetY(), unitClass, effect);
                            isOtherReached = FUN_0048872f((*place).GetX(), (*place).GetY(), unitClass, otherEffect);
                            isFound = !isReached && !isOtherReached
#ifdef PORT
                                && build->FUN_004686e0(continent, unitClass, *place, size, true, true, &center);
#else
                                && build->FUN_004686e0(continent, unitClass, *place, size, true, true);
#endif
                            if (isFound)
                                tile = *place;
                        }
                    }
                }
            }
            break;
        }
        }
    }
    return isFound;
}

S32 EECPResourceCenter::FUN_00488279(U32 unitClass)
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

KEPT EECPResourceCenter::FUN_004882ec()
{
    std::vector<EEComplexUnit *> houses;
    U2DRectangle<S32> area;
    float share = 1.0f;
    EEComplexUnit *dropOff = mDropOff;

    if (dropOff != NULL) {
        S32 half = dropOff->mClass->mField_194 / 2;
        S32 x = dropOff->mTileX + half;
        S32 y = dropOff->mTileY + half;

        for (std::vector<EEAreaEffect *>::iterator item = dropOff->mUnknowne4.begin();
             item != dropOff->mUnknowne4.end(); ++item) {
            EEAEMoraleFromBuildings *morale = dynamic_cast<EEAEMoraleFromBuildings *>(*item);

            if (morale != NULL) {
                morale->Slot3c();
                morale->Slot44(0);

                U32 count = morale->FUN_006640b3();
                S32 most = morale->mTemplate->mField_88;
                S32 radius = URound(morale->FUN_0066497b());

                area.SetTop(y - radius);
                area.SetLeft(x - radius);
                area.SetBottom(y + radius - 1);
                area.SetRight(x + radius - 1);
                FUN_00488b73(area, houses, IsUnfinishedHouse(mPlayer, area), true);
                if (most == 0)
                    share = 1.0f;
                else
                    share = (KEPT)(houses.size() + count) / most;
                break;
            }
        }
    }
    return share;
}

void EECPResourceCenter::FUN_0048844c(U2DPoint<S32> &tile)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> at;
    U2DPoint<S32> center;
    U2DRectangle<S32> bounds;
    bool isFound = false;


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
        std::sort(tiles.begin(), tiles.end(), NearestTileSorter(center));
    } else if (mResources.size() > 0)
        FUN_00630de5(true, mResources[0]->GetTileX(), mResources[0]->GetTileY(), mResources[0]->GetClass()->GetField_194(), tiles, false);
    else if (mDropOff != NULL)
        FUN_00630de5(true, mDropOff->mTileX, mDropOff->mTileY, mDropOff->mClass->mField_194, tiles, false);
    for (std::vector<U2DPoint<S32> >::iterator place = tiles.begin(); place != tiles.end() && !isFound; ++place) {
        RTSTile *there = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(*place);

        isFound = there != NULL && there->mFirstUnit == NULL;
        if (isFound)
            tile = *place;
    }
    if (!isFound && tiles.size() > 0)
        tile = tiles.front();
}

EEUnit *EECPResourceCenter::FUN_004886f2(U32 resource)
{
    EEUnit *result = NULL;

    for (U32 i = 0, count = mResources.size(); i < count && result == NULL; i++) {
        EEUnit *unit = mResources[i];

        if (unit->mResource == resource && unit->mResourceAmount > 0)
            result = unit;
    }
    return result;
}

bool EECPResourceCenter::FUN_0048872f(S32 x, S32 y, U32 unitClass, S32 effect)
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

S32 EECPResourceCenter::FUN_004887b3(U32 major, U32 minor, FSFile &file)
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

S32 EECPResourceCenter::FUN_0048884a(U32 major, U32 minor)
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
        mDropOff = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)mDropOff));
        if (mDropOff != NULL)
            mDropOff->Reference();
        else
            result = 3;
    } else
        mDropOff = NULL;
    return result;
}

bool EECPResourceCenter::FUN_00488949(EEUnit *resource)
{
    U2DPoint<S32> middle;
    S32 distance = mPlayer->mDropOffDistance;

    FUN_0048844c(middle);

    U2DPoint<S32> at;

    at.SetXY(resource->mTileX, resource->mTileY);
    return middle.DistanceToSquared(at) < distance * distance;
}

S32 EECPResourceCenter::FUN_00488993(U32 major, U32 minor, FSFile &file)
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

void EECPResourceCenter::FUN_00488a50(bool isOwn, bool)
{
    U2DPoint<S32> middle;

    mIsOwn = isOwn;
    if (isOwn)
        FUN_0048844c(middle);               // nothing uses it
}

void EECPResourceCenter::FUN_00488a74(EEUnit *building)
{
    if (mDropOff == building) {
        mDropOff->FUN_004fcad3();
        mDropOff = NULL;
    }
}

// Compiled without optimisation, as the others
#pragma optimize("", off)
bool NearestTileSorter::operator()(const U2DPoint<S32> &a, const U2DPoint<S32> &b) const
{
    S32 distance = a.DistanceToSquared(mFrom);
    S32 thatDistance = b.DistanceToSquared(mFrom);
    bool result = distance < thatDistance;

    return result;
}
#pragma optimize("", on)

KEPT EEComplexUnit::FUN_00489d06(EEUnit *other)
{
    KEPT y;
    KEPT x;

    if (other->mComplexUnit != NULL) {
        y = mModel.GetLocation().GetY() - other->mComplexUnit->mModel.GetLocation().GetY();
        x = mModel.GetLocation().GetX() - other->mComplexUnit->mModel.GetLocation().GetX();
    } else {
        y = mModel.GetLocation().GetY() - other->mTileY;
        x = mModel.GetLocation().GetX() - other->mTileX;
    }
    return x * x + y * y;
}

KEPT EEComplexUnit::FUN_00406d5e(EEComplexUnit *other)
{
    KEPT y = mModel.GetLocation().GetY() - other->mModel.GetLocation().GetY();
    KEPT x = mModel.GetLocation().GetX() - other->mModel.GetLocation().GetX();

    return x * x + y * y;
}
