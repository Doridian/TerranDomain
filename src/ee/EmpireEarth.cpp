// "Empire Earth.cpp": how the game starts, what it makes and how it ends.
#include <windows.h>
#include <stdlib.h>
#include <string.h>

#include "EmpireEarth.h"

// The pools of these two's lists come first in the original, as in RTSWorld.cpp
#include "../lle/U2DSparseArrayPointContainerListHeader.h"
#include "../lle/GELOD.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/GEModelManager.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETextureManager.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UEncryption.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "../lle/UShutdown.h"
#include "CivilizationBuilder.h"
#include "EEAmbientSoundManager.h"
#include "EECheatCodes.h"
#include "EEGameState.h"
#include "Class_005343b0.h"
#include "Class_0052aa81.h"
#include "EEButtonObject.h"
#include "EECPCombatManager.h"
#include "EECameraControl.h"
#include "EEComputerPlayer.h"
#include "EEDataPreLoading.h"
#include "EEEffect.h"
#include "EEGraphics.h"
#include "EEMouse.h"
#include "EEMusicManager.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEROGroundShadows.h"
#include "EEROTerrain.h"
#include "EEROUnits.h"
#include "EEUIFMGStatusBox.h"
#include "EEUIMiniMap.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "DbAIUnitTargeting.h"
#include "DbCPBehavior.h"
#include "DbFamily.h"
#include "EEAEManager.h"
#include "EEAIContinentManager.h"
#include "EECivilizationManager.h"
#include "EEDatabase.h"
#include "EEDoppelgangerManager.h"
#include "EEEvent.h"
#include "EEPathManager.h"
#include "EERandomMapTable.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EETerrainColorTable.h"
#include "EETerrainTable.h"
#include "EETerrainTypeTable.h"
#include "EEUnitSet.h"
#include "EEWorldTable.h"
#include "RTSMousePointer.h"
#ifdef PORT
#include "../common/Look.h"
#ifdef PORT
#include "../common/Edition.h"
#endif
#endif

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\Empire Earth.cpp", line, #condition)

const U32 kThePhysicsPrecision = 0x10000;       // UMSetFloatingPointPrecision's _PC_53 (our name)

static LRESULT CALLBACK FUN_00536099(int code, WPARAM wParam, LPARAM lParam);

static const float kWorldLeft = 0.0f;           // where the world is shown at first, (our names)
static const float kWorldRight = 1600.0f;       // in 1600 by 1200 units
static const float kWorldTop = 35.0f;
static const float kWorldBottom = 1085.0f;
static const float kPerWidth = 1.0f / 1600.0f;  // (our names)
static const float kPerHeight = 1.0f / 1200.0f;
static const float kWaterRipple1 = 3.1415927f;  // (our names)
static const float kWaterRipple2 = 0.025f;
static const float kWaterRipple3 = 0.05f;

extern bool DAT_009432a4;                       // EEUIFMGStatusBox has its pictures

// The game's variables, in the original's order
static volatile bool DAT_00919874;              // the loading window was drawn
TMTimer *sTimer;
bool DAT_0091986c;
U32 DAT_00919868;
HHOOK__ *DAT_00919864;
HANDLE DAT_00919860;                            // the mutex that says that the game runs
HINSTANCE__ *DAT_0091985c;
EECheatCodes *gCheatCodes;
EEArtificialIntelligence *gArtificialIntelligence;
EEWonNet *DAT_00919850;
NESynchronousCommunications *DAT_0091984c;
SESoundManager *gSoundManager;
SEConductor *DAT_00919844;
GEFont *gFontTahoma72;
GEFont *gFontTahoma48;
GEFont *gFontTahoma36;
GEFont *gFontTahoma24;
GEFont *gFontTahoma20;
GEFont *gFontTahoma18;
GEFont *gFontTahoma16;
GEFont *gFontTahoma14;
GEFont *gFontTahoma12;
GEFont *gFontTahoma10;
GEFont *gFontTahoma9;
GEFont *gFontTahoma8;
GEFont *gFontCourier14;
GEFont *gFontCourier12;
GEFont *gFontCourier10;
GEFont *gFontCourier8;
GEFont *gFontTimesNewRoman14;
GEFont *gFontTimesNewRoman12;
GEFont *gFontTimesNewRoman10;
GEFont *gFontTimesNewRoman9;
GEFont *DAT_009197f0;
GEFont *DAT_009197ec;
GEFont *DAT_009197e8;
GEFont *DAT_009197e4;
GEFont *DAT_009197e0;
GEFont *DAT_009197dc;
GEFont *gFontArial72;
GEFont *gFontArial48;
GEFont *gFontArial36;
GEFont *gFontArial24;
GEFont *gFontArial20;
GEFont *gFontArial18;
GEFont *gFontArial16;
GEFont *gFontArial14;
GEFont *gFontArial12;
GEFont *gFontArial10;
GEFont *gFontArial9;
GEFont *gFontArial8;
EEMouse *gMouse;
GEWindow *DAT_009197a4;
EEUIManager *gUIManager;
GETextureManager *gTextureManager;
GEModelManager *gModelManager;
GERasterizer *DAT_00919794;
FSPath *DAT_00919790;
FSPath *DAT_0091978c;
EEMusicManager *gMusicManager;
EEDataPreLoading *gDataPreLoadingThread;
RTSMousePointer *gMousePointerThread;
EEUserInterface *gUserInterfaceThread;
EEGraphics *gGraphicsThread;
EEPhysics *gPhysicsThread;
UResourceFile *gResource;
// Its text is encrypted in the original, and isn't here: a file's name
#ifdef PORT
UString DAT_00919760;
#endif
UWideString DAT_00919748;
static UString DAT_00919738("Empire Earth.exe");            // used by none
UString DAT_00919728(".ees");
UString DAT_00919718(".scn");
UString DAT_00919708(".ssa");
UString DAT_009196f8(".ssa");
GEViewport DAT_00919470;
Class_0052aa81 DAT_00918ea8;
// EEWorld::DAT_00918300 comes here: a variable of this file in the original
static EEEvent DAT_009182f0;                                // the tables, used by none
EEDatabase DAT_009182e8;
EETechTree DAT_00917de8;
EEToHitTable DAT_00917de0;
static EEAIUnitTargetingTable DAT_00917ddc;
EEPathManager DAT_00917d00;
EEAIContinentManager DAT_00917bc8;
EEWorldTable DAT_00917bb0;
static EETerrainTable DAT_00917b20;
static EETerrainColorTable DAT_00917b10;
static EETerrainTypeTable DAT_00917af0;
static EERandomMapTable DAT_00917a90;
EEGameState DAT_00917588;
static EEComputerPlayerBehaviorTable DAT_00917584;
EEUnitSetManager DAT_00917570;
EEAEManager DAT_00917548;
EEAmbientSoundManager DAT_009174e0;
EECivilizationManager DAT_00913bd8;
EEDoppelgangerManager DAT_00913b60;
UWideString DAT_00913b48("EETheGreeks");
UWideString DAT_00913b30("EETheBritish");
UWideString DAT_00913b18("EETheGermans");
UWideString DAT_00913b00("EETheFuture");
UWideString DAT_00913ae8("EEDemo");
UWideString DAT_00913ad0("EELearningCampaign");
UWideString DAT_00913ab8("een1ve1s_");
UString DAT_00913aa8("Physics");                            // the threads' names
UString DAT_00913a98("Graphics");
UString DAT_00913a88("DataPreLd");
UString DAT_00913a78("MousePtr");
UString DAT_00913a68("ScenEdit");
UString DAT_00913a58("UserIntfc");
static UString DAT_00913a48("CommSend");                    // these are used by none
static UString DAT_00913a38("CommRecv");
static UString DAT_00913a28("CommMain");
static UString DAT_00913a18("CommLagLoss");
static UString DAT_00913a08("CommRecPlay");
static UString DAT_009139f8("SoundScavngr");
static UString DAT_009139e8("CDAudio");

U32 DAT_008aa06c = 1;
U32 DAT_008aa070 = 1;
U32 DAT_008aa074 = 1;
U32 DAT_008aa078 = 1;
U32 DAT_008aa07c = 1;
U32 DAT_008aa080 = 1;
U32 DAT_009139e0;                                           // the desktop's mode
static BITMAP DAT_009139c8;                                 // what the loading window's picture is like,
static HBITMAP DAT_009139c4;                                // itself,
static HDC DAT_009139c0;                                    // and in a context

// In the original this is in a file of its own (0051c818 to 0051c9e8), whose other texts are encrypted
// and aren't here
UWideString DAT_00913260("2002.09.12.v2.00");

// makes the window that is shown while the game loads
Class_005343b0::Class_005343b0(HINSTANCE__ *instance)
{
    mInstance = instance;
    VERIFY(364, TSScheduler::CreateEvent(this->mEndThreadEvent) == keseOK);
    mIsEnding = false;
}

Class_005343b0::~Class_005343b0()
{
    TSScheduler::DestroyEvent(mEndThreadEvent);
}

// shows it, and waits until it was drawn
void Class_005343b0::FUN_005343f8()
{
#ifndef PORT                                    // the picture is a resource of the original's executable
    if (DAT_00918ea8.mValues.mIsFullScreen == true) {
        DAT_00919874 = false;
        TSScheduler::CreateThread(mThread, FUN_005344fb, this, 0, false);
        while (!DAT_00919874)
            Sleep(1);
    }
#endif
}

void Class_005343b0::FUN_00534433()
{
#ifndef PORT
    if (DAT_00918ea8.mValues.mIsFullScreen == true) {
        mIsEnding = true;
        mEndThreadEvent->Wait(INFINITE);
        TSScheduler::DestroyThread(mThread);
    }
#endif
}

LRESULT CALLBACK FUN_0053445a(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_SETCURSOR:
        ShowCursor(FALSE);
        return 0;
    case WM_PAINT: {
        HDC context = GetDC(window);
        HBITMAP previous = (HBITMAP)SelectObject(DAT_009139c0, DAT_009139c4);
        BitBlt(context, 0, 0, DAT_009139c8.bmWidth, DAT_009139c8.bmHeight, DAT_009139c0, 0, 0, SRCCOPY);
        ReleaseDC(window, context);
        SelectObject(DAT_009139c0, previous);
        DAT_00919874 = true;
        return 0;
    }
    case WM_ERASEBKGND:
        return 0;
    default:
        return DefWindowProc(window, message, wParam, lParam);
    }
}

// the window's thread
U32 Class_005343b0::FUN_005344fb(void *argument)
{
    Class_005343b0 *loading = (Class_005343b0 *)argument;
    WNDCLASSEX windowClass;
    RECT desktop;
    U32 message;
    void *first;
    void *second;

    DAT_009139c4 = LoadBitmap(loading->mInstance, MAKEINTRESOURCE(112));
    if (DAT_009139c4 != NULL) {
        GetObject(DAT_009139c4, sizeof(DAT_009139c8), &DAT_009139c8);
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = FUN_0053445a;
        windowClass.cbClsExtra = 0;
        windowClass.cbWndExtra = 0;
        windowClass.hInstance = loading->mInstance;
        windowClass.hIcon = NULL;
        windowClass.hCursor = LoadCursor(DAT_0091985c, MAKEINTRESOURCE(104));
        windowClass.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
        windowClass.lpszMenuName = NULL;
        windowClass.lpszClassName = "Loading Game Window";
        windowClass.hIconSm = NULL;
        RegisterClassEx(&windowClass);
        HWND desktopWindow = GetDesktopWindow();
        GetWindowRect(desktopWindow, &desktop);
        desktop.left = URound((desktop.right - desktop.left) * 0.5f) - URound(DAT_009139c8.bmWidth * 0.5f);
        desktop.top = URound((desktop.bottom - desktop.top) * 0.5f) - URound(DAT_009139c8.bmHeight * 0.5f);
        HWND window = CreateWindowEx(WS_EX_TOOLWINDOW, "Loading Game Window", "", WS_POPUP | WS_VISIBLE, desktop.left,
                                     desktop.top, DAT_009139c8.bmWidth, DAT_009139c8.bmHeight, NULL, NULL,
                                     loading->mInstance, NULL);
        if (window != NULL) {
            HDC context = GetDC(window);
            DAT_009139c0 = CreateCompatibleDC(context);
            ReleaseDC(window, context);
            do {
                loading->mThread->Receive(message, first, second);
                if (UMGetFloatingPointPrecision() != kDoublePrecision)
                    UMSetFloatingPointPrecision(kDoublePrecision);
                if (UMGetFloatingPointRoundingMode() != 0)
                    UMSetFloatingPointRoundingMode(0);
                if (loading->mIsEnding == true)
                    PostQuitMessage(0);
                Sleep(1);
            } while (message != WM_QUIT);
            loading->mEndThreadEvent->Set();
            ReleaseDC(window, DAT_009139c0);
        }
        DeleteObject(DAT_009139c4);
    }
    return 0;
}

void FUN_005346e4(U32 playerNumber, bool alliesToo)
{
    std::vector<EEComputerPlayer *> friends;
    std::vector<EEComputerPlayer *> enemies;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(playerNumber);

    if (player != NULL) {
        for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
            EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(i);
            if (other != NULL && other->mComputerPlayer != NULL && !other->mUnknown467) {
                EEPlayer *computer = other->mComputerPlayer;
                if (!player->IsEnemy(computer))
                    friends.push_back((EEComputerPlayer *)computer);
                else
                    enemies.push_back((EEComputerPlayer *)computer);
            }
        }
        for (S32 j = enemies.size() - 1; j >= 0; j--)
            enemies[j]->mCombatManager->FUN_0046ffb7(player);
        SPEND(2, DAT_00918ea8.GetScreenID());
        if (alliesToo) {
            for (S32 k = friends.size() - 1; k >= 0; k--)
                friends[k]->mCombatManager->FUN_004700e9(player);
        }
    }
}

// The checksum of the files that a pattern stands for in a directory: all their
// bytes, or only what the system says of them.
U32 FUN_00534814(FSFileSpec &directory, const UString &pattern, bool isQuick)
{
    FSFileSpec file;
    UString exception;
    UWideString path;
    U32 length = 0;
    S32 sum = 0;
    unsigned char byte;

    if (directory.GetFirstFile(pattern, file) == keseOK) {
#ifndef PORT                    // ours is empty (docs/PORT.md)
        UEDecryptUString(DAT_00919760, exception);
#endif
        do {
            path = file.GetFile();
            if (!file.GetFile().EqualsIgnoreCase(exception)) {
                if (isQuick) {
                    WIN32_FILE_ATTRIBUTE_DATA attributes;
                    path = file.GetVolume();
                    path += file.GetDirectory();
                    path += file.GetFile();
                    GetFileAttributesEx(path, GetFileExInfoStandard, &attributes);
                    sum += attributes.ftLastWriteTime.dwHighDateTime + (attributes.nFileSizeHigh + attributes.nFileSizeLow);
                } else {
                    file.Open(kfsaRead);
                    file.GetLength(length);
                    if (length <= 2048) {
                        for (U32 i = 0; i < length; i++) {
                            file.Read(byte);
                            sum += byte;
                        }
                    } else {
                        unsigned char *buffer = new unsigned char[2048];
                        U32 left = length;
                        U32 read;
                        while (left >= 2048) {
                            file.Read(buffer, 2048, read);
                            left -= read;
                            for (U32 i = 0; i < read; i++)
                                sum += buffer[i];
                        }
                        for (; left > 0; left--) {
                            file.Read(byte);
                            sum += byte;
                        }
                        delete buffer;
                    }
                    file.Close();
                }
                file.GetFile();
            }
        } while (directory.GetNextFile(file) == keseOK);
    }
    return sum;
}

// six numbers that a language can have its own of
void FUN_00534a18()
{
    UWideString text;
    char *end;

#ifdef PORT
    if (IsConquest()) {                         // The Art of Conquest has three of its own (aoc:0053ef02)
        DAT_00913b48 = "AOCRoman";
        DAT_00913b30 = "AOCPacific";
        DAT_00913b18 = "AOCAsian";
        DAT_00913b00 = "";
    }
#endif
    if (gResource->GetString(50, text) == keseOK)
        DAT_008aa06c = strtoul(text, &end, 10);
    if (gResource->GetString(51, text) == keseOK)
        DAT_008aa070 = strtoul(text, &end, 10);
    if (gResource->GetString(52, text) == keseOK)
        DAT_008aa074 = strtoul(text, &end, 10);
    if (gResource->GetString(53, text) == keseOK)
        DAT_008aa078 = strtoul(text, &end, 10);
    if (gResource->GetString(55, text) == keseOK)
        DAT_008aa07c = strtoul(text, &end, 10);
    if (gResource->GetString(54, text) == keseOK)
        DAT_008aa080 = strtoul(text, &end, 10);
}

void FUN_00534d27()
{
    sTimer = new TMTimer(0);
    VERIFY(1960, sTimer != NULL);
}

// what the graphics need in a game
void FUN_00534d67()
{
    EEUIFMGStatusBox::FUN_00655830();
    EEUIMiniMap::FUN_0065e432();
    EEEffect::FUN_004f8dbc();
    EEROUnits::FUN_0050c1a2();
    EEROTerrain::FUN_0050750a();
    EEROGroundShadows::FUN_00506851();
}

// Where the game looks for its files: the archives in the directory that it was
// started in and in the one it was installed to, then the directories themselves.
void FUN_00534f42()
{
    FSArchive archive;
    FSFileSpec archiveFile;
    FSFileSpec directory;
    FSPath *path = new FSPath;
    FSPath *savePath = new FSPath;

    archiveFile.SetVolume(gStartupVolume);
    archiveFile.SetDirectory(gStartupDirectory + "data\\");
    archiveFile.SetFile("data" + DAT_00919708);
    archive.SetArchive(archiveFile);
    path->AddArchive(archive, true);
    archiveFile.SetVolume(DAT_00918ea8.mValues.mInstalledFromVolume);
    archiveFile.SetDirectory(DAT_00918ea8.mValues.mInstalledFromDirectory + "data\\");
    archiveFile.SetFile("data" + DAT_00919708);
    archive.SetArchive(archiveFile);
    path->AddArchive(archive, true);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\");
    path->AddDirectory(directory, true);
    directory.SetVolume(DAT_00918ea8.mValues.mInstalledFromVolume);
    directory.SetDirectory(DAT_00918ea8.mValues.mInstalledFromDirectory + "data\\");
    path->AddDirectory(directory, true);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(FUN_00667d5a(true));
    savePath->AddDirectory(directory, true);
    if (DAT_0091978c != NULL)
        DAT_0091978c->Dereference();
    if (DAT_00919790 != NULL)
        DAT_00919790->Dereference();
    DAT_00919790 = savePath;
    DAT_0091978c = path;
}

void FUN_005351e8(const GERectangle &rectangle)
{
    GERectangle view;

    if (!DAT_0091986c) {
        KEPT width = (KEPT)DAT_00918ea8.mValues.mGameWindowWidth;
        view.SetLeft(rectangle.GetLeft() * kPerWidth * width);
        view.SetRight(rectangle.GetRight() * kPerWidth * width);
        KEPT height = (KEPT)DAT_00918ea8.mValues.mGameWindowHeight;
        view.SetTop(rectangle.GetTop() * kPerHeight * height);
        view.SetBottom(rectangle.GetBottom() * kPerHeight * height);
        view.RoundToNearest();
    } else {
        view = rectangle;
    }
    DAT_00919470.SetViewRectangle(view);
    DAT_009128ca = false;
    DAT_009128cb = false;
    DAT_009128cc = false;
}

void RTSMousePointer::FUN_0053a0f1()
{
    mThread->Post(kMousePointerQuit, NULL, NULL, true);
    mThreadDone->Wait(INFINITE);
}

// Sets the resolution. The pointer has a thread of its own that draws to the
// screen, so it's ended before and begun again after.
void FUN_0053529d(U32 width, U32 height, bool hasZBuffer)
{
    GERectangle world;
    U32 screen = DAT_00918ea8.GetScreenID();
    GE2DPoint origin = DAT_009197a4->GetClientOrigin();
    GE2DPoint end(origin.GetX() + DAT_009197a4->GetWidth(), origin.GetY() + DAT_009197a4->GetHeight());
    bool hadPointer = false;
    U32 precision = UMGetFloatingPointPrecision();
    S32 theResult;

#ifdef PORT
    if (gLook.mFillsWindow) {
        bool isEditor = width == 800 && height == 600;          // it has parts at fixed pixels, and stays as it is

        if (!isEditor) {
            LookChooseSize(width, height);
            DAT_00918ea8.mValues.mGameWindowWidth = width;
            DAT_00918ea8.mValues.mGameWindowHeight = height;
        }
        gLook.mWidth = isEditor ? 0 : width;
        gLook.mHeight = isEditor ? 0 : height;
        gLook.mHasZBuffer = hasZBuffer;
        FollowTextSize();
    }
#endif
    if (gMousePointerThread != NULL) {
        hadPointer = true;
        gMousePointerThread->FUN_0053a0f1();
        delete gMousePointerThread;
        gMousePointerThread = NULL;
    }
    gMouse->FUN_00510e04();
    if (DAT_00919794->GetIsActivated()) {
        DAT_00919794->GetPrimarySurface(screen)->Clear(GERectangle(origin, end), GEColor(0.0f, 0.0f, 0.0f), 1.0f);
        DAT_00919794->GetSecondarySurface(screen)->Clear(GERectangle(origin, end), GEColor(0.0f, 0.0f, 0.0f), 1.0f);
        DAT_00919794->GetScreen(screen)->Release(DAT_009197a4);
        EEEffect::FUN_004f8b26();
        DAT_00919794->Deactivate();
    }
    theResult = DAT_00919794->Activate();
    VERIFY(3002, theResult == keseOK);
    EEEffect::FUN_004f83a7();
    theResult = DAT_00919794->GetScreen(screen)->Capture(DAT_009197a4, DAT_00918ea8.mValues.mIsFullScreen);
    VERIFY(3011, theResult == keseOK);
    FUN_0053590d(width, height, DAT_00918ea8.mValues.mGameBitDepth, true);
    DAT_009197a4->Resize(width, height);
    theResult = DAT_00919794->ActivateScreen(screen, gTextureManager, DAT_009197a4, DAT_00918ea8.mValues.mUnknown524, hasZBuffer,
                                             DAT_00918ea8.mValues.mGameBitDepth == 16 ? kPixelFormatShallowestZ : kPixelFormatDeepestZ);
    VERIFY(3028, theResult == keseOK);
    if (gGraphicsThread != NULL)
        gGraphicsThread->FUN_00510525(DAT_00919794->GetSecondarySurface(screen));
    EEWorld::DAT_00918300.mCamera.FUN_0051e790();
    EEWorld::DAT_00918300.mCamera.FUN_0051ee1d();
    world.SetLeft(kWorldLeft);
    world.SetRight(kWorldRight);
    world.SetTop(kWorldTop);
    world.SetBottom(kWorldBottom);
    FUN_005351e8(world);
    DAT_00919794->SetFog(0, screen);
    DAT_00919794->SetFogColor(GEColor(0.0f, 0.0f, 0.0f), screen);
    DAT_00919794->SetFogType(0, screen);
    DAT_00919794->SetAmbientColor(GEColor(1.0f, 1.0f, 1.0f), screen);
    DAT_00919794->SetAmbientIntensity(0.0f, screen);
    DAT_00919794->SetColorKeying(1, screen);
    DAT_00919794->SetCulling(kCullClockwise);
    DAT_00919794->SetLighting(1, screen);
    DAT_00919794->SetShading(kShadingGouraud, screen);
    DAT_00919794->SetSpecular(0, screen);
    DAT_00919794->SetZBuffer(0, screen);
    DAT_00919794->SetZCompare(kCompareLessEqual, screen);
    DAT_00919794->SetDithering(1, screen);
    DAT_00919794->SetAntiAliasing(DAT_00918ea8.mValues.mUnknown5bc ? 1 : 0, screen);
    DAT_00919794->SetAlphaTesting(1, screen);
    DAT_00919794->SetAlphaTestingCompareState(kCompareGreater, screen);
    DAT_00919794->SetAlphaTestingRefValue(0.0f, screen);
    DAT_00919794->SetWaitForVSync(DAT_00918ea8.mValues.mWaitForVSync, screen);
    DAT_00919794->SetWaterRippleEffect(kWaterRipple1, kWaterRipple2, kWaterRipple3);
    DAT_00919794->GetPrimarySurface(screen)->Clear(
        GERectangle(origin, GE2DPoint(origin.GetX() + DAT_009197a4->GetWidth(), origin.GetY() + DAT_009197a4->GetHeight())),
        GEColor(0.0f, 0.0f, 0.0f), 1.0f);
    DAT_00919794->GetSecondarySurface(screen)->Clear(
        GERectangle(origin, GE2DPoint(origin.GetX() + DAT_009197a4->GetWidth(), origin.GetY() + DAT_009197a4->GetHeight())),
        GEColor(0.0f, 0.0f, 0.0f), 1.0f);
    gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
    gMouse->FUN_00510abc(DAT_00919794->GetScreen(screen));
    theResult = gTextureManager->RefreshAllTextures();
    VERIFY(3094, theResult == keseOK);
    EEButtonObject::FUN_004d036e();
    if (DAT_009432a4 == true) {
        EEUIFMGStatusBox::FUN_00656e5a();
        EEUIFMGStatusBox::FUN_00655c06();
        EEUIFMGStatusBox::FUN_00655830();
    }
    if (hadPointer) {
        gMousePointerThread = new RTSMousePointer(gMouse, DAT_009197a4, 0);
        VERIFY(3118, gMousePointerThread != NULL);
    }
    if (gMousePointerThread != NULL)
        gMousePointerThread->mThread->Post(kMousePointerSetSurface, DAT_00919794->GetPrimarySurface(DAT_00918ea8.GetScreenID()), NULL, true);
    UMSetFloatingPointPrecision(precision);
    if (UMGetFloatingPointRoundingMode() != 0)
        UMSetFloatingPointRoundingMode(0);
}

// The screen's mode: of those with this size and depth the one with the lowest
// refresh rate above 60 Hz, or just the first
void FUN_0053590d(U32 width, U32 height, U32 depth, bool wantsRate)
{
#ifdef PORT
    if (gLook.mFillsWindow && gLook.mAddMode != NULL)
        gLook.mAddMode(width, height);
#endif
    U32 theModeCount = DAT_00919794->GetScreen(DAT_00918ea8.mValues.mScreenID)->GetModeCount();
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    U32 rate = 0;
    U32 theMode;
    GEVideoMode mode = DAT_00919794->GetScreen(screen)->GetCurrentMode();

    if (mode.mWidth != width || mode.mHeight != height || mode.mPixelDepth != depth) {
        if (wantsRate) {
            theMode = theModeCount;
            for (U32 i = 0; i < theModeCount; i++) {
                mode = DAT_00919794->GetScreen(screen)->GetMode(i);
                if (mode.mWidth == width && mode.mHeight == height && mode.mPixelDepth == depth &&
                    (theMode == theModeCount || (rate == 60 && mode.mRefreshRate > 60) ||
                     (mode.mRefreshRate > 60 && mode.mRefreshRate < rate))) {
                    rate = mode.mRefreshRate;
                    theMode = i;
                }
            }
        } else {
            for (theMode = 0; theMode < theModeCount; theMode++) {
                mode = DAT_00919794->GetScreen(screen)->GetMode(theMode);
                if (mode.mWidth == width && mode.mHeight == height && mode.mPixelDepth == depth)
                    break;
            }
        }
        VERIFY(2506, theMode < theModeCount);
        DAT_00919794->GetScreen(screen)->SetMode(theMode);
        DAT_009197a4->Resize(width, height);
        GE2DPoint origin = DAT_009197a4->GetClientOrigin();
        GE2DPoint end(origin.GetX() + DAT_009197a4->GetWidth(), origin.GetY() + DAT_009197a4->GetHeight());
        if (DAT_00919794->GetPrimarySurface(screen) != NULL)
            DAT_00919794->GetPrimarySurface(screen)->Clear(GERectangle(origin, end), GEColor(0.0f, 0.0f, 0.0f), 1.0f);
        if (DAT_00919794->GetSecondarySurface(screen) != NULL)
            DAT_00919794->GetSecondarySurface(screen)->Clear(GERectangle(origin, end), GEColor(0.0f, 0.0f, 0.0f), 1.0f);
        mode = DAT_00919794->GetScreen(screen)->GetMode(theMode);
        ESDebugOut("!::EESetVideoMode: Video mode changed to %dx%dx%d at %dHz.\n", mode.mWidth, mode.mHeight,
                   mode.mPixelDepth, mode.mRefreshRate);
    } else {
        ESDebugOut("!::EESetVideoMode: Requested video mode is already active.\n");
    }
}

void FUN_00535c1f()
{
    if (gMusicManager != NULL)
        gMusicManager->FUN_00527466();
    DAT_009174e0.FUN_0051aef8();
    DAT_009174e0.FUN_0051ae6a(false);
    gSoundManager->StopAllOneShotSounds();
}

void FUN_00535c52()
{
    EEUIFMGStatusBox::FUN_00655c06();
    EEUIMiniMap::FUN_0065e56c();
    EEEffect::FUN_004f9a27();
    EEROUnits::FUN_0050dcc0();
    EEROTerrain::FUN_005089ee();
    EEROGroundShadows::FUN_00506e94();
}

void FUN_00535c70()
{
    gTextureManager->SetTexturePath(DAT_0091978c);
    gModelManager->SetModelPath(DAT_0091978c);
    gSoundManager->SetPath(DAT_0091978c);
}

#pragma optimize("g", off)
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR commandLine, int)
{
    Class_005343b0 theLoadingWindow(instance);
    FSFileSpec file;
    FSFileSpec recordFile;
    HRESULT theHResult;
    S32 theResult;
    bool isStarted;

    if (FUN_0053883f()) {
        DAT_00919864 = SetWindowsHookEx(WH_CALLWNDPROC, FUN_00536099, NULL, 0);
        theHResult = CoInitialize(NULL);
        VERIFY(3623, theHResult == S_OK || theHResult == S_FALSE);
        UMSetFloatingPointPrecision(kDoublePrecision);
        UMFastMath::BuildSqrtTable();
        if (FUN_00522c91(commandLine)) {

            DAT_0091985c = instance;
            ESInitialize(instance);
            FSInitialize("");
            recordFile.SetVolume(gStartupVolume);
            recordFile.SetDirectory(gStartupDirectory);
            ESBeginRecording(recordFile);
            file.SetVolume(gStartupVolume);
            file.SetDirectory(gStartupDirectory);
            file.SetFile("Language.dll");
            gResource = new UResourceFile(file);
            VERIFY(3652, gResource);
            Class_0052aa81::FUN_00527ae7();
            theResult = DAT_00918ea8.FUN_00527b5a();
            VERIFY(3657, theResult == keseOK);
            FUN_00534a18();
            FUN_00534f42();
            if (true) {
                theLoadingWindow.FUN_005343f8();
                isStarted = FUN_005360ca();
                theLoadingWindow.FUN_00534433();
                if (isStarted) {
                    FUN_00538867();
                    FUN_00536308();
                    if (FUN_00522a36(commandLine)) {
                        theResult = gUserInterfaceThread->FUN_006603c4(commandLine);
                        isStarted = theResult == keseOK;
                        FUN_00535fcc();
                        UShutdown(isStarted, false);
                        DAT_0091978c->Dereference();
                        DAT_00919790->Dereference();
                    }
                } else {
                    UShutdown(isStarted, false);
                    DAT_0091978c->Dereference();
                    DAT_00919790->Dereference();
                }
            }
        }
        CoUninitialize();
        UnhookWindowsHookEx(DAT_00919864);
    }
    return 0;
}
#pragma optimize("g", on)

// ends a game: each thread is stopped before what it uses is let go of
void FUN_00535fcc()
{
    gGraphicsThread->FUN_005103fe();
    while (!gGraphicsThread->IsPaused())
        Sleep(1);
    gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
    while (gPhysicsThread->mIsRunning)
        Sleep(1);
    gGraphicsThread->FUN_004ffd92();
    gGraphicsThread->FUN_004ffe0b();
    gDataPreLoadingThread->FUN_004cef0f();
#ifdef PORT
    // in the scenario editor the simulation's thread looks for messages in it even when it's stopped, with this lock
    EEWorld::DAT_00918300.mLock->WriteLock();
    NESynchronousCommunications *communications = DAT_0091984c;
    DAT_0091984c = NULL;
    EEWorld::DAT_00918300.mLock->WriteUnlock();
    delete communications;
#else
    NESynchronousCommunications *communications = DAT_0091984c;
    if (communications != NULL) {
        DAT_0091984c = NULL;
        delete communications;
    }
#endif
    EEWorld::DAT_00918300.mLock->WriteLock();
    EEWorld::DAT_00918300.FUN_0053b7ab();
    DAT_00917588.FUN_00525793();
    gPhysicsThread->FUN_005476a8();
    EEWorld::DAT_00918300.mUnknownb97 = false;
    EEWorld::DAT_00918300.mLock->WriteUnlock();
}

// Windows' hook for all messages: the game's window doesn't get those for the
// pointer's shape
static LRESULT CALLBACK FUN_00536099(int code, WPARAM wParam, LPARAM lParam)
{
    CWPSTRUCT *message = (CWPSTRUCT *)lParam;

    if (code >= 0 && (message == NULL || message->message == WM_SETCURSOR))
        return 0;
    return CallNextHookEx(DAT_00919864, code, wParam, lParam);
}
