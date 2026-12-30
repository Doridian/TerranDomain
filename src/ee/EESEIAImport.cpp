#include "EESEIAImport.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "EESEIAExport.h"
#include "EESEInstructions.h"
#include "EEScenarioManager.h"
#include "EEWorld.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

#include <mbstring.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The texts (our names)
const S32 kStringNoFileName = 0x271f;
const S32 kStringNoFile = 0x2723;
const S32 kStringFileError = 0x2728;
const S32 kStringRead = 0x272f;
const S32 kStringReplaces = 0x2730;
const S32 kStringErrors = 0x2731;
const S32 kStringNoVersion = 0x2749;

void EESEIAImport::FUN_0040164c()
{
    UWideString unused;
    UWideString line;
    UWideString text;
    char buffer[512];

    FSFileSpec &file = mFile;

    if (file.FOpen("r") == keseOK && !feof((FILE *)file)) {
        line = fgets(buffer, sizeof(buffer), file);
        U32 at = line.Find("{Version_");
        if (at <= line.GetLength()) {
            line = (const char *)_mbsninc((const unsigned char *)(const char *)line, at + 9);
            at = line.Find("}");
            if (at <= line.GetLength()) {
                char *end = (char *)_mbsninc((const unsigned char *)(const char *)line, at);
                strcpy(end, "");
                U32 version = atoi(line);
                if (version <= DAT_008ac590) {
                    if (EEWorld::DAT_00918300.GetScenarioManager()->FUN_005a3899(mFile, version, mIsChecked) != keseOK) {
                        if (mIsChecked == true) {
                            gResource->GetString(kStringErrors, line);
                            line += "\n\n";
                            for (U32 i = 0; i < EEWorld::DAT_00918300.GetScenarioManager()->mUnknown154.size(); i++) {
                                line += EEWorld::DAT_00918300.GetScenarioManager()->mUnknown154[i];
                                line += "\n\n";
                            }
                            EESEIAImportFile *file = new EESEIAImportFile;
                            file->mFile = mFile;
                            file->mIsChecked = false;
                            gUIManager->FUN_0065c6e5(line, 1, (UPTR)file, FUN_00560c6a, NULL);
                        }
                    } else {
                        gResource->GetString(kStringRead, text);
                        gUIManager->FUN_0065c6a9(text, 1, 0, 0, true);
                    }
                    gUIManager->GetScenarioEditor()->FUN_0058f326();
                    mFile.Close();
                    return;
                }
            }
        }
        gResource->GetString(kStringNoVersion, line);
        gUIManager->FUN_0065c6a9(line, 1, 0, 0, true);
    } else {
        gResource->GetString(kStringFileError, line);
        gUIManager->FUN_0065c6a9(line, 1, 0, 0, true);
    }
}

void FUN_00560c6a(UPTR argument)
{
    EESEIAImportFile *file = (EESEIAImportFile *)argument;

    gUserInterfaceThread->FUN_0066192f(new EESEIAImport(file->mFile, file->mIsChecked));
    delete file;
}

S32 EESEIEImport::ProcessEvent(UIForm *form, UIEntity *)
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
            EESEIAImportFile *import = new EESEIAImportFile;
            import->mFile = file;
            import->mIsChecked = true;
            gResource->GetString(kStringReplaces, text);
            manager->FUN_0065c6e5(text, 1, (UPTR)import, FUN_00560c6a, NULL);
            file.Close();
        } else {
            gResource->GetString(kStringNoFile, text);
            manager->FUN_0065c6a9(text, 1, 0, 0, true);
        }
    } else {
        gResource->GetString(kStringNoFileName, text);
        manager->FUN_0065c6a9(text, 1, 0, 0, true);
    }
    return result;
}
