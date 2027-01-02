#include "EECPAttackCommander.h"

#include "../lle/FSFile.h"
#include "EEAIContinentManager.h"
#include "EECPCombatStrategy.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EETechTree.h"
#include "EEWorld.h"

const U32 kCleanupPause = 45000;        // ms between two looks for groups that are done
const S32 kUpdatedLeast = 35;           // it goes on until it has updated so many units

// (our name) not one that guards a continent
inline bool IsFree(EECPAttackGroup *group) { return group != NULL && group->mContinent == 0; }

EECPAttackCommander::EECPAttackCommander(EEComputerPlayer *player, EECPPersonnel *personnel,
                                         EECPIntelligence *intelligence)
{
    mPlayer = player;
    mPersonnel = personnel;
    mIntelligence = intelligence;
    mNextCleanup = 0;
    mUnknown28 = 0;
    mUpdatedLeast = kUpdatedLeast;
    mUnknown38 = 0;
    mUpdated = 0;
    mUnknown34 = 0;
}

EECPAttackCommander::~EECPAttackCommander()
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        delete mGroups[i];
}

bool EECPAttackCommander::FUN_00450dc2(EEComplexUnit *from, EEComplexUnit *unit)
{
    bool isTaken = false;

    for (S32 i = mGroups.size() - 1; i >= 0; i--) {
        isTaken = mGroups[i]->FUN_00453cf1(from, unit);
        if (isTaken)
            break;
    }
    return isTaken;
}

bool EECPAttackCommander::FUN_00450e07(EEComplexUnit *unit)
{
    EEAIContinent *continent;
    bool isTaken = false;

    if (unit->mUnknown1d8 == NULL)
        continent = DAT_00917bc8.FUN_0042c49a(unit);
    else
        continent = DAT_00917bc8.FUN_0042c49a(unit->mUnknown1d8);
    if (continent != NULL && !mPlayer->mUnknown467) {
        for (S32 i = mGroups.size() - 1; i >= 0; i--)
            if (mGroups[i]->mContinent == continent->GetNumber() && mGroups[i]->FUN_0040dd91() > 0) {
                isTaken = mGroups[i]->FUN_00453e10(unit);
                if (isTaken)
                    break;
            }
        if (!isTaken) {
            EECPAttackGroup *group = new EECPAttackGroup(this);

            group->mContinent = continent->GetNumber();
            isTaken = group->FUN_00453e10(unit);
            if (isTaken)
                mGroups.push_back(group);
            else
                delete group;
        }
    }
    return isTaken;
}

EECPAttackGroup *EECPAttackCommander::FUN_00450f36(const EECPAGTask &task, S32 kind)
{
    EECPCombatStrategy strategy;
    EECPUnitRequirement requirement;
    std::vector<U32> units;
    EECPAttackGroup *group = new EECPAttackGroup(this);

    group->mTask = task;
    strategy.mKind = kind;
    switch (kind) {
    case kStrategyAttack:
    case kStrategyDefense:
    case 2:
        strategy.FUN_00473ca7();
        strategy.mUsesFavorites = true;
        strategy.mKind = kind;
        requirement.Clear();
        requirement.mKind = kUnitsSpecial;
        strategy.FUN_0049740f().push_back(requirement);
        requirement.Clear();
        requirement.mKind = kUnitsCounter;
        strategy.FUN_0049740f().push_back(requirement);
        break;
    case 3:
        strategy.FUN_00473ca7();
        strategy.mUsesFavorites = true;
        strategy.mKind = kind;
        requirement.Clear();
        requirement.mKind = kUnitsSpecified;
        strategy.FUN_0049740f().push_back(requirement);
        break;
    default:
        strategy.FUN_00473ca7();
        strategy.mUsesFavorites = true;
        strategy.mKind = kind;
        requirement.Clear();
        requirement.mKind = kUnitsSpecial;
        strategy.FUN_0049740f().push_back(requirement);
        requirement.Clear();
        requirement.mKind = kUnitsCounter;
        strategy.FUN_0049740f().push_back(requirement);
        break;
    }
    group->FUN_00456077(strategy, units);
    if (!group->FUN_004518a2()) {
        mGroups.push_back(group);
    } else {
        delete group;
        group = NULL;
    }
    return group;
}

EECPAttackGroup *EECPAttackCommander::FUN_0045106c(const EECPAGTask &task, const EECPCombatStrategy &from,
                                                   const std::vector<U32> &units)
{
    EECPCombatStrategy strategy(from);
    EECPAttackGroup *group = new EECPAttackGroup(this);

    group->mTask = task;
    group->FUN_00456077(strategy, units);
    if (!group->FUN_004518a2()) {
        mGroups.push_back(group);
    } else {
        delete group;
        group = NULL;
    }
    return group;
}

void EECPAttackCommander::FUN_004510f2(EEPlayer *player, bool isGone)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        mGroups[i]->FUN_00454b90(player, isGone);
    FUN_0045113f(mNextCleanup);
}

void EECPAttackCommander::FUN_0045113f(U32 time)
{
    std::deque<EECPAttackGroup *>::iterator at = mGroups.begin();

    while (at != mGroups.end())
        if ((*at)->FUN_004518a2()) {
            EECPAttackGroup *group = *at;

            at = mGroups.erase(at);
            delete group;
        } else {
            ++at;
        }
    mNextCleanup = time + kCleanupPause;
}

void EECPAttackCommander::FUN_004511ce()
{
    // they go when they are no more its own
    std::deque<EECPAttackGroup *> groups;

    groups.insert(groups.begin(), mGroups.begin(), mGroups.end());
    mGroups.clear();
    for (S32 i = groups.size() - 1; i >= 0; i--)
        delete groups[i];
    groups.clear();
}

EECPAttackSubGroup *EECPAttackCommander::FUN_0045125d(EEComplexUnit *unit)
{
    EECPAttackSubGroup *found = NULL;

    for (S32 i = mGroups.size() - 1; i >= 0 && found == NULL; i--)
        found = mGroups[i]->FUN_00455834(unit);
    return found;
}

S32 EECPAttackCommander::FUN_0045129e(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        mGroups[i]->FUN_0045587e(unit, groups);
    return groups.size();
}

EECPAttackSubGroup *EECPAttackCommander::FUN_004512f3(U32 number)
{
    EECPAttackSubGroup *found = NULL;

    for (S32 i = mGroups.size() - 1; i >= 0 && found == NULL; i--)
        found = mGroups[i]->FUN_00455944(number);
    return found;
}

void EECPAttackCommander::FUN_00451334(std::vector<EEComplexUnit *> &units)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (mGroups[i]->mContinent == 0)
            mGroups[i]->FUN_004558cd(units);
}

bool EECPAttackCommander::FUN_00451391(EEComplexUnit *unit)
{
    bool isGuard = false;

    for (S32 i = mGroups.size() - 1; i >= 0; i--) {
        isGuard = mGroups[i]->FUN_00455a16(unit);
        if (isGuard)
            break;
    }
    return isGuard;
}

S32 EECPAttackCommander::FUN_004513d3(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    S32 result = file.Read(count);

    if (result == 0) {
        mGroups.resize(count);
        for (U32 i = 0; i < count; i++) {
            mGroups[i] = new EECPAttackGroup(this);
            if (result == 0)
                result = mGroups[i]->FUN_00455a2f(major, minor, file);
        }
        if (result == 0)
            result = file.Read(mUnknown28);
    }
    return result;
}

void EECPAttackCommander::FUN_004514a5()
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        mGroups[i]->FUN_00456154();
}

void EECPAttackCommander::FUN_004514de(std::vector<EEReplacedUnit> &units)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        for (S32 j = units.size() - 1; j >= 0; j--) {
            EEReplacedUnit &unit = units[j];
            EEComplexUnit *&from = units[j].mFrom;

            mGroups[i]->FUN_004570a3(from, unit.mTo);
        }
}

bool EECPAttackCommander::FUN_00451557(EEUnit *unit)
{
    bool isFound = false;

    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (mGroups[i]->mContinent != 0) {
            isFound = mGroups[i]->FUN_0045636d(unit);
            if (isFound)
                break;
        }
    return isFound;
}

S32 EECPAttackCommander::FUN_004515c0(U32 major, U32 minor)
{
    S32 result = 0;

    for (U32 i = 0; i < mGroups.size(); i++)
        if (result == 0)
            result = mGroups[i]->FUN_004563d1(major, minor);
    return result;
}

S32 EECPAttackCommander::FUN_0045160b(U32 major, U32 minor, FSFile &file)
{
    U32 count = mGroups.size();
    S32 result = file.Write(count);

    if (result == 0) {
        for (U32 i = 0; i < mGroups.size(); i++)
            if (result == 0)
                result = mGroups[i]->FUN_00456d76(major, minor, file);
        if (result == 0)
            result = file.Write(mUnknown28);
    }
    return result;
}

bool EECPAttackCommander::FUN_00451684(EEUnit *unit)
{
    bool hasLeft = false;

    for (S32 i = mGroups.size() - 1; i >= 0; i--) {
        hasLeft = mGroups[i]->FUN_004570e5(unit);
        if (hasLeft)
            break;
    }
    return hasLeft;
}

void EECPAttackCommander::FUN_004516c6(U32 time)
{
    EECPAttackGroup *group = NULL;
    S32 count = mGroups.size();
    S32 done = 0;
    S32 share = mGroups.size() / EEWorld::DAT_00918300.mPlayerCount;

    mUpdated = 0;
    // each time a share of them, in turn, and more until enough units were
    while (done < count && (mUpdated < mUpdatedLeast || done < share)) {
        group = mGroups.front();
        group->FUN_0045717d(time);
        mGroups.push_back(group);
        mGroups.pop_front();
        done++;
    }
    if (mPlayer->mFirstUnit == NULL || mPlayer->mUnknown467 || mNextCleanup < time)
        FUN_0045113f(time);
}

bool EECPGroupScreen::FUN_0046f015(EECPAttackSubGroup *group)
{
    EETechTreeNode *node;
    bool isFit;

    if (group->FUN_00409870() != 0 && group->mState != kGroupState2006 && group->mRole != kRoleAttack
        && (!group->mTask.mUnknown30 || group->mTask.mUnknown2c != 3)) {
        isFit = true;
    } else {
        isFit = false;
        // one that does what it was told to, but not about a wonder
        if (group->mTask.mUnknown2c == 3 && group->FUN_00409870() != 0 && group->mRole != kRoleAttack
            && (group->mTask.mTarget == NULL || (node = group->mTask.mTarget->FUN_0040dce7()) == NULL
                || node->mData->mKind != kTechWonder))
            isFit = true;
    }
    if (isFit)
        switch (group->mKind) {
        case kSubGroupLand:
            isFit = mWithLand;
            break;
        case kSubGroupSea:
        case kSubGroupSubmarine:
            isFit = mIsNearWater && mWithSea;
            break;
        case kSubGroupAir:
            isFit = mWithAir;
            break;
        case kSubGroupSeaTransport:
        case kSubGroupAirTransport:
            isFit = false;
            break;
        case kSubGroupHelicopter:
            isFit = mWithLand || mWithAir;
            break;
#ifdef PORT
        case kSubGroupSpace:
        case kSubGroupSpaceFighter:
            isFit = mIsNearSpace;
            break;
        case kSubGroupSpaceTransport:
            isFit = false;
            break;
#endif
        }
    return isFit;
}

void EECPAttackCommander::FUN_004737e7(std::vector<EECPAttackSubGroup *> &groups, EECPCountScreen &screen)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (IsFree(mGroups[i]))
            mGroups[i]->FUN_00473a06(groups, screen);
}

void EECPAttackCommander::FUN_0047384b(std::vector<EECPAttackSubGroup *> &groups, EECPGroupScreen &screen)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (IsFree(mGroups[i]))
            mGroups[i]->FUN_00473a8c(groups, screen);
}

void EECPAttackCommander::FUN_004738d6(std::vector<EECPAttackSubGroup *> &groups, EECPWonderScreen &screen)
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (mGroups[i] != NULL)
            mGroups[i]->FUN_00473ad9(groups, screen);
}

void EECPAttackGroup::FUN_00473a06(std::vector<EECPAttackSubGroup *> &groups, EECPCountScreen &screen)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (screen.FUN_00473a53(mSubGroups[i]))
            groups.push_back(mSubGroups[i]);
}

bool EECPCountScreen::FUN_00473a53(EECPAttackSubGroup *group)
{
    return group->FUN_00409870() > 0 && group->mState != kGroupState2006 && group->mTask.mUnknown30
        && group->mTask.mUnknown28 == 10;
}

void EECPAttackGroup::FUN_00473a8c(std::vector<EECPAttackSubGroup *> &groups, EECPGroupScreen &screen)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (screen.FUN_0046f015(mSubGroups[i]))
            groups.push_back(mSubGroups[i]);
}

void EECPAttackGroup::FUN_00473ad9(std::vector<EECPAttackSubGroup *> &groups, EECPWonderScreen &screen)
{
    for (S32 i = mSubGroups.size() - 1; i >= 0; i--)
        if (screen.FUN_00473b26(mSubGroups[i]))
            groups.push_back(mSubGroups[i]);
}

bool EECPWonderScreen::FUN_00473b26(EECPAttackSubGroup *group)
{
    EETechTreeNode *node;
    bool isFit;

    if (!(group->mTask.mUnknown30 && group->mTask.mUnknown2c == 3)) {
        isFit = true;
    } else {
        isFit = false;
        // not one that is on its way to a wonder already
        if (group->mTask.mTarget == NULL || (node = group->mTask.mTarget->FUN_0040dce7()) == NULL
            || node->mData->mKind != kTechWonder)
            isFit = true;
    }
    if (isFit)
        switch (group->mKind) {
        case kSubGroupSea:
            isFit = mIsNearWater;
            break;
#ifdef PORT
        case kSubGroupSpace:
            isFit = mIsNearSpace;
            break;
        case kSubGroupSpaceTransport:
#endif
        case kSubGroupSeaTransport:
        case kSubGroupAirTransport:
            isFit = false;
            break;
        }
    return isFit;
}
