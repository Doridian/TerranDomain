#include "EESEIAExport.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "EESEInstructions.h"
#include "EEScenarioManager.h"
#include "EEWorld.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

#include <stdio.h>

// The texts (our names)
const S32 kStringNoFileName = 0x271f;
const S32 kStringOverwrite = 0x2722;
const S32 kStringFileError = 0x2728;
const S32 kStringWritten = 0x2729;
const S32 kStringOtherFile = 0x272a;

U32 DAT_008ac590 = 1;

void EESEIAExport::FUN_0040164c()
{
    UWideString name;
    UWideString text;
    UWideString message;

    if (mFile.FOpen("w") == keseOK) {
        gUIManager->GetScenarioEditor()->FUN_0058f866();
        U32 written = fprintf(mFile, "{Version_%d}\n\n", DAT_008ac590);
        if (written > 0) {
            if (EEWorld::DAT_00918300.mScenarioManager->FUN_005a21c8(mFile) != keseOK) {
                gResource->GetString(kStringFileError, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
            } else {
                gResource->GetString(kStringWritten, message);
                name = mFile.GetFile();
                if (name != EEWorld::DAT_00918300.mScenarioManager->mUnknownac) {
                    gResource->GetString(kStringOtherFile, text);
                    message += "\n";
                    message += text;
                }
                EEWorld::DAT_00918300.mScenarioManager->mUnknownac = name;
                gUIManager->FUN_0065c6a9(message, 1, 0, 0, true);
            }
            mFile.Close();
            return;
        }
    }
    gResource->GetString(kStringFileError, text);
    gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
}

void FUN_005607b1(UPTR argument)
{
    FSFileSpec *file = (FSFileSpec *)argument;

    gUserInterfaceThread->FUN_0066192f(new EESEIAExport(*file));
    delete file;
}

S32 EESEIEExport::ProcessEvent(UIForm *form, UIEntity *)
{
    FSFileSpec file;
    UWideString name;
    UWideString text;
    EEUIManager *manager = (EEUIManager *)form->GetManager();
    UIEditBox *box = (UIEditBox *)form->GetControlById(kInstructionsFile);
    S32 result = keseOK;

    name = box->GetLine(0);
    if (name.GetLength() > 0) {
        name += ".lcl";
        file.SetVolume(gStartupVolume);
        file.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
        file.SetFile((const char *)name);
        result = file.FOpen("r");
        if (result == keseOK) {
            file.Close();
            gResource->GetString(kStringOverwrite, text);
            manager->FUN_0065c6e5(text, 1, (UPTR)new FSFileSpec(file), FUN_005607b1, NULL);
        } else
            FUN_005607b1((UPTR)new FSFileSpec(file));
    } else {
        gResource->GetString(kStringNoFileName, text);
        manager->FUN_0065c6a9(text, 1, 0, 0, true);
    }
    return result;
}
