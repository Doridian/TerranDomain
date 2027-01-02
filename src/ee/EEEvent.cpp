#include "EEEvent.h"

#include "../common/Spend.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UFloat.h"
#include "DbRowReader.h"
#include "EEButtonObject.h"
#include "EEComplexUnit.h"
#include "EEGameVariant.h"
#include "EEGraphicObject.h"
#include "EEPlayer.h"
#include "EESavedGroup.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../lle/UResourceFile.h"
#include "EEUnitSet.h"
#endif

EEEvent EEEvent::DAT_0093b1b8[kEventCount];
DbEffectRow DAT_00919e70[kEffectCount];
bool DAT_008af394 = true;

EEEvent::EEEvent()
    : mEffects(NULL), mEffectCount(0), mValue(0)
{
}

EEEvent::~EEEvent()
{
    if (mEffects != NULL)
        delete[] mEffects;
}

KEPT FUN_005b9e98(float base, float amount, DbEffectRow *effect)
{
    KEPT result = 0.0f;

    if (effect->add != 0.0f)
        result = amount + effect->add;
    else if (effect->multiply != 0.0f)
        result = base * effect->multiply + amount;
    else if (effect->set != 0.0f)
        result = effect->set;
    return result;
}

S32 FUN_005b9ee6(S32 base, S32 amount, DbEffectRow *effect)
{
    S32 result = 0;

    if (effect->add != 0.0f)
        result = (S32)effect->add + amount;
    else if (effect->multiply != 0.0f)
        result = (S32)(base * effect->multiply + 0.0001f) + amount;
    else if (effect->set != 0.0f)
        result = (S32)effect->set;
    return result;
}

// The original returns nothing, though the start checks the result
#ifndef PORT
#pragma warning(disable: 4716)
#endif
S32 EEEvent::Create(FSFileSpec &events, FSFileSpec &effects)
{
    U32 read = 0;

    events.Open(kfsaRead);
    effects.Open(kfsaRead);
#ifdef PORT
    for (U32 i = 0; i < kEffectCount; i++)
        DbReadRow(effects, DAT_00919e70[i], read);
#else
    effects.Read((char *)DAT_00919e70, sizeof(DAT_00919e70), read);
#endif
    for (U32 j = 0; j < kEventCount; j++) {
        char name[100];
        events.Read((char *)name, sizeof(name), read);
        events.Read(DAT_0093b1b8[j].mValue);
        events.Read(DAT_0093b1b8[j].mEffectCount);
        U32 count = DAT_0093b1b8[j].mEffectCount;
        if (count > 0) {
            DAT_0093b1b8[j].mEffects = new U32[count];
            events.Read((char *)DAT_0093b1b8[j].mEffects, DAT_0093b1b8[j].mEffectCount * sizeof(U32), read);
        } else {
            DAT_0093b1b8[j].mEffects = NULL;
        }
    }
#ifdef PORT
    return keseOK;
#endif
}

S32 FUN_005ba0d2(U32 index, U32 player, S32 technology, EEPlayer *who);
S32 FUN_005ba24b(DbEffectRow *effect, U32 number, EEPlayer *who, EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade);
S32 FUN_005ba2b8(DbEffectRow *effect, U32 number, EEPlayer *who);
S32 FUN_005ba383(DbEffectRow *effect, U32 number, EEPlayer *who);
S32 FUN_005ba3d6(DbEffectRow *effect, U32 number, S32 technology, EEPlayer *who);
S32 FUN_005ba4a8(DbEffectRow *effect, U32 number, S32 technology, EEPlayer *who);
S32 FUN_005ba59d(DbEffectRow *effect, U32 number, S32 technology);
S32 FUN_005ba67e(DbEffectRow *effect, U32 number, EEPlayer *who);
S32 FUN_005baebf(DbEffectRow *effect);
S32 FUN_005baedd(DbEffectRow *effect, U32 number, EEPlayer *who);
S32 FUN_005baf21(DbEffectRow *effect, U32 number, EEPlayer *who);
S32 FUN_005baf56(DbEffectRow *effect, U32 number, S32 technology, EEPlayer *who);
void FUN_005baf8f(DbEffectRow *effect, S32 index, EEPlayer *player, EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade);
S32 FUN_004f43a5(DbEffectRow *effect, U32 number, EEPlayer *who);       // does nothing any more

S32 FUN_005ba072(S32 event, U32 player, S32 technology, EEPlayer *who)
{
    S32 result = keseOK;
    U32 number = who != NULL ? who->mPlayerNumber : player;

    if (event >= 0 && event <= (S32)kEventCount) {
        EEEvent *what = &EEEvent::DAT_0093b1b8[event];

        if (what != NULL && what->mEffects != NULL) {
            for (U32 i = 0; i < what->mEffectCount; i++)
                result = FUN_005ba0d2(what->mEffects[i], number, technology, who);
        }
    }
    return result;
}

// One effect
S32 FUN_005ba0d2(U32 index, U32 player, S32 technology, EEPlayer *who)
{
    S32 result = kErrorFailed;
    U32 number = who != NULL ? who->mPlayerNumber : player;

    if (index < kEffectCount) {
        switch (DAT_00919e70[index].type) {
        case kEffectAttribute:
            result = FUN_005ba67e(&DAT_00919e70[index], number, who);
            break;
        case kEffectResearch:
            result = FUN_005baf56(&DAT_00919e70[index], number, technology, who);
            break;
        case kEffectObsolete:
            result = FUN_005baf21(&DAT_00919e70[index], number, who);
            break;
        case kEffectGraphic:
            result = FUN_005ba3d6(&DAT_00919e70[index], number, technology, who);
            break;
        case kEffectUnknown12:
        case kEffectUnknown13:
        case kEffectUnknown14:
            result = FUN_005ba383(&DAT_00919e70[index], number, who);
            break;
        case kEffectResearchNow:
            result = FUN_005baedd(&DAT_00919e70[index], number, who);
            break;
        case kEffectButton:
            result = FUN_005ba2b8(&DAT_00919e70[index], number, who);
            break;
        case kEffectArea:
            result = FUN_004f43a5(&DAT_00919e70[index], number, who);
            break;
        case kEffectSound:
            result = FUN_005baebf(&DAT_00919e70[index]);
            break;
        case kEffectSound15:
        case kEffectSound16:
        case kEffectSound17:
        case kEffectSound18:
        case kEffectSound20:
        case kEffectSound21:
            result = FUN_005ba4a8(&DAT_00919e70[index], number, technology, who);
            break;
        case kEffectReplace:
            if (DAT_008af394 && !EEWorld::DAT_00918300.mUnknownb98)
                result = FUN_005ba59d(&DAT_00919e70[index], number, technology);
            else
                result = keseOK;
            break;
        case 22:
            result = keseOK;
            break;
        default:
            result = kErrorNotFound;
            break;
        }
    }
    return result;
}

S32 FUN_005ba24b(DbEffectRow *effect, U32 number, EEPlayer *who, EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);

    if (unitClass != NULL) {
        upgrade->mField_2f0[0] = effect->behavior;
        if (!EEWorld::DAT_00918300.mUnknownb98) {
            for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                if (unit->mClass->mIndex == unitClass->mIndex && unit->mComplexUnit != NULL && unit->mHitPoints > 0)
                    unit->mComplexUnit->FUN_005f17af();
            }
        }
    }
    return keseOK;
}

S32 FUN_005ba2b8(DbEffectRow *effect, U32 number, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(effect->tech);
    EEButtonObject *button = EEButtonObject::FUN_005bb037(effect->button);
    S32 result = kErrorFailed;

    if (node != NULL && button != NULL) {
        node->FUN_005bf53b(effect->button);

        EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(node->GetMadeObject());

        if (unitClass != NULL) {
            player->FUN_00555b31(unitClass->mIndex, button);
            if (!EEWorld::DAT_00918300.mUnknownb98 && player == EEWorld::DAT_00918300.GetOwnPlayer()) {
                for (U32 i = 0; i < kSavedGroupCount; i++) {
                    if (player->mSavedGroups[i]->FUN_004039d7() != NULL && player->mSavedGroups[i]->FUN_004039d7()->mClass == unitClass
                        && gUserInterfaceThread != NULL)
                        gUserInterfaceThread->FUN_00662088(i + 1);
                }
            }
        }
        result = keseOK;
    }
    return result;
}

S32 FUN_005ba383(DbEffectRow *effect, U32 number, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);

    if (player != NULL) {
        player->mTechTree->SetUnknown4f4(effect->graphic);
        gUserInterfaceThread->FUN_00661b3f();
        if (player == EEWorld::DAT_00918300.GetOwnPlayer())
            gUserInterfaceThread->FUN_00661b3f();
    }
    return keseOK;
}

S32 FUN_005ba3d6(DbEffectRow *effect, U32 number, S32 technology, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(effect->object);

    SPEND(12, EEWorld::DAT_00918300.mTeams.size());
    if (unitClass != NULL && EETechTree::FUN_005bc011(player->GetTechTree(), technology, unitClass->GetIndex(), effect->type)) {
        EEUnitClassUpgrade *upgrade = player->GetUpgrade(unitClass->GetIndex());

        if (upgrade != NULL) {
            EEGraphicObject *graphic = EEGraphicObject::FUN_00406a4f(effect->graphic);

            if (graphic != NULL) {
                EEGraphicObject *old = upgrade->mGraphic;

                player->FUN_00555b0d(unitClass->GetIndex(), graphic);
                for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                    EEComplexUnit *complex = unit->mComplexUnit;

                    if (complex != NULL && complex->mClass == unitClass && upgrade->GetReferenceCount() > 0)
                        complex->FUN_005f1463(old, graphic);
                }
                return keseOK;
            }
        }
    }
    return kErrorFailed;
}

S32 FUN_005ba4a8(DbEffectRow *effect, U32 number, S32 technology, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(effect->object);
    S32 result = kErrorFailed;

    if (unitClass != NULL && EETechTree::FUN_005bc011(player->GetTechTree(), technology, unitClass->GetIndex(), effect->type)
        && player->GetUpgrade(unitClass->GetIndex()) != NULL) {
        EESoundObject *sound = EESoundObject::FUN_00405a58(effect->sound);

        if (sound != NULL) {
            switch (effect->type) {
            case kEffectSound15:
                player->FUN_00555a9d(unitClass->GetIndex(), sound, 0);
                break;
            case kEffectSound16:
                player->FUN_00555ac5(unitClass->GetIndex(), sound);
                break;
            case kEffectSound17:
                player->FUN_00555ae9(unitClass->GetIndex(), sound);
                break;
            case kEffectSound18:
                player->FUN_00555b55(unitClass->GetIndex(), sound, 0);
                break;
            case kEffectSound20:
                player->FUN_00555a9d(unitClass->GetIndex(), sound, 1);
                break;
            case kEffectSound21:
                player->FUN_00555b55(unitClass->GetIndex(), sound, 1);
                break;
            }
            result = keseOK;
        }
    }
    return result;
}

S32 FUN_005ba59d(DbEffectRow *effect, U32 number, S32 technology)
{
    S32 result = keseOK;
    std::vector<EEUnit *> units;
    SPEND(15, units.size());
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);
    U32 from = effect->object;
    U32 to = effect->newObject;
#ifdef PORT
    if (effect->object == -1) {                 // the researching unit itself, and no other
        EEUnit *unit = player->mTechTree->mResearcher;
        const EEUnitSet *set = DAT_00917570.GetSet(effect->unitSet);
        if (unit == NULL || unit->mHitPoints <= 0 || set == NULL || !DAT_00917570.FUN_004a7618(unit->mClass->mIndex, effect->unitSet))
            return kErrorNotFound;
        EEUnitClass *other = EEUnitClass::FUN_005e7c16(to);
        player->GetUpgrade(unit->mClass->mIndex)->FUN_00627855(player->GetUpgrade(to));
        EETechTreeNode *node = player->mTechTree->FUN_004019a1(other->mTech);
        if (node != NULL)
            node->mTimesSkipped++;
        player->mTechTree->mResearcher = NULL;
        unit = FUN_0062f192((EEComplexUnit *)unit, number, other);
        unit->mComplexUnit->SetBehavior(unit->mClass->mBehavior);
        return keseOK;
    }
#endif
    EEUnitClassUpgrade *old = player->GetUpgrade(from);
    EEUnitClassUpgrade *upgrade = player->GetUpgrade(to);

    old->FUN_00627855(upgrade);
    FUN_0062f0e8(player, old->mUnitClass, upgrade->mUnitClass->mTech);
    if (FUN_006363cd(from, number, units) > 0) {
        EEUnitClass *unitClass = EEUnitClass::FUN_005e7c16(to);

        player->FUN_00555e0b(from, to);
        for (std::vector<EEUnit *>::iterator at = units.begin(); at != units.end(); ++at) {
            EEUnit *unit = *at;

            if (unit->mHitPoints > 0 && (unit->mLink == NULL || unit->mComplexUnit->mUnknown1cc == NULL))
                FUN_0062f192((EEComplexUnit *)unit, number, unitClass);
        }
    } else {
        result = kErrorNotFound;
    }
    return result;
}

S32 FUN_005ba67e(DbEffectRow *effect, U32 number, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    std::vector<EEUnitClass *> classes;
    SPEND(100, classes.size());
    SPEND(25, classes.size());
    EEUnitClass *unitClass = NULL;
    S32 result = keseOK;

    if (player != NULL) {
        bool isPlayers = true;

        switch (effect->attribute) {
        case kAttributePlayer23:
            player->mUnknownb20 += (S32)effect->add;
            break;
        case kAttributePlayer38:
            player->SetUnknowna38(effect->multiply);
            break;
        case kAttributePlayer39:
            player->mUnknownb40 = true;
            break;
        default:
            isPlayers = false;
            break;
        }
        if (!isPlayers) {
            if (effect->object != -1) {
                unitClass = EEUnitClass::FUN_005e7c16(effect->object);
                classes.push_back(unitClass);
            }
            if (unitClass == NULL && effect->unitSet != -1)
                EEUnitClass::FUN_00620f1e(effect->unitSet, classes);
        }
        for (U32 i = 0; i < classes.size(); i++) {
            unitClass = classes[i];

            EEUnitClassUpgrade *upgrade = player->GetUpgrade(unitClass->GetIndex());

            switch (effect->attribute) {
            case kAttributeAttack:
                upgrade->mAttack = FUN_005b9e98(unitClass->GetAttack(), upgrade->GetAttack(), effect);
                break;
            case kAttributeReloadTime:
                upgrade->mReloadTime = FUN_005b9ee6(unitClass->GetReloadTime(), upgrade->GetReloadTime(), effect);
                break;
            case kAttributeRange:
                upgrade->FUN_0062814d(FUN_005b9e98(unitClass->GetRange(), upgrade->GetRange(), effect));
                break;
            case kAttributeLineOfSight: {
                EEUnit *unit;

                for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                    if (unit->mClass->mIndex == unitClass->GetIndex())
                        unit->FUN_005f34b5();
                }
                upgrade->mLineOfSight = FUN_005b9e98(unitClass->GetLineOfSight(), upgrade->GetLineOfSight(), effect);
                for (unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                    if (unit->mClass->mIndex == unitClass->GetIndex())
                        unit->FUN_005f3467();
                }
                break;
            }
            case kAttributeAreaEffect:
                upgrade->mAreaEffect = FUN_005b9e98(unitClass->GetAreaEffect(), upgrade->GetAreaEffect(), effect);
                break;
            case kAttributeHitPoints: {
                KEPT share = EEGameVariant::Get(EEWorld::DAT_00918300.mOptions.mGameVariant)->FUN_0040f834(upgrade->mUnitClass->GetIndex()) + 1.0f;
                U32 old = upgrade->GetHitPoints();
                S32 hitPoints = FUN_005b9ee6((S32)(share * unitClass->GetHitPoints()), old, effect);

                upgrade->mHitPoints = hitPoints > 1 ? hitPoints : 1;
                if (old > 0 && !EEWorld::DAT_00918300.mUnknownb98) {
                    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                        if (unit->mClass->mIndex == unitClass->GetIndex() && unit->mHitPoints > 0
                            && (unit->mComplexUnit == NULL || unit->mComplexUnit->mUnknown340 == true)) {
                            KEPT now = URoundUp((KEPT)unit->mHitPoints / old * upgrade->mHitPoints);

                            if (unit->mHitPoints > 0)
                                unit->FUN_00616f30((S32)now);
                        }
                    }
                    for (U32 j = 0; j < player->GetWaitingCount(); j++) {
                        EEUnit *unit = (EEUnit *)player->FUN_0055fad7(j);

                        if (unit->mClass->mIndex == unitClass->GetIndex() && unit->mHitPoints > 0) {
                            S32 now = (S32)URoundUp((KEPT)unit->mHitPoints / old * upgrade->mHitPoints);

                            if (unit->mHitPoints > 0 && (unit->mComplexUnit == NULL || unit->mComplexUnit->mUnknown340 == true))
                                unit->FUN_00616f30(now);
                        }
                    }
                }
                break;
            }
            case kAttributeSpeed:
                upgrade->FUN_00628051(FUN_005b9e98(unitClass->GetSpeed(), upgrade->GetSpeed(), effect));
                break;
            case kAttributeFlightTime: {
                U32 old = upgrade->GetFlightTime();

                upgrade->mFlightTime = FUN_005b9ee6(unitClass->GetFlightTime(), old, effect);
                if (old > 0 && !EEWorld::DAT_00918300.mUnknownb98) {
                    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext) {
                        if (unit->mClass->mIndex == unitClass->GetIndex() && unit->mHitPoints > 0 && unit->mComplexUnit != NULL) {
                            S32 now = (S32)URoundUp((KEPT)unit->mComplexUnit->mFlightTime / old * upgrade->mFlightTime);

                            if (unit->mComplexUnit->mFlightTime > 0)
                                unit->mComplexUnit->SetFlightTime(now);
                        }
                    }
                    for (U32 j = 0; j < player->GetWaitingCount(); j++) {
                        EEUnit *unit = (EEUnit *)player->FUN_0055fad7(j);

                        if (unit->mClass->mIndex == unitClass->GetIndex() && unit->mHitPoints > 0 && unit->mComplexUnit != NULL) {
                            S32 now = (S32)URoundUp((KEPT)unit->mComplexUnit->mFlightTime / old * upgrade->mFlightTime);

                            if (unit->mComplexUnit->mFlightTime > 0)
                                unit->mComplexUnit->SetFlightTime(now);
                        }
                    }
                }
                break;
            }
            case kAttributeLeadership:
                upgrade->mLeadership = FUN_005b9e98(unitClass->GetLeadership(), upgrade->GetLeadership(), effect);
                break;
            case kAttributeArmor0:
                upgrade->mArmor[0] = FUN_005b9e98(unitClass->GetArmor(0), upgrade->GetArmor(0), effect);
                break;
            case kAttributeArmor2:
                upgrade->mArmor[2] = FUN_005b9e98(unitClass->GetArmor(2), upgrade->GetArmor(2), effect);
                break;
            case kAttributeArmor1:
                upgrade->mArmor[1] = FUN_005b9e98(unitClass->GetArmor(1), upgrade->GetArmor(1), effect);
                break;
            case kAttributeArmor3:
                upgrade->mArmor[3] = FUN_005b9e98(unitClass->GetArmor(3), upgrade->GetArmor(3), effect);
                break;
            case kAttributeArmor5:
                upgrade->mArmor[5] = FUN_005b9e98(unitClass->GetArmor(5), upgrade->GetArmor(5), effect);
                break;
            case kAttributeArmor4:
                upgrade->mArmor[4] = FUN_005b9e98(unitClass->GetArmor(4), upgrade->GetArmor(4), effect);
                break;
            case kAttributeTime0:
                FUN_005baf8f(effect, 0, player, unitClass, upgrade);
                break;
            case kAttributeTime1:
                FUN_005baf8f(effect, 1, player, unitClass, upgrade);
                break;
            case kAttributeTime2:
                FUN_005baf8f(effect, 2, player, unitClass, upgrade);
                break;
            case kAttributeTime3:
                FUN_005baf8f(effect, 3, player, unitClass, upgrade);
                break;
            case kAttributeTime4:
                FUN_005baf8f(effect, 4, player, unitClass, upgrade);
                break;
            case kAttributeTime5:
                FUN_005baf8f(effect, 5, player, unitClass, upgrade);
                break;
            case kAttributeTime6:
                FUN_005baf8f(effect, 6, player, unitClass, upgrade);
                break;
            case kAttributeConvertPriest:
                upgrade->mConvertPriest = true;
                break;
            case kAttributeConvertBuilding:
                upgrade->mConvertBuilding = true;
                break;
            case kAttributeAreaEffects:
                result = FUN_005ba24b(effect, number, who, unitClass, upgrade);
                break;
            case kAttribute41:
                upgrade->mField_38c = FUN_005b9ee6(unitClass->GetField_38c(), upgrade->GetField_38c(), effect);
                break;
#ifdef PORT
            case kAttributeTerrain:
                if (effect->field_3c >= 0 && effect->field_3c < 17)
                    upgrade->SetCanEnter(effect->field_3c, effect->set != 0.0f);
                break;
            case kAttributeRegeneration:
                upgrade->mRegeneration = FUN_005b9ee6(unitClass->mField_1e4, upgrade->mRegeneration, effect);
                break;
            case kAttributePower:
                upgrade->mPower = FUN_005b9ee6(unitClass->mPower, upgrade->mPower, effect);
                break;
            case kAttributeName: {
                UWideString name;
                gResource->GetString((U32)effect->set, name);
                upgrade->FUN_005b4775(name);
                break;
            }
#endif
            case 22:
            case 24:
            case 25:
            case 34:
            case 35:
                break;
            default:
                result = kErrorFailed;
                break;
            }
        }
    } else {
        result = kErrorFailed;
    }
    return result;
}

S32 FUN_005baebf(DbEffectRow *effect)
{
    EESoundObject *sound = EESoundObject::FUN_00405a58(effect->sound);
    S32 result = kErrorFailed;

    if (sound != NULL) {
        sound->FUN_004d4a51();
        result = keseOK;
    }
    return result;
}

S32 FUN_005baedd(DbEffectRow *effect, U32 number, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    S32 result = keseOK;

    if (player != NULL) {
        EETechTree *tree = player->mTechTree;
        EETechTreeNode *node = tree->FUN_004019a1(effect->tech);

        if (node != NULL)
            result = node->FUN_005bf335();
    } else {
        result = kErrorFailed;
    }
    return result;
}

S32 FUN_005baf21(DbEffectRow *effect, U32 number, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    S32 result = keseOK;

    if (player != NULL)
        player->mTechTree->FUN_005bc3de(effect->tech);
    else
        result = kErrorFailed;
    return result;
}

S32 FUN_005baf56(DbEffectRow *effect, U32 number, S32 technology, EEPlayer *who)
{
    EEPlayer *player = who != NULL ? who : EEWorld::DAT_00918300.GetPlayer(number);
    S32 result = keseOK;

    if (player != NULL)
        player->mTechTree->FUN_005bc440(effect->tech, technology);
    else
        result = kErrorFailed;
    return result;
}

// One of the times of a class: added, a share of the class's added, or set
void FUN_005baf8f(DbEffectRow *effect, S32 index, EEPlayer *player, EEUnitClass *unitClass, EEUnitClassUpgrade *upgrade)
{
    if (upgrade != NULL) {
        if (effect->add != 0.0f)
            upgrade->mTimes[index] += (S32)effect->add;
        else if (effect->multiply != 0.0f)
            upgrade->mTimes[index] += (S32)(unitClass->mTimes[index] * effect->multiply);
        else if (effect->set != 0.0f)
            upgrade->mTimes[index] = (S32)effect->set;
    }
}

void EEEvent::FUN_005b9fe0()
{
    EEGraphicObject *first = EEGraphicObject::DAT_008d1d54;
    EEGraphicObject *second = EEGraphicObject::DAT_008d1d58;
    EEGraphicObject *third = EEGraphicObject::DAT_008d1d5c;
    EEGraphicObject *fourth = EEGraphicObject::DAT_008d1d60;

    if (fourth != NULL) {
        fourth->FUN_004d343b();
        if (fourth->mIndex == -1)
            delete fourth;
    }
    if (third != NULL) {
        third->FUN_004d343b();
        if (third->mIndex == -1)
            delete third;
    }
    if (second != NULL) {
        second->FUN_004d343b();
        if (second->mIndex == -1)
            delete second;
    }
    if (first != NULL) {
        first->FUN_004d343b();
        if (first->mIndex == -1)
            delete first;
    }
}

S32 FUN_004f43a5(DbEffectRow *, U32, EEPlayer *)
{
    return 0;
}
