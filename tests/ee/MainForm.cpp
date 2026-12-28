// What the modes of the main form do with the mouse, the pointer for a unit
// under it, and the arrow and the rectangle that its controls draw. The units
// are SmallWorld.h's, what else is called is stood in for.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/lle/GELine.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/ISKeyboard.h"
#include "../../src/lle/InputSystem.h"
#include "../../src/lle/TSLocks.h"
#include "../../src/lle/UIManager.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EEABuild.h"
#include "../../src/ee/EEACalamity.h"
#include "../../src/ee/EEGhostUnit.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EERenderObject.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEServer.h"
#include "../../src/ee/EEUICCommandUnits.h"
#include "../../src/ee/EEUICSelectUnits.h"
#include "../../src/ee/EEUIFMainGame.h"
#undef private
#undef protected

static Made<EEUIFMainGame> sForm;
static Made<UIManager> sManager;
static Made<EEMouse> sMouse;
static Made<EEServer> sServer;
static Made<EESelectedGroup> sGroup;
static Made<EEGraphicObject> sGraphic;
static Made<EEGhostUnit> sGhosts[2];
static Made<TSCriticalSection> sLock;
static Made<GERasterizer> sRasterizer;
static Made<GERasterizer::Screen> sScreen;
static Made<ISKeyboard> sKeyboard;
static U32 sButtons[2];                     // no more than their virtual functions
static U32 sShift;
static Virtuals sEntity, sSession, sKeys, sGroupVirtuals, sUnit, sClass, sPriest, sDrawing;
static S32 sButtonValues[2];
static bool sIsShiftHeld;

// the left button, the right one, or shift
static S32 WhichEntity(void *entity) { return entity == &sShift ? 2 : entity == &sButtons[1]; }

static S32 __fastcall EntityValue(void *entity, int)
{
    S32 which = WhichEntity(entity);
    sTest->Put("value");
    sTest->Put(which);
    return which == 2 ? (S32)sIsShiftHeld : sButtonValues[which];
}

static bool __fastcall JustPressed(void *entity, int)
{
    sTest->Put("pressed");
    sTest->Put(WhichEntity(entity));
    return sTest->OneIn(3);
}

static bool __fastcall JustUnpressed(void *entity, int)
{
    sTest->Put("unpressed");
    sTest->Put(WhichEntity(entity));
    return sTest->OneIn(2);
}

static S32 __fastcall GetKey(void *, int, U32 key, void *&entity)
{
    sTest->Put(key);
    entity = &sShift;
    return 0;
}

// a message of the player's: what it carries
static S32 __fastcall Post(void *, int, NEMessage *message, unsigned char slot)
{
    U32 size = 0;

    sTest->Put("post");
    sTest->Put((U32)message->mType);
    sTest->Put((U32)slot);
    switch (message->mType) {
    case kEEMSetAirportCommand:
        size = offsetof(EEMSetAirportCommand, mIsQueued) + 1;
        break;
    case kEEMAttackGround:
        size = sizeof(EEMAttackGround);
        break;
    case kEEMHealUnit:
        size = sizeof(EEMHealUnit);
        break;
    }
    if (size != 0)
        sTest->Put((char *)message + sizeof(NEMessage), size - sizeof(NEMessage));
    return 0;
}

static bool sIsOnMap;

static bool __cdecl PlaceUnderMouse(const GE2DPoint &mouse, RTSTile *&tile, GE3DPoint &location, bool isPrecise)
{
    sTest->Put(&mouse, sizeof(mouse));
    sTest->Put(isPrecise);
    tile = sTiles[sTest->Random(0, kSize * kSize - 1)];
    location.SetXYZ(sTest->RandomFloat(0.0f, 9.0f), sTest->RandomFloat(0.0f, 9.0f), sTest->RandomFloat(-1.0f, 4.0f));
    return sIsOnMap;
}

static bool __cdecl Selected(EEComplexUnit *&unit)
{
    sTest->Put("selected");
    if (sTest->OneIn(5))
        return false;
    unit = sThings[sTest->Random(0, 2)];
    return true;
}

static EEUnit *__fastcall UnitAt(EESelectedGroup *, int, U32 index)
{
    sTest->Put(index);
    return sThings[index % kThings];
}

static U32 sSelectedCount;
static U32 __fastcall SelectedCount(EESelectedGroup *, int) { return sSelectedCount; }
static EEGraphicObject *__fastcall GraphicOf(EEUnit *, int) { return sGraphic; }

static float sDamage[9][13];                // by family and kind of ammunition
static float *sDamageRows[9];
static float ***sDamageTable;

static void StartForm(Test &t)
{
    sTest = &t;
    t.Find("DAT_008d200c", sDamageTable);
    sEntity.Fill(Watch("another of a button", ":v"));
    sEntity.Set(3, EntityValue);
    sEntity.Set(7, JustPressed);
    sEntity.Set(8, JustUnpressed);
    sEntity.Give(&sButtons[0]);
    sEntity.Give(&sButtons[1]);
    sEntity.Give(&sShift);
    // by their own names: these are private in lle
    *(U32 **)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), "?sLMouseButton@UIManager@@0PAVISEntity@@A") = &sButtons[0];
    *(U32 **)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), "?sRMouseButton@UIManager@@0PAVISEntity@@A") = &sButtons[1];
    sKeys.Fill(GetKey);
    sKeys.Give((U32 *)(ISKeyboard *)sKeyboard);
    gISKeyboard = sKeyboard;
    sSession.Fill(Watch("another of the session", ":v"));
    sSession.Set(0x18 / 4, Post);
    sSession.Give((U32 *)(EEServer *)sServer);
    DAT_0091984c = (NESynchronousCommunications *)(EEServer *)sServer;
    sGroupVirtuals.Fill(Watch("another of the group", ":v"));
    sGroupVirtuals.Set(0x14 / 4, UnitAt);
    sGroupVirtuals.Set(0x18 / 4, SelectedCount);
    sGroupVirtuals.Give((U32 *)(EESelectedGroup *)sGroup);
    sUnit.Fill(Watch("another of the unit", ":v"));
    sUnit.Set(0x54 / 4, GraphicOf);
    sClass.Copy("EEUCBuilding::vftable", 60);
    sClass.Set(0x68 / 4, Watch("can be damaged", ":b"));
    sPriest.Copy("EEUCBasicPriest::vftable", 60);
    sPriest.Set(0x68 / 4, Watch("can be damaged", ":b"));
    sPriest.Set(0xdc / 4, Watch("can convert", "uuB:b"));
    static GERasterizer::Screen *screens[1] = { sScreen };
    U32 *vector = (U32 *)&sRasterizer->mScreens;    // its begin and ends
    vector[1] = (U32)screens;
    vector[2] = vector[3] = (U32)(screens + 1);
    DAT_00919794 = sRasterizer;
    DAT_00918ea8.mValues.mScreenID = 0;
    gMouse = sMouse;
    EEWorld::DAT_00918300.mUnknownb18 = sLock;      // a real one, that only its functions look into
    InitializeCriticalSection(&sLock->mCriticalSection);

    Replace(t, "FUN_0066326e", PlaceUnderMouse);
    Replace(t, "FUN_006631f5", Selected);
    Watch(t, "EEUnitPicker::FUN_0050ec37", "xb:u");
    Watch(t, "RTSUnit::FUN_004fcad3", ":v");
    Watch(t, "FUN_00631b64", "_uib:b");
    Watch(t, "EEUIFMainGame::FUN_0064fc01", "i:v");
    Watch(t, "FUN_005f4dda", "_x:v");
    Watch(t, "EEWorld::FUN_0052e1ad", ":v");
    Watch(t, "EEABuild::FUN_004017e3", "x:v");
    Watch(t, "FUN_00663138", "_lu:v");
    Watch(t, "RTSTile::FUN_0044e46e", "p:b");
    Watch(t, "EEComplexUnit::FUN_0060a86b", "l:d");
    Watch(t, "EEUnitSetManager::FUN_004a7618", "ii:b");
    Watch(t, "EEACalamity::FUN_00401c47", "x:r");
    Watch(t, "EEACalamity::FUN_00401b59", "x:v");
}

static Made<EEABuild> sBuild;
static Made<EEACalamity> sCalamity;

static void MakeForm(Test &t)
{
    GERectangle view(GE2DPoint(0.0f, 0.0f), GE2DPoint(100.0f, 100.0f));
    S32 i;

    MakeWorld(t);
    for (i = 0; i < 9; i++) {
        sDamageRows[i] = sDamage[i];
        for (S32 j = 0; j < 13; j++)
            sDamage[i][j] = t.OneIn(2) ? 0.0f : 1.5f;
    }
    *sDamageTable = sDamageRows;
    sForm.Clear();
    sForm->mMouseCaptured = (UIControl *)(t.OneIn(8) ? &sForm : NULL);
    sForm->mBuild = sBuild;
    sForm->mCalamity = sCalamity;
    sCalamity->mUnitID = t.Random(0, 1);
    sBuild->mIsQueued = false;
    sMouse->mPointer = 99;
    DAT_00919470.SetViewRectangle(view);
    sScreen->SetViewRectangle(view);
    sIsShiftHeld = t.OneIn(2);
    sIsOnMap = !t.OneIn(5);
    for (i = 0; i < 2; i++)
        sButtonValues[i] = t.OneIn(4);
    for (i = 0; i < 3; i++)
        sPlayers[i]->mPredictedSelection = sGroup;
    EEWorld::DAT_00918300.mUnknown9c0.clear();
    for (i = 0; i < 2; i++) {
        sGhosts[i]->mClass = sClasses[i];
        sGhosts[i]->mTileX = t.Random(0, 8);
        sGhosts[i]->mTileY = t.Random(0, 8);
        sGhosts[i]->mCanBeThere = !t.OneIn(3);
        if (i == 0 || t.OneIn(2))
            EEWorld::DAT_00918300.mUnknown9c0.push_back(sGhosts[i]);
    }
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];

        sUnit.Give((U32 *)thing);
        if (t.OneIn(2))
            sPriest.Give((U32 *)(EEUnitClass *)sClasses[i]);
        else
            sClass.Give((U32 *)(EEUnitClass *)sClasses[i]);
        sClasses[i]->mFamily = t.Random(0, 8);
        sClasses[i]->mAmmoType = t.Random(0, 9);
        sClasses[i]->mMinRange = t.OneIn(2) ? 0.0f : t.RandomFloat(0.0f, 9.0f);
        thing->mUnitID = t.Random(0, 1);
    }
}

static void PutForm(Test &t)
{
    t.Put(sMouse->mPointer);
    t.Put(sForm->mUnknown5de);
    t.Put(sBuild->mIsQueued);
}

static void RunMode(Test &t)
{
    S32 (*mode)(const GE2DPoint &, EEUIFMainGame *);

    t.Function(mode);
    StartForm(t);
    while (t.Case(5000)) {
        MakeForm(t);
        GE2DPoint mouse(t.RandomFloat(-10.0f, 110.0f), t.RandomFloat(-10.0f, 110.0f));
        t.Put(mode(mouse, sForm));
        PutForm(t);
    }
}

DIFFTEST(ModeAttackGround, "FUN_00658a41") { RunMode(t); }
DIFFTEST(ModeBuild, "FUN_00658c60") { RunMode(t); }
DIFFTEST(ModeHeal, "FUN_00659391") { RunMode(t); }
DIFFTEST(ModeCalamity, "FUN_006594e7") { RunMode(t); }

DIFFTEST(ModeAirport, "FUN_006587bc")
{
    S32 (*order)(const GE2DPoint &, EEUIFMainGame *, S32, S32);

    t.Function(order);
    StartForm(t);
    while (t.Case(5000)) {
        MakeForm(t);
        GE2DPoint mouse(t.RandomFloat(-10.0f, 110.0f), t.RandomFloat(-10.0f, 110.0f));
        S32 command = t.Random(8, 15);
        t.Put(order(mouse, sForm, command, t.OneIn(2) ? 0 : 12));
        PutForm(t);
    }
}

// the units that are selected, and the one below the mouse
static void MakePointer(Test &t)
{
    S32 i;

    MakeForm(t);
    sSelectedCount = t.Random(0, kThings);
    sGraphic->mModel = (GEModel *)(t.OneIn(4) ? NULL : &sGraphic);
    sGraphic->mAttackPoint.SetXYZ(t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f));
    for (i = 0; i < kThings; i++) {
        static const S32 sIndices[] = { 66, 126, 127, 7 };
        static EEComplexUnit *sPassengers[kThings][2];
        EEComplexUnit *thing = sThings[i];
        U32 *units = (U32 *)&thing->mUnknown6c;
        GETransformation transformation;

        // the vector's begin and ends
        sPassengers[i][0] = sThings[t.Random(0, kThings - 1)];
        sPassengers[i][1] = sThings[t.Random(0, kThings - 1)];
        units[1] = (U32)sPassengers[i];
        units[2] = units[3] = (U32)(sPassengers[i] + t.Random(0, 2));
        thing->mLink = (RTSUnitLink *)(t.OneIn(3) ? NULL : &sForm);
        thing->mComplexUnit = thing;
        thing->mTileX = t.Random(0, 8);
        thing->mTileY = t.Random(0, 8);
        transformation.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
        transformation.SetPosition(GE3DPoint(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(-1.0f, 4.0f)));
        *(GETransformation *)&thing->mModel.GetLocation() = transformation;
        sClasses[i]->mIndex = sIndices[t.Random(0, 3)];
        sUpgrades[i]->mAttack = t.OneIn(2) ? 0.0f : 3.0f;
        sUpgrades[i]->mField_e8 = t.RandomFloat(0.5f, 2.0f);
    }
}

// The pointer for an enemy: it has its own test, as it is 0064f232's callee
DIFFTEST(PointerEnemy, "FUN_0064ee0f")
{
    S32 (*pointer)(EEUnit *, U32, bool);

    t.Function(pointer);
    StartForm(t);
    Watch(t, "EEComplexUnit::FUN_004c02a3", "p:b");
    while (t.Case(5000)) {
        MakePointer(t);
        EEComplexUnit *unit = sThings[t.Random(0, kThings - 1)];
        if (t.OneIn(4)) {
            unit->mComplexUnit = NULL;      // which is no airport or carrier either
            unit->mLink = NULL;
            unit->mClass->mIndex = 7;
        }
        t.Put(pointer(unit, t.OneIn(6) ? 8 : 1, t.OneIn(3)));
    }
}

DIFFTEST(PointerPriest, "EEUIFMainGame::FUN_0064f232")
{
    S32 (EEUIFMainGame::*pointer)(EEUnit *, U32, U32, bool);

    t.Function(pointer);
    StartForm(t);
    Watch(t, "EEComplexUnit::FUN_004c02a3", "p:b");
    Watch(t, "EEGroup::FUN_004039d7", ":w");
    Watch(t, "EEUUGetIsUnitClassTargetable", "_p:b");
    Watch(t, "FUN_00630e07", "_uu:b");
    Watch(t, "FUN_0062a7b6", "_ii:b");
    while (t.Case(5000)) {
        MakePointer(t);
        EEComplexUnit *unit = sThings[t.Random(0, kThings - 1)];
        if (t.OneIn(6))
            unit->mComplexUnit = NULL;
        // the original looks at what's in the unit without looking whether it's a complex one
        if (unit->mComplexUnit == NULL)
            unit->mLink = NULL;
        t.Put((sForm->*pointer)(unit, t.OneIn(6) ? 8 : 1, t.Random(0, 0xffff), t.OneIn(3)));
    }
}

// --- the controls ---------------------------------------------------------------

DIFFTEST(CommandDrag, "EEUICCommandUnits::MouseMove")
{
    static Made<EEUICCommandUnits> sControl;
    static Made<GEWindow> sWindow;
    S32 (EEUICCommandUnits::*move)(const GE2DPoint &);

    t.Function(move);
    sTest = &t;
    GEViewport *seen;
    t.Find("DAT_008d2768", seen);
    DAT_009197a4 = sWindow;
    *seen = GEViewport();
    while (t.Case(10000)) {
        GEViewport &view = *seen;
        float width = (float)t.Random(640, 1600);
        float height = (float)t.Random(480, 1200);

        sWindow->mWidth = (U32)width;
        view.SetViewRectangle(GERectangle(GE2DPoint(0.0f, 0.0f), GE2DPoint(width, height)));
        DAT_00918ea8.mValues.mUnknown5b5 = t.OneIn(3);
        sControl->mStart.SetXY(t.RandomFloat(0.0f, width), t.RandomFloat(0.0f, height));
        sControl->mPlace.SetXYZ(t.RandomFloat(-50.0f, 50.0f), t.RandomFloat(-50.0f, 50.0f), t.RandomFloat(-1.0f, 4.0f));
        sControl->mYaw = 0.0f;
        sControl->mCanFace = !t.OneIn(4);
        sControl->mShouldFace = t.OneIn(3);
        GE2DPoint mouse(sControl->mStart.GetX() + t.RandomFloat(-40.0f, 40.0f), sControl->mStart.GetY() + t.RandomFloat(-40.0f, 40.0f));
        t.Put((sControl->*move)(mouse));
        t.Put(sControl->mShouldFace);
        t.Put(sControl->mYaw);
    }
}

static U32 sEnds[8];                        // of a line: no more than their virtual functions

static void __fastcall SetEnd(U32 *ends, int, const GE3DPoint &point, U32 index)
{
    sTest->Put((S32)(ends - sEnds));
    sTest->Put(index);
    sTest->Put(&point, sizeof(point));
}

DIFFTEST(Rectangle, "EEUICSelectUnits::DrawPolygons")
{
    static Made<EEUICSelectUnits> sControl;
    static Made<GELine> sLines[8];
    S32 (EEUICSelectUnits::*draw)();

    t.Function(draw);
    sTest = &t;
    sDrawing.Fill(Watch("another of the rasterizer", ":v"));
    sDrawing.Set(0x50 / 4, Watch("lines", "pii:v"));
    sDrawing.Give((U32 *)(GERasterizer *)sRasterizer);
    DAT_00919794 = sRasterizer;
    sForm->mManager = sManager;             // which screen is all that's asked
    sUnit.Fill(Watch("another of the control", ":v"));
    sUnit.Set(0x84 / 4, Watch("the border", "pi:r"));
    sUnit.Give((U32 *)(EEUICSelectUnits *)sControl);
    sControl->mForm = sForm;
    sEntity.Fill(SetEnd);
    for (S32 i = 0; i < 8; i++) {
        sEntity.Give(&sEnds[i]);
        sLines[i]->mVertexArray = (GEVertexArray *)&sEnds[i];
    }
    sControl->mLines = sLines[0];
    while (t.Case(5000)) {
        sControl->mIsRectangleDrawn = !t.OneIn(5);
        sControl->mDrawnRectangle.SetLeft(t.RandomFloat(-100.0f, 2000.0f));
        sControl->mDrawnRectangle.SetTop(t.RandomFloat(-100.0f, 2000.0f));
        sControl->mDrawnRectangle.SetRight(t.RandomFloat(-100.0f, 2000.0f));
        sControl->mDrawnRectangle.SetBottom(t.RandomFloat(-100.0f, 2000.0f));
        t.Put((sControl->*draw)());
    }
}
