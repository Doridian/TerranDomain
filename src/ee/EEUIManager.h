// EEUIManager: the windows of the user interface. It isn't decompiled yet: this
// is only what others need of it.
#ifndef EE_EEUIMANAGER_H
#define EE_EEUIMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIManager.h"
#include "EEUIFMainGame.h"

class EEUIFScenarioEditor;
class UWideString;

class EEUIManager : public UIManager {
public:
    void FUN_005248d4();                        // does nothing
    void FUN_0065b9f5();                        // makes the scenario editor's form
    EEUIFScenarioEditor *GetScenarioEditor() const { return mUnknown130; }  // NULL if it isn't open (our name)

    // a message box; the callback gets the argument when its button is pressed
    void FUN_0065c6a9(const UWideString &text, S32, U32 argument, void (*callback)(U32), bool);

    EEUIFMainGame *GetUnknown12c() const { return mUnknown12c; }    // (our name)

    EEUIFMainGame *mUnknown12c;                 // 12c
    EEUIFScenarioEditor *mUnknown130;           // 130
    unsigned char mUnknown134[8];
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
