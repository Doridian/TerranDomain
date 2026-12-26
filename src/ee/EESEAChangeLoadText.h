// EESEAChangeLoadText: shows what the scenario editor's thread is loading (from RTTI).
#ifndef EE_EESEACHANGELOADTEXT_H
#define EE_EESEACHANGELOADTEXT_H

#include "../common/StaticAssert.h"
#include "../lle/UWideString.h"
#include "EEAction.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

class EESEAChangeLoadText : public EEAction {
public:
    EESEAChangeLoadText();
    virtual ~EESEAChangeLoadText() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    void Show(const UWideString &text)          // (our name)
    {
        mText = text;
        gUserInterfaceThread->FUN_0066192f(this);
    }

private:
    UWideString mText;                          // c  empty: nothing (our name)
};

ASSERT_SIZE(EESEAChangeLoadText, 0x20);

#endif
