// EECheatCodes: what is typed to cheat. "Empire Earth\\EECheatCodes.cpp", RTTI. The codes themselves are texts of
// the game's, in its resource file.
#include "../lle/NESynchronousCommunications.h"
#include "../lle/UResourceFile.h"
#include "EECheatCodes.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EEUCUpgradeTable.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <stdlib.h>
#include <string.h>
#include <tchar.h>

const S32 kSome = 1000;
const S32 kMany = 100000;
const U32 kNotSelected = 10;                    // added to the number of a player: all but what's selected
const S32 kLastEpoch = 14;

// The texts of the resource file
enum {
    kStringKillPlayer = 0x779e,
    kStringWin,
    kStringExplore,
    kStringRevealMap,
    kStringGold,
    kStringWood,
    kStringStone,
    kStringIron,
    kStringAllResources = 0x77a7,
    kStringEpoch,
    kStringBuildFast,
    kStringFood = 0x77ab,
    kStringNoGold,
    kStringNoWood,
    kStringNoFood,
    kStringNoStone,
    kStringNoIron,
    kStringNoResources = 0x77b2,
    kStringEverything,
    kStringImproveUnits,
    kStringList,
    kStringPower = 0x77cb,
    kStringHeal,
    kStringLose,
    kStringFuel,
    kStringTitle
};

EECheatCodes::EECheatCodes()
{
    FUN_005205aa();
}

EECheatCodes::~EECheatCodes()
{
    mCodes.clear();
}

void EECheatCodes::FUN_0051fa0c(const UWideString &code, U32 cheat, bool isForOneOnly)
{
    std::pair<UWideString, U32> entry;
    UWideString lower;

    lower = code;
    lower.ToLower();
    entry.first = lower;
    entry.second = cheat;
    mCodes.insert(entry);
    mIsForOneOnly.insert(std::pair<const U32, bool>(cheat, isForOneOnly));
}

void EECheatCodes::FUN_0051faaa(S32 resource, U32 player, S32 amount)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount)
        EEWorld::DAT_00918300.GetPlayer(player)->FUN_0042f783(resource, amount);
}

void EECheatCodes::FUN_0051facd()
{
    UWideString first;
    UWideString second;
    UWideString third;
    UWideString fourth;
    UWideString fifth;
    UWideString line;
    UWideString title;

    gResource->GetString(kStringTitle, title);

    gResource->GetString(kStringKillPlayer, first);
    gResource->GetString(kStringWin, second);
    gResource->GetString(kStringExplore, third);
    gResource->GetString(kStringRevealMap, fourth);
    gResource->GetString(kStringGold, fifth);
    line = first + "     " + second + "     " + third + "     " + fourth + "     " + fifth;
    gUserInterfaceThread->FUN_00661f79(title + line, 0);

    gResource->GetString(kStringFood, first);
    gResource->GetString(kStringWood, second);
    gResource->GetString(kStringGold, third);
    gResource->GetString(kStringStone, fourth);
    gResource->GetString(kStringIron, fifth);
    line = first + "     " + second + "     " + third + "     " + fourth + "     " + fifth;
    gUserInterfaceThread->FUN_00661f79(title + line, 0);

    // the first is still the one before, and so is the last of the next line
#ifdef PORT
    first = "";
#endif
    gResource->GetString(kStringAllResources, second);
    gResource->GetString(kStringEpoch, third);
    gResource->GetString(kStringBuildFast, fourth);
    gResource->GetString(kStringNoGold, fifth);
    line = first + "     " + second + "     " + third + "     " + fourth + "     " + fifth;
    gUserInterfaceThread->FUN_00661f79(title + line, 0);

    gResource->GetString(kStringNoWood, first);
    gResource->GetString(kStringNoFood, second);
    gResource->GetString(kStringNoStone, third);
    gResource->GetString(kStringNoIron, fourth);
#ifdef PORT
    fifth = "";
#endif
    line = first + "     " + second + "     " + third + "     " + fourth + "     " + fifth;
    gUserInterfaceThread->FUN_00661f79(title + line, 0);

    gResource->GetString(kStringNoResources, first);
    gResource->GetString(kStringEverything, second);
    gResource->GetString(kStringImproveUnits, third);
    gResource->GetString(kStringList, fourth);
    fifth = "";
    line = first + "     " + second + "     " + third + "     " + fourth + "     " + fifth;
    gUserInterfaceThread->FUN_00661f79(title + line, 0);

    gResource->GetString(kStringPower, first);
    gResource->GetString(kStringHeal, second);
    gResource->GetString(kStringLose, third);
    gResource->GetString(kStringFuel, fourth);
    fifth = "";
    line = first + "     " + second + "     " + third + "     " + fourth + "     " + fifth;
    gUserInterfaceThread->FUN_00661f79(title + line, 0);
}

void EECheatCodes::FUN_00520339(U32 cheat, U32 player, S32 argument)
{
    if (!EEWorld::DAT_00918300.mUnknownb9a)
        return;
    switch (cheat) {
    case kCheatKillPlayer:
        FUN_005208fc(argument);
        break;
    case kCheatWin:
        FUN_00520fca(player);
        break;
    case kCheatExplore:
        FUN_00520d0d(player);
        break;
    case kCheatRevealMap:
        FUN_00520e33(player);
        break;
    case kCheatGold:
        FUN_0051faaa(kGold, player, kSome);
        break;
    case kCheatWood:
        FUN_0051faaa(kWood, player, kSome);
        break;
    case kCheatFood:
        FUN_0051faaa(kFood, player, kSome);
        break;
    case kCheatStone:
        FUN_0051faaa(kStone, player, kSome);
        break;
    case kCheatIron:
        FUN_0051faaa(kIron, player, kSome);
        break;
    case kCheatAllResources:
        FUN_0051faaa(kStone, player, kMany);
        FUN_0051faaa(kGold, player, kMany);
        FUN_0051faaa(kWood, player, kMany);
        FUN_0051faaa(kFood, player, kMany);
        FUN_0051faaa(kIron, player, kMany);
        break;
    case kCheatEpoch:
        FUN_00520f3e(argument - 1, player);
        break;
    case kCheatBuildFast:
        FUN_00520f75(player);
        break;
    case kCheatNoGold:
        FUN_00520ffc(kGold, player);
        break;
    case kCheatNoWood:
        FUN_00520ffc(kWood, player);
        break;
    case kCheatNoFood:
        FUN_00520ffc(kFood, player);
        break;
    case kCheatNoStone:
        FUN_00520ffc(kStone, player);
        break;
    case kCheatNoIron:
        FUN_00520ffc(kIron, player);
        break;
    case kCheatNoResources:
        FUN_00520ffc(kStone, player);
        FUN_00520ffc(kGold, player);
        FUN_00520ffc(kWood, player);
        FUN_00520ffc(kFood, player);
        FUN_00520ffc(kIron, player);
        break;
    case kCheatEverything:
        FUN_0051faaa(kStone, player, kMany);
        FUN_0051faaa(kGold, player, kMany);
        FUN_0051faaa(kWood, player, kMany);
        FUN_0051faaa(kFood, player, kMany);
        FUN_0051faaa(kIron, player, kMany);
        FUN_00520d0d(player);
        FUN_00520e33(player);
        FUN_00520f75(player);
        FUN_00520e8a(player);
        break;
    case kCheatImproveUnits:
        FUN_00520e8a(player);
        break;
    case kCheatList:
        FUN_0051facd();
        break;
    case kCheatLose:
        FUN_00520f98(player);
        break;
    case kCheatPower:
        FUN_00520de3(player);
        break;
    case kCheatHeal:
        FUN_00520da6(player);
        break;
    case kCheatFuel:
        FUN_00520d2e(player);
        break;
    }
}

void EECheatCodes::FUN_005205aa()
{
    UWideString code;

    gResource->GetString(kStringKillPlayer, code);
    FUN_0051fa0c(code, kCheatKillPlayer, true);
    gResource->GetString(kStringWin, code);
    FUN_0051fa0c(code, kCheatWin, true);
    gResource->GetString(kStringExplore, code);
    FUN_0051fa0c(code, kCheatExplore, false);
    gResource->GetString(kStringRevealMap, code);
    FUN_0051fa0c(code, kCheatRevealMap, false);
    gResource->GetString(kStringGold, code);
    FUN_0051fa0c(code, kCheatGold, false);
    gResource->GetString(kStringFood, code);
    FUN_0051fa0c(code, kCheatFood, false);
    gResource->GetString(kStringWood, code);
    FUN_0051fa0c(code, kCheatWood, false);
    gResource->GetString(kStringGold, code);        // once more
    FUN_0051fa0c(code, kCheatGold, false);
    gResource->GetString(kStringStone, code);
    FUN_0051fa0c(code, kCheatStone, false);
    gResource->GetString(kStringIron, code);
    FUN_0051fa0c(code, kCheatIron, false);
    gResource->GetString(kStringAllResources, code);
    FUN_0051fa0c(code, kCheatAllResources, false);
    gResource->GetString(kStringEpoch, code);
    FUN_0051fa0c(code, kCheatEpoch, false);
    gResource->GetString(kStringBuildFast, code);
    FUN_0051fa0c(code, kCheatBuildFast, false);
    gResource->GetString(kStringNoGold, code);
    FUN_0051fa0c(code, kCheatNoGold, false);
    gResource->GetString(kStringNoWood, code);
    FUN_0051fa0c(code, kCheatNoWood, false);
    gResource->GetString(kStringNoFood, code);
    FUN_0051fa0c(code, kCheatNoFood, false);
    gResource->GetString(kStringNoStone, code);
    FUN_0051fa0c(code, kCheatNoStone, false);
    gResource->GetString(kStringNoIron, code);
    FUN_0051fa0c(code, kCheatNoIron, false);
    gResource->GetString(kStringNoResources, code);
    FUN_0051fa0c(code, kCheatNoResources, false);
    gResource->GetString(kStringEverything, code);
    FUN_0051fa0c(code, kCheatEverything, false);
    gResource->GetString(kStringImproveUnits, code);
    FUN_0051fa0c(code, kCheatImproveUnits, false);
    gResource->GetString(kStringList, code);
    FUN_0051fa0c(code, kCheatList, false);
    gResource->GetString(kStringPower, code);
    FUN_0051fa0c(code, kCheatPower, false);
    gResource->GetString(kStringHeal, code);
    FUN_0051fa0c(code, kCheatHeal, false);
    gResource->GetString(kStringLose, code);
    FUN_0051fa0c(code, kCheatLose, false);
    gResource->GetString(kStringFuel, code);
    FUN_0051fa0c(code, kCheatFuel, false);
}

void EECheatCodes::FUN_005208fc(U32 player)
{
    U32 playerCount = EEWorld::DAT_00918300.mPlayerCount;
    bool all = true;

    if (player >= playerCount) {
        player -= kNotSelected;
        all = false;
        if (player >= playerCount)
            return;
    }
    for (EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.GetPlayer(player)->mFirstUnit; unit != NULL;
         unit = (EEUnit *)unit->mNext) {
        EEComplexUnit *complexUnit = unit->mComplexUnit;

        if (!all && EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown9d8 == unit)
            continue;
        if (complexUnit != NULL) {
            if (all || !EEWorld::DAT_00918300.GetOwnPlayer()->mSelection->FUN_005f6507(complexUnit))
                complexUnit->FUN_00616c31(false, false, false);
        } else {
            unit->SetResourceAmount(0);
            unit->FUN_00616c31(false, false, false);
            if (unit->mClass->mClassType == kClassResource)
                unit->GetPlayer()->FUN_0055fd76(unit, false);
        }
    }
}

U32 EECheatCodes::FUN_005209b6(const UWideString &code)
{
    std::map<UWideString, U32>::iterator found = mCodes.find(code);
    U32 cheat = found != mCodes.end() ? (*found).second : (U32)kCheatNone;

    if (cheat != kCheatNone) {
        std::map<U32, bool>::iterator isForOne = mIsForOneOnly.find(cheat);

        if ((isForOne == mIsForOneOnly.end() || (*isForOne).second) && DAT_0091984c->GetIsMultiplayerSession())
            cheat = kCheatNone;
    }
    return cheat;
}

void EECheatCodes::FUN_00520a17(const UWideString &text, U32 &cheat, U32 &argument)
{
    std::vector<UWideString> words;
    UWideString separator(" ");
    UWideString code;
    GE3DPoint place;
    GE3DPoint point;
    S32 x, y;

    code = text;
    if (code.Find("goto") == 0) {
        code.Tokenize(separator, words);
        if (words.size() == 3) {
            point.SetX((KEPT)atof(words[1]));
            point.SetY((KEPT)atof(words[2]));
            if (EEWorld::DAT_00918300.GetMap() != NULL
                && EEWorld::DAT_00918300.GetMap()->GetClosestTile(point, x, y) != NULL) {
                EEWorld::DAT_00918300.mCamera.GetPlace(place);
                place.SetX(x);
                place.SetY(y);
                EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, true, true);
            }
        }
        cheat = kCheatNone;
    } else if (code.Find("find") == 0) {
        S32 id = -1;

        // a unit's number, or its player's and the one that he gave it
        code.Tokenize(separator, words);
        if (words.size() >= 2) {
            if (words.size() == 2)
                id = atoi(words[1]);
            else if (words.size() == 3) {
                S32 player = atoi(words[1]);

                id = atoi(words[2]);
                id += player << 24;
            }
        }
        if (id != -1) {
            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(id);

            if (unit != NULL) {
                EEWorld::DAT_00918300.mCamera.GetPlace(place);
                place.SetX(unit->mTileX);
                place.SetY(unit->mTileY);
                EEWorld::DAT_00918300.mCamera.FUN_0051ec85(place, true, true);
            }
        }
        cheat = kCheatNone;
    } else {
        // the last two characters are the number
        if ((S32)code.GetLength() > 1) {
            char *number = (char *)_tcsninc(code, code.GetLength() - 2);

            argument = atoi(number);
            if (argument != 0 || _tcscmp(number, UWideString(" 0")) == 0) {
                if (argument > 9 && (const char *)code != number)
                    number = (char *)_tcsdec(code, number);
                strcpy(number, "");
            }
        }
        code.ToLower();
        cheat = FUN_005209b6(code);
    }
}

void EECheatCodes::FUN_00520d0d(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount)
        EEWorld::DAT_00918300.GetMap()->FUN_005190ae(EEWorld::DAT_00918300.GetPlayer(player));
}

void EECheatCodes::FUN_00520d2e(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        for (EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.GetPlayer(player)->mFirstUnit; unit != NULL;
             unit = (EEUnit *)unit->mNext) {
            EEComplexUnit *complexUnit = unit->mComplexUnit;

            if (unit->mHitPoints > 0 && complexUnit != NULL && complexUnit->mUpgrade->mFlightTime > 0) {
#ifdef PORT
                if (complexUnit->mFlightTime == 0)
#else
                if (complexUnit->mFlightTime == 0 && complexUnit->GetUnknown335())
#endif
                    complexUnit->SetUnknown335(true);
                complexUnit->SetFlightTime(complexUnit->mUpgrade->mFlightTime);
            }
        }
    }
}

void EECheatCodes::FUN_00520da6(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        for (EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.GetPlayer(player)->mFirstUnit; unit != NULL;
             unit = (EEUnit *)unit->mNext) {
            if (unit->mHitPoints > 0)
                unit->FUN_00616f30(unit->mUpgrade->mHitPoints);
        }
    }
}

void EECheatCodes::FUN_00520de3(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        for (EEUnit *unit = (EEUnit *)EEWorld::DAT_00918300.GetPlayer(player)->mFirstUnit; unit != NULL;
             unit = (EEUnit *)unit->mNext) {
            EEComplexUnit *complexUnit = unit->mComplexUnit;

            if (unit->mHitPoints > 0 && complexUnit != NULL && complexUnit->mUnknown2cc > 0)
                complexUnit->SetPower(complexUnit->mUpgrade->mPower);
        }
    }
}

void EECheatCodes::FUN_00520e33(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        EEPlayer *thePlayer = EEWorld::DAT_00918300.GetPlayer(player);

        if (thePlayer == EEWorld::DAT_00918300.GetOwnPlayer()) {
            EEMMakeWorldVisible *message = new EEMMakeWorldVisible;

            message->SetOriginatingSlot(thePlayer->mUnknown464);
            DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
        }
    }
}

void EECheatCodes::FUN_00520e8a(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        EEPlayer *thePlayer = EEWorld::DAT_00918300.GetPlayer(player);

        for (S32 i = 0; i < kUnitClassCount - 1; i++) {
            EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(i);

            if (unitClass != NULL) {
                EEUnitClassUpgrade *upgrade = thePlayer->mUpgrades[i];

                if (upgrade != NULL) {
                    for (U32 kind = 0; kind < kUpgradeCount; kind++) {
                        if (thePlayer->FUN_00555954(i, kind, 0)) {
                            S32 most = unitClass->mUpgrade->mField_d8;
                            U32 times = most - upgrade->GetLevel(kind) + 1;

                            for (U32 j = 0; j < times; j++)
                                thePlayer->FUN_0055c0e0(i, kind, false);
                        }
                    }
                }
                thePlayer->FUN_00555c1a(i);
            }
        }
    }
}

void EECheatCodes::FUN_00520f3e(S32 epoch, U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        EEPlayer *thePlayer = EEWorld::DAT_00918300.GetPlayer(player);

        if (epoch < kLastEpoch && epoch > 0 && epoch > thePlayer->mTechTree->GetCurrentEpoch())
            thePlayer->mTechTree->FUN_005bc893(epoch);
    }
}

void EECheatCodes::FUN_00520f75(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount) {
        bool &isFast = EEWorld::DAT_00918300.GetPlayer(player)->mUnknownb41;

        isFast = !isFast;
    }
}

void EECheatCodes::FUN_00520f98(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount)
        gPhysicsThread->FUN_00545d2a(EEWorld::DAT_00918300.GetPlayer(player) != EEWorld::DAT_00918300.GetOwnPlayer());
}

void EECheatCodes::FUN_00520fca(U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount)
        gPhysicsThread->FUN_00545d2a(EEWorld::DAT_00918300.GetPlayer(player) == EEWorld::DAT_00918300.GetOwnPlayer());
}

void EECheatCodes::FUN_00520ffc(S32 resource, U32 player)
{
    if (player <= EEWorld::DAT_00918300.mPlayerCount)
        EEWorld::DAT_00918300.GetPlayer(player)->mResources[resource] = 0;
}
