// EEUIFMGGroup and its classes (from RTTI): what the main form's panel shows, of which one is at a time.
// Only EEUIFMGMainGroup and EEUIFMGGStatistics do something; the others are empty.
#ifndef EE_EEUIFMGGROUP_H
#define EE_EEUIFMGGROUP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEUIFMainGame;

class EEUIFMGGroup {
public:
    EEUIFMGGroup(EEUIFMainGame *form);
    virtual ~EEUIFMGGroup();
    virtual void Slot04() = 0;                  // the numbers are to be shown anew
    virtual void Slot08() = 0;
    virtual void Slot0c() = 0;                  // it's shown now
    virtual void Slot10() {}                    // what is selected has changed
    virtual bool Slot14() = 0;                  // whether Slot04 can't wait

    EEUIFMainGame *mForm;                       // 4
};

ASSERT_SIZE(EEUIFMGGroup, 8);

class EEUIFMGGChat : public EEUIFMGGroup {
public:
    EEUIFMGGChat(EEUIFMainGame *form);
    virtual ~EEUIFMGGChat();
    virtual void Slot04() {}
    virtual void Slot08() {}
    virtual void Slot0c() {}
    virtual bool Slot14() { return false; }
};

class EEUIFMGGCivBuilder : public EEUIFMGGroup {
public:
    EEUIFMGGCivBuilder(EEUIFMainGame *form);
    virtual ~EEUIFMGGCivBuilder();
    virtual void Slot04() {}
    virtual void Slot08() {}
    virtual void Slot0c() {}
    virtual bool Slot14() { return false; }
};

class EEUIFMGGDiplomacy : public EEUIFMGGroup {
public:
    EEUIFMGGDiplomacy(EEUIFMainGame *form);
    virtual ~EEUIFMGGDiplomacy();
    virtual void Slot04() {}
    virtual void Slot08() {}
    virtual void Slot0c() {}
    virtual bool Slot14() { return false; }
};

class EEUIFMGGOptions : public EEUIFMGGroup {
public:
    EEUIFMGGOptions(EEUIFMainGame *form);
    virtual ~EEUIFMGGOptions();
    virtual void Slot04() {}
    virtual void Slot08() {}
    virtual void Slot0c() {}
    virtual bool Slot14() { return false; }
};

class EEUIFMGGStatistics : public EEUIFMGGroup {
public:
    EEUIFMGGStatistics(EEUIFMainGame *form);
    virtual ~EEUIFMGGStatistics();
    virtual void Slot04();
    virtual void Slot08() {}
    virtual void Slot0c();
    virtual bool Slot14() { return false; }
};

#endif
