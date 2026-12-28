// The control of the small map (EEUIMiniMap): what it shows, and where a click
// on it puts a flare. The bitmaps are only their places and sizes here.
#include "Watch.h"

#define private public
#define protected public
#include "../../src/lle/GEBitmap.h"
#include "../../src/lle/GESurface.h"
#include "../../src/lle/GETexture.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/UIManager.h"
#include "../../src/ee/Class_0052aa81.h"
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEMiniMap.h"
#include "../../src/ee/EEMouse.h"
#include "../../src/ee/EEServer.h"
#include "../../src/ee/EEUIFMainGame.h"
#include "../../src/ee/EEUIManager.h"
#include "../../src/ee/EEUIMiniMap.h"
#undef private
#undef protected

static Made<EEUIMiniMap> sSmall;
static Made<EEUIFMainGame> sMainForm;
static Made<EEMiniMap> sPictures;
static Made<EEMouse> sPointer;
static Made<EEServer> sGame;
static Made<EEUIManager> sForms;
static Made<GEWindow> sWindow;
static Made<GETexture> sFlareTexture;
static Made<GEBitmap> sBitmaps[3];              // the ground, the units, the flare
static GETexture *sFlareTextures[1];
static U32 sFlareSurface;                       // no more than its virtual functions
static Virtuals sControlVirtuals, sGameVirtuals, sSurfaceVirtuals;

static void InLibrary(const char *mangled, void *by)
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), mangled), by);
}

// a bitmap has been moved or scaled
static void __fastcall Moved(GEBitmap *bitmap, int)
{
    sTest->Put((S32)((U32 *)bitmap - (U32 *)(GEBitmap *)sBitmaps[0]));
    sTest->Put(&bitmap->mLocation, sizeof(bitmap->mLocation));
    sTest->Put(bitmap->mXScale);
    sTest->Put(bitmap->mYScale);
}

static void __fastcall Colored(GEBitmap *, int, const GEColor &color)
{
    sTest->Put("color");
    sTest->Put(&color.mRed, 3 * sizeof(float));
}

static void PutLine(const char *what, GELine *line, const GE2DPoint &point)
{
    sTest->Put(what);
    sTest->Put((S32)((U32 *)line - (U32 *)(GELine *)sSmall->mLines));
    sTest->Put(&point, sizeof(point));
}

static void __fastcall Start(GELine *line, int, GE2DPoint &point) { PutLine("start", line, point); }
static void __fastcall End(GELine *line, int, GE2DPoint &point) { PutLine("end", line, point); }

static U32 sFlareSizes[2];
static U32 __fastcall FlareWidth(void *, int) { return sFlareSizes[0]; }
static U32 __fastcall FlareHeight(void *, int) { return sFlareSizes[1]; }

// the message with the flare's place
static S32 __fastcall SendFlare(void *, int, EEMSendFlare *message, unsigned char slot)
{
    sTest->Put("flare");
    sTest->Put((U32)message->mType);
    sTest->Put((U32)slot);
    sTest->Put((char *)message + sizeof(NEMessage), sizeof(EEMSendFlare) - sizeof(NEMessage));
    return 0;
}

static void StartSmallMap(Test &t)
{
    static const char *const kBitmaps[] = { "EEUIMiniMap::DAT_009432e0", "EEUIMiniMap::DAT_009432e4", "EEUIMiniMap::DAT_009432e8" };
    static UIControl *sControls[1];
    GEBitmap **bitmap;

    sTest = &t;
    for (S32 i = 0; i < 3; i++) {
        t.Find(kBitmaps[i], bitmap);
        *bitmap = sBitmaps[i];
        sBitmaps[i].Clear();                    // of what the other side has left
    }
    sSmall.Clear();
    sControlVirtuals.Fill(Watch("another of the control", ":v"));
    sControlVirtuals.Set(0x58 / 4, Watch("lets go of the mouse", ":v"));
    sControlVirtuals.Give((U32 *)(EEUIMiniMap *)sSmall);
    sGameVirtuals.Fill(Watch("another of the game", ":v"));
    sGameVirtuals.Set(0x18 / 4, SendFlare);
    sGameVirtuals.Give((U32 *)(EEServer *)sGame);
    sSurfaceVirtuals.Fill(Watch("another of the surface", ":v"));
    sSurfaceVirtuals.Set(0x30 / 4, FlareHeight);
    sSurfaceVirtuals.Set(0x64 / 4, FlareWidth);
    sSurfaceVirtuals.Give(&sFlareSurface);
    sFlareTexture->mSurface = (GESurface *)&sFlareSurface;
    sFlareTextures[0] = sFlareTexture;
    sBitmaps[2]->mTextures = sFlareTextures;
    sControls[0] = (EEUIMiniMap *)sSmall;
    sMainForm->mControls = sControls;
    sSmall->mForm = sMainForm;
    DAT_009428a8 = sPictures;
    DAT_009197a4 = sWindow;
    DAT_00918ea8.mValues.mScreenID = 0;
    DAT_0091984c = (NESynchronousCommunications *)(EEServer *)sGame;
    gMouse = sPointer;
    gUIManager = sForms;
    Watch(t, "EEUIFMainGame::FUN_0064fc01", "i:v");
}

static float Coordinate(Test &t) { return t.RandomFloat(0.0f, 128.0f); }

static void Turn(Test &t, GETransformation &transformation)
{
    GETransformation turned;

    turned.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
    turned.SetPosition(GE3DPoint(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f));
    transformation = turned;
}

DIFFTEST(SmallMapPictures, "EEUIMiniMap::CopyData")
{
    S32 (EEUIMiniMap::*copy)();

    t.Function(copy);
    StartSmallMap(t);
    InLibrary("?ComputeRotation@GEBitmap@@AAEXXZ", Moved);
    InLibrary("?SetColor@GEBitmap@@QAEXABVGEColor@@@Z", Colored);
    InLibrary("?SetStartPoint@GELine@@QAEXAAVGE2DPoint@@@Z", Start);
    InLibrary("?SetEndPoint@GELine@@QAEXAAVGE2DPoint@@@Z", End);
    InLibrary("?RedrawAll@UIManager@@QAEXXZ", Watch("redraws all", ":v"));
    InLibrary("?CopyData@UIControl@@UAEJXZ", Watch("the control's", ":r"));
    Watch(t, "EEMiniMap::FUN_0051416f", ":v");
    while (t.Case(5000)) {
        GERectangle rectangle(GE2DPoint(Coordinate(t), Coordinate(t)), GE2DPoint(200.0f + Coordinate(t), 200.0f + Coordinate(t)));
        S32 i;

        sSmall->mShowsEvent = t.OneIn(2);
        sSmall->mIsRed = t.OneIn(2);
        for (i = 0; i < 4; i++)
            sSmall->mUnknowndc[i] = t.OneIn(2);
        sPictures->mUnknown12185 = t.OneIn(2);
        DAT_0091986c = t.OneIn(3);
        // else nothing has moved, and the flare is where it was
        if (t.GetCase() == 1 || !t.OneIn(3)) {
            sWindow->mWidth = t.Random(640, 1600);
            sWindow->mHeight = t.Random(480, 1200);
            sSmall->mRectangle = rectangle;
            sSmall->mOrigin.SetXY(rectangle.GetLeft() + 2.0f, rectangle.GetTop() + 2.0f);
            sPictures->mTopLeft.SetXY(Coordinate(t), Coordinate(t));
            sPictures->mTopRight.SetXY(Coordinate(t), Coordinate(t));
            sPictures->mBottomLeft.SetXY(Coordinate(t), Coordinate(t));
            sPictures->mBottomRight.SetXY(Coordinate(t), Coordinate(t));
            sPictures->mUnknown1216c.SetXY(Coordinate(t), Coordinate(t));
            Turn(t, sPictures->mTileToTerrain);
            sBitmaps[2]->mWidth = t.RandomFloat(8.0f, 32.0f);
            sBitmaps[2]->mXScale = t.RandomFloat(0.5f, 2.0f);
            sFlareSizes[0] = t.Random(8, 64);
            sFlareSizes[1] = t.Random(8, 64);
            // where the last case put it, or somewhere else: at the edge, or not
            if (t.OneIn(2))
                sBitmaps[2]->mLocation.SetXY(Coordinate(t) * 3.0f, Coordinate(t) * 3.0f);
        }
        t.Put((sSmall->*copy)());
        t.Put(sSmall->mShowsEvent);
        t.Put(sSmall->mIsRed);
        t.Put(sSmall->mUnknowndc, sizeof(sSmall->mUnknowndc));
    }
}

DIFFTEST(SmallMapFlare, "EEUIMiniMap::MouseLButtonUp")
{
    S32 (EEUIMiniMap::*up)();

    t.Function(up);
    StartSmallMap(t);
    Watch(t, "EEUIMiniMap::FUN_0065eafa", ":v");
    MakeWorld(t);
    while (t.Case(5000)) {
        GERectangle rectangle(GE2DPoint(Coordinate(t), Coordinate(t)), GE2DPoint(200.0f + Coordinate(t), 200.0f + Coordinate(t)));

        sSmall->mRectangle = rectangle;
        sMainForm->mMouseCaptured = t.OneIn(6) ? NULL : (EEUIMiniMap *)sSmall;
        sMainForm->mMouseLocation.SetXY(t.RandomFloat(0.0f, 330.0f), t.RandomFloat(0.0f, 330.0f));
        sPointer->mPointer = t.OneIn(4) ? kPointerUsual : kPointerFlare;
        // some of the tiles are off the map
        Turn(t, sPictures->mTerrainToTile);
        sPictures->mTerrainToTile.SetScale(t.RandomFloat(0.02f, 0.1f));
        t.Put((sSmall->*up)());
        t.Put(sPointer->mPointer);
    }
}
