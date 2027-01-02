#include "EEAirTrafficControl.h"

#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#ifdef PORT
#include "../common/Edition.h"
#include "UnitClassRows.h"
#endif
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/UString.h"

#include <algorithm>

typedef std::deque<EEAirTrafficRequest>::iterator Request;

// Where an iterator is compared or moved in an unusual way, or SPEND stands, it is for what the compiler
// puts inline (docs/DECOMPILING.md).

UString EEAirTrafficControl::DAT_00919b30("EEAirTrafficControl Data");

EEAirTrafficControl::EEAirTrafficControl(EEPlayer *player)
{
    mAirports.clear();
    mUnknown18 = 0;
    mUnknown1c = 0;
    mPlayer = player;
}

EEAirTrafficControl::~EEAirTrafficControl()
{
    Request at;

    for (Airport airport = mAirports.begin(); airport != mAirports.end(); ++airport) {
        for (at = airport->mTakeoffs.begin(); at != airport->mTakeoffs.end(); ++at)
            (*at).mPlane->FUN_004fcad3();
        for (at = airport->mLandings.begin(); at != airport->mLandings.end(); ++at)
            (*at).mPlane->FUN_004fcad3();
        airport->mLandings.clear();
        airport->mTakeoffs.clear();
        airport->mAirport->FUN_004fcad3();
    }
    mAirports.clear();
}

#ifdef PORT
S32 EEAirTrafficControl::CountPlaces(EEComplexUnit *airport)
{
    for (Airport i = mAirports.begin(); i != mAirports.end(); ++i)
        if (i->mAirport == airport)
            return FUN_005429be(i);
    return -1;
}
#endif

void EEAirTrafficControl::FUN_005428b2(EEComplexUnit *unit)
{
    EEAirport airport;

    airport.mAirport = unit;
    airport.mAirport->Reference();
    mAirports.push_back(airport);
    mUnknown18 += unit->GetClass()->mField_1b0;
}

S32 EEAirTrafficControl::FUN_005428fb(EEComplexUnit *airport, EEComplexUnit *plane, S32 request)
{
    Airport at = mAirports.begin();
    EEAirTrafficRequest wish = {NULL, 0};
    S32 result = 3;

    if (mUnknown1c <= mUnknown18 || request == 0) {
        for (; at != mAirports.end(); ++at) {
            if (at->mAirport == airport) {
                FUN_00542d4e(at, plane);
                bool hasPlace;
                if (request == 1) {
                    S32 weight = plane->GetClass()->mField_1ac;
                    hasPlace = FUN_005429be(at) - weight >= 0;
                } else {
                    hasPlace = true;
                }
                if (hasPlace) {
                    wish.mPlane = plane;
                    wish.mRequest = request;
                    if (request == 1)
                        at->mLandings.push_back(wish);
                    else
                        at->mTakeoffs.push_back(wish);
                    plane->SetClearanceGranted(false);
                    plane->Reference();
                    result = 0;
                } else {
                    result = 7;
                }
                break;
            }
        }
    }
    return result;
}

S32 EEAirTrafficControl::FUN_005429be(Airport &airport)
{
    Request at;
    S32 places = airport->mAirport->mUnknown2a4;
    bool isIn;

    for (at = airport->mLandings.begin(); at != airport->mLandings.end(); ++at) {
        isIn = false;
        for (U32 i = 0; i < airport->mAirport->GetPassengerCount() && !isIn; i++)
            isIn = airport->mAirport->GetPassenger(i) == (*at).mPlane;
        if (!isIn)
            places -= (*at).mPlane->GetClass()->mField_1ac;
    }
    for (at = airport->mTakeoffs.begin(); at != airport->mTakeoffs.end(); ++at) {
        isIn = false;
        for (U32 i = 0; i < airport->mAirport->GetPassengerCount() && !isIn; i++)
            isIn = airport->mAirport->GetPassenger(i) == (*at).mPlane;
        if (isIn)
            places += (*at).mPlane->GetClass()->mField_1ac;
    }
    SPEND(4, mAirports.size());
    return places;
}

bool EEAirTrafficControl::FUN_00542b1e(EEComplexUnit *plane)
{
    Request at;
    bool isFound = false;

    for (Airport airport = mAirports.begin(); airport != mAirports.end() && !isFound; ++airport) {
        for (at = airport->mTakeoffs.begin(); at != airport->mTakeoffs.end(); ++at) {
            isFound = (*at).mPlane == plane;
            if (isFound) {
                plane->SetClearanceGranted(false);
                plane->FUN_004fcad3();
                airport->mTakeoffs.erase(at);
                break;
            }
        }
    }
    return isFound;
}

bool EEAirTrafficControl::FUN_00542bc2(EEComplexUnit *unit, S32 queue)
{
    Request at;
    bool isAny = false;
    bool isIt = false;
    bool isFound = false;

    for (Airport airport = mAirports.begin(); airport != mAirports.end() && !isFound; ++airport) {
        isFound = airport->mAirport == unit;
        if (isFound) {
            at = airport->mTakeoffs.begin();
            while (at != airport->mTakeoffs.end()) {
                switch (queue) {
                case 0:
                    isIt = true;
                    break;
                case 1:
#ifdef PORT
                    isIt = (*at).mPlane->GetClass()->mFamily == 5
                        || (IsConquest() && (*at).mPlane->GetClass()->mFamily == kFamilySpaceFighter);
#else
                    isIt = (*at).mPlane->GetClass()->mFamily == 5;
#endif
                    break;
                case 2:
                    isIt = (*at).mPlane->GetClass()->mFamily == 20;
                    break;
                case 3:
                    isIt = (*at).mPlane->GetClass()->mFamily == 42;
                    break;
                }
                if (isIt && (*at).mPlane->GetState() == kStateIdle) {
                    bool &isGranted = (*at).mPlane->mClearanceGranted;
                    if (isGranted)
                        isGranted = false;
                    (*at).mPlane->FUN_004fcad3();
                    if (airport->mAirport->mUnknown294 != -1
                        && (*at).mPlane == airport->mAirport->FUN_005ec40d(airport->mAirport->mUnknown294))
                        airport->mAirport->SetUnknown294(-1);
                    SPEND(1, (*at).mPlane->GetUnitID());
                    at = airport->mTakeoffs.erase(at, at + 1);
                    isIt = false;
                    isAny = true;
                } else {
                    ++at;
                }
            }
            break;
        }
    }
    return isAny;
}

void EEAirTrafficControl::FUN_00542d4e(Airport &airport, EEComplexUnit *plane)
{
    Request at;

    at = airport->mLandings.begin();
    while (at != airport->mLandings.end()) {
        if (plane == NULL || (*at).mPlane == plane) {
            (*at).mPlane->FUN_004fcad3();
            bool &isGranted = (*at).mPlane->mClearanceGranted;
            if (isGranted)
                isGranted = false;
            at = airport->mLandings.erase(at);
            SPEND(1, (*at).mPlane->GetUnitID());
        } else {
            ++at;
        }
    }
    at = airport->mTakeoffs.begin();
    while (!(at == airport->mTakeoffs.end())) {
        if (plane == NULL || (*at).mPlane == plane) {
            (*at).mPlane->FUN_004fcad3();
            bool &isGranted = (*at).mPlane->mClearanceGranted;
            if (isGranted)
                isGranted = false;
            at = airport->mTakeoffs.erase(at, at + 1);
            SPEND(1, (*at).mPlane->GetUnitID());
        } else {
            ++at;
        }
    }
}

void EEAirTrafficControl::FUN_00542eb1(Airport &airport)
{
    Request at;

    at = airport->mLandings.begin();
    while (at != airport->mLandings.end()) {
        if ((*at).mPlane->mHitPoints <= 0) {
            (*at).mPlane->FUN_004fcad3();
            at = airport->mLandings.erase(at);
            SPEND(1, (*at).mPlane->GetUnitID());
        } else {
            ++at;
        }
    }
    at = airport->mTakeoffs.begin();
    while (at != airport->mTakeoffs.end()) {
        if ((*at).mPlane->mHitPoints <= 0) {
            (*at).mPlane->FUN_004fcad3();
            at = airport->mTakeoffs.erase(at, at + 1);
            SPEND(1, (*at).mPlane->GetUnitID());
        } else {
            ++at;
        }
    }
}

#define OOS "EEAirTrafficControl::DumpOOSInformation - "

void EEAirTrafficControl::DumpOOSInformation(FILE *file)
{
    fprintf(file, OOS "The max cargo weight is %d\n", mUnknown18);
    fprintf(file, OOS "The used cargo weight is %d\n", mUnknown1c);
    for (U32 i = 0; i < mAirports.size(); i++) {
        fprintf(file, OOS "The Airport %d ID is #%08x\n", i, mAirports[i].mAirport->GetUnitID());
        U32 j;
        for (j = 0; j < mAirports[i].mLandings.size(); j++)
            fprintf(file, OOS "The Landing Request %d has a unit ID of #%08x with a request of %d\n", j,
                mAirports[i].mLandings[j].mPlane->GetUnitID(), mAirports[i].mLandings[j].mRequest);
        for (j = 0; j < mAirports[i].mTakeoffs.size(); j++)
            fprintf(file, OOS "The Takeoff Request %d has a unit ID of #%08x with a request of %d\n", j,
                mAirports[i].mTakeoffs[j].mPlane->GetUnitID(), mAirports[i].mTakeoffs[j].mRequest);
    }
}

void EEAirTrafficControl::FUN_005431ad(EEComplexUnit *unit, std::vector<EENearAirport> &airports)
{
    Airport at = mAirports.begin();
    EENearAirport near_ = {NULL, 0.0f, 0};

    airports.clear();
    for (; at != mAirports.end(); ++at) {
        S32 places = FUN_005429be(at);
        if (places > 0 && unit != at->mAirport) {
            near_.mAirport = at->mAirport;
            near_.mDistance = unit->FUN_00545a2a(at->mAirport);
            near_.mPlaces = places;
            airports.push_back(near_);
        }
    }
    if (airports.size() > 0)
        std::sort(airports.begin(), airports.end());
    // what was written of them is gone
    for (U32 i = 0; i < airports.size(); i++)
        airports.begin()[i].mAirport, airports[i].mPlaces, airports[i].mDistance, airports.begin()[i].mAirport;
    SPEND(10, airports.size());
}

U32 EEAirTrafficControl::FUN_005432d3()
{
    U32 checksum = mUnknown18 + mUnknown1c;

    for (U32 i = 0; i < mAirports.size(); i++) {
        checksum += mAirports[i].mAirport->GetUnitID();
        U32 j;
        for (j = 0; j < mAirports[i].mLandings.size(); j++) {
            U32 id = mAirports[i].mLandings[j].mPlane->GetUnitID();
            checksum += id + mAirports[i].mLandings[j].mRequest;
        }
        for (j = 0; j < mAirports[i].mTakeoffs.size(); j++) {
            U32 id = mAirports[i].mTakeoffs[j].mPlane->GetUnitID();
            checksum += id + mAirports[i].mTakeoffs[j].mRequest;
        }
    }
    return checksum;
}

S32 EEAirTrafficControl::FUN_00543450(EEComplexUnit *airport)
{
    S32 count = 0;

    for (Airport at = mAirports.begin(); at != mAirports.end(); ++at) {
        if (at->mAirport == airport) {
            count = at->mTakeoffs.size();
            break;
        }
    }
    return count;
}

S32 EEAirTrafficControl::FUN_00543472(EEComplexUnit *plane, S32 request)
{
    Request at;
    S32 place = -1;

    for (Airport airport = mAirports.begin(); airport != mAirports.end(); ++airport) {
        if (airport->mAirport == plane->mUnknown1d4) {
            Request end;
            if (request == 0) {
                at = airport->mTakeoffs.begin();
                end = airport->mTakeoffs.end();
            } else {
                at = airport->mLandings.begin();
                end = airport->mLandings.end();
            }
            for (; at != end; ++at) {
                place++;
                if ((*at).mPlane == plane)
                    break;
            }
            if (at != end)
                break;
        }
        place = -1;
    }
    return place;
}

bool EEAirTrafficControl::FUN_0054352e(Airport &airport, EEComplexUnit *plane)
{
    bool isDone;

    if (plane->GetClass()->GetField_344() == 2)
        isDone = plane->GetState() != 1014;
    else
        isDone = plane->GetState() == kStateIdle;
    return isDone;
}

bool EEAirTrafficControl::FUN_0054356c(Airport &airport, EEComplexUnit *plane)
{
    return (plane->GetClass()->GetField_344() == 1
        ? plane->GetZ()
            >= plane->GetClass()->mField_1d4 * 0.05f + airport->mAirport->GetZ()
        : airport->mAirport->mModel.GetLocation().DistanceSquaredTo(plane->mModel.GetLocation()) > 6.0f)
        && plane->mUnknown1d8 == NULL;
}

S32 EEAirTrafficControl::FUN_005435df(U32 major, U32 minor, FSFile &file)
{
    EEAirport airport;
    EEAirTrafficRequest request = {NULL, 0};
    U32 airports;
    U32 requests;
    U32 id;

    mAirports.clear();
    S32 result = file.Read(airports);
    if (result == keseOK) {
        for (U32 i = 0; i < airports && result == keseOK; i++) {
            result = file.Read(id);
            airport.mAirport = (EEComplexUnit *)id;         // until FUN_00543b3a
            airport.mLandings.clear();
            airport.mTakeoffs.clear();
            if (result == keseOK) {
                result = file.Read(requests);
                if (result == keseOK) {
                    for (U32 j = 0; j < requests && result == keseOK; j++) {
                        result = file.Read(id);
                        request.mPlane = (EEComplexUnit *)id;
                        if (result == keseOK) {
                            result = file.Read((U32 &)request.mRequest);
                            if (result == keseOK) {
                                if (request.mRequest == 1)
                                    airport.mLandings.push_back(request);
                                else
                                    airport.mTakeoffs.push_back(request);
                            }
                        }
                    }
                    mAirports.push_back(airport);
                }
            }
        }
        if (result == keseOK) {
            result = file.Read(mUnknown18);
            if (result == keseOK)
                result = file.Read(mUnknown1c);
        }
    }
    return result;
}

void EEAirTrafficControl::FUN_00543710(std::vector<EEReplacedUnit> &units)
{
    Request at;

    for (std::vector<EEReplacedUnit>::iterator unit = units.begin(); unit != units.end(); ++unit) {
        EEComplexUnit *from = unit->mFrom;
        EEComplexUnit *to = unit->mTo;
        bool wasPlane = IsPlaneClass(from->GetClass()->mClassType);
        bool isPlane = IsPlaneClass(to->GetClass()->mClassType);

        if (wasPlane)
            mUnknown1c -= from->GetClass()->mField_1ac;
        if (isPlane)
            mUnknown1c += to->GetClass()->mField_1ac;
        if (wasPlane) {
            for (Airport airport = mAirports.begin(); airport != mAirports.end(); ++airport) {
                if (!isPlane) {
                    FUN_00542d4e(airport, from);
                } else {
                    for (at = airport->mLandings.begin(); at != airport->mLandings.end(); ++at) {
                        if ((*at).mPlane == from) {
                            (*at).mPlane->FUN_004fcad3();
                            (*at).mPlane = to;
                            (*at).mPlane->Reference();
                        }
                    }
                    for (at = airport->mTakeoffs.begin(); at != airport->mTakeoffs.end(); ++at) {
                        if ((*at).mPlane == from) {
                            (*at).mPlane->FUN_004fcad3();
                            (*at).mPlane = to;
                            (*at).mPlane->Reference();
                        }
                    }
                }
            }
        }
    }
}

void EEAirTrafficControl::FUN_00543884(Airport &airport)
{
    std::vector<EENearAirport> airports;
    Request at;

    FUN_005431ad(airport->mAirport, airports);
    for (at = airport->mTakeoffs.begin(); at != airport->mTakeoffs.end(); ++at) {
        if ((*at).mPlane->GetZ() < (*at).mPlane->GetClass()->mField_1d4 * 0.35f
            && (*at).mPlane->mUnknown1d8 == NULL && (*at).mPlane->mHitPoints > 0) {
            (*at).mPlane->FUN_00616c31(true, false, false);
            SPEND(1, (*at).mPlane->GetUnitID());
        }
    }
    for (at = airport->mLandings.begin(); !(at == airport->mLandings.end()); ++at) {
        if ((*at).mPlane->mHitPoints > 0) {
            S32 weight = (*at).mPlane->GetClass()->mField_1ac;
            EEComplexUnit *other = NULL;
            for (U32 i = 0; i < airports.size() && other == NULL; i++) {
                if (airports.begin()[i].mPlaces >= weight)
                    other = airports.begin()[i].mAirport;
            }
            if (other != NULL) {
                (*at).mPlane->FUN_005f0755(other);
                (*at).mPlane->FUN_005efcf0(kStateRequestLanding);
                (*at).mPlane->GetClass()->FUN_0061ad41((*at).mPlane);
                SPEND(1, (*at).mPlane->GetUnitID());
            } else {
                (*at).mPlane->FUN_00616c31(true, false, false);
                SPEND(1, (*at).mPlane->GetUnitID());
            }
        }
    }
}

void EEAirTrafficControl::FUN_00543a92(EEComplexUnit *unit)
{
    Airport at = mAirports.begin();

    while (at != mAirports.end()) {
        EEComplexUnit *airport = at->mAirport;
        if (unit == airport) {
            FUN_00542eb1(at);
            mUnknown18 -= airport->GetClass()->mField_1b0;
            FUN_00543884(at);
            FUN_00542d4e(at, NULL);
            airport->FUN_004fcad3();
            at = mAirports.erase(at);
        } else {
            ++at;
        }
    }
}

void EEAirTrafficControl::FUN_00543b07(EEComplexUnit *airport, EEComplexUnit *plane)
{
    for (Airport at = mAirports.begin(); at != mAirports.end(); ++at) {
        if (at->mAirport == airport) {
            FUN_00542d4e(at, plane);
            return;
        }
    }
}

S32 EEAirTrafficControl::FUN_00543b3a(U32 major, U32 minor)
{
    Request at;
    EEComplexUnit *unit;
    Airport airport = mAirports.begin();

    while (airport != mAirports.end()) {
        unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)airport->mAirport));
        if (unit != NULL) {
            airport->mAirport = unit;
            unit->Reference();
            at = airport->mLandings.begin();
            while (at != airport->mLandings.end()) {
                unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)(*at).mPlane));
                if (unit != NULL) {
                    (*at).mPlane = unit;
                    unit->Reference();
                    ++at;
                } else {
                    at = airport->mLandings.erase(at);
                }
            }
            at = airport->mTakeoffs.begin();
            while (at != airport->mTakeoffs.end()) {
                unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)(*at).mPlane));
                if (unit != NULL) {
                    (*at).mPlane = unit;
                    unit->Reference();
                    ++at;
                } else {
                    at = airport->mTakeoffs.erase(at);
                }
            }
            ++airport;
        } else {
            airport = mAirports.erase(airport);
        }
    }
    return keseOK;
}

S32 EEAirTrafficControl::FUN_00543cf3(U32 major, U32 minor, FSFile &file)
{
    U32 count = mAirports.size();
    S32 result = file.Write(count);

    if (result == keseOK) {
        U32 id;
        U32 requests;
        for (U32 i = 0; i < count && result == keseOK; i++) {
            id = mAirports[i].mAirport->GetUnitID();
            result = file.Write(id);
            if (result == keseOK) {
                requests = mAirports[i].mLandings.size() + mAirports[i].mTakeoffs.size();
                result = file.Write(requests);
                if (result == keseOK) {
                    U32 j;
                    for (j = 0; j < mAirports[i].mLandings.size() && result == keseOK; j++) {
                        id = mAirports[i].mLandings[j].mPlane->GetUnitID();
                        result = file.Write(id);
                        if (result == keseOK)
                            result = file.Write((U32 &)mAirports[i].mLandings[j].mRequest);
                    }
                    for (j = 0; j < mAirports[i].mTakeoffs.size() && result == keseOK; j++) {
                        id = mAirports[i].mTakeoffs[j].mPlane->GetUnitID();
                        result = file.Write(id);
                        if (result == keseOK)
                            result = file.Write((U32 &)mAirports[i].mTakeoffs[j].mRequest);
                    }
                }
            }
        }
        if (result == keseOK) {
            result = file.Write(mUnknown18);
            if (result == keseOK)
                result = file.Write(mUnknown1c);
        }
    }
    SPEND(1, mAirports.size());
    return result;
}

EEComplexUnit *EEAirTrafficControl::FUN_00543f92(EEComplexUnit *plane)
{
    std::vector<EENearAirport> airports;
    S32 weight = plane->GetClass()->mField_1ac;
    EEComplexUnit *airport = NULL;

    if (mUnknown1c <= mUnknown18) {
        FUN_005431ad(plane, airports);
        for (U32 i = 0; i < airports.size() && airport == NULL; i++) {
            if (airports[i].mPlaces >= weight)
                airport = airports[i].mAirport;
        }
    }
    return airport;
}

void EEAirTrafficControl::FUN_0054401a()
{
    Airport at = mAirports.begin();

    while (at != mAirports.end()) {
        EEComplexUnit *airport = at->mAirport;
        bool isBusy = false;
        if (airport->mHitPoints > 0) {
            FUN_005440bd(at, isBusy);
            if (!isBusy)
                FUN_005442cd(at);
            ++at;
        } else {
            FUN_00542eb1(at);
            mUnknown18 -= airport->GetClass()->mField_1b0;
            FUN_00543884(at);
            FUN_00542d4e(at, NULL);
            airport->FUN_004fcad3();
            at = mAirports.erase(at);
        }
    }
}

bool EEAirTrafficControl::FUN_005440bd(Airport &airport, bool &isBusy)
{
    Request at;
    std::vector<EENearAirport> airports;
    bool isDone = false;

    at = airport->mLandings.begin();
    while (at != airport->mLandings.end() && !isDone) {
        EEComplexUnit *plane = (*at).mPlane;
        S32 weight = (*at).mPlane->GetClass()->mField_1ac;
        if (plane->mHitPoints > 0) {
            plane->SetClearanceGranted(true);
            isDone = FUN_0054352e(airport, plane);
            if (!isDone) {
                if (FUN_005429be(airport) < -weight) {
                    FUN_005431ad(airport->mAirport, airports);
                    EEComplexUnit *other = NULL;
                    for (U32 i = 0; i < airports.size() && other == NULL; i++) {
                        if (airports[i].mPlaces >= weight)
                            other = airports[i].mAirport;
                    }
                    if (other != NULL && FUN_005428fb(other, (*at).mPlane, 1) == 0) {
                        (*at).mPlane->FUN_005f0755(other);
                        (*at).mPlane->FUN_005efcf0(kStateRequestLanding);
                        (*at).mPlane->GetClass()->FUN_0061ad41((*at).mPlane);
                    } else {
                        (*at).mPlane->FUN_00616c31(true, false, false);
                    }
                }
                if (FUN_004b6f21((*at).mPlane))
                    isBusy = true;
                ++at;
                continue;
            }
        } else {
            isDone = true;
        }
        plane->FUN_004fcad3();
        at = airport->mLandings.erase(at, Request(at) += 1);
    }
    return isDone;
}

bool EEAirTrafficControl::FUN_005442cd(Airport &airport)
{
    Request at;
    bool isDone = false;

    at = airport->mTakeoffs.begin();
    while (at != airport->mTakeoffs.end()) {
        EEComplexUnit *plane = (*at).mPlane;
        if (plane->mHitPoints > 0) {
            plane->SetClearanceGranted(true);
            isDone = FUN_0054356c(airport, plane);
        } else {
            isDone = true;
        }
        if (!isDone)
            break;
        plane->FUN_004fcad3();
        plane->SetClearanceGranted(false);
        at = airport->mTakeoffs.erase(at);
    }
    return isDone;
}

bool EEAirTrafficControl::FUN_004b6f21(EEComplexUnit *plane)
{
    return false;
}
