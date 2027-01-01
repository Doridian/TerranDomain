// What the functions of EECPASGUProphetCalamityAnalyzer* have in common (our
// names). Macros, as the original has it all written out in each.

// whether the calamity can be cast there, on that unit
#define CAN_CAST(at, target) \
    (mClass->FUN_004a8952(mProphet->GetUnit(), GE3DPoint((at).GetX() + 0.5f, (at).GetY() + 0.5f, 0.0f), (at).GetX(), \
                          (at).GetY(), true, target) == 0)

// the last of the targets that it can be cast on; the others are dropped. look is
// what is done first with the one that is found
#define TAKE_LAST_TARGET(targets, found, look) \
    while (!(targets).empty()) { \
        U2DPoint<S32> at; \
\
        at = (targets).back()->GetUnit()->GetTilePoint(); \
        if (CAN_CAST(at, (targets).back()->GetUnit())) { \
            look; \
            mTile = at; \
            FUN_004098ed((targets).back()->GetUnit()); \
            found = mTarget; \
            break; \
        } \
        (targets).pop_back(); \
    }

// how many next to each other the enemies are that it does something to: the most
#define MOST_NEIGHBOURS(targets, most) \
    for (S32 i = (targets).size() - 1; i >= 0; i--) \
        if (mSet->FUN_0052bfa4((targets).begin()[i]->mUnit->mClass->mIndex) && (*((targets).begin() + i))->mUnknownc > 0) { \
            S32 more = most > (*((targets).begin() + i))->mUnknownc ? most : (*((targets).begin() + i))->mUnknownc; \
\
            most = more; \
        }

// nothing is good enough
#define FIND_NONE() \
    ClearTarget(); \
    value = 0.0f; \
    mFoundNone = true

// how many of the targets are citizens
#define COUNT_CITIZENS(targets, count) \
    for (S32 i = (targets).size() - 1; i >= 0; i--) \
        if ((targets)[i]->mUnit->mClass->GetIsCitizen()) \
            count++

// the comparison of a SplashSorter. It isn't optimised: turn that off around it
#ifdef PORT
#define SPLASH_SORTER(Kind) \
    template <> \
    bool SplashSorter<Kind>::operator()(EECPASTargetUnit *first, EECPASTargetUnit *second) const \
    { \
        S32 left = first->GetNeighbours(); \
        S32 right = second->GetNeighbours(); \
\
        /* all who use it take the last, which is to be the one with the most */ \
        if (left != right) \
            return IsFixed(kFixCalamitiesHitTheMost) ? left < right : left > right; \
        return first->GetUnit()->GetTilePoint().DistanceToSquared(mTile) \
            > second->GetUnit()->GetTilePoint().DistanceToSquared(mTile); \
    }
#else
#define SPLASH_SORTER(Kind) \
    template <> \
    bool SplashSorter<Kind>::operator()(EECPASTargetUnit *first, EECPASTargetUnit *second) const \
    { \
        bool isSo = false; \
\
        if (first->GetNeighbours() < second->GetNeighbours()) \
            ; \
        else if (first->GetNeighbours() == second->GetNeighbours()) { \
            S32 left = first->GetUnit()->GetTilePoint().DistanceToSquared(mTile); \
            S32 right = second->GetUnit()->GetTilePoint().DistanceToSquared(mTile); \
\
            isSo = left > right; \
        } else \
            isSo = true; \
        return isSo; \
    }
#endif

// the one in the middle of the targets, or else the last that will do
#define TAKE_MIDDLE_TARGET(tiles, targets, found) \
    U2DPoint<S32> at; \
    S32 i; \
\
    (tiles).resize((targets).size()); \
    for (i = (targets).size() - 1; i >= 0; i--) \
        (tiles)[i] = (targets)[i]->mUnit->GetTilePoint(); \
    at = FUN_00409065(tiles, true); \
    for (i = (targets).size() - 1; i >= 0; i--) \
        if (at.IsAt((targets)[i]->mUnit->GetTilePoint())) { \
            EEComplexUnit *middle = (targets)[i]->mUnit; \
\
            if (middle != NULL && CAN_CAST(at, middle)) { \
                FUN_004098ed(middle); \
                mTile = at; \
                found = mTarget; \
            } \
            break; \
        } \
    for (; !(targets).empty() && found == NULL; (targets).pop_back()) { \
        at = (targets).back()->GetUnit()->GetTilePoint(); \
        if (CAN_CAST(at, (targets).back()->GetUnit())) { \
            mTile = at; \
            FUN_004098ed((targets).back()->mUnit); \
            found = mTarget; \
            break; \
        } \
    }

// the last after sorting them; Kind says whose copy of the sorter it is
#define SORT_AND_TAKE(targets, found, Kind, look) \
    if ((targets).size() > 0) { \
        std::sort((targets).begin(), (targets).end(), \
                  SplashSorter<Kind>(mProphet->FUN_0040986c()->FUN_00409823())); \
        TAKE_LAST_TARGET(targets, found, look) \
    }

// the same for those with others next to them
#define TAKE_SPLASH_TARGET(targets, found, Kind, look) \
    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenOnlySplashUnits(mProphet, this, true)); \
    SORT_AND_TAKE(targets, found, Kind, look)

// the whole of a function that finds the target with the highest value
#define BEST_TARGET(target, isInSet, GetValue) \
    std::multimap<float, EECPASTargetUnit *, std::greater<float> > best; \
    std::vector<EECPASTargetUnit *> targets; \
    float result; \
\
    SPEND(4, targets.size()); \
    target = NULL; \
    FUN_00409e5f(targets, EECPASGUPCTargetIsUnitSetScreenBase(mProphet, this, isInSet)); \
    for (S32 i = targets.size() - 1; i >= 0; i--) { \
        float value = GetValue(targets[i]->GetUnit()); \
\
        if (value != 0.0f) { \
            EECPASTargetUnit *unit = targets[i]; \
\
            best.insert(std::multimap<float, EECPASTargetUnit *, std::greater<float> >::value_type(value, unit)); \
        } \
    } \
    result = 0.0f; \
    if (best.size() > 0) { \
        target = best.begin()->second->mUnit; \
        result = best.begin()->first; \
        mTile = target->GetTilePoint(); \
        FUN_004098ed(target); \
    } \
    return result

// the whole of a Slot18: enough enemies, or the prophet is in need, and some of
// a kind among them
#define ENOUGH_AND(count) \
    U32 targets = mProphet->mGroup->mTargets.size(); \
    bool isSo = false; \
\
    if (targets >= mProphet->mGroup->FUN_00409870() || targets >= 5 || mProphet->FUN_00463b77()) \
        isSo = mProphet->mGroup->mTargetStats.count > 0; \
    return isSo

#define AT_MOST(value, most) ((value) > (most) ? (most) : (value))
#define AT_MOST_ONE(value) ((value) < 1.0f ? (value) : 1.0f)

// which of a prophet's own units: two of the calamities are for one
#define TAKE_OWN(own, result) \
    result = 0.0f; \
    if (best.size() > 0) { \
        own = best.begin()->second; \
        result = best.begin()->first; \
        FUN_00408794(own); \
    }
