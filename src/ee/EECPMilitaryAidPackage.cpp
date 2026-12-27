#include "EECPMilitaryAidPackage.h"

#include "../lle/FSFile.h"
#include "EECPAttackCommander.h"
#include "EECPAttackSubGroup.h"
#include "EECPCombatManager.h"
#include "EECPDefenseCommander.h"
#include "EECPILocation.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EETown.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <map>

// calls that take from what the compiler inlines in the rest of a function
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

// ms from an update to the next (our names)
const U32 kPauseAtEase = 35000;
const U32 kPauseDefends = 20000;
const U32 kPauseUnknown2 = 25000;
const U32 kPauseUnknown3 = 30000;

const S32 kNearThreat = 144;            // a group so near a place, squared, is there
const S32 kFarFromTown = 1200;          // and one so far from the town has other things to do

EECPMilitaryAidPackage::EECPMilitaryAidPackage(EEComputerPlayer *player)
    : mNeed(0.0f), mComputer(player), mPlayer(NULL), mTown(0), mState(kAidAtEase), mEnemy(0)
{
    if (gPhysicsThread != NULL && player != NULL) {
        S32 pause;

        if (!player->FUN_00431141()) {
            BY_DIFFICULTY(player, pause, mTownGuardUpdateEasy, mTownGuardUpdateMedium, mTownGuardUpdateHard);
        } else {
            BY_DIFFICULTY(player, pause, mTownGuardUpdateDeathmatchEasy, mTownGuardUpdateDeathmatchMedium, mTownGuardUpdateDeathmatchHard);
        }
        mNextGroup = gPhysicsThread->mTime + pause;
    } else {
        mNextGroup = 0;
    }
    mNextUpdate = 0;
}

void EECPMilitaryAidPackage::FUN_0048098a()
{
    std::map<U2DPoint<S32>, EECPThreat> threats;
    SPEND4(mGroups);
    SPEND4(mGroups);
    SPEND4(mGroups);
    SPEND4(mGroups);
    std::map<U2DPoint<S32>, EECPThreat>::iterator at;
    std::vector<EECPThreat> strongest;
    S32 open = 0;
    bool hasAsked = false;

    mComputer->mCombatManager->mDefenseCommander->FUN_00475270(mPlayer, mTown, threats, strongest);
    if (strongest.size() > 0) {
        if (mGroups.size() < strongest.size()) {
            if (mNextGroup <= gPhysicsThread->mTime) {
                mComputer->mCombatManager->mDefenseCommander->FUN_004777ea(this, false);
                hasAsked = true;
            }
        } else if (mPlayer == mComputer && mGroups.size() < strongest.size() * 2) {
            for (at = threats.begin(); at != threats.end(); ++at)
                open += (*at).second.mAttack - (*at).second.mDefense;
            if (open > 0 && mNextGroup <= gPhysicsThread->mTime) {
                mComputer->mCombatManager->mDefenseCommander->FUN_004777ea(this, false);
                hasAsked = true;
            }
        }
        FUN_00480eff(strongest);
        if (hasAsked) {
            S32 pause;

            if (mPlayer != NULL && mPlayer->mComputerPlayer == NULL) {
                BY_DIFFICULTY(mComputer, pause, mAllyAidEasy, mAllyAidMedium, mAllyAidHard);
            } else {
                if (!mComputer->FUN_00431141()) {
                    BY_DIFFICULTY(mComputer, pause, mTownGuardUpdateEasy, mTownGuardUpdateMedium, mTownGuardUpdateHard);
                } else {
                    BY_DIFFICULTY(mComputer, pause, mTownGuardUpdateDeathmatchEasy, mTownGuardUpdateDeathmatchMedium, mTownGuardUpdateDeathmatchHard);
                }
            }
            mNextGroup = gPhysicsThread->mTime + pause;
        }
    }
    mComputer->FUN_00431141();
}

void EECPMilitaryAidPackage::FUN_00480b4e()
{
    mState = kAidUnknown3;
}

U2DPoint<S32> EECPMilitaryAidPackage::FUN_00480b56()
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> tile;
    EETown *town = mPlayer->FUN_0055706e(mTown);

    if (town != NULL && town->mTiles.Size() > 0) {
        town->mTiles.BuildPointList(tiles, true);
        if (tiles.size() > 0)
            tile = *tiles.begin();
    }
    mTile = tile;
    return tile;
}

void EECPMilitaryAidPackage::FUN_00480bcc()
{
    for (S32 i = mGroups.size() - 1; i >= 0; i--) {
        EECPAttackSubGroup *group = mComputer->GetCombatManager()->mAttackCommander->FUN_004512f3(mGroups.begin()[i]);

        SPEND4(mGroups);
        SPEND4(mGroups);
        SPEND4(mGroups);
        SPEND4(mGroups);
        if (group != NULL && group->FUN_00409870() > 0) {
            if (group->mRole == 3)
                group->mTask.mUnknown2c = 2;
            else
                group->mTask.mUnknown30 = false;
        }
    }
}

void EECPMilitaryAidPackage::FUN_00480c4d(S32 state)
{
    mState = state;
    switch (state) {
    case kAidAtEase:
        FUN_00480bcc();
        break;
    case kAidDefends:
        FUN_0048098a();
        break;
    case kAidUnknown2:
        FUN_004813a6();
        break;
    case kAidUnknown3:
        FUN_00480b4e();
        break;
    }
}

U32 EECPMilitaryAidPackage::FUN_00480c7f(U32 time)
{
    U32 pause = kPauseAtEase;

    FUN_00481186();
    if (mGroups.size() > 0) {
        EETown *town = mPlayer->FUN_0055706e(mTown);

        if (town != NULL) {
            switch (mState) {
            case kAidAtEase:
                pause = FUN_0048149d(town);
                break;
            case kAidDefends:
                pause = FUN_004813ae(town);
                break;
            case kAidUnknown2:
                pause = FUN_004814f3(town);
                break;
            case kAidUnknown3:
                pause = FUN_0048143e(town);
                break;
            }
        } else {
            FUN_00481248();
            mNextGroup = 0;
            mNeed = 0.0f;
        }
    }
    mNextUpdate = time + pause;
    return pause;
}

S32 EECPMilitaryAidPackage::FUN_00480d08(U32 major, U32 minor, FSFile &file)
{
    S32 result;

    if (major == 0 && minor < 0xd4) {
        U32 count = 0;

        result = file.Read(count);
        if (result == keseOK) {
            mGroups.resize(count, 0);
            for (U32 i = 0; i < count; i++) {
                U32 number = 0;

                if (result == keseOK)
                    result = file.Read(number);
                mGroups[i] = number;
            }
            if (result == keseOK)
                result = mTile.Load(file);
        }
        {
            U32 player = 0;

            if (result == keseOK) {
                result = file.Read(player);
                mPlayer = (EEPlayer *)player;
            }
        }
        if (result == keseOK)
            result = file.Read(mNeed);
        if (result == keseOK)
            result = file.Read(mTown);
        if (result == keseOK)
            result = file.Read(mState);
        if (result == keseOK)
            result = file.Read(mNextUpdate);
        if (result == keseOK)
            result = file.Read(mEnemy);
    } else {
        U32 count = 0;

        result = file.Read(count);
        if (result == keseOK) {
            mGroups.resize(count, 0);
            for (U32 i = 0; i < count; i++) {
                U32 number = 0;

                if (result == keseOK)
                    result = file.Read(number);
                mGroups[i] = number;
            }
            if (result == keseOK)
                result = mTile.Load(file);
        }
        {
            U32 player = 0;

            if (result == keseOK) {
                result = file.Read(player);
                mPlayer = (EEPlayer *)player;
            }
        }
        if (result == keseOK)
            result = file.Read(mNeed);
        if (result == keseOK)
            result = file.Read(mTown);
        if (result == keseOK)
            result = file.Read(mState);
        if (result == keseOK)
            result = file.Read(mNextUpdate);
        if (result == keseOK)
            result = file.Read(mEnemy);
        if (result == keseOK)
            result = file.Read(mNextGroup);
    }
    return result;
}

// Deals the groups out to the threats, one after the other. One that's at one
// of them, or on its way there, stays with it.
void EECPMilitaryAidPackage::FUN_00480eff(const std::vector<EECPThreat> &threats)
{
    EETown *town = mPlayer->FUN_0055706e(mTown);
    EECPILocation place;
    U2DPoint<S32> nearest;
    U2DPoint<S32> tile;
    U32 next = 0;

    SPEND4(threats);
    SPEND4(threats);
    SPEND4(threats);
    if (town != NULL && !threats.empty()) {
        for (S32 i = mGroups.size() - 1; i >= 0; i--) {
            EECPAttackSubGroup *group = mComputer->GetCombatManager()->mAttackCommander->FUN_004512f3(mGroups[i]);
            std::vector<EECPThreat>::const_iterator at;
            std::vector<EECPThreat>::const_iterator end;

            if (group == NULL || group->FUN_00409870() <= 0 || !group->mWay.empty())
                continue;
            group->FUN_0045a524(tile, true, false);
            nearest = town->mHull.GetClosestVertex(tile);

            S32 distance = nearest.DistanceToSquared(tile);

            if (distance > kFarFromTown && !town->mHull.FUN_0040dda4(tile))
                continue;
            if (distance <= kNearThreat) {
                if (std::find(threats.begin(), threats.end(), nearest) != threats.end())
                    continue;
            }
            if (group->mTask.mUnknown30) {
                if (std::find(threats.begin(), threats.end(), group->mTask.mLocation.mTile) != threats.end())
                    continue;
            }
            place = group->mTask.mLocation;
            place.Clear();
            place.mTile = threats.begin()[next % threats.size()].mTile;
            place.mPlayer = mPlayer->mPlayerNumber;
            group->mTask.mUnknown2c = 2;
            group->mTask.mLocation = place;
            distance = place.mTile.DistanceToSquared(tile);
            switch ((U32)group->mState) {
            case 1000:
            case 2002:
            case 2005:
            case 2006:
            case 2007:
            case 3000:
            case 3003:
            case 8000:
            case 8001:
                break;
            default:
                if (distance > kNearThreat)
                    group->FUN_0045d53b(place);
                break;
            }
            next++;
        }
    }
}

void EECPMilitaryAidPackage::FUN_00481186()
{
    EECPAttackCommander *commander = mComputer->mCombatManager->mAttackCommander;

    for (S32 i = mGroups.size() - 1; i >= 0; i--)
        if (commander->FUN_004512f3(mGroups[i]) == NULL)
            mGroups.erase(mGroups.begin() + i);
}

S32 EECPMilitaryAidPackage::FUN_00481200(U32 major, U32 minor)
{
    U2DPoint<S32> nearest;

    mPlayer = EEWorld::DAT_00918300.GetPlayer((U32)mPlayer);

    EETown *town = mPlayer->FUN_0055691a(mTile, nearest);

    if (town != NULL)
        mTown = town->mNumber;
    else
        mTown = 0;
    FUN_00481186();
    return keseOK;
}

void EECPMilitaryAidPackage::FUN_00481248()
{
    EECPAttackCommander *commander = mComputer->mCombatManager->mAttackCommander;

    for (S32 i = mGroups.size() - 1; i >= 0; i--) {
        EECPAttackSubGroup *group = commander->FUN_004512f3(mGroups[i]);

        if (group != NULL) {
            group->mTask.mUnknown2c = 0;
            group->mTask.mUnknown30 = false;
        }
    }
    mGroups.clear();
}

S32 EECPMilitaryAidPackage::FUN_004812a5(U32 major, U32 minor, FSFile &file)
{
    U32 i;
    U32 player = 0;
    U32 count;
    S32 result;

    FUN_00480b56();
    count = mGroups.size();
    result = file.Write(count);
    if (result == keseOK) {
        for (i = 0; i < count; i++)
            if (result == keseOK)
                result = file.Write(mGroups[i]);
        if (result == keseOK)
            result = mTile.Save(file);
    }
    player = mPlayer->mPlayerNumber;
    if (result == keseOK)
        result = file.Write(player);
    if (result == keseOK)
        result = file.Write(mNeed);
    if (result == keseOK)
        result = file.Write(mTown);
    if (result == keseOK)
        result = file.Write(mState);
    if (result == keseOK)
        result = file.Write(mNextUpdate);
    if (result == keseOK)
        result = file.Write(mEnemy);
    if (result == keseOK)
        result = file.Write(mNextGroup);
    return result;
}

void EECPMilitaryAidPackage::FUN_004813a6()
{
    mState = kAidUnknown2;
}

U32 EECPMilitaryAidPackage::FUN_004813ae(EETown *town)
{
    EECPDefenseCommander *commander = mComputer->mCombatManager->mDefenseCommander;
    U32 enemy = 0;
    U32 pause = kPauseDefends;
    float need;

    {
        std::map<U2DPoint<S32>, EECPThreat> threats;

        need = commander->FUN_004759ce(town, enemy, threats, false);
    }

    mNeed = need;

    float least = mComputer->mUnknownc48;

    if (need <= least) {
        FUN_00480c4d(kAidAtEase);
        pause = kPauseAtEase;
    } else {
        FUN_0048098a();
    }
    return pause;
}

U32 EECPMilitaryAidPackage::FUN_0048143e(EETown *town)
{
    EECPDefenseCommander *commander = mComputer->mCombatManager->mDefenseCommander;
    U32 enemy = 0;
    U32 pause = kPauseUnknown3;

    float need = commander->FUN_0047a686(town, enemy);

    mNeed = need;

    float least = mComputer->mUnknownc48;

    if (need <= least) {
        FUN_00480c4d(kAidAtEase);
        pause = kPauseAtEase;
    } else {
        FUN_0048098a();
    }
    return pause;
}

U32 EECPMilitaryAidPackage::FUN_0048149d(EETown *town)
{
    EECPDefenseCommander *commander = mComputer->mCombatManager->mDefenseCommander;
    U32 enemy = 0;
    U32 pause = kPauseAtEase;

    float need = commander->FUN_0047a686(town, enemy);

    mNeed = need;

    float least = mComputer->mUnknownc48;

    if (need > least) {
        FUN_00480c4d(kAidDefends);
        pause = kPauseDefends;
    }
    return pause;
}

U32 EECPMilitaryAidPackage::FUN_004814f3(EETown *town)
{
    EECPDefenseCommander *commander = mComputer->mCombatManager->mDefenseCommander;
    U32 enemy = 0;
    U32 pause = kPauseUnknown2;

    float need = commander->FUN_0047a686(town, enemy);

    mNeed = need;

    float least = mComputer->mUnknownc48;

    if (need <= least) {
        FUN_00480c4d(kAidAtEase);
        pause = kPauseAtEase;
    } else {
        FUN_0048098a();
    }
    return pause;
}

EECPMilitaryAidPackage &EECPMilitaryAidPackage::operator=(const EECPMilitaryAidPackage &other)
{
    mComputer = other.mComputer;
    mNeed = other.mNeed;
    mGroups = other.mGroups;
    mPlayer = other.mPlayer;
    mTown = other.mTown;
    mNextUpdate = other.mNextUpdate;
    mEnemy = other.mEnemy;
    mState = other.mState;
    mNextGroup = other.mNextGroup;
    return *this;
}
