// EESEIAImport: reads the scenario's texts from a file that EESEIAExport wrote (from RTTI); and
// EESEIEImport, the event of its button on the page of the instructions.
#ifndef EE_EESEIAIMPORT_H
#define EE_EESEIAIMPORT_H

#include "../common/StaticAssert.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UIEvent.h"
#include "EEAction.h"

class EESEIAImport : public EEAction {
public:
    EESEIAImport(const FSFileSpec &file, bool isChecked) : mFile(file), mIsChecked(isChecked) {}
    virtual ~EESEIAImport() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    FSFileSpec mFile;                           // c (these are our names)
    bool mIsChecked;                            // 54 nothing changes yet: only what is wrong with the file is found out
};

ASSERT_SIZE(EESEIAImport, 0x58);

// What a question before the import keeps for its answer (our name; the class's isn't known)
struct EESEIAImportFile {
    FSFileSpec mFile;                           // 0
    bool mIsChecked;                            // 48
};

ASSERT_SIZE(EESEIAImportFile, 0x4c);

class EESEIEImport : public UIEvent {
public:
    virtual ~EESEIEImport() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEIEImport, 0xc);

void FUN_00560c6a(UPTR argument);                // posts the action for an EESEIAImportFile, which it deletes

#endif
