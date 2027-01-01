// "Empire Earth.cpp", the second half: the parts of the game in the order in which
// they are made, and what lets go of each. URegisterShutdown keeps the latter in a
// list that UShutdown works off from its end.
#define GERECTANGLE_ASSIGN_IMPORTED
#define DINKUM_ASSIGN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#include "EmpireEarth.h"
#include "EEMiniMap.h"

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/GEFont.h"
#include "../lle/GELOD.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEMovie.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETextureManager.h"
#include "../lle/ISKeyboard.h"
#include "../lle/ISMouse.h"
#include "../lle/InputSystem.h"
#include "../lle/NEMessage.h"
#include "../lle/NEProtocol.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/PIMModule.h"
#include "../lle/SECD.h"
#include "../lle/SEConductor.h"
#include "../lle/SESoundManager.h"
#include "../lle/SoundEngine.h"
#include "../lle/TMTimer.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UFloat.h"
#include "../lle/UIFontTable.h"
#include "../lle/UIManager.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "../lle/UShutdown.h"
#include "../lle/UserInterface.h"
#include "EEAmbientSoundManager.h"
#include "EECivilizationManager.h"
#include "Class_0052aa81.h"
#include "DbAIUnitTargeting.h"
#include "DbCPBehavior.h"
#include "DbFamily.h"
#include "DbFileNames.h"
#include "DbWeaponToHit.h"
#include "EEAEManager.h"
#include "EEAIContinentManager.h"
#include "EEAnimal.h"
#include "EEArtificialIntelligence.h"
#include "EEButtonObject.h"
#include "EECPASTargetUnit.h"
#include "EECalamityManager.h"
#include "EECheatCodes.h"
#include "EECliffTerrainTable.h"
#include "EEColorTable.h"
#include "EEDataPreLoading.h"
#include "EEDatabase.h"
#include "EEDoppelgangerManager.h"
#include "EEE2DParticle.h"
#include "EEE3DParticle.h"
#include "EEEffect.h"
#include "EEEvent.h"
#include "EEGameVariant.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEGameState.h"
#include "EEGraphics.h"
#include "EEMessage.h"
#include "EEMouse.h"
#include "EEMusicManager.h"
#include "EEMusicObject.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EEROEffects.h"
#include "EEROGroundShadows.h"
#include "EEROTerrain.h"
#include "EEROUnits.h"
#include "EEROWater.h"
#include "EERandomMap.h"
#include "EERandomMapTable.h"
#include "EESoundObject.h"
#include "EEStartingResources.h"
#include "EETechTree.h"
#include "EETerrainColorTable.h"
#include "EETerrainTable.h"
#include "EETerrainTypeTable.h"
#include "EETile.h"
#include "EEUCUpgradeTable.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUnitAction.h"
#include "EEUnitBehavior.h"
#include "EEUnitClass.h"
#include "EEUnitPicker.h"
#include "EEUnitSet.h"
#include "EEUserInterface.h"
#include "EEVideoModes.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "RTSMousePointer.h"
#ifdef PORT
#include "../common/Look.h"
#endif

#ifndef PORT
// The original's file has the pools of these from its start on (EmpireEarth.cpp)
extern template class UList<GELODVertex *>;
extern template class UList<GELODPolygon *>;
extern template class UList<GELODMetaVertex *>;
#endif

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\Empire Earth.cpp", line, #condition)

// what the libraries and the drivers may have left the FPU in
#define RESET_FPU() \
    if (UMGetFloatingPointPrecision() != kDoublePrecision) \
        UMSetFloatingPointPrecision(kDoublePrecision); \
    if (UMGetFloatingPointRoundingMode() != 0) \
        UMSetFloatingPointRoundingMode(0)

static const float kWorldLeft = 0.0f;           // where the world is shown at first, (our names)
static const float kWorldRight = 1600.0f;       // in 1600 by 1200 units
static const float kWorldTop = 35.0f;
static const float kWorldBottom = 1085.0f;
static const float kWaterRipple1 = 3.1415927f;  // (our names)
static const float kWaterRipple2 = 0.025f;
static const float kWaterRipple3 = 0.05f;

extern HANDLE DAT_00919860;                     // EmpireEarth.cpp has it
extern U32 DAT_009139e0;                        // and it, too

static void FUN_00538b98(bool isNormal);
static void FUN_00538bb4(bool isNormal);
static void FUN_00538cac(bool isNormal);
static void FUN_00538d76(bool isNormal);
static void FUN_005390f6(bool isNormal);
static void FUN_00539141();
static void FUN_00539155(bool isNormal);
static void FUN_00539156(bool isNormal);
static void FUN_00539185(bool isNormal);
static bool FUN_005392e9();
static void FUN_00536364();
static void FUN_005371bf();
static void FUN_00537467();
static void FUN_00537f95();
static void FUN_00537fe5();
static void FUN_00538360();
static void FUN_005386dd();

// all but the threads and what is saved with a game
bool FUN_005360ca()
{
    S32 theResult = URegisterShutdown(FUN_00538b98);
    VERIFY(762, theResult == keseOK);
    theResult = PIMInitialize();
    VERIFY(766, theResult == keseOK);
    RESET_FPU();
    theResult = TSInitialize();
    VERIFY(784, theResult == keseOK);
    RESET_FPU();
    theResult = TMInitialize();
    VERIFY(802, theResult == keseOK);
    RESET_FPU();
    bool hasWindow = FUN_005392e9();
    if (hasWindow) {
        FUN_00537467();
        RESET_FPU();
        theResult = ISInitialize(DAT_0091985c, DAT_009197a4, gResource, 100, 250);
        VERIFY(841, theResult == keseOK);
        RESET_FPU();
        FUN_00538360();
        RESET_FPU();
        FUN_00537fe5();
        RESET_FPU();
        FUN_00536364();
        RESET_FPU();
        FUN_005371bf();
        RESET_FPU();
        gUserInterfaceThread = new EEUserInterface;
        VERIFY(929, gUserInterfaceThread != NULL);
    }
    return hasWindow;
}

void FUN_00536308()
{
    FUN_005386dd();
    RESET_FPU();
    FUN_00534b1f();
    RESET_FPU();
}

// the tables of the database, and the directories for the player's files
static void FUN_00536364()
{
    FSFileSpec directory;
    FSFileSpec *theDbFile;
    FSFileSpec *theDbEventsFile;
    FSFileSpec *theDbEffectsFile;
    UString users;
    UWideString name;
    S32 theResult;

    theResult = DAT_0091978c->FindFile(DAT_008d16e8, theDbFile);
    VERIFY(1011, theResult == keseOK);
    VERIFY(1012, theDbFile != NULL);
    theResult = EEStartingResources::Create(*theDbFile);
    VERIFY(1014, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d16f8, theDbFile);
    VERIFY(1019, theResult == keseOK);
    VERIFY(1020, theDbFile != NULL);
    theResult = EEUnitBehavior::Create(*theDbFile);
    VERIFY(1022, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1888, theDbFile);
    VERIFY(1027, theResult == keseOK);
    VERIFY(1028, theDbFile != NULL);
    theResult = EESoundObject::Create(*theDbFile);
    VERIFY(1030, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1898, theDbFile);
    VERIFY(1035, theResult == keseOK);
    VERIFY(1036, theDbFile != NULL);
    theResult = EEGraphicObject::Create(*theDbFile);
    VERIFY(1038, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d17a8, theDbFile);
    VERIFY(1043, theResult == keseOK);
    VERIFY(1044, theDbFile != NULL);
    theResult = EEGraphicEffect::Create(*theDbFile);
    VERIFY(1046, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d18b8, theDbFile);
    VERIFY(1051, theResult == keseOK);
    VERIFY(1052, theDbFile != NULL);
    theResult = EEMusicObject::Create(*theDbFile);
    VERIFY(1054, theResult == keseOK);
    delete theDbFile;
#ifdef PORT                                     // The Art of Conquest's table of families needs it (aoc:005414a3)
    theResult = DAT_0091978c->FindFile(DAT_008d17d8, theDbFile);
    VERIFY(1163, theResult == keseOK);
    VERIFY(1164, theDbFile != NULL);
    theResult = DAT_00917bb0.FUN_004d6c57(*theDbFile);
    VERIFY(1166, theResult == keseOK);
    delete theDbFile;
#endif
    theResult = DAT_0091978c->FindFile(DAT_008d1838, theDbFile);
    VERIFY(1059, theResult == keseOK);
    VERIFY(1060, theDbFile != NULL);
    theResult = FUN_004d5ff9(*theDbFile);
    VERIFY(1062, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1878, theDbFile);
    VERIFY(1067, theResult == keseOK);
    VERIFY(1068, theDbFile != NULL);
    theResult = EEButtonObject::Create(*theDbFile);
    VERIFY(1070, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1868, theDbFile);
    VERIFY(1075, theResult == keseOK);
    VERIFY(1076, theDbFile != NULL);
    theResult = DAT_00917de8.Create(*theDbFile);
    VERIFY(1078, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1848, theDbEventsFile);
    VERIFY(1083, theResult == keseOK);
    VERIFY(1084, theDbEventsFile);
    theResult = DAT_0091978c->FindFile(DAT_008d1858, theDbEffectsFile);
    VERIFY(1086, theResult == keseOK);
    VERIFY(1087, theDbEffectsFile);
    theResult = EEEvent::Create(*theDbEventsFile, *theDbEffectsFile);
    VERIFY(1089, theResult == keseOK);
    delete theDbEventsFile;
    delete theDbEffectsFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1708, theDbFile);
    VERIFY(1095, theResult == keseOK);
    VERIFY(1096, theDbFile != NULL);
    theResult = EEAnimal::Create(*theDbFile);
    VERIFY(1098, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1828, theDbFile);
    VERIFY(1103, theResult == keseOK);
    VERIFY(1104, theDbFile != NULL);
    theResult = EEColorTable::Create(*theDbFile);
    VERIFY(1106, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1818, theDbFile);
    VERIFY(1111, theResult == keseOK);
    VERIFY(1112, theDbFile != NULL);
    theResult = FUN_004cef72(*theDbFile);
    VERIFY(1114, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1808, theDbFile);
    VERIFY(1119, theResult == keseOK);
    VERIFY(1120, theDbFile != NULL);
    theResult = EETerrainTable::Create(*theDbFile);
    VERIFY(1122, theResult == keseOK);
    delete theDbFile;
    theResult = EETerrainColorTable::Create();
    VERIFY(1127, theResult == keseOK);
    theResult = DAT_0091978c->FindFile(DAT_008d17e8, theDbFile);
    VERIFY(1131, theResult == keseOK);
    VERIFY(1132, theDbFile != NULL);
    theResult = EETerrainTypeTable::Create(*theDbFile);
    VERIFY(1134, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d16b8, theDbFile);
    VERIFY(1139, theResult == keseOK);
    VERIFY(1140, theDbFile != NULL);
    theResult = EECliffTerrainTable::Create(*theDbFile);
    VERIFY(1142, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d17b8, theDbFile);
    VERIFY(1147, theResult == keseOK);
    VERIFY(1148, theDbFile != NULL);
    theResult = DAT_00913bd8.FUN_00669292(*theDbFile);
    VERIFY(1150, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d17c8, theDbFile);
    VERIFY(1155, theResult == keseOK);
    VERIFY(1156, theDbFile != NULL);
    theResult = EERandomMapTable::Create(*theDbFile);
    VERIFY(1158, theResult == keseOK);
    delete theDbFile;
#ifndef PORT
    theResult = DAT_0091978c->FindFile(DAT_008d17d8, theDbFile);
    VERIFY(1163, theResult == keseOK);
    VERIFY(1164, theDbFile != NULL);
    theResult = DAT_00917bb0.FUN_004d6c57(*theDbFile);
    VERIFY(1166, theResult == keseOK);
    delete theDbFile;
#endif
    theResult = DAT_0091978c->FindFile(DAT_008d1788, theDbFile);
    VERIFY(1171, theResult == keseOK);
    VERIFY(1172, theDbFile != NULL);
    theResult = FUN_004d6b8b(*theDbFile);
    VERIFY(1174, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1778, theDbFile);
    VERIFY(1179, theResult == keseOK);
    VERIFY(1180, theDbFile != NULL);
    theResult = EECalamityManager::Instance()->FUN_004a8b09(*theDbFile);
    VERIFY(1182, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1768, theDbFile);
    VERIFY(1187, theResult == keseOK);
    VERIFY(1188, theDbFile != NULL);
    theResult = DAT_00917570.FUN_0052c0a3(*theDbFile);
    VERIFY(1190, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1758, theDbFile);
    VERIFY(1195, theResult == keseOK);
    VERIFY(1196, theDbFile != NULL);
    theResult = DAT_00917548.FUN_0066396a(*theDbFile);
    VERIFY(1198, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1738, theDbFile);
    VERIFY(1203, theResult == keseOK);
    VERIFY(1204, theDbFile != NULL);
    theResult = EEUCUpgradeTable::Create(*theDbFile);
    VERIFY(1206, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d1728, theDbFile);
    VERIFY(1211, theResult == keseOK);
    VERIFY(1212, theDbFile != NULL);
    theResult = FUN_004d070e(*theDbFile);
    VERIFY(1214, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d16d8, theDbFile);
    VERIFY(1219, theResult == keseOK);
    VERIFY(1220, theDbFile != NULL);
    theResult = EEGameVariant::Create(*theDbFile);
    VERIFY(1222, theResult == keseOK);
    delete theDbFile;
    theResult = DAT_0091978c->FindFile(DAT_008d16c8, theDbFile);
    VERIFY(1227, theResult == keseOK);
    VERIFY(1228, theDbFile != NULL);
    theResult = DAT_00913bd8.FUN_0066932b(*theDbFile);
    VERIFY(1230, theResult == keseOK);
    delete theDbFile;
    theResult = UIInitialize();
    VERIFY(1235, theResult == keseOK);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Campaigns\\");
    if (!directory.IsDirectory())
        directory.CreateDirectory();
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Saved Games\\");
    if (!directory.IsDirectory())
        directory.CreateDirectory();
    directory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
    if (!directory.IsDirectory())
        directory.CreateDirectory();
    directory.SetDirectory(gStartupDirectory + "Users\\");
    if (!directory.IsDirectory())
        directory.CreateDirectory();
    users = gStartupDirectory + "Users\\default\\";
    directory.SetDirectory(users);
    if (!directory.IsDirectory())
        directory.CreateDirectory();
    theResult = gResource->GetString(29783, name);
    VERIFY(1281, theResult == keseOK);
    users = users + name + "\\";
    directory.SetDirectory(users);
    if (!directory.IsDirectory())
        directory.CreateDirectory();
    theResult = DAT_0091978c->FindFile(DAT_008d1718, theDbFile);
    VERIFY(1292, theResult == keseOK);
    VERIFY(1293, theDbFile != NULL);
    DAT_009174e0.FUN_0051a74e(*theDbFile);
    delete theDbFile;
    if (EESoundObject::FUN_00405a58(962) != NULL)
        EESoundObject::FUN_00405a58(962)->FUN_004d49a6();
    EEGraphicEffect::FUN_004d1559();
    theResult = FUN_004f43a5();
    VERIFY(1306, theResult == keseOK);
    EEEffect::FUN_004f8dbc();
    FUN_00537f95();
    theResult = URegisterShutdown(FUN_00538bb4);
    VERIFY(1316, theResult == keseOK);
}

// the interface, and what else a game needs beside its world
static void FUN_005371bf()
{
    FSFileSpec directory;
    S32 theResult;

    directory.SetDirectory(gStartupDirectory);
    EERandomMap::Initialize(directory);
    EEWorld::DAT_00918300.mUnknown51c.FUN_00524ed6();
    EEWorld::DAT_00918300.mOptions.FUN_00524ed6();
    EEPhysicsModel::FUN_00547f3d();
    FUN_005f88cf();
    gMouse = new EEMouse;
    VERIFY(1351, gMouse != NULL);
    theResult = gMouse->FUN_00510abc(DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID()));
    VERIFY(1355, theResult == keseOK);
    gMouse->SetBounds(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
    gMouse->SetPosition(GE2DPoint(512.0f, 384.0f));
    gMouse->mUnknown88 = DAT_00918ea8.mValues.mMouseSensitivity;
    gMouse->mPointer = 0;
    EEUnitClass::FUN_0062188d();
    EETechTree::FUN_005bb475();
    gUIManager = new EEUIManager(DAT_00919794, DAT_00918ea8.GetBackBufferCount() + 1, DAT_00918ea8.GetScreenID(), "db\\");
    VERIFY(1379, gUIManager != NULL);
    UIManager::SetMouseLeftHanded(DAT_00918ea8.mValues.mRightHandMouseOrientation == false);
    UIControl::SetBorderColors(GEColor(89 / 256.0f, 101 / 256.0f, 100 / 256.0f), GEColor(177 / 256.0f, 195 / 256.0f, 194 / 256.0f));
    gArtificialIntelligence = new EEArtificialIntelligence;
    VERIFY(1389, gArtificialIntelligence != NULL);
    gCheatCodes = new EECheatCodes;
    VERIFY(1393, gCheatCodes != NULL);
    FUN_00534d27();
    theResult = URegisterShutdown(FUN_00538cac);
    VERIFY(1400, theResult == keseOK);
}

// the graphics: the films' mode at first, what draws the parts of a frame, the fonts
static void FUN_00537467()
{
    UWideString text;
    UString name;
    GERectangle world;
    S32 theResult;

    gTextureManager = new GETextureManager(DAT_0091978c);
    VERIFY(1421, gTextureManager != NULL);
    gModelManager = new GEModelManager(DAT_0091978c);
    VERIFY(1425, gModelManager != NULL);
    FUN_0053590d(640, 480, DAT_00918ea8.mValues.mGameBitDepth, true);
    DAT_009197a4->Resize(640, 480);
    theResult = DAT_00919794->ActivateScreen(DAT_00918ea8.GetScreenID(), gTextureManager, DAT_009197a4, DAT_00918ea8.GetBackBufferCount(), false,
                                             kPixelFormatShallowestZ);
    VERIFY(1435, theResult == keseOK);
    world.SetLeft(kWorldLeft);
    world.SetRight(kWorldRight);
    world.SetTop(kWorldTop);
    world.SetBottom(kWorldBottom);
    FUN_005351e8(world);
    DAT_00919794->SetFog(0, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetFogColor(GEColor(0.0f, 0.0f, 0.0f), DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetFogType(0, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetAmbientColor(GEColor(1.0f, 1.0f, 1.0f), DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetAmbientIntensity(0.0f, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetColorKeying(1, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetCulling(kCullClockwise);
    DAT_00919794->SetLighting(1, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetProjectionMode(kProjectionPerspective, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetShading(kShadingGouraud, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetSpecular(0, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetZBuffer(0, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetZCompare(kCompareLessEqual, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetDithering(1, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetAntiAliasing(DAT_00918ea8.mValues.mUnknown5bc ? 1 : 0, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetAlphaTesting(1, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetAlphaTestingCompareState(kCompareGreater, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetAlphaTestingRefValue(0.0f, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetWaitForVSync(DAT_00918ea8.mValues.mWaitForVSync, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->SetWaterRippleEffect(kWaterRipple1, kWaterRipple2, kWaterRipple3);
    DAT_00943314 = new EEROTerrain;
    DAT_00943310 = new EEROGroundShadows;
    DAT_0094330c = new EEROUnits;
    DAT_00943308 = new EEROWater;
    DAT_00943318 = new EEROEffects;
    gResource->GetString(1, text);
    name = (const char *)text;
    gFontArial8 = UIFontTable::FindOrCreateFont(name, 0, 2, 8);
    VERIFY(1488, gFontArial8);
    gFontArial9 = UIFontTable::FindOrCreateFont(name, 0, 2, 9);
    VERIFY(1491, gFontArial9);
    gFontArial10 = UIFontTable::FindOrCreateFont(name, 0, 2, 10);
    VERIFY(1494, gFontArial10);
    gFontArial12 = UIFontTable::FindOrCreateFont(name, 0, 2, 12);
    VERIFY(1497, gFontArial12);
    gFontArial14 = UIFontTable::FindOrCreateFont(name, 0, 2, 14);
    VERIFY(1500, gFontArial14);
    gFontArial16 = UIFontTable::FindOrCreateFont(name, 0, 2, 16);
    VERIFY(1503, gFontArial16);
    gFontArial18 = UIFontTable::FindOrCreateFont(name, 0, 2, 18);
    VERIFY(1506, gFontArial18);
    gFontArial20 = UIFontTable::FindOrCreateFont(name, 0, 2, 20);
    VERIFY(1509, gFontArial20);
    gFontArial24 = UIFontTable::FindOrCreateFont(name, 0, 2, 24);
    VERIFY(1512, gFontArial24);
    gFontArial36 = UIFontTable::FindOrCreateFont(name, 0, 2, 36);
    VERIFY(1515, gFontArial36);
    gFontArial48 = UIFontTable::FindOrCreateFont(name, 0, 2, 48);
    VERIFY(1518, gFontArial48);
    gFontArial72 = UIFontTable::FindOrCreateFont(name, 0, 2, 72);
    VERIFY(1521, gFontArial72);
    DAT_009197dc = UIFontTable::FindOrCreateFont(name, 1, 2, 8);
    VERIFY(1524, gFontArial8);
    DAT_009197e0 = UIFontTable::FindOrCreateFont(name, 1, 2, 9);
    VERIFY(1527, gFontArial9);
    DAT_009197e4 = UIFontTable::FindOrCreateFont(name, 1, 2, 10);
    VERIFY(1530, gFontArial10);
    DAT_009197e8 = UIFontTable::FindOrCreateFont(name, 1, 2, 12);
    VERIFY(1533, gFontArial12);
    DAT_009197ec = UIFontTable::FindOrCreateFont(name, 1, 2, 14);
    VERIFY(1536, gFontArial14);
    DAT_009197f0 = UIFontTable::FindOrCreateFont(name, 1, 2, 16);
    VERIFY(1539, gFontArial16);
    gResource->GetString(2, text);
    name = (const char *)text;
    gFontTimesNewRoman9 = UIFontTable::FindOrCreateFont(name, 0, 2, 9);
    VERIFY(1546, gFontTimesNewRoman9);
    gFontTimesNewRoman10 = UIFontTable::FindOrCreateFont(name, 0, 2, 10);
    VERIFY(1549, gFontTimesNewRoman10);
    gFontTimesNewRoman12 = UIFontTable::FindOrCreateFont(name, 0, 2, 12);
    VERIFY(1552, gFontTimesNewRoman12);
    gFontTimesNewRoman14 = UIFontTable::FindOrCreateFont(name, 0, 2, 14);
    VERIFY(1555, gFontTimesNewRoman14);
    gResource->GetString(3, text);
    name = (const char *)text;
    gFontCourier8 = UIFontTable::FindOrCreateFont(name, 0, 2, 8);
    VERIFY(1562, gFontCourier8);
    gFontCourier10 = UIFontTable::FindOrCreateFont(name, 0, 2, 10);
    VERIFY(1565, gFontCourier10);
    gFontCourier12 = UIFontTable::FindOrCreateFont(name, 0, 2, 12);
    VERIFY(1568, gFontCourier12);
    gFontCourier14 = UIFontTable::FindOrCreateFont(name, 0, 2, 14);
    VERIFY(1571, gFontCourier14);
    gResource->GetString(4, text);
    name = (const char *)text;
    gFontTahoma8 = UIFontTable::FindOrCreateFont(name, 0, 2, 8);
    VERIFY(1578, gFontTahoma8);
    gFontTahoma9 = UIFontTable::FindOrCreateFont(name, 0, 2, 9);
    VERIFY(1581, gFontTahoma9);
    gFontTahoma10 = UIFontTable::FindOrCreateFont(name, 0, 2, 10);
    VERIFY(1584, gFontTahoma10);
    gFontTahoma12 = UIFontTable::FindOrCreateFont(name, 0, 2, 12);
    VERIFY(1587, gFontTahoma12);
    gFontTahoma14 = UIFontTable::FindOrCreateFont(name, 0, 2, 14);
    VERIFY(1590, gFontTahoma14);
    gFontTahoma16 = UIFontTable::FindOrCreateFont(name, 0, 2, 16);
    VERIFY(1593, gFontTahoma16);
    gFontTahoma18 = UIFontTable::FindOrCreateFont(name, 0, 2, 18);
    VERIFY(1596, gFontTahoma18);
    gFontTahoma20 = UIFontTable::FindOrCreateFont(name, 0, 2, 20);
    VERIFY(1599, gFontTahoma20);
    gFontTahoma24 = UIFontTable::FindOrCreateFont(name, 0, 2, 24);
    VERIFY(1602, gFontTahoma24);
    gFontTahoma36 = UIFontTable::FindOrCreateFont(name, 0, 2, 36);
    VERIFY(1605, gFontTahoma36);
    gFontTahoma48 = UIFontTable::FindOrCreateFont(name, 0, 2, 48);
    VERIFY(1608, gFontTahoma48);
    gFontTahoma72 = UIFontTable::FindOrCreateFont(name, 0, 2, 72);
    VERIFY(1611, gFontTahoma72);
#ifdef PORT
    FollowTextSize();
#endif
    theResult = URegisterShutdown(FUN_00538d76);
    VERIFY(1615, theResult == keseOK);
}

#ifdef PORT
// The fonts above in the size that the picture wants. Who has the last ones keeps them
void FollowTextSize()
{
    static const struct {
        GEFont **mFont;
        U32 mSize;
    } kFonts[] = {
        { &gFontArial8, 8 }, { &gFontArial9, 9 }, { &gFontArial10, 10 }, { &gFontArial12, 12 }, { &gFontArial14, 14 },
        { &gFontArial16, 16 }, { &gFontArial18, 18 }, { &gFontArial20, 20 }, { &gFontArial24, 24 },
        { &gFontArial36, 36 }, { &gFontArial48, 48 }, { &gFontArial72, 72 }, { &DAT_009197dc, 8 },
        { &DAT_009197e0, 9 }, { &DAT_009197e4, 10 }, { &DAT_009197e8, 12 }, { &DAT_009197ec, 14 },
        { &DAT_009197f0, 16 }, { &gFontTimesNewRoman9, 9 }, { &gFontTimesNewRoman10, 10 },
        { &gFontTimesNewRoman12, 12 }, { &gFontTimesNewRoman14, 14 }, { &gFontCourier8, 8 }, { &gFontCourier10, 10 },
        { &gFontCourier12, 12 }, { &gFontCourier14, 14 }, { &gFontTahoma8, 8 }, { &gFontTahoma9, 9 },
        { &gFontTahoma10, 10 }, { &gFontTahoma12, 12 }, { &gFontTahoma14, 14 }, { &gFontTahoma16, 16 },
        { &gFontTahoma18, 18 }, { &gFontTahoma20, 20 }, { &gFontTahoma24, 24 }, { &gFontTahoma36, 36 },
        { &gFontTahoma48, 48 }, { &gFontTahoma72, 72 },
    };

    for (const auto &each : kFonts) {
        GEFont *font = *each.mFont;
        if (font != NULL)
            *each.mFont = UIFontTable::FindOrCreateFont(font->GetFontName(), font->GetFontStyle(), font->GetFontQuality(),
                                                        LookGetTextSize(each.mSize));
    }
}
#endif

// the pools
static void FUN_00537f95()
{
    EETile::FUN_005170af(500, 100);
    SESoundManager::InitializeSoundsPool(500, 100, 10);
    DAT_00913b60.FUN_0040ebdc(500, 100);
    DAT_00913b60.FUN_0040ebf1(100, 100);
    EEE2DParticle::FUN_004dda35(256, 20);
    EEE3DParticle::FUN_004eb0e0(256, 20);
}

// The network, and what has to be the same for all who play together: a checksum
// of the game's files and the archives' times. Its last 13 bits end the version.
static void FUN_00537fe5()
{
    FSFileSpec directory;
    FSFileSpec plugIns;
    UString unused;
    UWideString version(DAT_00913260);
    UWideString timestamp;
    UWideString number;
    S32 time = 0;
    U32 sum;
    S32 theResult;

    plugIns.SetDirectory(gStartupDirectory);
    theResult = NEInitialize(plugIns);
    VERIFY(1667, theResult == keseOK);
    NEMessage::RegisterKnownMessages();
    EEMessage::FUN_004b18a8();
    theResult = URegisterShutdown(FUN_00539155);
    VERIFY(1675, theResult == keseOK);
    directory.SetVolume(gStartupVolume);
    TMGetTime();
    directory.SetDirectory(gStartupDirectory);
    sum = FUN_00534814(directory, "Low-Level Engine.dll", false);
    sum += FUN_00534814(directory, "sxlrt233.dll", false);
    directory.SetDirectory(gStartupDirectory);
    sum += FUN_00534814(directory, "TCP Protocol.dll", false);
    directory.SetDirectory(gStartupDirectory + "Data\\Db\\");
    sum += FUN_00534814(directory, "*.dat", false);
    directory.SetDirectory(gStartupDirectory + "Data\\Unit AI Scripts\\");
    sum += FUN_00534814(directory, "*.tai", false);
    directory.SetDirectory(gStartupDirectory + "Data\\Models\\");
    sum += FUN_00534814(directory, "*.cem", false);
    for (U32 i = 0; i < DAT_0091978c->GetArchiveCount(); i++) {
        if (DAT_0091978c->GetArchive(i).GetTag(UWideString("Timestamp"), timestamp) == keseOK) {
            sscanf(timestamp, "%d", &time);
            sum += time;
        }
    }
    TMGetTime();
    DAT_00919868 = sum;
    DAT_00913260 = version.GetIndexedSubstring(version.Find("v"), version.GetLength() - 1);
    sprintf(number, ".%04d", DAT_00919868 & 0x1fff);
    DAT_00913260 += number;
#ifdef PORT
    DAT_00913260 += GetSimulationMark().c_str();
#endif
}

// the sound and the music
static void FUN_00538360()
{
    FSFileSpec plugIns;
    FSFileSpec directory;
    FSFileSpec file;
    UWideString folder(260);
    S32 theResult;

    plugIns.SetDirectory(gStartupDirectory);
    theResult = SEInitialize(plugIns, DAT_009197a4, false);
    VERIFY(1983, theResult == keseOK);
    theResult = SEMixer::GetMixer(0, (SEMixer *&)DAT_00919844);
    VERIFY(1987, theResult == keseOK);
    theResult = SEMixer::UseMixer((SEMixer *)DAT_00919844);
    VERIFY(1989, theResult == keseOK);
    theResult = DAT_00919844->SetChannelGroupCount(8);
    VERIFY(1992, theResult == keseOK);
    if (DAT_00918ea8.mValues.mMusicEnabled) {
        theResult = DAT_00919844->SetConductorState(kSEConductorOn);
        VERIFY(1997, theResult == keseOK || theResult == keseAlready);
    } else {
        theResult = DAT_00919844->SetConductorState(kSEConductorOff);
        VERIFY(2002, theResult == keseOK);
    }
    if (DAT_00918ea8.mValues.mReverbEnabled)
        DAT_00919844->SetReverb(1);
    else
        DAT_00919844->SetReverb(0);
    DAT_00919844->SetVolume(DAT_00918ea8.mValues.mMusicVolume);
    DAT_00919844->SetIntensity(0, false);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "Data\\Music\\");
    if (directory.GetFirstFile(file) != keseOK) {
        directory.SetVolume(DAT_00918ea8.mValues.mInstalledFromVolume);
        directory.SetDirectory(DAT_00918ea8.mValues.mInstalledFromDirectory + "Data\\Music\\");
        directory.GetFirstFile(file);
    }
    sprintf(folder, "%s%s", (const char *)file.GetVolume(), (const char *)file.GetDirectory());
    theResult = DAT_00919844->SetMusicFolder(folder);
    VERIFY(2028, theResult == keseOK);
    gSoundManager = new SESoundManager(DAT_0091978c, (SEMixer *)DAT_00919844, 50, 0);
    VERIFY(2032, gSoundManager);
    U32 channels = URound(gSoundManager->GetMaxChannels() * DAT_00918ea8.GetMaxNumberOfSounds());
    gSoundManager->SetMaxChannels(channels < 8 ? 8 : channels);
    gSoundManager->SetMasterVolume(DAT_00918ea8.mValues.mSoundVolume);
    gSoundManager->SetCategoryPriority(49, 0);
    gSoundManager->SetCategoryPercentage(49, 1.0f);
    SECD::SetNotificationRecipient(DAT_009197a4);
    gSoundManager->SetLatency(200);
    theResult = URegisterShutdown(FUN_00539156);
    VERIFY(2060, theResult == keseOK);
}

// The threads. Each constructor waits until its thread has begun
static void FUN_005386dd()
{
    gMusicManager = new EEMusicManager(DAT_00919844, 0);
    VERIFY(2078, gMusicManager != NULL);
    gMousePointerThread = new RTSMousePointer(gMouse, DAT_009197a4, 0);
    VERIFY(2082, gMousePointerThread != NULL);
    gGraphicsThread = new EEGraphics(DAT_00919794, DAT_00918ea8.GetScreenID(), gMouse, gUIManager, 0);
    VERIFY(2090, gGraphicsThread != NULL);
    gDataPreLoadingThread = new EEDataPreLoading(0);
    VERIFY(2094, gDataPreLoadingThread != NULL);
    gPhysicsThread = new EEPhysics(gGraphicsThread, sTimer);
    VERIFY(2098, gPhysicsThread != NULL);
    S32 theResult = URegisterShutdown(FUN_00539185);
    VERIFY(2102, theResult == keseOK);
}

bool FUN_0053883f()
{
    DAT_00919860 = CreateMutex(NULL, FALSE, "StainlessSteelStudiosPresentsEmpireEarth");
    if (DAT_00919860 != NULL && GetLastError() == ERROR_SUCCESS)
        return true;
    return false;
}

// Escape, space or the first mouse button end a film
void FUN_00538867()
{
    std::vector<UString> movies;
    GERectangle screen(0.0f, 0.0f, 640.0f, 480.0f);
    FSFileSpec *file;
    U32 message;
#ifdef PORT
    bool isClosed = false;
#endif
    void *first;
    void *second;
    ISEntity *button;

    S32 priority = TSScheduler::GetCurrentThread()->GetPriority();
    TSScheduler::GetCurrentThread()->SetPriority(0);
    SetFocus(DAT_009197a4->GetOSRepresentation());
    DAT_00919794->SetWaitForVSync(true, DAT_00918ea8.mValues.mScreenID);
    gISMouse->Resume();
    gISKeyboard->Resume();
    movies.push_back("Movies\\Sierra.bik");
    movies.push_back("Movies\\SSSI.bik");
    movies.push_back("Movies\\Empire Earth.bik");
    for (std::vector<UString>::iterator at = movies.begin(); at != movies.end(); ++at) {
        if (DAT_0091978c->FindFile(*at, file) == keseOK) {
            GEMovie *movie = DAT_00919794->CreateMovie(*file, DAT_00918ea8.GetScreenID(), screen, false);
            if (movie != NULL) {
                S32 result;
                do {
#ifdef PORT
                    message = 0;
#endif
                    gUserInterfaceThread->mThread->Receive(message, first, second);
                    result = movie->RenderFrame();
                    if (result == keseOK)
                        result = DAT_00919794->ShowScene(DAT_00918ea8.GetScreenID());
                    if (result != keseOK && result != 7)
                        DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->RestoreAllSurfaces();
                    gISMouse->Refresh();
                    gISKeyboard->Refresh();
                    gISKeyboard->GetEntity(DIK_ESCAPE, button);
                    if (button->JustPressed())
                        result = 7;
                    gISKeyboard->GetEntity(DIK_SPACE, button);
                    if (button->JustPressed())
                        result = 7;
                    gISMouse->GetEntity(3, button);
                    if (button->JustPressed())
                        result = 7;
#ifdef PORT
                    if (message == WM_QUIT) {       // the original goes on with the films
                        result = 7;
                        isClosed = true;
                    }
#endif
                    Sleep(1);
                } while (result != 7);
                DAT_00919794->Clear(GEColor(0.0f, 0.0f, 0.0f), screen, DAT_00918ea8.mValues.mScreenID);
                DAT_00919794->ShowScene(DAT_00918ea8.mValues.mScreenID);
                movie->Stop();
                movie->Dereference();
            }
            delete file;
        }
#ifdef PORT
        if (isClosed) {
            PostQuitMessage(0);                     // for the interface, which ends the game
            break;
        }
#endif
    }
    DAT_00919794->Clear(GEColor(0.0f, 0.0f, 0.0f), screen, DAT_00918ea8.mValues.mScreenID);
    DAT_00919794->ShowScene(DAT_00918ea8.mValues.mScreenID);
    SPEND(5, DAT_00918ea8.GetScreenID());
    FUN_0053529d(1024, 768, false);
    gISMouse->Suspend();
    gISKeyboard->Suspend();
    DAT_00919794->SetWaitForVSync(DAT_00918ea8.mValues.mWaitForVSync, DAT_00918ea8.mValues.mScreenID);
    TSScheduler::GetCurrentThread()->SetPriority(priority);
}

static void FUN_00538b98(bool)
{
    CloseHandle(DAT_00919860);
    ESEndRecording();
    DAT_00918ea8.FUN_0052aa81();
}

static void FUN_00538bb4(bool isNormal)
{
    DAT_00917d00.FUN_004a368e();
    FUN_00539141();
    EEComplexUnit::FUN_005eb15f();
    EEUnitAction::FUN_0061a020();
    EEUnitClass::FUN_0061f68f();
    FUN_004f43a5();
    if (EESoundObject::FUN_00405a58(962) != NULL)
        EESoundObject::FUN_00405a58(962)->FUN_004d4aee();
    EEEvent::FUN_005b9fe0();
    EEAnimal::DeleteAll();
    DAT_009174e0.FUN_0051af34();
    FUN_004d6699();
    EECalamityManager::Instance()->FUN_004a9195(isNormal);
    DAT_009182e8.FUN_004d08f0();
    EEButtonObject::DeleteAll();
    EEGraphicEffect::DeleteAll();
    EEGraphicObject::DeleteAll();
    EEMusicObject::DeleteAll();
    EESoundObject::DeleteAll();
    EEColorTable::DeleteAll();
    FUN_004cf0a9();
    EETerrainTable::DeleteAll();
    EETerrainColorTable::DeleteAll();
    EETerrainTypeTable::DeleteAll();
    EECliffTerrainTable::DeleteAll();
    EERandomMapTable::DeleteAll();
    EEUCUpgradeTable::DeleteAll();
    EEUnitBehavior::DeleteAll();
    EEStartingResources::DeleteAll();
    EEGameVariant::DeleteAll();
    DAT_00917bb0.FUN_004d6d09();
    DAT_00917de8.FUN_005bb8ad();
    USingleton<EECalamityManager>::Destroy();
    delete gResource;
    FUN_005390f6(true);
}

static void FUN_00538cac(bool)
{
    delete sTimer;
    sTimer = NULL;
    EEAIContinentManager::FUN_00422af4();
    delete gCheatCodes;
    gCheatCodes = NULL;
    delete gArtificialIntelligence;
    gArtificialIntelligence = NULL;
    delete gUIManager;
    gUIManager = NULL;
    gMouse->FUN_00510e04();
    delete gMouse;
    gMouse = NULL;
    EEWorld::DAT_00918300.FUN_0053b7ab();
    if (DAT_009428a8 != NULL) {
        delete DAT_009428a8;
        DAT_009428a8 = NULL;
    }
    DAT_00917548.FUN_00663d5a();
    DAT_00917588.FUN_00525793();
    EEPhysicsModel::FUN_005488af();
    EERandomMap::FUN_0066f8c3();
}

static void FUN_00538d76(bool)
{
    gModelManager->RemoveAllModels();
    gTextureManager->RemoveAllTextures();
    DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->SetMode(DAT_009139e0);
    DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->Release(DAT_009197a4);
    gFontTimesNewRoman9->Dereference();
    gFontTimesNewRoman10->Dereference();
    gFontTimesNewRoman12->Dereference();
    gFontTimesNewRoman14->Dereference();
    gFontArial8->Dereference();
    gFontArial9->Dereference();
    gFontArial10->Dereference();
    gFontArial12->Dereference();
    gFontArial14->Dereference();
    gFontArial16->Dereference();
    gFontArial18->Dereference();
    gFontArial20->Dereference();
    gFontArial24->Dereference();
    gFontArial36->Dereference();
    gFontArial48->Dereference();
    gFontArial72->Dereference();
    DAT_009197dc->Dereference();
    DAT_009197e0->Dereference();
    DAT_009197e4->Dereference();
    DAT_009197e8->Dereference();
    DAT_009197ec->Dereference();
    DAT_009197f0->Dereference();
    gFontCourier8->Dereference();
    gFontCourier10->Dereference();
    gFontCourier12->Dereference();
    gFontCourier14->Dereference();
    gFontTahoma8->Dereference();
    gFontTahoma9->Dereference();
    gFontTahoma10->Dereference();
    gFontTahoma12->Dereference();
    gFontTahoma14->Dereference();
    gFontTahoma16->Dereference();
    gFontTahoma18->Dereference();
    gFontTahoma20->Dereference();
    gFontTahoma24->Dereference();
    gFontTahoma36->Dereference();
    gFontTahoma48->Dereference();
    gFontTahoma72->Dereference();
    DAT_00919880.clear();
    delete DAT_009197a4;
    DAT_009197a4 = NULL;
    UnregisterClass("SSSI Empire Earth", DAT_0091985c);
    EEEffect::FUN_004f8b26();
    DAT_00919794->Deactivate();
    delete DAT_00943308;
    DAT_00943308 = NULL;
    delete DAT_00943310;
    DAT_00943310 = NULL;
    delete DAT_00943304;
    DAT_00943304 = NULL;
    delete DAT_00943314;
    DAT_00943314 = NULL;
    delete DAT_0094330c;
    DAT_0094330c = NULL;
    delete DAT_00943318;
    DAT_00943318 = NULL;
    delete gTextureManager;
    gTextureManager = NULL;
    delete gModelManager;
    gModelManager = NULL;
}

static void FUN_005390f6(bool)
{
    EEE3DParticle::FUN_004eb2fe();
    EEE2DParticle::FUN_004ddd2a();
    EEComplexUnit::FUN_005eb0d3();
    UList<EEMiniMap::MMPlayerUnit>::sPool.DumpStats(false);
    UList<EEMiniMap::MMMapUnit>::sPool.DumpStats(false);
    UList<GELODPolygon *>::sPool.DumpStats(false);
    UList<GELODVertex *>::sPool.DumpStats(false);
    UList<EEComplexUnit *>::sPool.DumpStats(false);
}

static void FUN_00539141()
{
    EECPASTargetUnit::FUN_0045b4e3();
    EETile::FUN_00516bdf();
    DAT_00913b60.FUN_0040dfcc();
}

static void FUN_00539155(bool)
{
}

static void FUN_00539156(bool)
{
    delete gSoundManager;
    gSoundManager = NULL;
    SESoundManager::DumpMemoryPoolInfo();
    SESoundManager::CleanupMemoryPoolAndDestroyCriticalSections();
}

// The threads: those that work are stopped first, then each is told to quit and
// waited for
static void FUN_00539185(bool)
{
    gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
    while (gPhysicsThread->mIsRunning)
        Sleep(1);
#ifdef PORT                                     // as in FUN_00535fcc
    EEWorld::DAT_00918300.mLock->WriteLock();
    NESynchronousCommunications *communications = DAT_0091984c;
    DAT_0091984c = NULL;
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    delete communications;
#else
    delete DAT_0091984c;
    DAT_0091984c = NULL;
#endif
    EEWonNet *wonNet = DAT_00919850;
    DAT_00919850 = NULL;
    delete wonNet;
    gMousePointerThread->mThread->Post(kMousePointerHide, NULL, NULL, true);
    while (gMousePointerThread->mIsShown)
        Sleep(1);
    gGraphicsThread->FUN_005103fe();
    while (!gGraphicsThread->IsPaused())
        Sleep(1);
    gPhysicsThread->FUN_0053a115();
    delete gPhysicsThread;
    gPhysicsThread = NULL;
    gDataPreLoadingThread->FUN_0053a139();
    delete gDataPreLoadingThread;
    gDataPreLoadingThread = NULL;
    gGraphicsThread->FUN_005103da();
    delete gGraphicsThread;
    gGraphicsThread = NULL;
    gMousePointerThread->FUN_0053a0f1();
    delete gMousePointerThread;
    gMousePointerThread = NULL;
    delete gMusicManager;
    gMusicManager = NULL;
    delete gUserInterfaceThread;
    gUserInterfaceThread = NULL;
    EEUnitPicker::DAT_009125d8.FUN_0050f663();
}

void RTSPhysics::FUN_0053a115()
{
    mThread->Post(kPhysicsQuit, NULL, NULL, true);
    mThreadDone->Wait(INFINITE);
}

void EEDataPreLoading::FUN_0053a139()
{
    mThread->Post(kPreLoadQuit, NULL, NULL, true);
    mThreadDone->Wait(INFINITE);
}

// the renderer, the screen and the window
static bool FUN_005392e9()
{
    GE2DPoint position;
    FSFileSpec directory;
    GERectangle desktop;
    WNDCLASSEX windowClass;
    S32 theResult;

    directory.SetDirectory(gStartupDirectory);
    theResult = GEInitialize(directory, DAT_0091985c);
    VERIFY(3393, theResult == keseOK);
    FUN_0053bd15();
    SPEND(10, DAT_00918ea8.GetScreenID());
    U32 i;
    UString &name = DAT_00918ea8.mValues.mRasterizerName;
    for (i = 0; i < GERasterizer::GetRasterizerCount(); i++) {
        DAT_00919794 = GERasterizer::GetRasterizer(i);
        if (DAT_00919794->GetName() == name)
            break;
    }
    if (i < GERasterizer::GetRasterizerCount()) {
        DAT_00919794 = GERasterizer::GetRasterizer(i);
    } else {
        DAT_00919794 = GERasterizer::GetRasterizer(0);
        name = DAT_00919794->GetName();
    }
    SPEND(10, DAT_00918ea8.GetScreenID());
    theResult = DAT_00919794->Activate();
    VERIFY(3426, theResult == keseOK);
    if (DAT_00918ea8.GetScreenID() >= DAT_00919794->GetScreenCount())
        DAT_00918ea8.mValues.mScreenID = 0;
    DAT_00919794->SetScreenID(DAT_00918ea8.mValues.mScreenID);
    if (DAT_00918ea8.GetGameBitDepth() != 32 && DAT_00918ea8.GetGameBitDepth() != 16)
        DAT_00918ea8.mValues.mGameBitDepth = 16;
    else if (DAT_00918ea8.GetGameBitDepth() == 32 && !DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->Get32BitDeviceSupport())
        DAT_00918ea8.mValues.mGameBitDepth = 16;
    if (DAT_00918ea8.GetTextureBitDepth() != 32 && DAT_00918ea8.GetTextureBitDepth() != 16)
        DAT_00918ea8.mValues.mTextureBitDepth = 16;
    else if (DAT_00918ea8.GetTextureBitDepth() == 32 && !DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->Get32BitTextureSupport())
        DAT_00918ea8.mValues.mTextureBitDepth = 16;
    SPEND(10, DAT_00918ea8.GetScreenID());
    U32 mode = 0;
    GEScreen *screen = DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID());
    for (; mode < screen->GetModeCount(); mode++) {
        if (screen->GetMode(mode).mWidth == DAT_00918ea8.GetGameWindowWidth() && screen->GetMode(mode).mHeight == DAT_00918ea8.GetGameWindowHeight() &&
            screen->GetMode(mode).mPixelDepth == DAT_00918ea8.GetGameBitDepth())
            break;
    }
    if (mode >= screen->GetModeCount()) {
        DAT_00918ea8.mValues.mGameWindowWidth = 800;
        DAT_00918ea8.mValues.mGameWindowHeight = 600;
        DAT_00918ea8.mValues.mGameBitDepth = 16;
    }
    DAT_00918ea8.FUN_0052aa81();
    EEEffect::FUN_004f83a7();
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = FUN_006622dd;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = DAT_0091985c;
    windowClass.hIcon = LoadIcon(DAT_0091985c, MAKEINTRESOURCE(102));
    windowClass.hCursor = LoadCursor(DAT_0091985c, MAKEINTRESOURCE(104));
    windowClass.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = "SSSI Empire Earth";
    windowClass.hIconSm = NULL;
    RegisterClassEx(&windowClass);
    desktop.Copy(DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->GetDesktopRectangle());
    position.SetXY(desktop.GetLeft(), desktop.GetTop());
    if (DAT_00918ea8.GetIsFullScreen())
        theResult = DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->CreateAWindow(
            position, (U32)desktop.GetWidth(), (U32)desktop.GetHeight(), UString("SSSI Empire Earth"),
            UString("Empire Earth"), DAT_009197a4, kWindowPlain, NULL);
    else
        theResult = DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->CreateAWindow(
            position, 640, 480, UString("SSSI Empire Earth"), UString("Empire Earth"), DAT_009197a4, kWindowFramed, NULL);
    VERIFY(3547, theResult == keseOK);
    theResult = DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->Capture(DAT_009197a4, DAT_00918ea8.GetIsFullScreen());
    VERIFY(3551, theResult == keseOK);
    SPEND(10, DAT_00918ea8.GetScreenID());
    DAT_009139e0 = DAT_00919794->GetScreen(DAT_00918ea8.GetScreenID())->GetCurrentModeIndex();
    return true;
}

S32 FUN_004f43a5()
{
    return 0;
}

// The last of the original's file, from WinMain on, isn't optimised, and what the compiler makes
// from the templates comes at its end: it is as this is left (tools/match.py)
#pragma optimize("g", off)
