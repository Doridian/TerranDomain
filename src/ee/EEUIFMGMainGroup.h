// EEUIFMGMainGroup: the main form's panel for the selected units, their numbers and buttons (from RTTI).
// It isn't decompiled yet: this is only what the main form needs of it.
#ifndef EE_EEUIFMGMAINGROUP_H
#define EE_EEUIFMGMAINGROUP_H

#include "EEUIFMGGroup.h"

class Class_006541e2;                           // the numbers of a unit, in EEUIFMGStatusBox.cpp

class EEUIFMGMainGroup : public EEUIFMGGroup {
public:
    EEUIFMGMainGroup(EEUIFMainGame *form);
    virtual ~EEUIFMGMainGroup();
    virtual void Slot04();
    virtual void Slot08() {}
    virtual void Slot0c() {}
    virtual void Slot10();
    virtual bool Slot14();

    void FUN_0065191b(EEUIFMainGame *form);     // the form is open: finds its controls

    Class_006541e2 *mUnknown8;                  // 8
    U32 mUnknownc;                              // c
    U32 mUnknown10;                             // 10
    U32 mUnknown14;                             // 14
    U32 mUnknown18;                             // 18
    U32 mUnknown1c;                             // 1c
    bool mUnknown20;                            // 20
    bool mUnknown21;                            // 21
};

ASSERT_SIZE(EEUIFMGMainGroup, 0x24);

#endif
