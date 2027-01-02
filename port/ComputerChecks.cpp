// What The Art of Conquest's computer players do with the powers and special attacks they have (src/aoc/ComputerAttacks.h).
#include "ComputerChecks.h"

#include "GameChecks.h"

#include "../src/aoc/Calamities.h"
#include "../src/aoc/Powers.h"
#include "../src/ee/EECPCombatManager.h"
#include "../src/ee/EECPDefenseCommander.h"
#include "../src/ee/EEComplexUnit.h"
#include "../src/ee/EEComputerPlayer.h"
#include "../src/ee/EEPlayer.h"
#include "../src/ee/EETechTree.h"
#include "../src/ee/EEUGAttackUnit.h"
#include "../src/ee/EEUGCastCalamity.h"
#include "../src/ee/EEUnitClass.h"
#include "../src/ee/UnitClassRows.h"

#include <algorithm>

namespace {

const U32 kBegin = 400;
const U32 kLastStand = 5000;
const U32 kAgain = 600;
const S32 kKnight = 744;                        // dbobjects: a crusader
const S32 kFanatic = 24;
const S32 kCyberNinja = 748;
const S32 kExplosivesExpert = 771;
const S32 kMarine = 31;
const S32 kSoldier = 679;
const S32 kBarracks = 34;
const S32 kTower = 465;
const S32 kEach = 6;
const S32 kBows = 12;                           // they don't last long in this epoch
const S32 kPower = 100;                         // enough for any of it

class Checks : public GameChecks {
public:
    Checks() : GameChecks("computer") {}
    void Tick(U32 tick);

private:
    void Watch(EEComplexUnit *unit);
    void SayOnce(const char *what, bool &hasSaid, bool isSo)
    {
        if (isSo && !hasSaid)
            Say(what, true);
        hasSaid |= isSo;
    }

    bool mHasArrows = false;
    bool mHasConverted = false;
    bool mHasFanatic = false;
    bool mHasBomb = false;
    bool mHasExplosives = false;
    bool mHasSoldiers = false;
};

void Checks::Watch(EEComplexUnit *unit)
{
    const S32 kind = unit->mClass->mIndex;
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(unit->mCurrentGoal);
    bool casts = dynamic_cast<EEUGCastCalamity *>(unit->mCurrentGoal) != NULL;

    SayOnce("flaming arrows", mHasArrows, kind == kFlamingLongBow && unit->mConquest355);
    SayOnce("a crusader converts", mHasConverted, attack != NULL && attack->mConquest40);
    SayOnce("Fanaticism", mHasFanatic, IsFanatic(unit));
    SayOnce("a logic bomb", mHasBomb, kind == kCyberNinja && casts);
    SayOnce("explosives", mHasExplosives, kind == kExplosivesExpert && casts);
}

void Checks::Tick(U32 tick)
{
    FindMade();
    if (tick == kBegin) {
        FindPlayers();
        std::swap(mOwn, mOther);                // here the computer player is the one that it's about
        Say("place", FindPlace(9));
        for (U32 power = kPowerFlamingArrows; power < kPowersEnd; power++)
            if (power != kPowerExploration)
                Give(mOwn, power);
        static const S32 kKinds[] = { kKnight, kFanatic, kCyberNinja, kExplosivesExpert, kFlamingLongBow };
        static const char *const kNames[] = { "knight", "fanatic", "ninja", "expert", "bow" };
        for (S32 i = 0; i < 5; i++)
            for (S32 j = 0; j < (kKinds[i] == kFlamingLongBow ? kBows : kEach); j++)
                Make((std::string(kNames[i]) + std::to_string(j)).c_str(), kKinds[i], mOwn, mX - 9 + j % kEach, mY - 8 + i * 2 + j / kEach);
        Make("barracks", kBarracks, mOther, mX + 5, mY - 5, true);
        Make("barracks2", kBarracks, mOther, mX + 5, mY + 4, true);
        Make("tower", kTower, mOther, mX + 2, mY - 1, true);
        for (S32 j = 0; j < kEach; j++)
            Make(("marine" + std::to_string(j)).c_str(), kMarine, mOther, mX + 1 + j % 2, mY - 6 + j);
    }
    if (tick > kBegin && tick < kLastStand && (tick - kBegin) % kAgain == 0 && !mHasArrows) {
        // the arrows are used by chance, and the first bows may have had none
        const std::string again = std::to_string(tick);
        Make(("barracks" + again).c_str(), kBarracks, mOther, mX + 5, mY + 4, true);
        for (S32 j = 0; j < kBows; j++)
            Make(("bow" + again + "-" + std::to_string(j)).c_str(), kFlamingLongBow, mOwn, mX - 1 + j % kEach, mY + 1 + j / kEach);
    }
    if (tick == kLastStand) {                   // its citizens fight when nobody else can any more
        for (S32 resource = kFood; resource <= kIron; resource++)
            mOwn->FUN_0042f783(resource, 20000);
        mOwn->mComputerPlayer->mCombatManager->mDefenseCommander->FUN_0047562c(mOther);
    }
    bool hasSoldier = false;
    if (tick > kBegin)
        for (EEUnit *unit = (EEUnit *)mOwn->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->mComplexUnit != NULL && unit->mHitPoints > 0) {
                hasSoldier |= tick > kLastStand && unit->mClass->mIndex == kSoldier;
                if (tick == kBegin + 1)
                    unit->mComplexUnit->mPower = kPower;
                Watch(unit->mComplexUnit);
            }
    SayOnce("citizens become soldiers", mHasSoldiers, hasSoldier);
}

Checks sChecks;

}

void CheckComputer(U32 tick)
{
    sChecks.Tick(tick);
}
