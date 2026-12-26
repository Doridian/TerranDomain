// EEUIManager: the windows of the user interface. It isn't decompiled yet: this
// is only what others need of it.
#ifndef EE_EEUIMANAGER_H
#define EE_EEUIMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"

class EEUIFScenarioEditor;
class UWideString;

// what shows a selected unit (its class's name isn't known)
class Class_0060bd19_4ec {
public:
    virtual void Slot00() = 0;
    virtual void Slot04() = 0;
    virtual void Slot08() = 0;
    virtual void Slot0c() = 0;
    virtual void Slot10() = 0;                  // the unit isn't as it was
};

// the one of the game itself
class EEUIFMainGame : public UIForm {
public:
    void FUN_0064fc01(U32 state);               // mUnknown5c0
    void FUN_0064ea61();                        // the bars of a cutscene are gone
    void FUN_0064fc73();                        // and they come

    unsigned char mUnknown[0x4ec - sizeof(UIForm)];
    Class_0060bd19_4ec *mUnknown4ec;            // 4ec
    unsigned char mUnknown4f0[0xd0];
    U32 mUnknown5c0;                            // 5c0
    unsigned char mUnknown5c4[0x1a];
    bool mUnknown5de;                           // 5de a cinematic is on
    bool mUnknown5df;                           // 5df it's to be filled anew
    unsigned char mUnknown5e0[3];
    bool mUnknown5e3;                           // 5e3 its button for the civilization blinks
};

ASSERT_SIZE(EEUIFMainGame, 0x5e4);

class EEUIManager : public UIManager {
public:
    EEUIFScenarioEditor *GetScenarioEditor() const { return mUnknown130; }  // NULL if it isn't open (our name)

    // a message box; the callback gets the argument when its button is pressed
    void FUN_0065c6a9(const UWideString &text, S32, U32 argument, void (*callback)(U32), bool);

    EEUIFMainGame *mUnknown12c;                 // 12c
    EEUIFScenarioEditor *mUnknown130;           // 130
    unsigned char mUnknown134[8];
    bool mUnknown13c;                           // 13c
    unsigned char mUnknown13d[3];
};

ASSERT_SIZE(EEUIManager, 0x140);

void FUN_005c2bfa();                            // the main form is as at the start
void FUN_00667a8a(bool isBlinking);             // the button for the civilization's points

// how long a player has for them, in milliseconds, and when he's told so
U32 FUN_00667d48();
U32 FUN_00667d4e();
U32 FUN_00667d54();
bool FUN_00651420();                            // always false

#endif
