// What a computer player's prophets do: which calamity they cast, and where the
// middle of what they hit is.
#include "ComputerWorld.h"

#include "../../src/ee/EECPASGUProphetCalamityAnalyzer.h"
#include "../../src/ee/EEUGCastCalamity.h"

DIFFTEST(MiddleOfTiles, "FUN_00409065")
{
    U2DPoint<S32> (*find)(std::vector<U2DPoint<S32> > &, bool);

    t.Function(find);
    while (t.Case(60000)) {
        std::vector<U2DPoint<S32> > points;
        S32 size = t.OneIn(3) ? 2 : t.Random(1, 200);

        for (S32 i = t.OneIn(9) ? 0 : t.Random(1, 12); i > 0; i--)
            points.push_back(U2DPoint<S32>(t.Random(0, size), t.Random(0, size)));

        U2DPoint<S32> middle = find(points, t.OneIn(2));

        t.Put(middle.GetX());
        t.Put(middle.GetY());
    }
}

// a prophet and what it thinks of six calamities, whose technologies are 70 to 75
const S32 kAnalyzers = 6;
const S32 kFirstCalamity = 70;

static Made<EECPASGUProphet> sProphet;
static U32 sAnalyzers[kAnalyzers][sizeof(EECPASGUProphetCalamityAnalyzerBase) / 4];
static U32 sGoalTable[0x101];
static U32 sGoal[sizeof(EEUGCastCalamity) / 4];
static U32 sValues[kAnalyzers];
static Virtuals sProphetFunctions;
static Virtuals sAnalyzerFunctions;

static EECPASGUProphetCalamityAnalyzerBase *Analyzer(S32 i) { return (EECPASGUProphetCalamityAnalyzerBase *)sAnalyzers[i]; }
static S32 AnalyzerNumber(EECPASGUProphetCalamityAnalyzerBase *analyzer)
{
    return analyzer->mTechnology - kFirstCalamity;
}
static bool __fastcall HasPower(EECPASGUProphetCalamityAnalyzerBase *analyzer)
{
    Tell(1, AnalyzerNumber(analyzer), 0);
    return Next(5) != 0;
}
static bool __fastcall IsWorthIt(EECPASGUProphetCalamityAnalyzerBase *analyzer)
{
    Tell(2, AnalyzerNumber(analyzer), 0);
    return Next(5) != 0;
}
static float __fastcall Values(EECPASGUProphetCalamityAnalyzerBase *analyzer)
{
    Tell(3, AnalyzerNumber(analyzer), 0);
    analyzer->mValue = *(float *)&sValues[AnalyzerNumber(analyzer)];
    return analyzer->mValue;
}
static void __fastcall MakeAnalyzers(EECPASGUProphet *prophet)
{
    Tell(4, prophet == sProphet, 0);
    for (S32 i = Next(kAnalyzers + 1); i > 0; i--)
        prophet->mAnalyzers.push_back(Analyzer(i - 1));
}
static bool __fastcall StillCasts(EECPASGUProphet *, void *, EEUGCastCalamity *goal)
{
    Tell(5, goal == (EEUGCastCalamity *)sGoal, 0);
    return Next(5) != 0;
}
static bool __fastcall GetsOrder(EECPAttackSubGroup *part, void *, EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore,
                                 U32 state)
{
    Tell(6, PartNumber(part), Number(unit));
    Tell(((U32 *)goal)[1], isBefore, state);
    return Next(3) != 0;
}
static void *__fastcall DeletesOrder(void *goal, void *, U32 flags)
{
    Tell(7, ((U32 *)goal)[1], flags);
    if (flags & 1)
        operator delete(goal);
    return goal;
}
static void *__fastcall MadeOrder(U32 *goal, void *, EEComplexUnit *source, EEUnit *target, S32 x, S32 y, S32 calamity,
                                  bool unknown1c)
{
    Tell(8, Number(source), Number(target));
    Tell(x, y, calamity * 2 + unknown1c);
    goal[0] = (U32)(sGoalTable + 1);
    goal[1] = 1234;
    return goal;
}

DIFFTEST(ProphetCasts, "EECPASGUProphet::FUN_0046286f")
{
    bool (EECPASGUProphet::*cast)();
    U32 *other = new U32[0x101];
    S32 i;

    t.Function(cast);
    ReplaceGame(t);
    ReplaceBoth(t, 0x60e2ff, "??0EEUGCastCalamity@@QAE@PAVEEComplexUnit@@PAVEEUnit@@JJJ_N@Z", (void *)MadeOrder);
    memset(sGoalTable, 0, sizeof(sGoalTable));
    sGoalTable[0] = ((U32 *)0x831a6c)[-1];
    for (i = 1; i < 0x101; i++)
        sGoalTable[i] = (U32)DeletesOrder;
    // another kind of order
    memcpy(other, sGoalTable, sizeof(sGoalTable));
    other[0] = ((U32 *)0x831dc0)[-1];
    sPartFunctions.Set(0xe4 / 4, (void *)GetsOrder);
    sProphetFunctions.Fill((void *)No);
    sProphetFunctions.Set(0x7c / 4, (void *)StillCasts);
    sProphetFunctions.Set(0x88 / 4, (void *)MakeAnalyzers);
    sAnalyzerFunctions.Fill((void *)No);
    sAnalyzerFunctions.Set(0x08 / 4, (void *)HasPower);
    sAnalyzerFunctions.Set(0x14 / 4, (void *)Values);
    sAnalyzerFunctions.Set(0x18 / 4, (void *)IsWorthIt);
    while (t.Case(80000)) {
        EEComplexUnit *unit = sThings[0];
        EEUGCastCalamity *goal = (EEUGCastCalamity *)sGoal;

        MakeSides(t);
        sProphet.Clear();
        sProphetFunctions.Give((EECPASGUProphet *)sProphet);
        sProphet->mUnit = unit;
        sProphet->mGroup = sParts[1];
        unit->mPower = t.OneIn(20) ? 0 : t.Random(1, 100);
        if (t.OneIn(20))
            unit->mTile = NULL;
        memset(sGoal, 0, sizeof(sGoal));
        ((U32 **)sGoal)[0] = t.OneIn(8) ? other + 1 : sGoalTable + 1;
        goal->mTileX = t.Random(0, 2);
        goal->mTileY = t.Random(0, 2);
        goal->mCalamityType = kFirstCalamity + t.Random(0, kAnalyzers);
        unit->mUnknown1ec = t.OneIn(5) ? NULL : (EEUnitGoal *)goal;
        for (i = 0; i < kAnalyzers; i++) {
            float value = t.OneIn(5) ? 0.0f : t.RandomFloat(0.0f, 1.0f);

            memset(sAnalyzers[i], 0, sizeof(sAnalyzers[i]));
            sAnalyzerFunctions.Give(Analyzer(i));
            Analyzer(i)->mTechnology = kFirstCalamity + i;
            Analyzer(i)->mTile.SetXY(t.OneIn(9) ? -1 : t.Random(0, 2), t.Random(0, 2));
            Analyzer(i)->mTarget = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[i];
            if (t.OneIn(9))
                value = 0.5f;               // some are worth the same
            sValues[i] = *(U32 *)&value;
            if (t.OneIn(2))
                sProphet->mAnalyzers.push_back(Analyzer(i));
        }
        t.Put((sProphet->*cast)());
        t.Put((U32)sProphet->mAnalyzers.size());
        t.Put(sState);
        sProphet->mAnalyzers.clear();
        ForgetSides();
    }
}
