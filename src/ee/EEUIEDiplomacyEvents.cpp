// The events of the form for diplomacy and tribute (EEUIEDS*). The original has them in "UI Events\", but the file's
// name isn't known.
#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/GETextureCoordinate.h"
#include "../lle/ISEntity.h"
#include "../lle/InputSystem.h"
#include "../lle/ISKeyboard.h"
#include "../lle/UIBitmap.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIDualButton.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEClient.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "MinMax.h"
#ifdef PORT
#include "../../port/OrderChecks.h"
#endif

// The form's controls: a row for the own player, then one for each of the others (our names)
const U32 kOwnRow = 11;                         // the picture, the name, the civilization
const U32 kOwnResources = 14;                   // five, in the order of the enumeration below
const U32 kOtherRows = 19;
const U32 kControlsPerRow = 11;
const U32 kOtherResources = 6;                  // the row's buttons for them
const U32 kOtherRowsLast = 183;
const U32 kOkButton = 184;
const U32 kClearButton = 185;
const U32 kCancelButton = 186;

const S32 kStringAlly = 0x7349;
const S32 kStringEnemy = 0x734a;

// The kinds of resource (our names)
enum {
    kFood = 2,
    kWood = 3,
    kStone = 4,
    kGold = 5,
    kIron = 6
};

const S32 kSmallTribute = 100;                  // for a click
const S32 kLargeTribute = 500;                  // with Shift
const S32 kMostTribute = 99999;

#define OWN_PLAYER EEWorld::DAT_00918300.GetOwnPlayer()

// The pictures of a player's state in the texture (our names)
#define kIconBottom 0.1875f
#define kIconRight 0.1875f
#define kComputerLeft 0.1953125f
#define kComputerRight 0.3828125f
#define kObserverLeft 0.390625f
#define kObserverRight 0.578125f
#define kDefeatedLeft 0.5859375f
#define kDefeatedRight 0.7734375f

#define CORNERS(left, right)                                                                                          \
    topLeft.SetU(left);                                                                                               \
    topLeft.SetV(0.0f);                                                                                               \
    bottomRight.SetU(right);                                                                                          \
    bottomRight.SetV(kIconBottom);                                                                                    \
    topRight.SetU(right);                                                                                             \
    topRight.SetV(0.0f);                                                                                              \
    bottomLeft.SetU(left);                                                                                            \
    bottomLeft.SetV(kIconBottom)
#define SET_CORNERS(bitmap) (bitmap)->GetBitmap()->SetTextureCoordinates(topLeft, topRight, bottomLeft, bottomRight)
#define TEXT_LABEL(index) dynamic_cast<UITextLabel *>(form->GetControl(index))
#define BUTTON(index) dynamic_cast<UIButton *>(form->GetControl(index))
#define TRIBUTE_BUTTON                                                                                                \
    button = BUTTON(control);                                                                                         \
    button->SetText(zero, button->GetGEText()->GetFont());                                                            \
    if (isHidden)                                                                                                     \
        button->SetDisplayMode(kDisplayHidden);                                                                       \
    else                                                                                                              \
        button->GetGEText()->SetFgColor(other->mColor);                                                               \
    button->SetTriggerEvent(kTriggerButtonUp, leftEvent);                                                             \
    button->SetTriggerEvent(kTriggerRightButtonUp, rightEvent);                                                       \
    control++

// (our name)
inline EEPlayer *GetPlayer(U32 number) { return EEWorld::DAT_00918300.GetPlayer(number); }

// Compiled without optimisation, as the original. The names of the locals decide where these are in the frame
#pragma optimize("", off)
S32 EEUIEDSOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString zero("0");
    UWideString empty("");
    UWideString ally;
    UWideString enemy;
    GETextureCoordinate topLeft;
    GETextureCoordinate topRight;
    GETextureCoordinate bottomLeft;
    GETextureCoordinate bottomRight;
    EEPlayer *player = OWN_PLAYER;
    U32 own = player->mPlayerNumber;
    U32 i = 1;
    UIBitmap *bitmap;
    UITextLabel *label;
    UIButton *button;
    UICheckBox *checkBox;
    EEPlayer *other;
    bool isHidden;

    gResource->GetString(kStringAlly, ally);
    gResource->GetString(kStringEnemy, enemy);

    UIEvent *chatEvent = new EEUIEDSCustomChatCheckBox;
    UIEvent *allyEvent = new EEUIEDSAlliedCheckBox;
    UIEvent *leftEvent = new EEUIEDSTributeLClick;
    UIEvent *rightEvent = new EEUIEDSTributeRClick;
    UIEvent *okEvent = new EEUIEDSOKButton;
    UIEvent *clearEvent = new EEUIEDSClearTribute;
    UIEvent *cancelEvent = new EEUIEDSCancel;
    U32 control = kOwnRow;

    bitmap = dynamic_cast<UIBitmap *>(form->GetControl(control));
    if (player->GetUnknowna30() == 2) {
        CORNERS(kDefeatedLeft, kDefeatedRight);
    } else if (player->GetUnknown467()) {
        CORNERS(kObserverLeft, kObserverRight);
    } else {
        CORNERS(0.0f, kIconRight);
    }
    SET_CORNERS(bitmap);
    bitmap->SetBgColor(GEColor(0.667f, 0.616f, 0.0f));
    control++;
    label = TEXT_LABEL(control);
    label->SetText(player->mName);
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    label = TEXT_LABEL(control);
    label->SetText(UWideString(player->mUnknown468.mName));
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    label = TEXT_LABEL(control);
    label->SetText(player->GetResource(kFood));
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    label = TEXT_LABEL(control);
    label->SetText(player->GetResource(kWood));
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    label = TEXT_LABEL(control);
    label->SetText(player->GetResource(kStone));
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    label = TEXT_LABEL(control);
    label->SetText(player->GetResource(kGold));
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    label = TEXT_LABEL(control);
    label->SetText(player->GetResource(kIron));
    label->GetGEText()->SetFgColor(player->mColor);
    control++;
    button = BUTTON(kOkButton);
    button->SetTriggerEvent(kTriggerButtonUp, okEvent);
    button = BUTTON(kClearButton);
    button->SetTriggerEvent(kTriggerButtonUp, clearEvent);
    button = BUTTON(kCancelButton);
    button->SetTriggerEvent(kTriggerButtonUp, cancelEvent);

    control = kOtherRows;
    if (i == own)
        i++;
    while (control <= kOtherRowsLast) {
        if (i < EEWorld::DAT_00918300.GetPlayerCount())
            other = GetPlayer(i);
        else
            other = NULL;
        isHidden = other == NULL || other->GetUnknown467() || (other->Slot74() && other->GetUnknown464() == 0xff)
                   || other->GetUnknowna30() == 2;

        bitmap = dynamic_cast<UIBitmap *>(form->GetControl(control));
        if (other == NULL) {
            bitmap->SetDisplayMode(kDisplayHidden);
        } else {
            if (other->GetUnknowna30() == 2) {
                CORNERS(kDefeatedLeft, kDefeatedRight);
                if (other->Slot74())
                    bitmap->SetBgColor(GEColor(0.667f, 0.616f, 0.0f));
                else
                    bitmap->SetBgColor(GEColor(0.85f, 0.85f, 0.85f));
            } else if (other->Slot74()) {
                if (other->GetUnknown464() == 0xff) {
                    CORNERS(kComputerLeft, kComputerRight);
                } else if (other->GetUnknown467()) {
                    CORNERS(kObserverLeft, kObserverRight);
                } else {
                    CORNERS(0.0f, kIconRight);
                }
                bitmap->SetBgColor(GEColor(0.667f, 0.616f, 0.0f));
            } else {
                CORNERS(0.0f, kIconRight);
                bitmap->SetBgColor(GEColor(0.85f, 0.85f, 0.85f));
            }
            SET_CORNERS(bitmap);
        }
        control++;

        checkBox = dynamic_cast<UICheckBox *>(form->GetControl(control));
        checkBox->SetChecked(other == NULL ? false : player->GetUnknownb2c(i) == true);
        if (isHidden)
            checkBox->SetDisplayMode(kDisplayHidden);
        checkBox->SetTriggerEvent(kTriggerChecked, chatEvent);
        checkBox->SetTriggerEvent(kTriggerUnchecked, chatEvent);
        control++;

        label = TEXT_LABEL(control);
        label->SetText(other == NULL ? empty : other->mName);
        if (isHidden)
            label->SetDisplayMode(kDisplayHidden);
        else
            label->GetGEText()->SetFgColor(other->mColor);
        control++;

        label = TEXT_LABEL(control);
        label->SetText(other == NULL ? empty : UWideString(other->mUnknown468.mName));
        if (isHidden)
            label->SetDisplayMode(kDisplayHidden);
        else
            label->GetGEText()->SetFgColor(other->mColor);
        control++;

        label = TEXT_LABEL(control);
        label->SetText(other == NULL ? empty : (other->GetIsEnemy(player->GetPlayerNumber()) == 0 ? ally : enemy));
        if (isHidden)
            label->SetDisplayMode(kDisplayHidden);
        else
            label->GetGEText()->SetFgColor(other->mColor);
        control++;

        checkBox = dynamic_cast<UICheckBox *>(form->GetControl(control));
        checkBox->SetChecked(other == NULL ? false : player->GetIsEnemy(i) == 0);
        if (isHidden)
            checkBox->SetDisplayMode(kDisplayHidden);
        if (!EEWorld::DAT_00918300.GetLockTeams()) {
            checkBox->SetTriggerEvent(kTriggerChecked, allyEvent);
            checkBox->SetTriggerEvent(kTriggerUnchecked, allyEvent);
        } else {
            checkBox->SetDisabled(true);
        }
        control++;

        TRIBUTE_BUTTON;
        TRIBUTE_BUTTON;
        TRIBUTE_BUTTON;
        TRIBUTE_BUTTON;
        TRIBUTE_BUTTON;
        i++;
        if (i == own)
            i++;
    }
    chatEvent->Dereference();
    allyEvent->Dereference();
    leftEvent->Dereference();
    rightEvent->Dereference();
    okEvent->Dereference();
    clearEvent->Dereference();
    cancelEvent->Dereference();
    SPEND(3, form->GetControl(0));
    return 0;
}
#pragma optimize("", on)

// How much more of a button's resource the player has, with what giving it costs
static S32 FUN_005c52e3(UIForm *form, U32 control)
{
    S32 amount;
    float cost;

    {
        UWideString text;
        UITextLabel *label = dynamic_cast<UITextLabel *>(
            form->GetControl((control - kOtherRows) % kControlsPerRow - kOtherResources + kOwnResources));

        amount = label->GetTextAsInt(0);
        cost = OWN_PLAYER->mUnknowna38;
    }
    return (S32)((amount + 0.0001f) / (cost + 1.0001f));
}

// Which resource a button is for
static S32 FUN_005c5369(U32 control)
{
    S32 resource = 0;

    switch ((control - kOtherRows) % kControlsPerRow - kOtherResources) {
    case 0:
        resource = kFood;
        break;
    case 1:
        resource = kWood;
        break;
    case 2:
        resource = kStone;
        break;
    case 3:
        resource = kGold;
        break;
    case 4:
        resource = kIron;
        break;
    }
    return resource;
}

// The player has more of a resource, or less: what is typed into the form is taken at once
static void FUN_005c5672(UIForm *form, S32 resource, S32 amount)
{
    EEPlayer *player = OWN_PLAYER;
    U32 control = kOwnResources - 1;

    if (player != NULL) {
        switch (resource) {
        case kFood:
            control = kOwnResources;
            break;
        case kWood:
            control = kOwnResources + 1;
            break;
        case kStone:
            control = kOwnResources + 2;
            break;
        case kGold:
            control = kOwnResources + 3;
            break;
        case kIron:
            control = kOwnResources + 4;
            break;
        }

        UITextLabel *label = dynamic_cast<UITextLabel *>(form->GetControl(control));
        S32 before = label->GetTextAsInt(0);

        label->SetText(before + amount);
#ifdef PORT
        if (IsFixed(kFixOrdersAreChecked))      // EEMPayTribute takes it
            return;
#endif
        DAT_0091984c->ProcessLocalUserInput(
            new EEMAddRemoveResources(player->GetPlayerNumber(), resource, amount > 0 ? amount : -amount, amount > 0),
            kNESlotAll);
    }
}

// Gives back all that the form's buttons have taken
static void FUN_005c53a4(UIForm *form)
{
    UWideString text;
    EEPlayer *player = OWN_PLAYER;
    U32 own = player->mPlayerNumber;
    UIButton *button;
    S32 food = 0;
    S32 wood = 0;
    S32 gold = 0;
    S32 stone = 0;
    S32 iron = 0;
    U32 control;

#ifdef PORT
    if (IsFixed(kFixOrdersAreChecked)) {        // nothing is taken yet
        for (S32 resource = kFood; player != NULL && resource <= kIron; resource++)
            TEXT_LABEL(kOwnResources + resource - kFood)->SetText(player->mResources[resource]);
        return;
    }
#endif
    if (player != NULL) {
        for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            if (i == own)
                continue;
            control = kOtherRows + i * kControlsPerRow;
            if (i > own)
                control -= 2 * kControlsPerRow;
            else
                control -= kControlsPerRow;
            control += kOtherResources;
            button = dynamic_cast<UIButton *>(form->GetControl(control));
            text = button->GetGEText()->GetText();
            food += atoi(text);
            control++;
            button = dynamic_cast<UIButton *>(form->GetControl(control));
            text = button->GetGEText()->GetText();
            wood += atoi(text);
            control++;
            button = dynamic_cast<UIButton *>(form->GetControl(control));
            text = button->GetGEText()->GetText();
            stone += atoi(text);
            control++;
            button = dynamic_cast<UIButton *>(form->GetControl(control));
            text = button->GetGEText()->GetText();
            gold += atoi(text);
            control++;
            button = dynamic_cast<UIButton *>(form->GetControl(control));
            text = button->GetGEText()->GetText();
            iron += atoi(text);
        }
        if (food > 0)
            FUN_005c5672(form, kFood, food + (S32)(OWN_PLAYER->GetUnknowna38() * food));
        if (wood > 0)
            FUN_005c5672(form, kWood, wood + (S32)(OWN_PLAYER->GetUnknowna38() * wood));
        if (stone > 0)
            FUN_005c5672(form, kStone, stone + (S32)(OWN_PLAYER->GetUnknowna38() * stone));
        if (gold > 0)
            FUN_005c5672(form, kGold, gold + (S32)(OWN_PLAYER->GetUnknowna38() * gold));
        if (iron > 0)
            FUN_005c5672(form, kIron, iron + (S32)(OWN_PLAYER->GetUnknowna38() * iron));
    }
}

// More of a resource for a player, as far as there is any
S32 EEUIEDSTributeLClick::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UWideString before;
    UWideString after;
    UIButton *button = dynamic_cast<UIButton *>(entity);
    ISEntity *shift;

    gISKeyboard->GetEntity(ISKeyboard::kShiftKey, shift);

    S32 step = shift->GetValue() > 0 ? kLargeTribute : kSmallTribute;
    GEText *text = button->GetGEText();

    before = text->GetText();

    S32 old = atoi(before);
    S32 most = old + FUN_005c52e3(form, button->GetIndex());
    S32 amount = EE_MIN(most, EE_MIN(kMostTribute, old + step));

    sprintf(after, "%d", amount);
    button->SetText(after, text->GetFont());
#ifdef PORT
    if (IsFixed(kFixOrdersAreChecked)) {
        // what will be taken: the original's rounding differs by one here and there
        if (old != amount)
            FUN_005c5672(form, FUN_005c5369(button->GetIndex()),
                         TributeCost(old, OWN_PLAYER->GetUnknowna38()) - TributeCost(amount, OWN_PLAYER->GetUnknowna38()));
        return 0;
    }
#endif
    if (old != amount)
        FUN_005c5672(form, FUN_005c5369(button->GetIndex()),
                     (S32)((OWN_PLAYER->GetUnknowna38() + 1.0001f) * (old - amount + 0.0001f)));
    return 0;
}

// Less of it
S32 EEUIEDSTributeRClick::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UWideString before;
    UWideString after;
    UIButton *button = dynamic_cast<UIButton *>(entity);
    ISEntity *shift;

    gISKeyboard->GetEntity(ISKeyboard::kShiftKey, shift);

    S32 step = shift->GetValue() > 0 ? kLargeTribute : kSmallTribute;
    GEText *text = button->GetGEText();

    before = text->GetText();

    S32 old = atoi(before);
    S32 amount = old - step < 0 ? 0 : old - step;

    sprintf(after, "%d", amount);
    button->SetText(after, text->GetFont());
#ifdef PORT
    if (IsFixed(kFixOrdersAreChecked)) {
        // what will be taken: the original's rounding differs by one here and there
        if (old != amount)
            FUN_005c5672(form, FUN_005c5369(button->GetIndex()),
                         TributeCost(old, OWN_PLAYER->GetUnknowna38()) - TributeCost(amount, OWN_PLAYER->GetUnknowna38()));
        return 0;
    }
#endif
    if (old != amount)
        FUN_005c5672(form, FUN_005c5369(button->GetIndex()),
                     (S32)((OWN_PLAYER->GetUnknowna38() + 1.0001f) * (old - amount + 0.0001f)));
    return 0;
}

// Sends what is new for each of the others: the tribute, who is an ally, who gets the chat
S32 EEUIEDSOKButton::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEPlayer *player = OWN_PLAYER;
    U32 own = player->mPlayerNumber;
    U32 control;

    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        if (i == own)
            continue;
        control = kOtherRows + i * kControlsPerRow;
        if (i > own)
            control -= 2 * kControlsPerRow;
        else
            control -= kControlsPerRow;
        control++;

        bool getsChat = dynamic_cast<UICheckBox *>(form->GetControl(control))->GetIsChecked();

        control += 4;

        bool isAlly = dynamic_cast<UICheckBox *>(form->GetControl(control))->GetIsChecked();

        control++;
        text = dynamic_cast<UIButton *>(form->GetControl(control))->GetGEText()->GetText();

        U32 food = atoi(text);

        control++;
        text = dynamic_cast<UIButton *>(form->GetControl(control))->GetGEText()->GetText();

        U32 wood = atoi(text);

        control++;
        text = dynamic_cast<UIButton *>(form->GetControl(control))->GetGEText()->GetText();

        U32 stone = atoi(text);

        control++;
        text = dynamic_cast<UIButton *>(form->GetControl(control))->GetGEText()->GetText();

        U32 gold = atoi(text);

        control++;
        text = dynamic_cast<UIButton *>(form->GetControl(control))->GetGEText()->GetText();

        U32 iron = atoi(text);

        if (food > 0 || wood > 0 || gold > 0 || stone > 0 || iron > 0)
            DAT_0091984c->ProcessLocalUserInput(new EEMPayTribute(i, food, wood, gold, stone, iron), kNESlotAll);
        if (!EEWorld::DAT_00918300.mUnknownb9f && isAlly != (player->mIsEnemy[i] == 0))
            DAT_0091984c->ProcessLocalUserInput(new EEMSetDiplomaticStance(i, isAlly == false), kNESlotAll);
        if (getsChat != player->mUnknownb2c[i])
            DAT_0091984c->ProcessLocalUserInput(new EEMSelectCustomPlayerForChat(i, getsChat), kNESlotAll);
    }
    if (player != NULL)
        gUserInterfaceThread->FUN_00661db4(NULL);
    return 0;
}

S32 EEUIEDSClearTribute::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString zero("0");
    UIButton *button;

    FUN_005c53a4(form);
    for (U32 control = kOtherRows; control <= kOtherRowsLast; control++) {
        control += kOtherResources;
        button = dynamic_cast<UIButton *>(form->GetControl(control));
        button->SetText(zero, button->GetGEText()->GetFont());
        control++;
        button = dynamic_cast<UIButton *>(form->GetControl(control));
        button->SetText(zero, button->GetGEText()->GetFont());
        control++;
        button = dynamic_cast<UIButton *>(form->GetControl(control));
        button->SetText(zero, button->GetGEText()->GetFont());
        control++;
        button = dynamic_cast<UIButton *>(form->GetControl(control));
        button->SetText(zero, button->GetGEText()->GetFont());
        control++;
        button = dynamic_cast<UIButton *>(form->GetControl(control));
        button->SetText(zero, button->GetGEText()->GetFont());
    }
    return 0;
}

S32 EEUIEDSCancel::ProcessEvent(UIForm *form, UIEntity *)
{
    if (OWN_PLAYER != NULL) {
        FUN_005c53a4(form);
        gUserInterfaceThread->FUN_00661db4(NULL);
    }
    return 0;
}
