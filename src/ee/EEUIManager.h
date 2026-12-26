// EEUIManager: the windows of the user interface. It isn't decompiled yet: this
// is only what others need of it.
#ifndef EE_EEUIMANAGER_H
#define EE_EEUIMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIForm.h"
#include "../lle/UIManager.h"

class EESMDialogMessage;
class EEUIFScenarioEditor;
class GEColor;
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
    void FUN_005248d4();                        // does nothing
    void FUN_0064df0a(const GE2DPoint &point, S32 direction);           // orders a gate
    void FUN_0064df20(const GE2DPoint &start, const GE2DPoint &end);    // and a wall
    void FUN_0064df36(bool);                    // empties it
    void FUN_0064e0a8(const UWideString &epoch);
    void FUN_0064e6ea(const GEColor &color, const UWideString &name, const UWideString &text, U32 time, U32 kind);
    void FUN_0064e711(const EESMDialogMessage *message);
    void FUN_0064fc01(U32 state);               // mUnknown5c0
    void FUN_0064ea61();                        // the bars of a cutscene are gone
    void FUN_0064f67d();                        // the game is paused
    void FUN_0064f70d();                        // and goes on
    void FUN_0064fc73();                        // and they come
    void FUN_0064fcfb();
    void FUN_006504c2();                        // shows the selected units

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
void FUN_00667a8a(bool isBlinking);             // the button for the civilization's points

// how long a player has for them, in milliseconds, and when he's told so
U32 FUN_00667d48();
U32 FUN_00667d4e();
U32 FUN_00667d54();
bool FUN_00651420();                            // always false

#endif
