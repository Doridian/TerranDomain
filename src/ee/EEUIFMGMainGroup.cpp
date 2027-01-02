#include "EEUIFMGMainGroup.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/UIBackground.h"
#include "../lle/UIButton.h"
#include "../lle/UIControl.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIHotKey.h"
#include "../lle/UWideString.h"
#include "EEButtonObject.h"
#include "EEComplexUnit.h"
#include "EEFormation.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EEUICUnitIconBar.h"
#include "EEUIFMGStatusBox.h"
#include "EEUIFMGStatusButton.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnitBehavior.h"
#include "EEUnitClass.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../aoc/Powers.h"
#include "../common/Edition.h"
#include "EEEffect.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "UnitClassRows.h"
#endif

// The form's controls (our names)
const U32 kAttributeLabels = 32;                // nine
const U32 kAttributes = 69;
const U32 kOrderButtons = 78;                   // nine
const U32 kOrderButtonCount = 9;
const U32 kBuildButtons = 110;
const U32 kBuildButtonCount = 96;
const U32 kTimerLabels = 208;                   // three
const U32 kTimerCount = 3;
const U32 kUnitIconBar = 222;
const U32 kCancelButton = 244;
const U32 kFormationButtons = 236;              // one for each formation: the order's button looks like it

const U32 kBehaviorGroup = 9;                   // the form's groups with a row of buttons, and their pictures
const U32 kFormationGroup = 8;
const U32 kBehaviorBackground = 0x97;
const U32 kFormationBackground = 0x98;
const U32 kButtonHotKeys = 2;                   // the form's group for the buttons' hot keys
const U32 kTimedTemple = 66;                    // the class whose orders wait for a time

#define SAME_LOOK(button, control)                                                                                    \
    (button)->SetNormalBitmap(((UIButton *)mForm->GetControl(control))->GetNormalBitmap());                           \
    (button)->SetPressedBitmap(((UIButton *)mForm->GetControl(control))->GetPressedBitmap())

EEUIFMGMainGroup::EEUIFMGMainGroup(EEUIFMainGame *form) : EEUIFMGGroup(form)
{
    mUnknown21 = false;
    mUnitID = 0;
    mHasUnit = false;
    mHitPoints = 0;
    mUnknown1c = 0;
    mUnknown8 = new EEUIFMGStatusBox(form);
}

EEUIFMGMainGroup::~EEUIFMGMainGroup()
{
    delete mUnknown8;
}

// The rows of buttons for the behaviours and the formations go (our name).
__forceinline void CloseRows()
{
    gUIManager->GetUnknown12c()->GetEntityGroup(kBehaviorGroup)->Disable();
    gUIManager->GetUnknown12c()->GetBackgroundByID(kBehaviorBackground)->SetVisibility(false);
    gUIManager->GetUnknown12c()->GetEntityGroup(kFormationGroup)->Disable();
    gUIManager->GetUnknown12c()->GetBackgroundByID(kFormationBackground)->SetVisibility(false);
}

void EEUIFMGMainGroup::Slot04()
{
    EEUnit *unit = FUN_006518bb();

    if (mForm->mUnknown5c0 != 0 && !EEWorld::DAT_00918300.mUnknownba0)
        mForm->GetControl(kCancelButton)->SetDisplayMode(kDisplayShown);
    else
        mForm->GetControl(kCancelButton)->SetDisplayMode(kDisplayHidden);
    if (mHasUnit) {
        if (unit == NULL) {
            mHasUnit = false;
            FUN_00651818(NULL);
            CloseRows();
        } else if (unit->mUnitID != mUnitID) {
            mUnitID = unit->mUnitID;
            FUN_00651818(unit);
            CloseRows();
        } else {
            if (mUnknown21) {
                mUnknown21 = false;
                FUN_00651818(unit);
            }
            FUN_0065241c(unit);
        }
    } else if (unit != NULL) {
        mHasUnit = true;
        mUnitID = unit->mUnitID;
        FUN_00651818(unit);
    }
}

void EEUIFMGMainGroup::FUN_00651818(EEUnit *unit)
{
    if (unit != NULL && unit->mComplexUnit != NULL && unit->mPlayer == EEWorld::DAT_00918300.GetOwnPlayer()) {
        if (unit->mClass->mClassType == kClassLandCitizen)
            mUnknownc = kButtonsAll;
        else
            mUnknownc = kButtonsAll;
    } else
        mUnknownc = kButtonsNone;
#ifdef PORT
    EndTicker();                                // aoc:00668070
    if (IsConquest() && mUnknownc == kButtonsAll && unit->mClass->mIndex == kMarket) {
        const U32 kTickerEffect = 284;          // dbgfxeffects
        EEGraphicEffect *effect = EEGraphicEffect::FUN_00404c83(kTickerEffect);

        mUnknownc = kButtonsMarket;
        if (effect == NULL || EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, effect, &mTicker, 0, 0, 0) != keseOK)
            mTicker = 0;
        else if (EEEffect *made = EEWorld::DAT_00918300.GetEffects()->FUN_004fbe3e(mTicker))
            made->mIsSaved = false;
    }
#endif
    if (unit != NULL) {
        mHitPoints = unit->mHitPoints;
        mUnknown1c = unit->mClass->mField_32c;
    } else {
        mHitPoints = 0;
        mUnknown1c = 0;
    }
    mUnknown8->FUN_006549c1(unit);
    mUnknown18 = 0;
    if (mForm->GetControl(kUnitIconBar) != NULL)
        dynamic_cast<EEUICUnitIconBar *>(mForm->GetControl(kUnitIconBar))->FUN_00644844();
    FUN_00651a19(unit);
}

EEUnit *EEUIFMGMainGroup::FUN_006518bb()
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    U32 count = selection->FUN_0055d82a();
    EEUnit *unit = NULL;

    for (U32 i = 0; i < count; i++) {
        unit = selection->FUN_0055d81b(i);
        if (unit->mHitPoints != 0)
            break;
#ifdef PORT
        unit = NULL;            // all are dead: the first, below
#endif
    }
    if (unit == NULL) {
        if (count != 0)
            unit = selection->FUN_0055d81b(0);
        else
            unit = EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown9dc;
    }
    return unit;
}

void EEUIFMGMainGroup::FUN_0065191b(EEUIFMainGame *form)
{
    U32 i;

    mUnknown8->FUN_006557a2();
    mUnknown8->mPortrait = (EEUICPortrait *)form->GetControl(42);
    mUnknown8->mOwner = (UITextLabel *)form->GetControl(100);
    mUnknown8->mName = (UITextLabel *)form->GetControl(43);
    mUnknown8->mHitPoints = (EEUIFMGStatusBar *)form->GetControl(30);
    mUnknown8->mPower = (EEUIFMGStatusBar *)form->GetControl(31);
    mUnknown8->mUnknown98 = (UITextLabel *)form->GetControl(41);
#ifdef PORT
    if (IsConquest()) {
        mUnknown8->mSmallPower = (EEUIFMGStatusBar *)form->GetControl(50);
        mUnknown8->mMiddlePower = (EEUIFMGStatusBar *)form->GetControl(51);
    }
#endif
    for (i = kAttributes; i < kAttributes + 5; i++)
        mUnknown8->SetAttribute(i - kAttributes, form->GetControl(i), form->GetControl(i - kAttributes + kAttributeLabels));
    for (i = kAttributes + 5; i < kAttributes + kMaxAttributes; i++)
        mUnknown8->SetAttribute(i - kAttributes, form->GetControl(i), form->GetControl(i - kAttributes + kAttributeLabels));
    mForm->RemoveAllHotKeysForAGroup(kButtonHotKeys);
    mHasUnit = false;
}

#ifdef PORT
static void SetEvents(UIHotKey &key, EEUIFMGStatusButton *button)
{
    UIEvent *event = new EEUIEMGHotKeyStatusButton(button, true);

    key.SetJustPressedEvent(event);
    event->Dereference();
    event = new EEUIEMGHotKeyStatusButton(button, false);
    key.SetJustUnpressedEvent(event);
    event->Dereference();
}

void EEUIFMGMainGroup::ShowOrder(U32 order, U32 control)
{
    EEButtonObject *object = EEButtonObject::FUN_005bb037(order);
    EEUIFMGStatusButton *button = (EEUIFMGStatusButton *)mForm->GetControl(control);

    if (object == NULL)
        return;
    button->FUN_00658587(order);
    button->SetDisplayMode(kDisplayShown);
    if (object->FUN_00652643() == NULL)
        return;
    object->FUN_00652643()->SetAlwaysFire(true);
    SetEvents(*object->FUN_00652643(), button);
    mForm->AddHotKey(*object->FUN_00652643(), kButtonHotKeys);
    if (mUnknownc == kButtonsMarket) {          // and with shift, for five times as much
        UIHotKey five(mForm, *object->FUN_00652643());

        five.SetModifier(0xe1, 0);
        SetEvents(five, button);
        mForm->AddHotKey(five, kButtonHotKeys);
    }
}

void EEUIFMGMainGroup::ShowConquestOrders(EEUnit *unit)
{
    EEPlayer *player = unit->GetPlayer();
    U32 order;

    if (mUnknownc == kButtonsMarket) {
        for (order = kOrderTrades; order < kOrderTrades + kTradeCount; order++)
            if (EEButtonObject::FUN_005bb037(order) != NULL)
                ShowOrder(order, kBuildButtons + EEButtonObject::FUN_005bb037(order)->GetPlace());
    } else if (mUnknownc == kButtonsOrders || mUnknownc == kButtonsAll) {
        if (CanBeFanatic(unit->mComplexUnit) && EEButtonObject::FUN_005bb037(kOrderFanaticism) != NULL)
            ShowOrder(kOrderFanaticism, kBuildButtons + EEButtonObject::FUN_005bb037(kOrderFanaticism)->GetPlace());
        if (HasPower(player, kPowerJustInTimeManufacturing) && CanHurry(unit->GetClass())) {
            order = player->mIsInHurry ? kOrderHurryOn : kOrderHurryOff;
            if (EEButtonObject::FUN_005bb037(order) != NULL)
                ShowOrder(order, kBuildButtons + EEButtonObject::FUN_005bb037(order)->GetPlace());
        }
    }
}

// aoc:0063d5c3
void EEUIFMGMainGroup::EndTicker()
{
    if (mTicker != 0)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fbeb2(mTicker);
    mTicker = 0;
}
#endif

void EEUIFMGMainGroup::FUN_00651a19(EEUnit *unit)
{
    EEComplexUnit *complexUnit = unit != NULL ? unit->GetComplexUnit() : NULL;
    U32 i;

    mForm->RemoveAllHotKeysForAGroup(kButtonHotKeys);
    for (i = 0; i < kBuildButtonCount; i++) {
        mForm->GetControl(kBuildButtons + i)->SetDisplayMode(kDisplayHidden);
        ((EEUIFMGStatusButton *)mForm->GetControl(kBuildButtons + i))->FUN_0065787c();
    }
    for (i = 0; i < kOrderButtonCount; i++) {
        mForm->GetControl(kOrderButtons + i)->SetDisplayMode(kDisplayHidden);
        ((EEUIFMGStatusButton *)mForm->GetControl(kOrderButtons + i))->FUN_0065787c();
    }
    mForm->GetControl(kTimerLabels)->SetDisplayMode(kDisplayHidden);
    mForm->GetControl(kTimerLabels + 1)->SetDisplayMode(kDisplayHidden);
    mForm->GetControl(kTimerLabels + 2)->SetDisplayMode(kDisplayHidden);

    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown467 ? NULL : EEWorld::DAT_00918300.GetOwnPlayer();

    if (unit == NULL || complexUnit == NULL || !complexUnit->mUnknown340 || unit->mHitPoints == 0
        || !complexUnit->mUnknown335 || unit->mPlayer != player
        || mForm->GetControl(kCancelButton)->GetDisplayMode() != kDisplayHidden || player == NULL
        || player->Slot74() != true)
        return;

    EETechTree *tree = player->mTechTree;
    EEUnitClass *unitClass = unit->GetClass();

#ifdef PORT
    if (IsConquest())
        ShowConquestOrders(unit);
#endif
    if (mUnknownc == kButtonsOrders || mUnknownc == kButtonsAll) {
        for (i = 0; i < kOrderButtonCount; i++) {
            U32 order = unitClass->mField_16c[i];

            if (order >= 2 && order < kNumOrders) {
                EEButtonObject *object = EEButtonObject::FUN_005bb037(order);

                if (object != NULL) {
                    EEUIFMGStatusButton *button = (EEUIFMGStatusButton *)mForm->GetControl(kOrderButtons + i);

                    button->FUN_00658587(unitClass->mField_16c[i]);
                    if (unitClass->mField_16c[i] == kOrderBehavior) {
                        if (complexUnit->GetBehavior() == EEComplexUnit::FUN_005e7c01(0)) {
                            SAME_LOOK(button, 232);
                        } else if (complexUnit->GetBehavior() == EEComplexUnit::FUN_005e7c01(1)) {
                            SAME_LOOK(button, 228);
                        } else if (complexUnit->GetBehavior() == EEComplexUnit::FUN_005e7c01(2)) {
                            SAME_LOOK(button, 233);
                        } else if (complexUnit->GetBehavior() == EEComplexUnit::FUN_005e7c01(5)) {
                            SAME_LOOK(button, 229);
                        } else
                            ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGMainGroup.cpp", 441,
                                     "false");
                    } else if (unitClass->mField_16c[i] == kOrderFormation) {
                        EEFormationKind kind = player->mPredictedSelection->mFormation->mKind;

                        if (kind == kFormationShortLine) {
                            SAME_LOOK(button, kFormationButtons);
                        } else if (kind == kFormationLongLine) {
                            SAME_LOOK(button, kFormationButtons + 1);
                        } else if (kind == kFormationLooseLine) {
                            SAME_LOOK(button, kFormationButtons + 2);
                        } else if (kind == kFormationStaggeredLine) {
                            SAME_LOOK(button, kFormationButtons + 3);
                        } else if (kind == kFormationDeepWedge) {
                            SAME_LOOK(button, kFormationButtons + 4);
                        } else if (kind == kFormationShallowWedge) {
                            SAME_LOOK(button, kFormationButtons + 5);
                        } else if (kind == kFormationInwardCircle) {
                            SAME_LOOK(button, kFormationButtons + 6);
                        } else if (kind == kFormationOutwardCircle) {
                            SAME_LOOK(button, kFormationButtons + 7);
                        } else
                            ESVerify("C:\\sssi development\\Empire Earth\\User Interface Thread\\EEUIFMGMainGroup.cpp", 488,
                                     "false");
                    }
                    button->SetDisplayMode(kDisplayShown);
                    if (object->FUN_00652643() != NULL) {
                        UIEvent *event;

                        object->FUN_00652643()->SetAlwaysFire(true);
                        event = new EEUIEMGHotKeyStatusButton(button, true);
                        object->FUN_00652643()->SetJustPressedEvent(event);
                        event->Dereference();
                        event = new EEUIEMGHotKeyStatusButton(button, false);
                        object->FUN_00652643()->SetJustUnpressedEvent(event);
                        event->Dereference();
                        mForm->AddHotKey(*object->FUN_00652643(), kButtonHotKeys);
                    }
                }
            }
        }
    } else if (mUnknownc == kButtonsBuild) {
        ((EEUIFMGStatusButton *)mForm->GetControl(kOrderButtons))->FUN_00658587(kOrderStop);
        mForm->GetControl(kOrderButtons)->SetDisplayMode(kDisplayShown);
    }
    if (complexUnit->mClass->GetIndex() == kTimedTemple)
        FUN_006522c6(unit);
    if (mUnknownc == kButtonsBuild || mUnknownc == kButtonsAll) {
        for (S32 j = 0; j < (S32)unitClass->mBuildTechCount; j++) {
            EETechTreeNode *node = tree->FUN_004019a1(unitClass->mBuildTechs[j]);
            EEButtonObject *object = node->mButton;

            if (object->GetPlace() >= 0 && object->GetPlace() < 10000 && node->FUN_005be746()
                && (node->mUnknown1d || complexUnit->FUN_004928b7(node->GetId()))) {
#ifdef PORT
                // a technology that is only there for an order, which comes after the class's own: the paratroopers' rally point
                if (IsConquest() && object->GetIndex() < (S32)kNumOrders && node->mData->mKind == kTechOrder) {
                    U32 at = 0;

                    while (at < kOrderButtonCount
                           && mForm->GetControl(kOrderButtons + at)->GetDisplayMode() != kDisplayHidden)
                        at++;
                    if (at < kOrderButtonCount)
                        ShowOrder(object->GetIndex(), kOrderButtons + at);
                    continue;
                }
#endif
                S32 place = object->GetPlace() >= 0 && object->GetPlace() <= 95 ? object->GetPlace() : 95;
                EEUIFMGStatusButton *button = (EEUIFMGStatusButton *)mForm->GetControl(kBuildButtons + place);

                button->FUN_006585bf(unitClass->mBuildTechs[j], unitClass->GetIndex(), unit->mUnitID);
                mForm->GetControl(kBuildButtons + place)->SetDisplayMode(kDisplayShown);
                if (node->FUN_00652668() != NULL) {
                    UIEvent *event;

                    node->FUN_00652668()->SetAlwaysFire(true);
                    event = new EEUIEMGHotKeyStatusButton(button, true);
                    node->FUN_00652668()->SetJustPressedEvent(event);
                    event->Dereference();
                    event = new EEUIEMGHotKeyStatusButton(button, false);
                    node->FUN_00652668()->SetJustUnpressedEvent(event);
                    event->Dereference();

                    // and with shift, for five of them
                    UIHotKey five(mForm, *node->FUN_00652668());

                    five.SetModifier(0xe1, 0);
                    event = new EEUIEMGHotKeyStatusButton(button, true);
                    five.SetJustPressedEvent(event);
                    event->Dereference();
                    event = new EEUIEMGHotKeyStatusButton(button, false);
                    five.SetJustUnpressedEvent(event);
                    event->Dereference();
                    mForm->AddHotKey(five, kButtonHotKeys);
                    mForm->AddHotKey(*node->FUN_00652668(), kButtonHotKeys);
                }
            }
        }
    }
    SPEND(8, EEWorld::DAT_00918300.mUnknown9c0.size());
}

void EEUIFMGMainGroup::FUN_006522c6(EEUnit *unit)
{
    UWideString text;
    EEComplexUnit *complexUnit = unit->GetComplexUnit();

    if (complexUnit != NULL && complexUnit->mClass->GetIndex() == kTimedTemple) {
        U32 i;

        for (i = 0; i < kTimerCount; i++) {
            UIButton *label = (UIButton *)mForm->GetControl(kTimerLabels + i);
            U32 time = complexUnit->GetGoalQueue(i + 1).FUN_005f5b29();

            if (time > 0) {
                U32 minutes;
                U32 seconds;

                gPhysicsThread->FUN_00546433(minutes, seconds, time);
                sprintf(text, "%d:%.2d", minutes, seconds);
                label->SetDisplayMode(kDisplayShown);
                label->SetText(text, gFontArial10);
            } else
                label->SetDisplayMode(kDisplayHidden);
        }
        if (complexUnit->mPlayer == EEWorld::DAT_00918300.GetOwnPlayer()) {
            for (i = 0; i < kOrderButtonCount; i++) {
                if ((U32)complexUnit->mClass->mField_16c[i] >= 2 && (U32)complexUnit->mClass->mField_16c[i] < kNumOrders
                    && complexUnit->mClass->mField_16c[i] == kOrderAtomicRally) {
                    EEButtonObject::FUN_005bb037(complexUnit->mClass->mField_16c[i]);
                    if (((EEPlayer *)complexUnit->mPlayer)->mTechTree->GetCurrentEpoch() < 10)
                        mForm->GetControl(kOrderButtons + i)->SetDisplayMode(kDisplayHidden);
                }
            }
        }
    }
    SPEND(8, EEWorld::DAT_00918300.mUnknown9c0.size());
}

void EEUIFMGMainGroup::FUN_0065241c(EEUnit *unit)
{
    U32 i;

    for (i = 0; i < kBuildButtonCount; i++) {
        ((EEUIFMGStatusButton *)mForm->GetControl(kBuildButtons + i))->mCount = 0;
        mForm->GetControl(kBuildButtons + i)->SetDirty(true);
    }
    if (unit->mHitPoints == 0 && mHitPoints != 0)
        FUN_00651a19(unit);
    else if (unit->mLink != NULL && unit->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer()) {
        EEComplexUnit *complexUnit = unit->GetComplexUnit();
        bool isCitizen = complexUnit->mClass->GetIsCitizen();
        bool isTimed = complexUnit->mClass->mIndex == kTimedTemple;
        U32 count = isCitizen ? complexUnit->mCitizenBuildQueue.size() : complexUnit->FUN_0049290c();

        for (i = 0; i < count; i++) {
            U32 same = 1;
            S32 technology;

            if (isCitizen) {
                technology = complexUnit->FUN_00652690(i)->mClass->mTech;
                while (i + 1 < count && complexUnit->FUN_00652690(i + 1)->mClass->mTech == technology) {
                    i++;
                    same++;
                }
            } else {
                technology = complexUnit->GetQueued(i);
                while (i + 1 < count && complexUnit->GetQueued(i + 1) == technology) {
                    i++;
                    same++;
                }
            }
            for (U32 j = 0; j < kBuildButtonCount; j++) {
                if (!((EEUIFMGStatusButton *)mForm->GetControl(kBuildButtons + j))->mIsOrder
                    && ((EEUIFMGStatusButton *)mForm->GetControl(kBuildButtons + j))->mTechnology == technology) {
                    ((EEUIFMGStatusButton *)mForm->GetControl(kBuildButtons + j))->mCount += same;
                    break;
                }
            }
        }
        if (isTimed)
            FUN_006522c6(unit);
        mUnknown8->FUN_00656cf2(complexUnit,
                                complexUnit->GetPlayer()->FUN_00642e3d(complexUnit->GetClass()->GetIndex()));
    }
    mUnknown8->FUN_00655e96(unit);
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
}

bool EEUIFMGMainGroup::Slot14()
{
    EEUnit *unit = FUN_006518bb();
    bool hasChanged = false;

    if (mHasUnit)
        hasChanged = unit != EEWorld::DAT_00918300.GetUnit(mUnitID);
    else if (unit != NULL)
        hasChanged = true;
    return hasChanged;
}

void EEUIFMGMainGroup::Slot10()
{
    mUnknown21 = true;
}
