// A part of a computer player's group: where it is, who leaves it when it's
// split, what it does with its units, and how it's saved.
#include "ComputerWorld.h"

#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EECPAGOrder.h"
#include "../../src/ee/EECPPersonnel.h"
#include "../../src/ee/EEGroup.h"
#include "../../src/ee/UnitFunctions.h"

static Made<EECPAttackSubGroup> sPart;
static Made<EECPAttackSubGroup> sOtherPart;
static Made<EECPAttackSubGroupUnit> sMembers[kThings];
static Made<EECPASTargetUnit> sTargetsOf[kThings];
static Made<EECPAttackGroup> sGroupOf;
static Virtuals sOwnFunctions;
static Virtuals sMemberFunctions;
static Virtuals sFileFunctions;

static S32 MemberNumber(EECPAttackSubGroupUnit *member)
{
    return member == NULL ? -1 : (S32)((Made<EECPAttackSubGroupUnit> *)member - sMembers);
}

// the group's own virtual functions
static bool __fastcall IsAtTile(EECPAttackSubGroup *part, void *, U2DPoint<S32> &tile, bool withLocked, bool isNow)
{
    Tell(50, withLocked, isNow);
    tile.SetXY(Next(4) == 0 ? 0 : (S32)Next(kSize + 3) - 1, Next(4) == 0 ? 0 : (S32)Next(kSize + 3) - 1);
    return true;
}
static bool __fastcall GetsOrder(EECPAttackSubGroup *part, void *, EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore,
                                 U32 state)
{
    Tell(51, Number(unit), isBefore * 0x10000 + state);
    sTest->Put(goal != NULL);
    return true;
}
static void __fastcall IsCounted(EECPAttackSubGroup *part) { Tell(52, part == sPart, part->mUnits.size()); }
static void __fastcall IsSorted(EECPAttackSubGroup *part) { Tell(53, part == sPart, part->mUnits.size()); }
static void __fastcall LoseUnits(EECPAttackSubGroup *part, void *, std::vector<EEComplexUnit *> &units)
{
    Tell(54, part == sPart, units.size());
}
static void __fastcall LosesTarget(EECPAttackSubGroup *part, void *, EECPAttackSubGroupUnit *member)
{
    Tell(55, MemberNumber(member), 0);
}
static bool __fastcall Gathers(EECPAttackSubGroup *part)
{
    Tell(56, part->mUnits.size(), 0);
    return Next(2) != 0;
}
static S32 __fastcall ByContinents(EECPAttackSubGroup *part, void *, std::map<U16, std::vector<EECPAttackSubGroupUnit *> *> &units,
                                   bool onlyOutside)
{
    Tell(57, onlyOutside, 0);
    for (S32 i = 0; i < (S32)part->mUnits.size(); i++) {
        U16 area = (U16)Next(3);
        std::vector<EECPAttackSubGroupUnit *> *&there = units[area];

        if (there == NULL)
            there = new std::vector<EECPAttackSubGroupUnit *>;
        there->push_back(part->mUnits[i]);
    }
    return units.size();
}
static void __fastcall BySpeed(EECPAttackSubGroup *part, void *, std::vector<EECPAttackSubGroupUnit *> &units, bool areFastest,
                               float share)
{
    Tell(58, areFastest, *(S32 *)&share);
    for (S32 i = Next(part->mUnits.size() + 1); i > 0; i--)
        units.push_back(part->mUnits[i - 1]);
}

// others
static U16 __fastcall AnyContinent(EEAIContinentManager *, void *, EEUnit *unit) { return (U16)((Number(unit) * 7 + sState / 9) % 3); }
static U16 __fastcall AnyArea(EEComplexUnit *unit) { return (U16)((Number(unit) * 5 + sState / 9) % 4); }
static void __cdecl InParts(std::vector<EEComplexUnit *> &units, std::vector<EEGroupPart *> &parts, S32 distance, bool isMore)
{
    U32 i;

    Tell(59, units.size(), distance * 2 + isMore);
    for (i = 0; i < units.size(); i++)
        sTest->Put(Number(units[i]));
    for (i = Next(4); i > 0; i--) {
        EEGroupPart *part = new EEGroupPart;

        for (U32 j = 0; j < units.size(); j++)
            if (Next(2) == 0)
                part->mUnits.push_back(units[j]);
        parts.push_back(part);
    }
}
static void __fastcall MemberTells(EECPAttackSubGroupUnit *member) { Tell(60, MemberNumber(member), 0); }
static EECPAttackSubGroupUnit *MakesMember(EEComplexUnit *unit, EECPAttackSubGroup *part, bool isLoaded)
{
    Tell(61, Number(unit), (part == sPart) * 2 + isLoaded);
    return sMembers[Number(unit)];
}
static EECPAttackSubGroupUnit *LoadsMember(EEComplexUnit *unit, EECPAttackSubGroup *part, S32 kind)
{
    Tell(62, unit == NULL, kind);
    return sMembers[Next(kThings)];
}
static S32 __fastcall MemberReads(EECPAttackSubGroupUnit *member, void *, U32 major, U32 minor, FSFile &file)
{
    Tell(63, MemberNumber(member), major * 100 + minor);
    return Next(8) == 0 ? 5 : 0;
}
static S32 __fastcall MemberIsLoaded(EECPAttackSubGroupUnit *member, void *, U32 major, U32 minor)
{
    Tell(64, MemberNumber(member), major * 100 + minor);
    return Next(3) == 0 ? 5 : 0;
}
static bool IsFine(EEComplexUnit *unit) { return Number(unit) % 3 != 1; }
static void __fastcall IsNoRequest(EECPPersonnel *, void *, U32 number) { Tell(65, number, 0); }
static void __fastcall IsFree(EECPPersonnel *, void *, EEUnit *unit) { Tell(66, Number(unit), 0); }
static bool __fastcall IsGuard(EECPAttackCommander *, void *, EEComplexUnit *unit)
{
    Tell(67, Number(unit), 0);
    return true;
}
static void __fastcall IsTrained(EECPPersonnelRequest *) { Tell(68, 0, 0); }
static void __fastcall LetsGo(EECPPersonnelRequest *) { Tell(69, 0, 0); }

// a file: every number that's asked for is another one, and now and then there's an error
static S32 __fastcall ReadsNumber(void *, void *, U32 *to)
{
    *to = Next(12) == 0 ? 0 : Next(4);
    Tell(70, *to, 0);
    return Next(90) == 0 ? 3 : 0;
}
static S32 __fastcall ReadsBool(void *, void *, bool *to)
{
    *to = Next(2) != 0;
    return Next(90) == 0 ? 3 : 0;
}
static S32 __fastcall WritesNumber(void *, void *, const U32 *number)
{
    Tell(71, *number, 0);
    return Next(90) == 0 ? 3 : 0;
}
static S32 __fastcall WritesBool(void *, void *, const bool *from)
{
    Tell(72, *from, 0);
    return Next(90) == 0 ? 3 : 0;
}

static void StandAt(EEComplexUnit *unit, float x, float y)
{
    float elements[4][4];

    memset(elements, 0, sizeof(elements));
    elements[0][3] = x;
    elements[1][3] = y;
    unit->mModel.SetLocation(GETransformation(elements));
}

// the group with some of the units, some of them in others and some on no tile
static void MakePart(Test &t)
{
    S32 i;

    MakeSides(t);
    sPart.Clear();
    sOwnFunctions.Give((EECPAttackSubGroup *)sPart);
    ((U32 *)(EECPAttackSubGroup *)sPart)[1] = 1000;         // references
    sPart->mPlayer = sComputer;
    sPart->mUnknown190 = sComputer;
    sPart->mGroup = sGroupOf;
    sPart->mTask.mPlayer = sSides[2];
    sPart->mTask.mUnknown28 = t.Random(1, 12);
    sPart->mTask.mUnknown30 = t.OneIn(2);
    sPart->mTask.mLocation.mTile.SetXY(t.Random(-1, kSize), t.Random(-1, kSize));
    sPart->mUnknowne4.mTile.SetXY(t.OneIn(3) ? 0 : t.Random(-1, kSize), t.OneIn(3) ? 0 : t.Random(-1, kSize));
    sPart->mUnknown178.SetXY(t.OneIn(2) ? 0 : t.Random(0, 9), t.OneIn(2) ? 0 : t.Random(0, 9));
    sPart->mNextPlace = sPhysics->mTime + t.Random(-1, 1);
    sGroupOf.Clear();
    sGroupOf->mCommander = sCommander;
    sGroupOf->mContinent = t.OneIn(3) ? 1 : 0;
    sGroupOf->mTask.mPlayer = sSides[2];
    sComputer->mDifficulty = t.Random(0, 2);
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *unit = sThings[i];

        unit->mUnknown1d8 = NULL;
        unit->mHitPoints = t.Random(0, 3);
        if (t.OneIn(4)) {
            unit->mTileX = kOffTheMap;
            unit->mUnknown124.SetX(t.OneIn(2) ? 0.0f : t.RandomFloat(-3.0f, 9.0f));
            unit->mUnknown124.SetY(t.OneIn(2) ? 0.0f : t.RandomFloat(-3.0f, 9.0f));
        }
        sUpgrades[i]->mSpeed = (float)t.Random(0, 3);
        sMembers[i].Clear();
        sMemberFunctions.Give((EECPAttackSubGroupUnit *)sMembers[i]);
        ((U32 *)(EECPAttackSubGroupUnit *)sMembers[i])[1] = 1000;           // references
        sMembers[i]->mUnit = unit;
        sMembers[i]->mKind = i;
        sMembers[i]->mUnknown64 = t.Random(4, 10) * 0.1f;
        sMembers[i]->mUnknown82 = t.OneIn(5);
    }
    for (i = 0; i < kThings; i++) {
        S32 in = t.Random(0, kThings - 1);

        if (t.OneIn(4) && in != i)
            sThings[i]->mUnknown1d8 = sThings[in];
        if (!t.OneIn(5))
            sPart->mUnits.push_back(sMembers[i]);
    }
    if (t.OneIn(9))
        sPart->mUnits.clear();
}
template <class T>
static void Forget(T &items)
{
    typedef T Items;

    items.~Items();
    memset((void *)&items, 0, sizeof(items));
}
static void ForgetPart()
{
    Forget(sPart->mUnits);
    Forget(sPart->mTargets);
    ForgetSides();
}

static void PutPart(EECPAttackSubGroup *part)
{
    sTest->Put(&part->mBounds, sizeof(part->mBounds));
    sTest->Put(&part->mUnknown178, sizeof(part->mUnknown178));
    sTest->Put(&part->mUnknowncc.mTile, 8);
    sTest->Put(&part->mUnknowne4.mTile, 8);
    sTest->Put(&part->mReach, (char *)&part->mUnknown1e1 + 1 - (char *)&part->mReach);
    PutTask(part->mTask);
    sTest->Put((U32)part->mUnits.size());
    for (U32 i = 0; i < part->mUnits.size(); i++)
        sTest->Put(MemberNumber(part->mUnits[i]));
}
static void PutUnits(const std::vector<EEComplexUnit *> &units)
{
    sTest->Put((U32)units.size());
    for (U32 i = 0; i < units.size(); i++)
        sTest->Put(Number(units[i]));
}
static void PutReferences()
{
    for (S32 i = 0; i < kThings; i++) {
        sTest->Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
        sTest->Put(((U32 *)(EECPAttackSubGroupUnit *)sMembers[i])[1]);
    }
}

static void ReplaceForPart(Test &t)
{
    ReplaceGame(t);
    sPart.Clear();
    sOwnFunctions.Fill((void *)No);
    sMemberFunctions.Fill((void *)No);
    sOwnFunctions.Set(0x20 / 4, (void *)LosesTarget);
    sOwnFunctions.Set(0x40 / 4, (void *)IsAtTile);
    sOwnFunctions.Set(0x74 / 4, (void *)ByContinents);
    sOwnFunctions.Set(0xe0 / 4, (void *)BySpeed);
    sOwnFunctions.Set(0xe4 / 4, (void *)GetsOrder);
    sOwnFunctions.Set(0x10c / 4, (void *)LoseUnits);
    sOwnFunctions.Set(0x144 / 4, (void *)Gathers);
    sOwnFunctions.Set(0x14c / 4, (void *)IsSorted);
    sOwnFunctions.Set(0x180 / 4, (void *)IsCounted);
    sMemberFunctions.Set(0x48 / 4, (void *)MemberTells);
}

typedef std::map<U16, std::vector<EECPAttackSubGroupUnit *> *> ByArea;
static void PutAreas(ByArea &areas)
{
    sTest->Put((U32)areas.size());
    for (ByArea::iterator at = areas.begin(); at != areas.end(); ++at) {
        sTest->Put((U32)(*at).first);
        sTest->Put((U32)(*at).second->size());
        for (U32 i = 0; i < (*at).second->size(); i++)
            sTest->Put(MemberNumber((*(*at).second)[i]));
        delete (*at).second;
    }
}

DIFFTEST(ComputerPartPlace, "EECPAttackSubGroup::FUN_0045a524")
{
    bool (EECPAttackSubGroup::*where)(U2DPoint<S32> &, bool, bool);

    t.Function(where);
    ReplaceForPart(t);
    while (t.Case(4000)) {
        U2DPoint<S32> tile;

        MakePart(t);
        t.Put((sPart->*where)(tile, t.OneIn(2), t.OneIn(2)));
        t.Put(&tile, sizeof(tile));
        PutPart(sPart);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartContinents, "EECPAttackSubGroup::FUN_0045b826")
{
    S32 (EECPAttackSubGroup::*count)(ByArea &, bool);

    t.Function(count);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x41e111, "EEAIContinentManager::FUN_0041e111", (void *)AnyContinent);
    while (t.Case(1000)) {
        ByArea areas;

        MakePart(t);
        t.Put((sPart->*count)(areas, t.OneIn(2)));
        PutAreas(areas);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartAreas, "EECPAttackSubGroup::FUN_0045b9bd")
{
    S32 (EECPAttackSubGroup::*count)(ByArea &, bool);

    t.Function(count);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x5ecb38, "EEComplexUnit::FUN_005ecb38", (void *)AnyArea);
    while (t.Case(1000)) {
        ByArea areas;

        MakePart(t);
        t.Put((sPart->*count)(areas, t.OneIn(2)));
        PutAreas(areas);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartContinent, "EECPAttackSubGroup::FUN_0045c5f0")
{
    U32 (EECPAttackSubGroup::*most)();

    t.Function(most);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x4262b5, "EEAIContinentManager::FUN_004262b5", (void *)AnyContinent);
    while (t.Case(1000)) {
        MakePart(t);
        t.Put((sPart->*most)() & 0xffff);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartSpeed, "EECPAttackSubGroup::FUN_0045ca47")
{
    void (EECPAttackSubGroup::*choose)(std::vector<EECPAttackSubGroupUnit *> &, bool, float);

    t.Function(choose);
    ReplaceForPart(t);
    while (t.Case(2000)) {
        std::vector<EECPAttackSubGroupUnit *> units;

        MakePart(t);
        if (t.OneIn(3))
            sMembers[2]->mUnit = NULL;
        (sPart->*choose)(units, t.OneIn(2), t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 1.2f));
        t.Put((U32)units.size());
        for (U32 i = 0; i < units.size(); i++)
            t.Put(MemberNumber(units[i]));
        ForgetPart();
    }
}

DIFFTEST(ComputerPartWhoLeaves, "EECPAttackSubGroup::FUN_0045bfc9")
{
    void (EECPAttackSubGroup::*choose)(std::vector<EEComplexUnit *> &);
    static const S32 sHow[] = { kSplitNot, kSplitHalf, kSplitBySpeed, kSplitByUnknown64, kSplitByArea, kSplitByDistance };

    t.Function(choose);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x5f70a3, "EEGroup::FUN_005f70a3", (void *)InParts);
    while (t.Case(6000)) {
        std::vector<EEComplexUnit *> units;

        MakePart(t);
        sPart->mSplit = sHow[t.Random(0, 5)];
        (sPart->*choose)(units);
        PutUnits(units);
        t.Put(sPhysics->mRandom.Generate());
        ForgetPart();
    }
}

DIFFTEST(ComputerPartSplits, "EECPAttackSubGroup::FUN_0045ccc3")
{
    bool (EECPAttackSubGroup::*split)();

    t.Function(split);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x5f70a3, "EEGroup::FUN_005f70a3", (void *)InParts);
    while (t.Case(6000)) {
        MakePart(t);
        sPart->mSplitCount = t.OneIn(9);
        sPart->mSplit = t.OneIn(9) ? kSplitNever : kSplitNot;
        t.Put((sPart->*split)());
        t.Put(sPart->mSplit);
        t.Put((U32)sGroupOf->mOrders.size());
        while (sGroupOf->mOrders.size() > 0) {
            EECPAGOrder &order = sGroupOf->mOrders.front();

            Tell(order.mKind, order.mUnknown30, order.mState);
            t.Put(order.mIsSet);
            sGroupOf->mOrders.pop_front();
        }
        t.Put(sPhysics->mRandom.Generate());
        ForgetPart();
    }
}

DIFFTEST(ComputerPartGivesUnits, "EECPAttackSubGroup::FUN_0045b231")
{
    bool (EECPAttackSubGroup::*give)(EECPAttackSubGroup *, std::vector<EEComplexUnit *> &);

    t.Function(give);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x455331, "FUN_00455331", (void *)MakesMember);
    while (t.Case(1000)) {
        std::vector<EEComplexUnit *> units;
        S32 i;

        MakePart(t);
        for (i = 0; i < (S32)(&sPart->mUnknown1e1 - (bool *)&sPart->mReach); i++)
            ((char *)&sPart->mReach)[i] = (char)t.Random(0, 1);
        sPart->mCaution = t.RandomFloat(0.0f, 1.0f);
        sPart->mSplit = t.OneIn(3) ? kSplitByArea : kSplitHalf;
        sPart->mBounds = Rectangle(1, 2, 3, 4);
        sPart->mUnknowncc.mTile.SetXY(5, t.Random(0, 9));
        sOtherPart.Clear();
        sOwnFunctions.Give((EECPAttackSubGroup *)sOtherPart);
        for (i = t.OneIn(3) ? 0 : t.Random(1, 5); i > 0; i--)
            units.push_back(sThings[i]);
        t.Put((sPart->*give)(sOtherPart, units));
        PutPart(sPart);
        PutPart(sOtherPart);
        for (i = 0; i < kThings; i++)
            t.Put(sMembers[i]->mUnknown82);
        Forget(sOtherPart->mUnits);
        ForgetPart();
    }
}

static Made<EECPPersonnel> sPersonnel;
static Made<EECPPersonnelRequest> sRequest;
static Virtuals sRequestFunctions;

static void MakeRequest(Test &t)
{
    sRequest.Clear();
    sRequestFunctions.Fill((void *)No);
    sRequestFunctions.Give((EECPPersonnelRequest *)sRequest);
    ((U32 *)(EECPPersonnelRequest *)sRequest)[1] = 7;
    sRequest->mNumber = 71;
    sCommander->mPersonnel = sPersonnel;
}

DIFFTEST(ComputerPartEnds, "EECPAttackSubGroup::FUN_0045b4fb")
{
    void (EECPAttackSubGroup::*end)();

    t.Function(end);
    ReplaceForPart(t);
    Replace(t, "EECPPersonnelRequest::FUN_0048199a", (void *)IsTrained);
    ReplaceBoth(t, 0x481857, "EECPPersonnelRequest::FUN_00481857", (void *)LetsGo);
    Replace(t, "EECPPersonnel::FUN_00483a4d", (void *)IsFree);
    ReplaceBoth(t, 0x450e07, "EECPAttackCommander::FUN_00450e07", (void *)IsGuard);
    while (t.Case(1000)) {
        MakePart(t);
        MakeRequest(t);
        sPart->mUnknown188 = t.OneIn(2) ? NULL : (EECPPersonnelRequest *)sRequest;
        for (S32 i = 0; i < kThings; i++) {
            sMembers[i]->mTarget = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[0];
            sClasses[i]->mClassType = t.Random(0, 30);
        }
        (sPart->*end)();
        t.Put(sPart->mUnknown188 == NULL);
        t.Put(((U32 *)(EECPPersonnelRequest *)sRequest)[1]);
        PutPart(sPart);
        PutReferences();
        ForgetPart();
    }
}

static float __fastcall Reach(EECPIntelligencePlayerFile *, void *, float sight)
{
    Tell(73, *(S32 *)&sight, 0);
    return sight + Next(5);
}
static void __fastcall LosesLast(EECPPersonnelRequest *request) { request->mUnits.pop_back(); }

DIFFTEST(ComputerPartTakesUnits, "EECPAttackSubGroup::FUN_0045bd56")
{
    bool (EECPAttackSubGroup::*take)();

    t.Function(take);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x455331, "FUN_00455331", (void *)MakesMember);
    Replace(t, "EECPPersonnelRequest::FUN_00482028", (void *)LosesLast);
    Replace(t, "EECPPersonnel::FUN_00482908", (void *)IsNoRequest);
    ReplaceBoth(t, 0x47d0d9, "EECPIntelligencePlayerFile::FUN_0047d0d9", (void *)Reach);
    while (t.Case(500)) {
        MakePart(t);
        MakeRequest(t);
        sPart->mUnknown188 = sRequest;
        sPart->mReach = 3;
        for (S32 i = t.Random(0, 5); i > 0; i--) {
            EECPPersonnelRequest::Unit one;

            one.mUnit = t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[i];
            one.mUnitClass = one.mUnitID = 0;
            one.mIsCertain = false;
            sRequest->mUnits.push_back(one);
            sUpgrades[i]->mLineOfSight = (float)t.Random(0, 9);
        }
        t.Put((sPart->*take)());
        t.Put(sPart->mUnknown188 == NULL);
        t.Put(((U32 *)(EECPPersonnelRequest *)sRequest)[1]);
        PutPart(sPart);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartGathers, "EECPAttackSubGroup::FUN_0045ad9b")
{
    bool (EECPAttackSubGroup::*gather)();

    t.Function(gather);
    ReplaceForPart(t);
    while (t.Case(2000)) {
        MakePart(t);
        t.Put((sPart->*gather)());
        PutPart(sPart);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartCrowds, "EECPAttackSubGroup::FUN_0045eae7")
{
    void (EECPAttackSubGroup::*count)();

    t.Function(count);
    ReplaceForPart(t);
    while (t.Case(1000)) {
        S32 i;

        MakePart(t);
        for (i = 0; i < kThings; i++) {
            sTargetsOf[i].Clear();
            sTargetsOf[i]->mUnit = sThings[i];
            StandAt(sThings[i], (float)t.Random(0, 4), (float)t.Random(0, 4));
        }
        for (i = t.Random(0, kThings); i > 0; i--)
            sPart->mTargets.push_back(sTargetsOf[i - 1]);
        (sPart->*count)();
        for (i = 0; i < kThings; i++)
            t.Put(sTargetsOf[i]->mUnknownc);
        ForgetPart();
    }
}

static Virtuals sTaskFunctions;
static S32 __fastcall TaskIsLoaded(EECPAGTask *, void *, U32 major, U32 minor)
{
    Tell(75, major, minor);
    return Next(5) == 0 ? 7 : 0;
}

DIFFTEST(ComputerPartIsLoaded, "EECPAttackSubGroup::FUN_0045da13")
{
    S32 (EECPAttackSubGroup::*load)(U32, U32);

    t.Function(load);
    ReplaceForPart(t);
    sMemberFunctions.Set(0x40 / 4, (void *)MemberIsLoaded);
    sTaskFunctions.Fill((void *)TaskIsLoaded);
    Replace(t, "EECPPersonnel::FUN_00482908", (void *)IsNoRequest);
    ReplaceBoth(t, 0x4720bd, "EECPCombatManager::FUN_004720bd", (void *)IsFine);
    while (t.Case(1000)) {
        MakePart(t);
        MakeRequest(t);
        sTaskFunctions.Give(&sPart->mTask);
        sPart->mUnknown188 = (EECPPersonnelRequest *)t.Random(-1, 2);
        sPart->mState = t.OneIn(2) ? kGroupGathers : t.Random(0, 9999);
        sPart->mGatherUntil = t.Random(0, 1);
        if (t.OneIn(3))
            sMembers[t.Random(0, 5)]->mUnit = NULL;
        sPersonnel.Clear();
        new (&sPersonnel->mRequests) std::map<U32, EECPPersonnelRequest *>;
        if (t.OneIn(2))
            sPersonnel->mRequests.insert(std::make_pair((U32)1, (EECPPersonnelRequest *)sRequest));
        t.Put((sPart->*load)(3, 4));
        t.Put(sPart->mUnknown188 == sRequest);
        t.Put(((U32 *)(EECPPersonnelRequest *)sRequest)[1]);
        PutPart(sPart);
        PutReferences();
        for (S32 i = 0; i < kThings; i++)
            t.Put(sThings[i]->mUnknown324);
        ForgetPart();
    }
}

static void MakeFile()
{
    sFileFunctions.Fill((void *)No);
    sFileFunctions.Set(0x3c / 4, (void *)ReadsBool);
    sFileFunctions.Set(0x44 / 4, (void *)ReadsNumber);
    sFileFunctions.Set(0x58 / 4, (void *)ReadsNumber);
    sFileFunctions.Set(0x5c / 4, (void *)ReadsNumber);
    sFileFunctions.Set(0x74 / 4, (void *)WritesBool);
    sFileFunctions.Set(0x7c / 4, (void *)WritesNumber);
    sFileFunctions.Set(0x90 / 4, (void *)WritesNumber);
    sFileFunctions.Set(0x94 / 4, (void *)WritesNumber);
}
static S32 __fastcall LocationIs(EECPILocation *place, void *, U32 major, U32 minor, FSFile &)
{
    Tell(74, (S32 *)place - (S32 *)(EECPAttackSubGroup *)sPart, major * 100 + minor);
    return Next(50) == 0 ? 6 : 0;
}
static void PutWay(EECPAttackSubGroup *part)
{
    sTest->Put((U32)part->mWay.size());
    for (U32 i = 0; i < part->mWay.size(); i++)
        Tell(part->mWay[i].mTile.GetX(), part->mWay[i].mTile.GetY(), part->mWay[i].mKind);
}
static void GiveWay(Test &t, EECPAttackSubGroup *part)
{
    for (S32 i = t.Random(0, 5); i > 0; i--) {
        EECPAttackSubGroup::WayPart one;

        one.mTile.SetXY(t.Random(0, 99), t.Random(0, 99));
        one.mKind = t.Random(0, 13);
        part->mWay.push_back(one);
    }
}

DIFFTEST(ComputerPartLoad, "EECPAttackSubGroup::FUN_0045cfea")
{
    S32 (EECPAttackSubGroup::*load)(U32, U32, FSFile &);
    U32 file;

    t.Function(load);
    ReplaceForPart(t);
    MakeFile();
    sFileFunctions.Give(&file);
    sTaskFunctions.Fill((void *)LocationIs);
    ReplaceBoth(t, 0x455442, "FUN_00455442", (void *)LoadsMember);
    ReplaceBoth(t, 0x47c5f9, "EECPILocation::FUN_0047c5f9", (void *)LocationIs);
    sMemberFunctions.Set(0x38 / 4, (void *)MemberReads);
    while (t.Case(3000)) {
        MakePart(t);
        sTaskFunctions.Give(&sPart->mTask);
        t.Put((sPart->*load)(5, 6, (FSFile &)file));
        PutWay(sPart);
        t.Put((U32)sPart->mUnknown188);
        PutPart(sPart);
        Forget(sPart->mWay);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartSave, "EECPAttackSubGroup::FUN_0045dc5c")
{
    S32 (EECPAttackSubGroup::*save)(U32, U32, FSFile &);
    U32 file;

    t.Function(save);
    ReplaceForPart(t);
    MakeFile();
    sFileFunctions.Give(&file);
    sTaskFunctions.Fill((void *)LocationIs);
    ReplaceBoth(t, 0x47c680, "EECPILocation::FUN_0047c680", (void *)LocationIs);
    sMemberFunctions.Set(0x44 / 4, (void *)MemberReads);
    while (t.Case(3000)) {
        MakePart(t);
        MakeRequest(t);
        sTaskFunctions.Give(&sPart->mTask);
        sPart->mUnknown188 = t.OneIn(2) ? NULL : (EECPPersonnelRequest *)sRequest;
        for (U32 *number = (U32 *)&sPart->mReach; number <= (U32 *)&sPart->mRole; number++)
            *number = t.Random(0, 1000);
        for (bool *is = &sPart->mUnknown1dc; is <= &sPart->mUnknown1e1; is++)
            *is = t.OneIn(2);
        GiveWay(t, sPart);
        t.Put((sPart->*save)(5, 6, (FSFile &)file));
        Forget(sPart->mWay);
        ForgetPart();
    }
}

DIFFTEST(ComputerPartWay, "EECPAttackSubGroup::FUN_0045e0ff")
{
    void (EECPAttackSubGroup::*take)(std::vector<EECPAttackSubGroup::WayPart> &);

    t.Function(take);
    ReplaceForPart(t);
    while (t.Case(300)) {
        std::vector<EECPAttackSubGroup::WayPart> way;

        MakePart(t);
        GiveWay(t, sPart);
        for (S32 i = t.Random(0, 9) * t.Random(0, 9); i > 0; i--) {
            EECPAttackSubGroup::WayPart one;

            one.mTile.SetXY(t.Random(0, 99), t.Random(0, 99));
            one.mKind = t.Random(0, 13);
            way.push_back(one);
        }
        (sPart->*take)(way);
        PutWay(sPart);
        Forget(sPart->mWay);
        ForgetPart();
    }
}

DIFFTEST(UnitsBounds, "FUN_0062c8a6")
{
    void (*bounds)(std::vector<EEComplexUnit *> &, GERectangle &, S32);

    t.Function(bounds);
    while (t.Case(1000)) {
        std::vector<EEComplexUnit *> units;
        GERectangle area(-1.0f, -2.0f, -3.0f, -4.0f);

        MakeWorld(t);
        for (S32 i = t.Random(0, kThings); i > 0; i--) {
            sThings[i - 1]->mTileX = t.Random(0, 99);
            sThings[i - 1]->mTileY = t.Random(0, 99);
            sClasses[i - 1]->mCanEnter[1] = t.OneIn(2);
            units.push_back(sThings[i - 1]);
        }
        bounds(units, area, t.Random(0, 3));
        t.Put(&area, sizeof(area));
    }
}

// what the constructor sets. The maps' comparators have no bytes of their own, and copy the stack's
DIFFTEST(ComputerPartNew, "EECPAttackSubGroup::EECPAttackSubGroup")
{
    EECPAttackSubGroup *(EECPAttackSubGroup::*make)(EECPAttackGroup *, S32);

    t.Function(make);
    ReplaceForPart(t);
    while (t.Case(50)) {
        MakePart(t);
        EEWorld::DAT_00918300.mUnknownb98 = t.OneIn(2);
        sCombat->mNextSubGroup = t.Random(1, 99);
        memset((void *)(EECPAttackSubGroup *)sOtherPart, 0xcd, sizeof(EECPAttackSubGroup));
        (sOtherPart->*make)(sGroupOf, t.Random(0, 8));
        t.Put(((U32 *)(EECPAttackSubGroup *)sOtherPart)[1]);
        t.Put((U32)(sOtherPart->mUnknown8.size() + sOtherPart->mUnknown14.size() + sOtherPart->mWay.size()));
        t.Put((U32)(sOtherPart->mTargets.size() + sOtherPart->mLesserTargets.size() + sOtherPart->mUnknown20.size()));
        t.Put(sCombat->mNextSubGroup);
        t.Put(&sOtherPart->mBounds, sizeof(sOtherPart->mBounds));
        t.Put((U32 *)&sOtherPart->mStats + 1, sizeof(sOtherPart->mStats) - 4);     // without its virtual functions
        t.Put(&sOtherPart->mTargetStats, sizeof(sOtherPart->mTargetStats));
        t.Put(sOtherPart->mFormation != NULL && sOtherPart->mSearch == NULL && sOtherPart->mUnknown188 == NULL);
        t.Put(sOtherPart->mPlayer == sComputer && sOtherPart->mUnknown190 == sComputer && sOtherPart->mGroup == sGroupOf);
        PutPart(sOtherPart);
        ForgetPart();
    }
}

static void __fastcall Likes(EECPAttackSubGroupUnit *member) { Tell(61, member->mUnknown7c, member->mKind); }

// what the constructor sets, and how often it lets its unit look for something
DIFFTEST(ComputerMemberNew, "??0EECPAttackSubGroupUnit@@QAE@PAVEEComplexUnit@@PAVEECPAttackSubGroup@@@Z")
{
    EECPAttackSubGroupUnit *(EECPAttackSubGroupUnit::*make)(EEComplexUnit *, EECPAttackSubGroup *);

    t.Function(make);
    ReplaceForPart(t);
    ReplaceBoth(t, 0x463340, "EECPAttackSubGroupUnit::FUN_00463340", (void *)Likes);
    while (t.Case(300)) {
        MakePart(t);

        EECPAttackSubGroupUnit *member = sMembers[1];
        EEComplexUnit *unit = sThings[0];
        static const S32 kKinds[4] = { 27, 20, 10, 3 };

        sClasses[0]->mField_224 = kKinds[t.Random(0, 3)];
        sClasses[0]->mField_370 = t.Random(0, 9);
        sClasses[0]->mUnknown61f = t.OneIn(2);
        sUpgrades[0]->mRange = t.OneIn(3) ? 3.0f : t.RandomFloat(0.0f, 9.0f);
        ((U32 *)unit)[1] = 1000;                                        // references
        ((U32 *)(EECPAttackSubGroup *)sOtherPart)[1] = 1000;
        memset((void *)member, 0xcd, sizeof(EECPAttackSubGroupUnit));
        (member->*make)(unit, t.OneIn(4) ? NULL : (EECPAttackSubGroup *)sOtherPart);
        t.Put(((U32 *)member)[1]);
        t.Put(((U32 *)unit)[1]);
        t.Put(((U32 *)(EECPAttackSubGroup *)sOtherPart)[1]);
        t.Put((U32)(member->mUnknown8.size() + member->mUnknown14.size()));
        t.Put(&member->mUnknown3c, sizeof(member->mUnknown3c));
        t.Put(member->mUnit == unit && member->mTarget == NULL);
        t.Put(member->mGroup == NULL ? 0 : member->mGroup == sOtherPart ? 1 : 2);
        t.Put(&member->mUnknown50, 0x83 - 0x50);
        ForgetPart();
    }
}
