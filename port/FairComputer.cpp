#include "FairComputer.h"

#include "../src/ee/EEAIFOUnitSelectionScreener.h"
#include "../src/ee/EEAIContinentManager.h"
#include "../src/ee/EEWorldTable.h"
#include "../src/ee/EECPBuildManager.h"
#include "../src/ee/EECPCivilizationManager.h"
#include "../src/ee/EECPResearchManager.h"
#include "../src/ee/EECPResourceCenter.h"
#include "../src/ee/EECPResourceManager.h"
#include "../src/ee/EECPUnitManager.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEComputerPlayer.h"
#include "../src/ee/EEGameState.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EEUGBuildRepair.h"
#include "../src/ee/EEUGGather.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/EEUnitClassUpgrade.h"
#include "../src/ee/EEWorld.h"
#include "../src/ee/UnitAIWords.h"
#include "../src/ee/UnitClassRows.h"

#include <algorithm>
#include <deque>
#include <map>
#include <vector>

enum {
    kFirstCitizens = 8,                 // until there are so many, nothing else is bought
    kCitizensForEpoch = 14,             // and so many before it saves for an epoch
    kGatherersEach = 22,                // the row of dbworld: how many may gather from one resource
    kGatherEvery = 2000,                // milliseconds
    kFeedCapitol = 16,                  // who bring as much food as the citizens cost that a capitol trains, two at a time
    kCitizensForHouses = 20,
    kCitizensForSoldiers = 8,
    kCarriers = 3,                      // who have far to go, for a settlement
    kSoldiersAtOnce = 2,
    kSoldiersToAttack = 8,              // and 4 more each epoch
    kForSoldiers = 3,
    kCitizensForScout = 10,
    kBuilders = 2,                      // at a site
    kClassFishingBoat = 22,
    kFamilyAnimal = 17
};

static S32 Least(S32 a, S32 b) { return a < b ? a : b; }
static S32 Most(S32 a, S32 b) { return a > b ? a : b; }

typedef S32 Costs[kResourceCount];

static void Add(Costs &to, EETechTreeNode *node, S32 object, S32 count)
{
    if (node == NULL)
        return;
    for (U32 i = kFood; i < kResourceCount; i++)
        to[i] += node->FUN_005be8b4(i, object, 1.0f) * count;
}

static EETechTreeNode *NodeOf(EEComputerPlayer &player, U32 unitClass)
{
    return player.GetTechTree()->FUN_004019a1(EEUnitClass::GetTechOf(unitClass));
}

static S32 CountCitizens(EEComputerPlayer &player) { return player.mCivilization->mUnits->FUN_0048f819(); }

static S32 CountSoldiers(EEComputerPlayer &player) { return player.mCivilization->mUnits->FUN_0048f84e(true, false); }

S32 FairCitizens(EEComputerPlayer &player)
{
    static const S32 kMost[] = { 30, 50, 70 };      // by the difficulty
    static const S32 kAtFirst[] = { 18, 24, 28 };   // as many as it wants in the first epoch
    S32 limit = player.FUN_00556ebc(0);
    S32 forEpoch = kAtFirst[Least(player.mDifficulty, 2u)] + 12 * player.GetTechTree()->GetCurrentEpoch();       // then it's the next epoch's turn
    return Least(Least(limit * 55 / 100, kMost[Least(player.mDifficulty, 2u)]), forEpoch);
}

// The next epoch, once all that it requires is there
static EETechTreeEpoch *GetNextEpoch(EEComputerPlayer &player)
{
    EETechTree *tree = player.GetTechTree();
    S32 epoch = tree->GetCurrentEpoch();
    if (epoch >= EEWorld::DAT_00918300.mOptions.mEndingEpoch)
        return NULL;
    EETechTreeEpoch *next = tree->GetEpoch(epoch + 1);
    return next->FUN_005bd681() >= next->GetField_fc() ? next : NULL;
}

// The soldiers of its enemies that it knows of
static S32 CountKnownEnemies(EEComputerPlayer &player)
{
    S32 count = 0;
    for (std::map<U32, U32>::iterator at = player.mLastSeen.begin(); at != player.mLastSeen.end(); ++at) {
        EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((*at).first);
        if (unit != NULL && unit->mPlayer != NULL && player.IsEnemy((EEPlayer *)unit->mPlayer) && unit->mHitPoints > 0
            && !unit->GetClass()->Slot54() && !unit->GetClass()->GetIsCitizen() && unit->GetClass()->mAttack > 0)
            count++;
    }
    return count;
}

static S32 WantedSoldiers(EEComputerPlayer &player)
{
    S32 citizens = CountCitizens(player);
    if (citizens < kCitizensForSoldiers)
        return 0;
    return Most(2 + (citizens - kCitizensForSoldiers) / 3 + 5 * player.GetTechTree()->GetCurrentEpoch(), CountKnownEnemies(player) + 2);
}

static bool IsSaving(EEComputerPlayer &player)
{
    return CountCitizens(player) >= kCitizensForEpoch && !player.mCivilization->mIsAdvancing && GetNextEpoch(player) != NULL;
}

bool FairMayAdvance(EECPCivilizationManager &civilization)
{
    EEComputerPlayer &player = *civilization.mPlayer;
    if (CountCitizens(player) < kCitizensForEpoch)
        return false;
    EETechTreeEpoch *next = GetNextEpoch(player);
    if (next == NULL)
        return true;                                // what it requires is to be built or researched
    Costs costs = { 0 };
    Add(costs, next, kCapitol, 1);
    for (U32 i = kFood; i < kResourceCount; i++)
        if (player.GetResource(i) < costs[i])
            return false;
    return true;
}

bool FairMayAttack(EEComputerPlayer &player)
{
    S32 soldiers = CountSoldiers(player);
    return soldiers >= kSoldiersToAttack + 4 * player.GetTechTree()->GetCurrentEpoch()
        && soldiers * 5 >= CountKnownEnemies(player) * 6;
}

// What it can make now and what is worth most: how long one stands and what it does in that time, for the price
// (isNow), or could if it built what it's made in
static U32 ChooseSoldier(EEComputerPlayer &player, bool isNow)
{
    EEAIFOFavoriteUnitScreener screener(&player, false, true, false, player.GetTechTree()->GetCurrentEpoch(), 3);
    EECPUnitManager &units = *player.mCivilization->mUnits;
    U32 chosen = 0;
    S32 best = 0;
    for (U32 i = 0; i < kUnitClassCount; i++) {
        EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];
        if (unitClass == NULL || !unitClass->mInGame || !screener.FUN_0042d99d(unitClass))
            continue;
        EETechTreeNode *node = NodeOf(player, i);
        EEUnitClassUpgrade *upgrade = player.mUpgrades[i];
        if (node == NULL || upgrade == NULL || (isNow && units.FUN_0048f885(node->FUN_0042e31f(0)) == 0))
            continue;
        Costs costs = { 0 };
        Add(costs, node, node->FUN_0042e31f(0), 1);
        S32 price = 0;
        bool isThere = true;
        for (U32 j = kFood; j < kResourceCount; j++) {
            price += costs[j];
            if (j != kFood && player.GetResource(j) < costs[j])
                isThere = false;
        }
        // fewer of what there is much of already: the other side would only need one answer
        S32 worth = (S32)upgrade->mAttack * (S32)(upgrade->mHitPoints / 10) * 100 / Most(price, 10) / (S32)(units.FUN_0048f885(i) + 4);
        if (isThere)
            worth *= 2;
        if (worth > best) {
            best = worth;
            chosen = i;
        }
    }
    return chosen;
}

// What it has to build first to have soldiers at all, or 0
static U32 GetFirstSoldiersBuilding(EEComputerPlayer &player)
{
    if (WantedSoldiers(player) == 0 || ChooseSoldier(player, true) != 0)
        return 0;
    U32 soldier = ChooseSoldier(player, false);
    U32 building = soldier != 0 ? NodeOf(player, soldier)->FUN_0042e31f(0) : 0;
    return building != 0 && !player.mCivilization->mUnits->FUN_0048eb1f(building) ? building : 0;
}

// What the next soldier costs, if there are too few and somewhere to train one
static bool NeedsSoldier(EEComputerPlayer &player, Costs &costs)
{
    if (CountSoldiers(player) >= WantedSoldiers(player))
        return false;
    U32 chosen = ChooseSoldier(player, true);
    if (chosen == 0)
        return false;
    EETechTreeNode *node = NodeOf(player, chosen);
    Add(costs, node, node->FUN_0042e31f(0), 1);
    return true;
}

bool FairMayBuy(EEComputerPlayer &player, EETechTreeNode &node)
{
    U32 id = node.mData->mId;
    if (id < (U32)kEpochCount)
        return true;
    S32 object = node.mData->mMakesObject ? node.mData->mObject : 0;
    if (object == kCitizen || object == kFemaleCitizen) {
        // the soldier first, if food is all that he still needs
        Costs soldier = { 0 };
        if (!NeedsSoldier(player, soldier))
            return true;
        for (U32 i = kWood; i < kResourceCount; i++)
            if (player.GetResource(i) < soldier[i])
                return true;
        return player.GetResource(kFood) >= soldier[kFood] + 50;
    }
    S32 citizens = CountCitizens(player);
    // the wood for it isn't spent on other things
    Costs kept = { 0 };
    U32 first = GetFirstSoldiersBuilding(player);
    if (first != 0 && first != (U32)object)
        Add(kept, NodeOf(player, first), 0, 1);
    Costs costs = { 0 };
    Add(costs, &node, object, 1);
    if (object == kSettlement || first == (U32)object && first != 0) {
        for (U32 i = kFood; i < kResourceCount; i++)
            if (costs[i] > 0 && player.GetResource(i) < costs[i] + kept[i])
                return false;
        return true;
    }
    EEUnitClass *made = object != 0 ? EEUnitClass::DAT_009418a0[object] : NULL;
    if (made != NULL && !made->Slot54() && made->mAttack <= 0 && player.mTechTree->GetCurrentEpoch() == 0)
        return citizens >= kCitizensForScout;       // a scout: it can't gather where it hasn't been
    bool isInDanger = player.mUnknownef7 || player.mUnknownef8;
    if (citizens < kFirstCitizens && !isInDanger)
        return false;
    if (object == kHouse && citizens < kCitizensForHouses)
        return false;
    bool isSoldier = object != 0 && EEUnitClass::DAT_009418a0[object] != NULL && !EEUnitClass::DAT_009418a0[object]->Slot54();
    if (citizens < FairCitizens(player) && !(isSoldier && CountSoldiers(player) < WantedSoldiers(player)))
        Add(kept, NodeOf(player, kCitizen), kCapitol, 1);
    if (!isSoldier && first == 0)
        NeedsSoldier(player, kept);
    bool isBuilding = object != 0 && EEUnitClass::DAT_009418a0[object] != NULL && EEUnitClass::DAT_009418a0[object]->Slot54();
    if (!isBuilding && !isInDanger && IsSaving(player) && (object == 0 || CountSoldiers(player) >= WantedSoldiers(player)))
        Add(kept, GetNextEpoch(player), kCapitol, 1);
    for (U32 i = kFood; i < kResourceCount; i++)
        if (costs[i] > 0 && player.GetResource(i) < costs[i] + kept[i])
            return false;
    return true;
}

// What it is to have in the next minutes
static void Plan(EEComputerPlayer &player, Costs &needs)
{
    EECPCivilizationManager &civilization = *player.mCivilization;
    S32 citizens = CountCitizens(player);
    EETechTree *tree = player.GetTechTree();

    if (citizens < kFirstCitizens)
        return;
    Add(needs, NodeOf(player, kSettlement), 0, 1);
    U32 left = 2;                                   // the first buildings that wait
    for (S32 epoch = 0; epoch <= tree->GetCurrentEpoch() && left > 0; epoch++) {
        std::deque<QueuedBuilding> &queue = civilization.mBuild->mToBuild[epoch];
        for (size_t i = 0; i < queue.size() && left > 0; i++, left--)
            Add(needs, NodeOf(player, queue[i].first), 0, 1);
    }
    if (IsSaving(player))
        Add(needs, GetNextEpoch(player), kCapitol, 1);
    Costs soldier = { 0 };
    if (NeedsSoldier(player, soldier)) {
        S32 count = Least(WantedSoldiers(player) - CountSoldiers(player), 5);
        for (U32 i = kFood; i < kResourceCount; i++)
            needs[i] += soldier[i] * count;
    }
    left = 1;
    for (S32 epoch = 0; epoch <= tree->GetCurrentEpoch() && left > 0; epoch++)
        if (!civilization.mResearch->mToResearch[epoch].empty()) {
            Add(needs, tree->FUN_004019a1(civilization.mResearch->mToResearch[epoch].front()), 0, 1);
            left--;
        }
}

// A bush with a free place on a tile it has explored, the nearest to one of its drop-offs, however far
static EEUnit *FindFarFood(EECPCivilizationManager &civilization, EEComplexUnit *citizen)
{
    EEComputerPlayer &player = *civilization.mPlayer;
    EEUnit *best = NULL;
    S32 least = 0;
    for (U32 i = 0; i < player.FUN_0046bf56(); i++) {
        EECPResourceCenter *area = player.FUN_0043142d(i);
        for (size_t j = 0; j < area->mResources.size(); j++) {
            EEUnit *food = area->mResources[j];
            if (food->GetClass()->mIndex != kForage || food->mResourceAmount <= 0 || !player.Knows(food)
                || DAT_00917bc8.FUN_0041e111(food) != DAT_00917bc8.FUN_0041e111(citizen)
                || EEWorld::DAT_00918300.FUN_0052e5f7(food) >= DAT_00917bb0.GetField_10(kGatherersEach)
                || civilization.mBuild->GetIsDangerous(food))
                continue;
            EEComplexUnit *dropOff = civilization.mResources->FUN_0048c4d0(food);
            if (dropOff == NULL)
                continue;
            S32 distance = food->GetTilePoint().DistanceToSquared(dropOff->GetTilePoint());
            if (best == NULL || distance < least) {
                best = food;
                least = distance;
            }
        }
    }
    return best;
}

// A settlement where most of its citizens have far to carry, one at a time
static void BuildDropOffs(EECPCivilizationManager &civilization)
{
    EEComputerPlayer &player = *civilization.mPlayer;
    EECPBuildManager &build = *civilization.mBuild;
    if (CountCitizens(player) < kFirstCitizens || build.FUN_00465640(kSettlement))
        return;
    std::map<EECPResourceCenter *, U32> carriers;
    S32 far = player.mDropOffDistance * player.mDropOffDistance;
    for (U32 resource = kFood; resource < kResourceCount; resource++) {
        std::deque<EEComplexUnit *> &gatherers = civilization.mResources->mGatherers[resource];
        for (size_t i = 0; i < gatherers.size(); i++) {
            EEUGGather *gather = dynamic_cast<EEUGGather *>(gatherers[i]->mCurrentGoal);
            EEUnit *target = gather != NULL ? gather->GetResourceTarget() : NULL;
            if (target == NULL || target->mResource == kWood || target->GetClass()->mFamily == kFamilyAnimal)
                continue;
            EEComplexUnit *dropOff = civilization.mResources->FUN_0048c4d0(target);
            EECPResourceCenter *area = player.FUN_0043143d(target);
            if (area != NULL && (dropOff == NULL || dropOff->FUN_00489d06(target) > far))
                carriers[area]++;
        }
    }
    U32 most = kCarriers - 1;
    U2DPoint<S32> place;
    for (U32 i = 0; i < player.FUN_0046bf56(); i++) {       // in their order, not that of their addresses
        EECPResourceCenter *area = player.FUN_0043142d(i);
        std::map<EECPResourceCenter *, U32>::iterator at = carriers.find(area);
        U2DPoint<S32> tile;
        if (at != carriers.end() && (*at).second > most && area->FUN_004874f6(kSettlement, tile)) {
            most = (*at).second;
            place = tile;
        }
    }
    if (most >= kCarriers)
        build.mToBuild[0].push_front(QueuedBuilding(kSettlement, place));
}

// A place for one more, the best there is
static EEUnit *FindPlace(EECPResourceManager &resources, U32 resource, EEComplexUnit *citizen)
{
    std::vector<EEUnit *> found;
    EEUnit *place = NULL;
    switch (resource) {
    case kFood:
        if ((place = resources.FUN_0048bba8(true, true, citizen)) != NULL)
            return place;
        resources.FUN_0048bfd0(1, found);           // a farm
        if (!found.empty())
            return found[0];
        resources.FUN_0048ba3b(1, true, found);     // an animal
        if (!found.empty())
            return found[0];
        if ((place = resources.FUN_0048bba8(false, true, citizen)) != NULL)
            return place;
        if ((place = resources.FUN_0048bba8(false, false, citizen)) != NULL)
            return place;
        resources.FUN_0048ba3b(1, false, found);
        return found.empty() ? FindFarFood(*resources.mCivilization, citizen) : found[0];
    case kWood:
        return resources.FUN_0048c060(1, citizen);
    default:
        return resources.FUN_0048c204(resource, citizen, false);
    }
}

static bool IsIdle(EEComplexUnit *unit) { return unit->IsIdle() && unit->mCitizenBuildQueue.size() == 0; }

// The citizens without work. Those who are on their way to nowhere or were drawn to a site that has its builders are, too.
static void FindFree(EECPCivilizationManager &civilization, std::vector<EEComplexUnit *> &free)
{
    EECPResourceManager &resources = *civilization.mResources;
    std::vector<EEComplexUnit *> citizens;
    std::map<U32, U32> builders;                    // by the numbers of the sites
    civilization.mUnits->FUN_0048f725(citizens);
    for (size_t i = 0; i < citizens.size(); i++) {
        EEComplexUnit *unit = citizens[i];
        EEUnitGoal *goal = unit->mCurrentGoal;
        if (unit->mHitPoints <= 0 || unit->mUnknown341 || unit->mUnknown33b || unit->mTileX == kOffTheMap
            || unit->mUnknown1d8 != NULL || unit->GetClass()->mClassType == kClassFishingBoat)
            continue;
        if (EEUGGather *gather = dynamic_cast<EEUGGather *>(goal)) {
            EEUnit *target = gather->GetResourceTarget();
            if (target != NULL) {
                std::deque<EEComplexUnit *> &its = resources.mGatherers[target->mResource];
                if (std::find(its.begin(), its.end(), unit) == its.end()) {
                    resources.FUN_0048b662(unit);
                    resources.FUN_0048a4ec(unit, target->mResource);
                }
            }
            continue;
        }
        bool isFree = IsIdle(unit);
        if (EEUGBuildRepair *build = dynamic_cast<EEUGBuildRepair *>(goal))
            isFree = build->GetTargetUnit() != NULL && ++builders[build->GetTargetUnit()->mUnitID] > kBuilders;
        else if (goal != NULL && goal->mKind == kGoalLocation)
            isFree = true;
        if (!isFree)
            continue;
        if (!IsIdle(unit)) {
            unit->FUN_005e9664(0);
            unit->EnterState(kStateIdle);
        }
        if (IsIdle(unit)) {
            resources.FUN_0048b662(unit);
            resources.FUN_0048a4ec(unit, 0);
            free.push_back(unit);
        }
    }
}

static void TrainSoldiers(EECPCivilizationManager &civilization)
{
    EEComputerPlayer &player = *civilization.mPlayer;
    EECPUnitManager &units = *civilization.mUnits;
    S32 wanted = WantedSoldiers(player);
    if (wanted == 0)
        return;
    U32 chosen = ChooseSoldier(player, true);
    if (chosen == 0) {
        U32 building = GetFirstSoldiersBuilding(player);
        if (building != 0 && !civilization.mBuild->FUN_00465640(building))
            civilization.mBuild->FUN_0046802d(building, false, true);
        return;
    }
    // not those that wait for a building that it doesn't have
    S32 queued = 0;
    for (U32 epoch = 0; epoch < kEpochCount; epoch++)
        for (size_t i = 0; i < units.mToTrain[epoch].size(); i++) {
            U32 unitClass = units.mToTrain[epoch][i].mUnitClass;
            EETechTreeNode *node = NodeOf(player, unitClass);
            if (unitClass != kCitizen && unitClass != kFemaleCitizen && node != NULL && units.FUN_0048f885(node->FUN_0042e31f(0)) > 0)
                queued += units.mToTrain[epoch][i].mCount;
        }
    if (queued < kSoldiersAtOnce && CountSoldiers(player) + queued < wanted)
        units.FUN_0048fb70(chosen, 1, 0, 0);
}

void FairGather(EECPCivilizationManager &civilization, U32 time)
{
    EECPResourceManager &resources = *civilization.mResources;
    EEComputerPlayer &player = *civilization.mPlayer;
    if (time < resources.mGatherTime)
        return;
    resources.mGatherTime = time + kGatherEvery;

    resources.FUN_0048b705();
    std::vector<EEComplexUnit *> free;
    FindFree(civilization, free);

    TrainSoldiers(civilization);
    BuildDropOffs(civilization);

    Costs needs = { 0 };
    Plan(player, needs);
    S32 all = 0, total = 0;
    for (U32 i = kFood; i < kResourceCount; i++) {
        needs[i] = Most(needs[i] - player.GetResource(i), 0);
        total += needs[i];
        all += resources.mGatherers[i].size();
    }
    all += free.size();
    if (total == 0) {                               // all is there: some of each, for what comes next
        static const S32 kUsual[kResourceCount] = { 0, 0, 40, 20, 10, 15, 15 };
        for (U32 i = kFood; i < kResourceCount; i++)
            total += needs[i] = kUsual[i];
    }
    // first some for each thing that the next soldier or where he comes from still needs, as little as it is
    S32 citizens = all;
    S32 least[kResourceCount] = { 0 };
    Costs soldier = { 0 };
    U32 first = GetFirstSoldiersBuilding(player);
    if (first != 0)
        Add(soldier, NodeOf(player, first), 0, 1);
    if (citizens >= kCitizensForSoldiers && (first != 0 || NeedsSoldier(player, soldier))) {
        S32 more = first != 0 ? 1 : Least((WantedSoldiers(player) - CountSoldiers(player)) / 3, citizens / 6);
        for (U32 i = kWood; i < kResourceCount; i++)
            if (soldier[i] * (first != 0 ? 1 : 3) > player.GetResource(i) && all > citizens / 2)
                all -= least[i] = Least(kForSoldiers + more, all - citizens / 2);
    }
    // then those who feed the next citizens, one after the other, then the others by what is missing
    S32 feeding = CountCitizens(player) < FairCitizens(player)
        ? Least(citizens < kFirstCitizens ? citizens : Least(citizens * 2 / 3, all), kFeedCapitol) : 0;
    all -= feeding;
    // and most of the others for the next epoch until it's paid: what is missing for it shrinks, while the buildings that wait
    // always need more
    Costs epoch = { 0 };
    S32 forEpoch[kResourceCount] = { 0 };
    if (IsSaving(player)) {
        Add(epoch, GetNextEpoch(player), kCapitol, 1);
        S32 missing = 0;
        for (U32 i = kFood; i < kResourceCount; i++)
            missing += epoch[i] = Most(epoch[i] - player.GetResource(i), 0);
        S32 saving = all * 3 / 4;
        for (U32 i = kFood; i < kResourceCount && missing > 0; i++)
            all -= forEpoch[i] = epoch[i] * saving / missing;
    }
    for (U32 i = kFood; i < kResourceCount; i++) {
        resources.mNeeded[i] = needs[i];
        resources.mWanted[i] = Most((needs[i] * all + total - 1) / total, least[i]) + forEpoch[i] + (i == kFood ? feeding : 0);
    }
    // one a time goes over from where most are too many
    if (free.empty()) {
        U32 from = 0;
        S32 most = 1;
        bool isMissing = false;
        for (U32 i = kFood; i < kResourceCount; i++) {
            S32 over = (S32)resources.mGatherers[i].size() - (S32)resources.mWanted[i];
            if (over > most) {
                most = over;
                from = i;
            }
            if (over < 0)
                isMissing = true;
        }
        if (from != 0 && isMissing) {
            std::deque<EEComplexUnit *> &gatherers = resources.mGatherers[from];
            for (size_t i = 0; i < gatherers.size(); i++)
                if (gatherers[i]->mResourceAmount == 0 && gatherers[i]->mCitizenBuildQueue.size() == 0
                    && gatherers[i]->GetClass()->mClassType != kClassFishingBoat) {
                    free.push_back(gatherers[i]);
                    break;
                }
        }
    }
    for (size_t i = 0; i < free.size(); i++) {
        bool isTried[kResourceCount] = { false };
        for (;;) {
            U32 to = 0;
            S32 most = -1000;
            for (U32 each = kFood; each < kResourceCount; each++) {
                S32 missing = (S32)resources.mWanted[each] - (S32)resources.mGatherers[each].size();
                if (!isTried[each] && missing > most) {
                    most = missing;
                    to = each;
                }
            }
            if (to == 0)
                break;
            isTried[to] = true;
            if (EEUnit *place = FindPlace(resources, to, free[i])) {
                resources.FUN_0048c81c(free[i], place, NULL);
                break;
            }
        }
    }
}
