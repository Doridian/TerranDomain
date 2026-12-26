// EEUIFScenarioEditor: the form of the scenario editor (from RTTI). It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EEUIFSCENARIOEDITOR_H
#define EE_EEUIFSCENARIOEDITOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "../lle/UIForm.h"

#include <vector>

class EEUICSelectUnits;
class EEUnit;
class TSThread;

// What one of its buttons shows (from RTTI)
class EEUIFSEMainGroup {
public:
    virtual ~EEUIFSEMainGroup();
};

// The one for units
class EESEUnit : public EEUIFSEMainGroup {
public:
    void FUN_0058be4b(EEUnit *unit);            // shows it, NULL for none
    EEUICSelectUnits *GetSelectUnits() const { return mSelectUnits; }       // (our name)

    unsigned char mUnknown4[0x108];
    EEUICSelectUnits *mSelectUnits;             // 10c where they're selected (our name)
};

// Tells the thread of a screen about players (its class's name isn't known)
class Class_00563102 {
public:
    void FUN_005104ad(U32 player, U32 epoch);   // message 0x407 with both
    void FUN_00563102(U32 player, U32 epoch);   // and 0x406
    void FUN_0056311d(U32 player, bool);

    U32 mUnknown0;
    TSThread *mThread;                          // 4
};

// The tiles under the mouse that a tool of the editor would change (its class's name isn't known)
struct EditorArea {
    GERectangle mArea;                          // 0
    unsigned char mUnknown10[0x1c];
    bool mIsShown;                              // 2c
};

class EEUIFScenarioEditor : public UIForm {
public:
    EEUIFScenarioEditor(UIManager *manager);
    void FUN_005248d4();                        // does nothing
    void FUN_0058f1e4(U32 tab, U32 group);
    void FUN_0058f623();
    Class_00563102 *GetUnknown200() const { return mUnknown200; }       // (our name)
    EESEUnit *FUN_00405a81() const { return (EESEUnit *)mGroups[3]; }
    EEUnit *FUN_00597169() const                // the first of them
    {
        if (mUnits.size() == 0)
            return NULL;
        return mUnits[0];
    }

    unsigned char mUnknown[0x200 - sizeof(UIForm)];
    Class_00563102 *mUnknown200;                // 200
    unsigned char mUnknown204[4];
    std::vector<EEUIFSEMainGroup *> mGroups;    // 208
    std::vector<EEUnit *> mUnits;               // 218 those that are selected (our name)
    unsigned char mUnknown228[0x1c];
    EditorArea *mArea;                          // 244 (our name)
    unsigned char mUnknown248[0x70];
};

ASSERT_SIZE(EEUIFScenarioEditor, 0x2b8);

#endif
