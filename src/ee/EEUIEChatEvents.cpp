// The events of the form that chat is typed in (EEUIECE*, which the campaign editor's are called, too). The original
// has them in "UI Events\", but the file's name isn't known.
#include "../lle/ISKeyboard.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIHotKey.h"
#include "../lle/UIRadioButton.h"
#include "EECheatCodes.h"
#include "EEClient.h"
#include "EEMessages.h"
#include "EEPlayer.h"
#include "EEUIEvents.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The form's controls (our names)
const U32 kTextEditBox = 1;
const U32 kAlliesRadioButton = 2;
const U32 kAllRadioButton = 3;
const U32 kEnemiesRadioButton = 4;
const U32 kCustomRadioButton = 5;

// Who gets what a player says: EEPlayer's mUnknown9e0 (our names)
enum {
    kChatAll = 0,
    kChatAllies = 1,
    kChatEnemies = 2,
    kChatCustom = 3                             // those checked in the form of diplomacy
};

// DirectInput's codes (our names)
const U32 kKeyEscape = 0x01;
const U32 kKeyTab = 0x0f;
const U32 kKeyEnter = 0x1c;

S32 EEUIECEChangeSendMessageType::ProcessEvent(UIForm *, UIEntity *)
{
    DAT_0091984c->ProcessLocalUserInput(new EEMSelectPlayerChatType(mChatType), kNESlotAll);
    return keseOK;
}

// Less is inline in the original than in ours (docs/GAMECODE.md)
#define LESS_INLINING text.GetLength()

#define RADIO_BUTTON(index) ((UIRadioButton *)form->GetControl(index))

// Tab: the next choice, or with Shift the one before
S32 EEUIECEChangeUserChatType::ProcessEvent(UIForm *form, UIEntity *)
{
    if (mIsBackwards == true) {
        if (RADIO_BUTTON(kAllRadioButton)->GetIsChecked())
            RADIO_BUTTON(kAlliesRadioButton)->Check();
        else if (RADIO_BUTTON(kAlliesRadioButton)->GetIsChecked())
            RADIO_BUTTON(kCustomRadioButton)->Check();
        else if (RADIO_BUTTON(kEnemiesRadioButton)->GetIsChecked())
            RADIO_BUTTON(kAllRadioButton)->Check();
        else if (RADIO_BUTTON(kCustomRadioButton)->GetIsChecked())
            RADIO_BUTTON(kEnemiesRadioButton)->Check();
    } else {
        if (RADIO_BUTTON(kAllRadioButton)->GetIsChecked())
            RADIO_BUTTON(kEnemiesRadioButton)->Check();
        else if (RADIO_BUTTON(kAlliesRadioButton)->GetIsChecked())
            RADIO_BUTTON(kAllRadioButton)->Check();
        else if (RADIO_BUTTON(kEnemiesRadioButton)->GetIsChecked())
            RADIO_BUTTON(kCustomRadioButton)->Check();
        else if (RADIO_BUTTON(kCustomRadioButton)->GetIsChecked())
            RADIO_BUTTON(kAlliesRadioButton)->Check();
    }
    return keseOK;
}

S32 EEUIECECloseChat::ProcessEvent(UIForm *form, UIEntity *)
{
    form->RemoveAllHotKeys();
    return keseOK;
}

S32 EEUIECEOpenChat::ProcessEvent(UIForm *form, UIEntity *)
{
    UIHotKey hotKey;
    EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();
    UIEvent *event = new EEUIECESendMessage;

    hotKey.SetKey(kKeyEnter);
    hotKey.SetJustPressedEvent(event);
    form->GetControl(kTextEditBox)->SetTriggerEvent(kTriggerEnter, event);
    event->Dereference();
    form->AddHotKey(hotKey, 0);

    event = new EEUIECEEscape;
    form->AddHotKey(kKeyEscape, UIHotKey::kNoKey, UIHotKey::kNoKey, UIHotKey::kNoKey, event, 0, 0, 0, 0, false);
    form->AddHotKey(kKeyTab, UIHotKey::kNoKey, UIHotKey::kNoKey, UIHotKey::kNoKey, new EEUIECEChangeUserChatType(false),
                    0, 0, 0, 0, false);
    form->AddHotKey(kKeyTab, ISKeyboard::kShiftKey, UIHotKey::kNoKey, UIHotKey::kNoKey,
                    new EEUIECEChangeUserChatType(true), 0, 0, 0, 0, false);

    if (player != NULL) {
        if (player->mUnknown467) {
            RADIO_BUTTON(kAllRadioButton)->Check();
            form->GetControl(kAllRadioButton)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kAlliesRadioButton)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kEnemiesRadioButton)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kCustomRadioButton)->SetDisplayMode(kDisplayHidden);
        } else {
            switch (player->mUnknown9e0) {
            case kChatAll:
                RADIO_BUTTON(kAllRadioButton)->Check();
                break;
            case kChatAllies:
                RADIO_BUTTON(kAlliesRadioButton)->Check();
                break;
            case kChatEnemies:
                RADIO_BUTTON(kEnemiesRadioButton)->Check();
                break;
            case kChatCustom:
                RADIO_BUTTON(kCustomRadioButton)->Check();
                break;
            }
        }
    }
    form->GetControl(kTextEditBox)->TabbedTo();

    event = new EEUIECEChangeSendMessageType(kChatAll);
    form->GetControl(kAllRadioButton)->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    event = new EEUIECEChangeSendMessageType(kChatAllies);
    form->GetControl(kAlliesRadioButton)->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    event = new EEUIECEChangeSendMessageType(kChatEnemies);
    form->GetControl(kEnemiesRadioButton)->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    event = new EEUIECEChangeSendMessageType(kChatCustom);
    form->GetControl(kCustomRadioButton)->SetTriggerEvent(kTriggerChecked, event);
    event->Dereference();
    event = new EEUIECEChatKeyboardFocus;
    form->SetFormKeyboardCapturedEvent(event);
    event->Dereference();
    return keseOK;
}

// When no control has the keyboard, the text gets it
S32 EEUIECEChatKeyboardFocus::ProcessEvent(UIForm *form, UIEntity *)
{
    if (!form->GetIsKeyboardCaptured())
        form->SetTabStop(kTextEditBox);
    return keseOK;
}

S32 EEUIECEEscape::ProcessEvent(UIForm *, UIEntity *)
{
    return gUserInterfaceThread->FUN_00661db4(gUIManager->mUnknown12c);
}

// A line that is a cheat code is sent as chat, too
S32 EEUIECESendMessage::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text(((UIEditBox *)form->GetControl(kTextEditBox))->GetLine(0));
    U32 cheat = kCheatNone;
    S32 argument = 0;

    if (text.GetLength() > 0) {
        if (EEWorld::DAT_00918300.mUnknownb9a) {
            gCheatCodes->FUN_00520a17(text, cheat, argument);
            if (cheat != kCheatNone)
                DAT_0091984c->ProcessLocalUserInput(new EEMCheatCode(cheat, argument), kNESlotAll);
        }
        DAT_0091984c->ProcessLocalUserInput(new EEMInGameChat(text), kNESlotAll);
    }
    S32 result = gUserInterfaceThread->FUN_00661db4(gUIManager->mUnknown12c);
    LESS_INLINING;
    return result;
}

// The mouse is pressed: outside of the form, that closes it
S32 EEUIECECancel::ProcessEvent(UIForm *form, UIEntity *)
{
    S32 result = keseOK;

    if (!form->GetRectangle().Contains(form->GetMouseLocation()))
        result = gUserInterfaceThread->FUN_00661db4(gUIManager->mUnknown12c);
    return result;
}
