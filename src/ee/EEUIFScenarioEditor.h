// EEUIFScenarioEditor: the form of the scenario editor (from RTTI; docs/GAMECODE.md, "The
// scenario editor"). It has a tab for each EEUIFSEMainGroup, the units that are selected, and the
// buttons that all tabs share.
#ifndef EE_EEUIFSCENARIOEDITOR_H
#define EE_EEUIFSCENARIOEDITOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "../lle/UIForm.h"
#include "Class_0052198c.h"
#include "EEUIFSEMainGroup.h"

#include <vector>

class Class_005900bb;
class EEAQuickSaveLoad;
class EEAScroll;
class EESELoadThread;
class EESEPlayerScreen;
class EESETriggerScreen;
class EESEUnit;
class EEUIFSEMainButton;
class EEUnit;
class GEBitmap;
class GETexture;
class TMPoll;
class UIButton;
class UICheckBox;
class UIComboBox;
class UIEvent;
class UIFullBackground;
class UITextLabel;

// One of the editor's pages (our names)
struct EEEditorPage {
    U32 mGroup;                                 // 0  of mGroups
    U32 mPlace;                                 // 4  its button's, from the left
    U32 mStringID;                              // 8
    float mTextureX;                            // c  the button's picture in its texture
    float mTextureY;                            // 10
    float mPressedTextureX;                     // 14
    float mPressedTextureY;                     // 18
    unsigned char mEntityGroup;                 // 1c of the form's controls
    bool mHidesWorld;                           // 1d it has the whole screen
    bool mHasBrush;                             // 1e
};

ASSERT_SIZE(EEEditorPage, 0x20);

// A button for the scenario's file, to try the scenario or to leave (our names)
struct EEEditorButton {
    U32 mID;                                    // 0
    U32 mX;                                     // 4  on the screen
    U32 mY;                                     // 8
    U32 mTextureX;                              // c  its picture in the texture
    U32 mTextureY;                              // 10
    U32 mPressedTextureX;                       // 14
    U32 mPressedTextureY;                       // 18
    U32 mHelpID;                                // 1c a string's
};

ASSERT_SIZE(EEEditorButton, 0x20);

class EEUIFScenarioEditor : public UIForm {
public:
    // the pages (our names), DAT_008adfc0's
    enum {
        kPageMap = 0,
        kPageElevation = 1,
        kPageTerrain = 2,
        kPageUnits = 3,
        kPageTriggers = 4,
        kPagePlayers = 5,
        kPageInstructions = 6,
        kPageCount = 7
    };

    // the buttons' IDs (our names)
    enum {
        kLoadButton = 10,
        kSaveButton = 11,
        kQuickLoadButton = 12,
        kQuickSaveButton = 13,
        kTestButton = 14,
        kExitButton = 15,
        kButtonCount = 6
    };

    EEUIFScenarioEditor(UIManager *manager);
    virtual ~EEUIFScenarioEditor();

    virtual S32 UpdateKeyboard();
    virtual S32 UpdateMouse();

protected:
    virtual S32 DrawBackground(const GERectangle &rectangle);
    virtual void Close();
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual void Open();

public:
    void FUN_005248d4();                        // does nothing
    void FUN_0056dfe4(const GERectangle &area); // the area to show on the ground, in tiles
    void FUN_0058e1e7(EEUnit *unit);            // selects it, too
    void FUN_0058f188();                        // leaves the page
    void FUN_0058f1e4(unsigned char entityGroup, U32 page);   // to another page
    void FUN_0058f2b8(bool isTested);           // leaves the editor: for the menu, or to test the scenario
    void FUN_0058f326();                        // something is saved or loaded: the input goes on
    void FUN_0058f34a(UIEvent *event);           // has it processed when the thread has loaded all
    void FUN_0058f60a(EEAQuickSaveLoad *action); // a quick save or load, likewise
    void FUN_0058f623();                        // nothing is selected any more
    void FUN_0058f688();                        // the first isn't
    void FUN_0058f753(EEUnit *unit);            // this one isn't
    void FUN_0058f866();                        // before it's saved: the page's own data
    void FUN_0058f883(const GERectangle &rectangle, bool isBeginning);  // the world is shown there while it's drawn
    void FUN_0058f8d8(const UWideString &text); // a line below; empty: none

    EEUnit *FUN_00597169() const { return mSelection.empty() ? NULL : mSelection.front(); }     // the first selected one
    EEUnit *GetSelected(U32 index) const { return mSelection[index]; }         // (our name)
    U32 FUN_005604a1() const { return mSelection.size(); }
    EESELoadThread *GetUnknown200() const { return mUnknown200; }       // (our name)
    EESEUnit *FUN_00405a81() const { return (EESEUnit *)mGroups[kPageUnits]; }
    EESETriggerScreen *FUN_005604ba() const { return (EESETriggerScreen *)mGroups[kPageTriggers]; }
    EESEPlayerScreen *FUN_00589864() const { return (EESEPlayerScreen *)mGroups[kPagePlayers]; }
    EESETriggerScreen *GetTriggerScreen() { return (EESETriggerScreen *)mGroups[kPageTriggers]; }         // the same (our name)
    EESEPlayerScreen *GetPlayerScreen() { return (EESEPlayerScreen *)mGroups[kPagePlayers]; }      // the same (our name)
    Class_005900bb *GetBrush() const { return mBrush; }                 // (our name)
    UIComboBox *GetPlayers() const { return mPlayers; }                 // these two (our names)
    GETexture *GetButtonTexture() const { return mButtonTexture; }
    EEUIFSEMainGroup *GetGroup() const { return mGroups[DAT_008adfc0[mPage].mGroup]; }      // (our name)

private:
    void FUN_0058eca2(U32 &index);              // adds the buttons for files, the test and the way out
    void FUN_0058e400();                        // loads the backgrounds
    void FUN_0058e79a(U32 &index);              // adds the pages' buttons, and the one for the player's own civilization
    void FUN_0058e5ec(U32 &index);              // adds the brush's sizes, undo and redo, and the pages' groups
    EEUIFSEMainGroup *FUN_0058eb4b(U32 group, U32 &index);     // makes one of mGroups
    void FUN_0058f912();                        // the interface alone is drawn,
    void FUN_0058f960();                        // or the world, too

public:
    Class_0052198c mCivilization;               // 1a0 the one that is being made (our name)
    GERectangle mWorldRectangle;                // 1e0 where the world is, on the screen
    GERectangle mBackgroundRectangle;           // 1f0
    EESELoadThread *mUnknown200;                // 200
    EEUIFSEMainButton **mPageButtons;           // 204
    std::vector<EEUIFSEMainGroup *> mGroups;    // 208
    std::vector<EEUnit *> mSelection;           // 218 with a reference to each
    UITextLabel *mUnknown228;                   // 228 FUN_0058f8d8's line
    GEBitmap *mBackground;                      // 22c
    GETexture *mButtonTexture;                  // 230
    EEAScroll *mScroll;                         // 234
    UIControl *mMiniMap;                        // 238 an EEUIMiniMap
    UIButton *mUndoButton;                      // 23c an EEUIFSEUndo
    UIButton *mRedoButton;                      // 240 and an EEUIFSERedo
    Class_005900bb *mBrush;                     // 244
    UIFullBackground *mFullBackground;          // 248 for the pages without the world
    UIEvent *mUnknown24c;                       // 24c
    UIComboBox *mPlayers;                       // 250 the player whose units they are
    UIButton *mLoadButton;                      // 254 these six (our names)
    UIButton *mTestButton;                      // 258
    UIButton *mSaveButton;                      // 25c
    UIButton *mExitButton;                      // 260
    UIButton *mQuickSaveButton;                 // 264
    UIButton *mQuickLoadButton;                 // 268
    UIButton *mUnknown26c;                      // 26c
    UICheckBox *mUnknown270;                    // 270
    UITextLabel *mUnknown274;                   // 274 the help
    UIEvent *mUnknown278;                       // 278
    TMPoll *mMiniMapPoll;                       // 27c every half second
    UIEvent *mUnknown280;                       // 280
    UIEvent *mUnknown284;                       // 284
    UIEvent *mUnknown288;                       // 288
    unsigned char mUnknown28c[8];
    UIEvent *mUnknown294;                       // 294
    UIEvent *mUnknown298;                       // 298
    UIEvent *mUnknown29c;                       // 29c
    UIEvent *mUnknown2a0;                       // 2a0
    U32 mEntityGroup;                           // 2a4 the page's controls
    U32 mPage;                                  // 2a8
    S32 mCarrierCount;                          // 2ac how many selected ones have units in them, or could
    bool mIsPageOpen;                           // 2b0
    bool mUnknown2b1;                           // 2b1
    bool mUnknown2b2;                           // 2b2
    bool mIsBusy;                               // 2b3 while it opens or closes
    bool mIsWaiting;                            // 2b4 no input: the thread saves or loads
    bool mUnknown2b5;                           // 2b5 FUN_0058f883's
    bool mUnknown2b6;                           // 2b6 and as it was for the last frame
    bool mUnknown2b7;                           // 2b7 it's to be left as soon as it's open

    static const EEEditorPage DAT_008adfc0[kPageCount];
    static const EEEditorButton DAT_008ae0a0[kButtonCount];
};

ASSERT_SIZE(EEUIFScenarioEditor, 0x2b8);

#endif
