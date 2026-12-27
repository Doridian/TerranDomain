// The events of the form with the chat's log (EEUIECLE*), and the lines that it keeps. The original has them in "UI
// Events\", but the file's name isn't known.
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEPlayer.h"
#include "EEUIECLEFormManager.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The form, its control and a text (our names)
const U32 kFormChatLog = 29;
const U32 kLogLabel = 1;
const S32 kStringNoLines = 0x7bdb;

const U32 kKeptLines = 40;                      // (our name)

static UString DAT_00941128 = UWideString("EEUIECLESaveLoadChatLog::");         // nothing uses it

EEUIECLEFormManager::EEUIECLEFormManager() {}

EEUIECLEFormManager::~EEUIECLEFormManager() {}

// The form's, made when it's first needed
static EEUIECLEFormManager *FUN_005c2bb3()
{
    UIForm *form = gUIManager->GetFormByID(kFormChatLog);
    EEUIECLEFormManager *manager;

    if (form->GetFormManager() != NULL) {
        manager = (EEUIECLEFormManager *)form->GetFormManager();
    } else {
        manager = new EEUIECLEFormManager;
        form->SetFormManager(manager);
    }
    return manager;
}

void FUN_005c2b74(const Class_005c2cc2 *line)
{
    EEUIECLEFormManager *manager = FUN_005c2bb3();

    manager->mLines.push_back(*line);
    if (manager->mLines.size() > kKeptLines) {
        for (U32 i = 0; i < manager->mLines.size() - kKeptLines; i++)
            manager->mLines.pop_front();
    }
}

void FUN_005c2bfa()
{
    EEUIECLEFormManager *manager = FUN_005c2bb3();

    manager->mLines.clear();
}

U32 FUN_005c2c07()
{
    return FUN_005c2bb3()->mLines.size();
}

S32 FUN_005c2c10(U32, U32, FSFile &file)
{
    Class_005c2cc2 line;
    U32 count;
    S32 result;

    FUN_005c2bfa();
    result = file.Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            result = file.Read(line.mKind);
            if (result == keseOK)
                result = line.mName.Load(file);
            if (result == keseOK)
                result = line.mColor.Load(file);
            if (result == keseOK)
                result = line.mText.Load(file);
            if (result == keseOK)
                result = file.Read(line.mTime);
            if (result == keseOK)
                FUN_005c2b74(&line);
        }
    }
    return result;
}

Class_005c2cc2::Class_005c2cc2() : mColor(1.0f, 1.0f, 1.0f) {}

S32 FUN_005c2ce9(U32, U32, FSFile &file)
{
    Class_005c2cc2 line;
    EEUIECLEFormManager *manager = FUN_005c2bb3();
    U32 count = manager->mLines.size();
    S32 result = file.Write(count);

    if (result == keseOK) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            line = manager->mLines[i];
            result = file.Write(line.mKind);
            if (result == keseOK)
                result = line.mName.Save(file);
            if (result == keseOK)
                result = line.mColor.Save(file);
            if (result == keseOK)
                result = line.mText.Save(file);
            if (result == keseOK)
                result = file.Write(line.mTime);
        }
    }
    return result;
}

// Pauses the game, and shows the lines from the oldest on, at their end
S32 EEUIECLEOpenChatLog::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString prefix;
    UWideString text;

    EEWorld::DAT_00918300.FUN_0052f7f6();

    UIForm *form = gUIManager->GetFormByID(kFormChatLog);
    EEUIECLEFormManager *manager = FUN_005c2bb3();
    UITextLabel *label = (UITextLabel *)form->GetControl(kLogLabel);

    label->DeleteArray();
    label->SetAlignment(0);
    for (U32 i = 0; i < manager->mLines.size(); i++) {
        if (manager->mLines[i].mName.GetLength() == 0)
            prefix = "  - ";
        else if (manager->mLines[i].mName == EEWorld::DAT_00918300.GetOwnPlayer()->mName) {
            UWideString own("  <");

            prefix = own + manager->mLines[i].mName + "> ";
        } else {
            UWideString other("  [");

            prefix = other + manager->mLines[i].mName + "] ";
        }
        label->AppendText(prefix + manager->mLines[i].mText + "\n");
    }
    if (manager->mLines.size() == 0) {
        label->SetAlignment(1);
        gResource->GetString(kStringNoLines, text);
        label->AppendText(text + "\n");
    }
    label->SetStartingDisplayLine(label->GetLineCount() - 1);
    return keseOK;
}

S32 EEUIECLECloseChatLog::ProcessEvent(UIForm *, UIEntity *)
{
    EEWorld::DAT_00918300.FUN_005318c3();
    gUIManager->Pop();
    return keseOK;
}

// The mouse is pressed: outside of the form, that closes it
S32 EEUIECLEMousePressed::ProcessEvent(UIForm *form, UIEntity *)
{
    if (!form->GetRectangle().Contains(form->GetMouseLocation())) {
        UIEvent *event = new EEUIECLECloseChatLog;

        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    }
    return keseOK;
}
