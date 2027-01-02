// The orders of The Art of Conquest's powers.
#include "PowerMessages.h"

#include "Powers.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEPlayer.h"
#include "../ee/EESelectedGroup.h"
#include "../ee/EETechTree.h"
#include "../ee/EEUserInterface.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"

#include <string.h>

// To and from the payload, which begins with the header
template <class Field>
static void Put(unsigned char *payload, U32 &at, const Field &field)
{
    memcpy(payload + at, &field, sizeof(field));
    at += sizeof(field);
}

template <class Field>
static void Take(const unsigned char *payload, U32 &at, Field &field)
{
    memcpy(&field, payload + at, sizeof(field));
    at += sizeof(field);
}

void EEMPowerOrder::ExportMessage(unsigned char **payload, U32 &size)
{
    size = ExportSize();
    *payload = new unsigned char[size];
    U32 at = ExportHeader(*payload);
    Put(*payload, at, mSelectionSerial);
}

U32 EEMPowerOrder::ExportSize()
{
    return kHeaderSize + sizeof(mSelectionSerial);
}

void EEMPowerOrder::ImportMessage(unsigned char *payload)
{
    U32 at = ImportHeader(payload);
    Take(payload, at, mSelectionSerial);
}

// aoc:004bf3ba
void EEMGoFanatic::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (!HasPower(player, kPowerFanaticism))
        return;
    for (S32 i = player->mSelection->FUN_0055d82a() - 1; i >= 0; i--) {
        EEComplexUnit *unit = player->mSelection->FUN_0055d81b(i);
        if (CanBeFanatic(unit) && unit->mHitPoints > 0)
            GoFanatic(unit);
    }
}

// aoc:004c036f
void EEMJITManufacturing::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    if (!HasPower(player, kPowerJustInTimeManufacturing))
        return;
    for (U32 i = 0; i < player->mSelection->FUN_0055d82a(); i++) {
        EEComplexUnit *unit = player->mSelection->FUN_0055d81b(i);
        if (unit->mHitPoints > 0) {             // at the other price nothing stays queued
            unit->FUN_005ef6a7();
            unit->FUN_005e94c1();
        }
    }
    player->mIsInHurry = !player->mIsInHurry;
    if (player == EEWorld::DAT_00918300.GetOwnPlayer())
        gUserInterfaceThread->FUN_00661fd4();
}

void EEMExchangeResources::ExportMessage(unsigned char **payload, U32 &size)
{
    size = ExportSize();
    *payload = new unsigned char[size];
    U32 at = ExportHeader(*payload);
    Put(*payload, at, mSelectionSerial);
    Put(*payload, at, mIsSale);
    Put(*payload, at, mResource);
    Put(*payload, at, mIsFive);
}

U32 EEMExchangeResources::ExportSize()
{
    return EEMPowerOrder::ExportSize() + sizeof(mIsSale) + sizeof(mResource) + sizeof(mIsFive);
}

void EEMExchangeResources::ImportMessage(unsigned char *payload)
{
    U32 at = ImportHeader(payload);
    Take(payload, at, mSelectionSerial);
    Take(payload, at, mIsSale);
    Take(payload, at, mResource);
    Take(payload, at, mIsFive);
}

// aoc:004be3b1
void EEMExchangeResources::Execute()
{
    EEPlayer *player = EEWorld::DAT_00918300.FUN_0052e6ef(GetOriginatingSlot());

    // what comes over the network may say anything
    if (!HasPower(player, kPowerMarket) || mResource < kFood || mResource > kIron || mResource == kGold)
        return;
    for (U32 i = mIsFive ? 5 : 1; i > 0; i--) {
        S32 price = GetMarketPrice(player, mResource, mIsSale);
        S32 amount = 100;
        S32 &traded = player->mConquestb50[mResource - kFood];
        if (!mIsSale) {
            S32 gold = player->mResources[kGold];
            if (gold < price) {                 // as much as there is gold for
                amount = (S32)(100.0f / price * gold + 0.5f);
                price = gold;
                if (amount < 1)
                    continue;
            }
            player->FUN_0042f783(mResource, amount);
            player->FUN_0055be18(kGold, price);
            traded += amount;
        } else {
            S32 left = player->mResources[mResource];
            if (left < amount) {
                price = (S32)((float)left * price * 0.01f + 0.5f);
                amount = left;
            }
            if (price <= 0)
                continue;
            player->FUN_0055be18(mResource, amount);
            player->FUN_0042f783(kGold, price);
            traded -= amount;
        }
    }
}
