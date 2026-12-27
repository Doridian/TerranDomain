// The scenario editor: the control that paints the ground, with stand-ins for the ground itself, the
// action and the brush that write down what they're told; a new map, by an elevation map or flat; the
// form's keys; and the list of the files.
#include "../difftest/Difftest.h"

#include "Watch.h"
#include "WholeMap.h"

#define private public
#define protected public
#include "../../src/lle/FSPath.h"
#include "../../src/lle/FileSystem.h"
#include "../../src/lle/ISEntity.h"
#include "../../src/lle/ISKeyboard.h"
#include "../../src/lle/InputSystem.h"
#include "../../src/lle/UIComboBox.h"
#include "../../src/ee/Class_005900bb.h"
#include "../../src/ee/EEAScroll.h"
#include "../../src/ee/EEAIContinentManager.h"
#include "../../src/ee/EEGraphics.h"
#include "../../src/ee/EEMap.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/EEROTerrain.h"
#include "../../src/ee/EESEACreateBlankMap.h"
#include "../../src/ee/EESEAPaint.h"
#include "../../src/ee/EESEAPaintTerrain.h"
#include "../../src/ee/EESEPlayerScreen.h"
#include "../../src/ee/EEUIFileComboBox.h"
#include "../../src/ee/EEUIFScenarioEditor.h"
#include "../../src/ee/EEUIFSEPaintElevation.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUserInterface.h"
#include "../../src/ee/EEWorld.h"
#include "../../src/ee/EmpireEarth.h"
#include "../../src/ee/RTSTile.h"

const S32 kEditorMap = 12;              // tiles each way

static RTSTile *sNextTile;              // what is under the mouse
static GE3DPoint sNextPoint;

static bool TileUnderMouse(const GE2DPoint &mouse, RTSTile *&tile, GE3DPoint &location, bool waterToo)
{
    sTest->Put(&mouse, sizeof(mouse));
    sTest->Put(waterToo);
    tile = sNextTile;
    location = sNextPoint;
    return sNextTile != NULL;
}

static RTSTile *__fastcall TileThere(EEMap *, void *, const GE2DPoint &mouse, GE3DPoint &location, bool waterToo)
{
    TileUnderMouse(mouse, sNextTile, location, waterToo);
    return sNextTile;
}

static EESEAPaint *sPaint;
static Class_005900bb *sShownBrush;

static void __fastcall PostPaint(void *, void *, EEAction *action)
{
    sTest->Put("post");
    sTest->Put(action == sPaint);
}

static void __fastcall ShowBrush(Class_005900bb *brush, void *, float x, float y, bool isBetween)
{
    sTest->Put(brush == sShownBrush);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(isBetween);
}

// the control with its form, the world and the mouse
class PaintSide {
public:
    PaintSide(Test &t)
    {
        static U32 control[(sizeof(EEUIFSEPaintElevation) + 3) / 4];
        static U32 editor[(sizeof(EEUIFScenarioEditor) + 3) / 4];
        static U32 manager[(sizeof(EEUIManager) + 3) / 4];
        static U32 map[(sizeof(EEMap) + 3) / 4];
        static U32 mouse[(sizeof(EEMouse) + 3) / 4];
        static U32 scroll[(sizeof(EEAScroll) + 3) / 4];
        static U32 brush[(sizeof(Class_005900bb) + 3) / 4];
        static U32 tiles[kEditorMap * kEditorMap][(sizeof(RTSTile) + 3) / 4];
        static RTSTile *all[kEditorMap * kEditorMap];
        static U32 action[8];
        static void *functions[8];

        sTest = &t;
        mControl = (EEUIFSEPaintElevation *)control;
        mEditor = (EEUIFScenarioEditor *)editor;
        mMap = (EEMap *)map;
        mMouse = (EEMouse *)mouse;
        mScroll = (EEAScroll *)scroll;
        mBrush = (Class_005900bb *)brush;
        sShownBrush = mBrush;
        mAction = sPaint = (EESEAPaint *)action;
        for (S32 i = 0; i < kEditorMap * kEditorMap; i++)
            all[i] = (RTSTile *)tiles[i];
        functions[3] = Watch("paint", "iiii:b");
        *(void ***)action = functions;
        mMap->mTiles = all;
        mMap->mSize = kEditorMap;
        mControl->mForm = mEditor;
        mControl->mBrush = mBrush;
        mControl->mScroll = mScroll;
        mEditor->mBrush = mBrush;
        gUIManager = (EEUIManager *)manager;
        gUIManager->mUnknown130 = mEditor;
        gMouse = mMouse;
        EEWorld::DAT_00918300.mMap = mMap;
    }

    void SetPoint(Test &t)
    {
        sNextTile = t.OneIn(5) ? NULL : mMap->mTiles[t.Random(0, kEditorMap * kEditorMap - 1)];
        sNextPoint.SetXYZ(t.RandomFloat(0.0f, kEditorMap - 0.01f), t.RandomFloat(0.0f, kEditorMap - 0.01f),
                          t.RandomFloat(-1.0f, 5.0f));
        if (sNextTile != NULL)
            sNextTile->mHeight = t.RandomFloat(-3.0f, 8.0f);
        mBrush->mSize = t.Random(0, 4);
        mEditor->mMouseLocation.SetXY(t.RandomFloat(0.0f, 1024.0f), t.RandomFloat(0.0f, 768.0f));
    }

    EEUIFSEPaintElevation *mControl;
    EEUIFScenarioEditor *mEditor;
    EEMap *mMap;
    EEMouse *mMouse;
    EEAScroll *mScroll;
    Class_005900bb *mBrush;
    EESEAPaint *mAction;
};

// moving with the button down paints every tile on the way
DIFFTEST(EditorPaintMove, "EEUIFSEPaint::MouseMove")
{
    S32 (EEUIFSEPaint::*move)(const GE2DPoint &);
    t.Function(move);
    PaintSide side(t);
    EEUIFSEPaint *control = side.mControl;
    Replace(t, "FUN_0066326e", TileUnderMouse);
    Replace(t, "EEUserInterface::FUN_0066192f", PostPaint);
    Replace(t, "Class_005900bb::FUN_0059051e", ShowBrush);
    while (t.Case(20000)) {
        GE2DPoint mouse(t.RandomFloat(0.0f, 1024.0f), t.RandomFloat(0.0f, 768.0f));
        side.SetPoint(t);
        control->mAction = t.OneIn(8) ? NULL : side.mAction;
        control->mIsBetween = t.OneIn(2);
        control->mSize = t.Random(0, 4);
        if (t.OneIn(3)) {               // often where it was
            float middle = control->mIsBetween ? 0.5f : 0.0f;
            control->mTileX = (S32)(sNextPoint.GetX() - middle);
            control->mTileY = (S32)(sNextPoint.GetY() - middle) + (t.OneIn(3) ? 1 : 0);
        } else {
            control->mTileX = t.Random(0, kEditorMap);
            control->mTileY = t.Random(0, kEditorMap);
        }
        t.Put((control->*move)(mouse));
        t.Put(control->mTileX);
        t.Put(control->mTileY);
    }
}

// the right button takes hold of the ground
DIFFTEST(EditorDrawBegin, "EEUIFSEPaintElevation::MouseRButtonDown")
{
    S32 (EEUIFSEPaintElevation::*press)();
    t.Function(press);
    PaintSide side(t);
    EEUIFSEPaintElevation *control = side.mControl;
    Replace(t, "EEMap::FUN_0051237d", TileThere);
    Watch(t, "RTSMouse::FUN_00510dad", ":v");
    while (t.Case(20000)) {
        side.SetPoint(t);
        side.mEditor->SetMouseCaptured(NULL);
        DAT_00919470.SetViewRectangle(GERectangle(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f),
                                                  t.RandomFloat(500.0f, 1024.0f), t.RandomFloat(300.0f, 768.0f)));
        t.Put((control->*press)());
        t.Put(side.mEditor->GetMouseCaptured() == control);
        t.Put(&side.mMouse->mBounds, sizeof(GERectangle));
        t.Put(&side.mScroll->mRectangle, sizeof(GERectangle));
        t.Put(&control->mPlane, sizeof(control->mPlane));
        t.Put(control->mDrawnTileX);
        t.Put(control->mDrawnTileY);
        t.Put(control->mDrawnSize);
        t.Put((S32)control->mDrawnLevel);
    }
}

static void WatchEngine(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

const S32 kElevationMaps = 11;          // with the first line, which is no map
const S32 kGoodMaps = 6;

static UIComboBox *sMaps;
static EEMap *sNewMap;
static S32 sBoxes[4];                   // what is written in the page's four boxes

static UIControl *__fastcall ControlOfPage(UIForm *, void *, U32 id)
{
    if (id == 0x75)
        return sMaps;
    sTest->Put(id);
    return (UIControl *)&sBoxes[id == 0x78 ? 0 : id == 0x79 ? 1 : id == 0x7c ? 2 : 3];
}

static S32 __fastcall NumberOfBox(S32 *box, void *, U32 line)
{
    sTest->Put(line);
    return *box;
}

static void __fastcall TakeMap(EEWorld *, void *, RTSMap *map) { sNewMap = (EEMap *)map; }

static void WriteElevationMaps(Test &t, const char *directory)
{
    static const char *const sParts[] = { "data\\", "Scenarios\\", "Elevation Maps\\" };
    char path[MAX_PATH];
    S32 i;
    strcpy(path, directory);
    for (i = 0; i < 3; i++) {
        strcat(path, sParts[i]);
        CreateDirectory(path, NULL);
    }
    char *name = path + strlen(path);
    for (i = 1; i < kElevationMaps; i++) {
        S32 columns = i == 1 ? 1 : t.Random(2, 14);
        S32 rows = i == 2 ? 1 : t.Random(2, 14);
        FILE *file;
        if (i != kGoodMaps + 1) {               // this one has no size
            sprintf(name, "map%d.txt", i);
            file = fopen(path, "wb");
            fprintf(file, i == kGoodMaps + 2 ? "0 5\r\n" : i % 2 ? "%d %d\r\n" : "%d\r\n%d\r\n", columns, rows);
            fclose(file);
        }
        if (i != kGoodMaps + 3) {               // no heights, or too few
            sprintf(name, "map%d.dat", i);
            file = fopen(path, "wb");
            for (S32 j = i == kGoodMaps + 4 ? 1 : 0; j < rows * columns; j++) {
                // every third map is a shallow sea with a peak here and there
                short height = (short)(i % 3 == 0 ? t.OneIn(20) ? t.Random(1, 300) : t.Random(-60, -1)
                                                  : t.OneIn(4) ? 0 : t.Random(-300, 300));
                fwrite(&height, 2, 1, file);
            }
            fclose(file);
        }
    }
}

DIFFTEST(EditorBlankMap, "EESEACreateBlankMap::FUN_005957f7")
{
    void (EESEACreateBlankMap::*make)();
    t.Function(make);
    PaintSide side(t);
    MapSide ground(t);
    static U32 combo[(sizeof(UIComboBox) + 3) / 4];
    static U32 list[(sizeof(UIListBox<UWideString>) + 3) / 4];
    static U32 room[(sizeof(EESEACreateBlankMap) + 3) / 4];
    EESEACreateBlankMap *action = (EESEACreateBlankMap *)room;
    std::vector<UWideString> *names = &((UIListBox<UWideString> *)list)->mLines;
    char directory[MAX_PATH];
    S32 i;

    sMaps = (UIComboBox *)combo;
    sMaps->mListBox = (UILBString *)list;
    new (names) std::vector<UWideString>;
    for (i = 0; i < kElevationMaps; i++) {
        sprintf(directory, "map%d", i);
        names->push_back(UWideString(directory));
    }
    strcpy(directory, t.EmptyDirectory());
    WriteElevationMaps(t, directory);
    gStartupDirectory = UString(directory);
    WatchEngine("?GetControlById@UIForm@@QAEPAVUIControl@@K@Z", ControlOfPage);
    WatchEngine("?GetTextAsInt@UIEditBox@@QBEJK@Z", NumberOfBox);
    Replace(t, "EEWorld::FUN_0053229a", TakeMap);
    Watch(t, "EEMap::FUN_00512d13", "iii:v");
    Watch(t, "EEMap::FUN_00512fb0", "iiii:v");
    EEWorld::DAT_00918300.mPlayerCount = 3;
    while (t.Case(150)) {
        sMaps->mCurrentSelection = t.OneIn(12) ? 0 : t.OneIn(5) ? t.Random(kGoodMaps + 1, kElevationMaps - 1)
                                                               : t.Random(1, kGoodMaps);
        for (i = 0; i < 4; i++)
            sBoxes[i] = t.OneIn(12) ? 0 : t.Random(-3, i == 1 || i == 2 ? 12 : 200);
        action->mWidth = t.Random(4, 12);
        action->mHeight = t.Random(4, 12);
        action->mTerrain = t.Random(0, 2);
        sLoads = 0;
        (action->*make)();
        t.Put(action->mHeight);
        t.Put(sNewMap->mSize);
        ground.mMap = sNewMap;
        ground.Put();
        t.Put(sNewMap->mTerrainMesh.GetMinimumZ());
        t.Put(sNewMap->mTerrainMesh.GetMaximumZ());
        delete sNewMap;
    }
}

// what goes on around it: everything stops, the old map goes and the new one is shown
static bool *sIsPaused;

static void WINAPI SleepsUntilPaused(DWORD milliseconds)
{
    sTest->Put("sleep");
    sTest->Put((U32)milliseconds);
    *sIsPaused = sTest->OneIn(2);
}

static void __fastcall PostGround(void *, void *, EEAction *action)
{
    EESEAPaintTerrain *paint = (EESEAPaintTerrain *)action;
    sTest->Put("post");
    sTest->Put(paint->mTerrain);
    sTest->Put(paint->mColors);
    sTest->Put(paint->mBoxes.size());
}

DIFFTEST(EditorBlankMapDone, "EESEACreateBlankMap::FUN_0040164c")
{
    void (EESEACreateBlankMap::*make)();
    t.Function(make);
    PaintSide side(t);
    MapSide ground(t);
    static U32 graphics[(sizeof(EEGraphics) + 3) / 4];
    static U32 miniMap[(sizeof(EEMiniMap) + 3) / 4];
    static void *functions[2];
    static U32 room[(sizeof(EESEACreateBlankMap) + 3) / 4];
    EESEACreateBlankMap *action = (EESEACreateBlankMap *)room;
    EEGraphics *thread = (EEGraphics *)graphics;

    gGraphicsThread = thread;
    sIsPaused = (bool *)&thread->mIsPaused;
    functions[1] = Watch("copy the small map", ":v");
    *(void ***)miniMap = functions;
    DAT_009428a8 = (EEMiniMap *)miniMap;
    Replace((U32)GetProcAddress(GetModuleHandle("kernel32.dll"), "Sleep"), SleepsUntilPaused);
    WatchEngine("?Enter@TSCriticalSection@@QAEXXZ", Watch("enter", ":v"));
    WatchEngine("?Leave@TSCriticalSection@@QAEXXZ", Watch("leave", ":v"));
    WatchEngine("?WriteLock@TSReadWriteLock@@QAEXXZ", Watch("write lock", ":v"));
    WatchEngine("?WriteUnlock@TSReadWriteLock@@QAEXXZ", Watch("write unlock", ":v"));
    Watch(t, "RTSGraphics::FUN_005103fe", ":r");
    Watch(t, "RTSGraphics::FUN_005104e3", ":v");
    Watch(t, "EEGraphics::FUN_004ffd92", ":v");
    Watch(t, "EEGraphics::FUN_004ffd4f", ":v");
    Watch(t, "EEWorld::FUN_0053b90b", ":v");
    Watch(t, "EEWorld::FUN_005334dc", "p:v");
    Watch(t, "EEWorld::FUN_00531191", "p:v");
    Watch(t, "EEWorld::FUN_0052f26a", "p:v");
    Watch(t, "EECameraControl::FUN_0051ec85", "lbb:v");
    Watch(t, "??0EEScenarioManager@@QAE@XZ", ":h");
    Watch(t, "??0EEEnvironmentManager@@QAE@XZ", ":h");
    Watch(t, "EESEACreateBlankMap::FUN_005957f7", ":v");
    Watch(t, "EEAIContinentManager::FUN_00426a47", "p:v");
    Watch(t, "EEAIContinentManager::FUN_00427d42", "p:v");
    Watch(t, "EEMiniMap::FUN_00514536", "p:v");
    Watch(t, "EEMiniMap::FUN_005150f2", ":v");
    Watch(t, "EEMiniMap::FUN_00515611", ":v");
    Watch(t, "EEUIMiniMap::FUN_0065ec44", "_p:v");
    Watch(t, "EESEAPaintTerrain::FUN_00598362", "iiii:b");
    Replace(t, "EEUserInterface::FUN_0066192f", PostGround);
    std::vector<EETerrainTable *> *terrains;
    t.Find("EETerrainTable::DAT_008d1fd8", terrains);
    while (t.Case(2000)) {
        *sIsPaused = t.OneIn(2);
        side.mMap->mSize = t.Random(1, 200);
        action->mTerrain = t.Random(0, kTerrains - 1);
        (*terrains)[action->mTerrain]->mField_a4 = t.Random(-1, 2);
        (action->*make)();
    }
}

// The form's keys. Few are down at a time, and asking for one is written down with its code
const S32 kKeys = 256;

static U32 sKeyEntities[kKeys];             // no more than their virtual functions
static bool sKeysPressed[kKeys];
static bool sKeysHeld[kKeys];

static S32 __fastcall EntityOfKey(void *, void *, U32 key, void *&entity)
{
    sTest->Put(key);
    entity = &sKeyEntities[key % kKeys];
    return 0;
}

static bool __fastcall KeyJustPressed(U32 *entity, void *)
{
    sTest->Put("pressed");
    sTest->Put((S32)(entity - sKeyEntities));
    return sKeysPressed[entity - sKeyEntities];
}

static S32 __fastcall KeyValue(U32 *entity, void *)
{
    sTest->Put("value");
    sTest->Put((S32)(entity - sKeyEntities));
    return sKeysHeld[entity - sKeyEntities] ? sTest->Random(1, 200) : 0;
}

static U32 sFormButton;

static UIControl *__fastcall ButtonOfForm(UIForm *, void *, U32 id)
{
    sTest->Put(id);
    return sTest->OneIn(4) ? NULL : (UIControl *)&sFormButton;
}

static U32 sFormGroups[EEUIFScenarioEditor::kPageCount];

static void __fastcall KeysOfGroup(U32 *group, void *)
{
    sTest->Put("the group's keys");
    sTest->Put((S32)(group - sFormGroups));
}

static UIComboBox *sPlayersBox;

static void __fastcall ChoosePlayer(UIComboBox *box, void *, U32 index)
{
    sTest->Put(box == sPlayersBox);
    sTest->Put(index);
}

static U32 __fastcall CountPlayers(U32 *group, void *)
{
    sTest->Put("players");
    sTest->Put((S32)(group - sFormGroups));
    return sTest->Random(0, 16);
}

DIFFTEST(EditorKeys, "EEUIFScenarioEditor::UpdateKeyboard")
{
    static const S32 kUsed[] = { 0x27, 0x35, 0x14, 2, 3, 4, 5, 6, 7, 8, 9 };
    static Made<EEUIFScenarioEditor> form;
    static Made<UIComboBox> players;
    static Made<ISKeyboard> keyboard;
    static U32 ground;
    static Virtuals entity, keys, group, others;
    std::vector<EEUIFSEMainGroup *> all;
    S32 (EEUIFScenarioEditor::*update)();
    S32 i;

    sTest = &t;
    t.Function(update);
    entity.Fill(Watch("another of a key", ":v"));
    entity.Set(3, KeyValue);
    entity.Set(7, KeyJustPressed);
    for (i = 0; i < kKeys; i++)
        entity.Give(&sKeyEntities[i]);
    keys.Fill(EntityOfKey);
    keys.Give((U32 *)(ISKeyboard *)keyboard);
    gISKeyboard = keyboard;
    group.Fill(Watch("a group's", ":v"));
    group.Set(0x28 / 4, KeysOfGroup);
    for (i = 0; i < EEUIFScenarioEditor::kPageCount; i++) {
        group.Give(&sFormGroups[i]);
        all.push_back((EEUIFSEMainGroup *)&sFormGroups[i]);
    }
    new (&form->mGroups) std::vector<EEUIFSEMainGroup *>(all);
    form->mPlayers = players;
    DAT_00943314 = (RTSRenderObject *)&ground;
    WatchEngine("?GetControlById@UIForm@@QAEPAVUIControl@@K@Z", ButtonOfForm);
    WatchEngine("?FireTriggerEvent@UIControl@@QAEXK@Z", Watch("fire", "i:v"));
    sPlayersBox = players;
    WatchEngine("?SetCurrentSelection@UIComboBox@@QAEXK@Z", ChoosePlayer);
    WatchEngine("?UpdateKeyboard@UIForm@@UAEJXZ", Watch("the form's own", ":r"));
    Watch(t, "EEROTerrain::FUN_005089c2", "b:v");
    Replace(t, "EESEPlayerScreen::FUN_005660de", CountPlayers);
    while (t.Case(3000)) {
        memset(sKeysPressed, 0, sizeof(sKeysPressed));
        for (i = t.Random(0, 2); i > 0; i--)
            sKeysPressed[kUsed[t.Random(0, sizeof(kUsed) / sizeof(kUsed[0]) - 1)]] = true;
        for (i = 0; i < kKeys; i++)
            sKeysHeld[i] = t.OneIn(2);
        form->mIsWaiting = t.OneIn(10);
        form->mKeyboardCaptured = t.OneIn(5) ? (UIControl *)&sFormButton : NULL;
        form->mPage = t.Random(0, EEUIFScenarioEditor::kPageCount - 1);
        players->mDisplayMode = t.OneIn(4) ? kDisplayHidden : kDisplayShown;
        t.Put((U32)form->mPage);
        t.Put((form->*update)());
    }
}

// the names of a directory's files, each without its ending
static S32 __fastcall TextOfLanguage(void *, void *, S32 id, UWideString &text)
{
    sTest->Put(id);
    text = "none of them";
    return 0;
}

static void __fastcall NoteLine(void *, void *, UWideString &line)
{
    sTest->Put("line");
    sTest->Put(line.GetLength());
    sTest->Put((const char *)line);
}

DIFFTEST(EditorFileList, "EEUIFileComboBox::FUN_0064c023")
{
    static Made<EEUIFileComboBox> box;
    static U32 strings;
    void (EEUIFileComboBox::*fill)();
    char directory[MAX_PATH];
    S32 i;

    sTest = &t;
    t.Function(fill);
    strcpy(directory, t.EmptyDirectory());
    new (&box->mPattern) UString("*.scn");
    box->mPath = new FSPath;
    box->mPath->AddDirectory(FSFileSpec(UString(directory)), true);
    gResource = (UResourceFile *)&strings;
    WatchEngine("?DeleteAllEntries@UIComboBox@@QAEXXZ", Watch("empty", ":v"));
    WatchEngine("?AppendLine@UIComboBox@@QAEXAAVUWideString@@@Z", NoteLine);
    WatchEngine("?GetString@UResourceFile@@QAEJJAAVUWideString@@@Z", TextOfLanguage);
    WatchEngine("?SetCurrentSelection@UIComboBox@@QAEXK@Z", Watch("choose", "i:v"));
    // the first finds none, and each other one or two more
    while (t.Case(12)) {
        (box->*fill)();
        for (i = t.Random(1, 2); i > 0; i--) {
            char path[MAX_PATH + 24];
            char *end = path + sprintf(path, "%s", directory);
            S32 length = t.Random(1, 15);
            FILE *file;

            while (length-- > 0)
                *end++ = (char)t.Random('a', 'e');
            strcpy(end, t.OneIn(4) ? ".sav" : ".scn");
            file = fopen(path, "wb");
            fclose(file);
        }
    }
}
