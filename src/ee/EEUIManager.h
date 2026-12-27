// EEUIManager: the forms of the user interface (from RTTI). What makes its own controls and backgrounds isn't
// decompiled yet.
#ifndef EE_EEUIMANAGER_H
#define EE_EEUIMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIManager.h"
#include "EEUIFMGMainGroup.h"
#include "EEUIFMainGame.h"

class EEUIFScenarioEditor;
class UWideString;

class EEUIManager : public UIManager {
public:
    EEUIManager(GERasterizer *rasterizer, U32 numberOfSurfaces, U32 screen, const UString &);
    virtual ~EEUIManager();
    virtual UIBackground *CreateUserDefinedBackground(const UIBackgroundTable &table);
    virtual UIControl *CreateUserDefinedControl(UIControlsTable &table);
    virtual UIForm *CreateForm(const UIDbDataForms &data);

protected:
    virtual S32 UpdateKeyboard();
    virtual S32 UpdateMouse(const GE2DPoint &location);

public:
    void FUN_005248d4();                        // does nothing
    void FUN_0065b9f5();                        // makes the scenario editor's form
    EEUIFScenarioEditor *GetScenarioEditor() const { return mUnknown130; }  // NULL if it isn't open (our name)

    void FUN_0065c618();                        // the scenario editor's form goes
    void FUN_0065c75d();                        // a game for the scenario editor begins

    // message boxes, with GEText's alignment; the callback gets the argument when its button is pressed
    void FUN_0065c634(const UWideString &text, S32 alignment, void (*callback)(const char *), bool isPassword);    // what is typed
    void FUN_0065c66d(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), UIForm *form);
    void FUN_0065c6a9(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), bool isShown);
    void FUN_0065c6e5(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), void (*other)(U32));
    void FUN_0065c721(const UWideString &text, S32 alignment, U32 argument, void (*callback)(U32), void (*other)(U32));

    // the panel for the selected units shows their orders, or what they can build
    void FUN_00658758();
    void FUN_0065876d();
    EEUIFMainGame *GetUnknown12c() const { return mUnknown12c; }    // (our name)
    bool GetUnknown13c() const { return mUnknown13c; }              // (our name)

    EEUIFMainGame *mUnknown12c;                 // 12c
    EEUIFScenarioEditor *mUnknown130;           // 130
    unsigned char mUnknown134[4];
    U32 mUnknown138;                            // 138
    bool mUnknown13c;                           // 13c what is loaded is for the editor
    bool mUnknown13d;                           // 13d
};

ASSERT_SIZE(EEUIManager, 0x140);

void FUN_005c2bfa();                            // the main form is as at the start
U32 FUN_005c2c07();                             // more than 0: its control 253 shows
void FUN_00667a8a(bool isBlinking);             // the button for the civilization's points

bool FUN_00651420();                            // always false

// how long a player has for them, in milliseconds, and when he's told so
U32 FUN_00667d48();
U32 FUN_00667d4e();
U32 FUN_00667d54();

#endif
