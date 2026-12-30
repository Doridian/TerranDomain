// EESEIAExport: writes the scenario's texts into a file (from RTTI), for who translates them; and
// EESEIEExport, the event of its button on the page of the instructions.
#ifndef EE_EESEIAEXPORT_H
#define EE_EESEIAEXPORT_H

#include "../common/StaticAssert.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UIEvent.h"
#include "EEAction.h"

class EESEIAExport : public EEAction {
public:
    EESEIAExport(const FSFileSpec &file) : mFile(file) {}
    virtual ~EESEIAExport() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    FSFileSpec mFile;                           // c (our name)
};

ASSERT_SIZE(EESEIAExport, 0x54);

class EESEIEExport : public UIEvent {
public:
    virtual ~EESEIEExport() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEIEExport, 0xc);

void FUN_005607b1(UPTR argument);                // posts the action for a FSFileSpec, which it deletes

extern U32 DAT_008ac590;                        // the version of these files

#endif
