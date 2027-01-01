#include "EEUICCommandUnits.h"

#include "../common/Spend.h"
#include "../lle/GEMaterial.h"
#include "../lle/GEModel.h"
#include "../lle/GEModelManager.h"
#include "../lle/GEPolygonArray.h"
#include "../lle/GERasterizer.h"
#include "../lle/GETexture.h"
#include "../lle/GETextureCoordinate.h"
#include "../lle/GETextureManager.h"
#include "../lle/GEVertexArray.h"
#include "../lle/GEViewport.h"
#include "../lle/GEWindow.h"
#include "../lle/InputSystem.h"
#include "../lle/ISKeyboard.h"
#include "../lle/UIForm.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEAMouseClick.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EESelectedGroup.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../common/Look.h"
#endif

const float kFarEnough = 0.02f;             // of the window's width, before the units are told where to look (our name)

EEUICCommandUnits::EEUICCommandUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click)
    : UIControl(0, id, GERectangle(DAT_00919470.GetViewRectangle().GetTopLeft(), 2.0f, 2.0f), form, index, 0)
    , mYaw(0.0f)
{
    mCanFace = false;
    mShouldFace = false;
    mDisplayMode = kDisplayHidden;
    mClick = click;
    mClick->Reference();
    SetAlwaysDirty(true);
    FUN_006413e6();
    FUN_006418b1();
    mArrow->GetMaterial(0)->SetTexture(mArrowTexture, DAT_00918ea8.mValues.mScreenID);
}

EEUICCommandUnits::~EEUICCommandUnits()
{
    mClick->Dereference();
    mArrow->Dereference();
    mArrowTexture->Dereference();
}

KEPT EEUICCommandUnits::FUN_0064138b(const GE3DPoint &from, const GE3DPoint &to)
{
    return UMArcTan2(-(to.GetX() - from.GetX()), to.GetY() - from.GetY());
}

S32 EEUICCommandUnits::CopyData()
{
    mIsArrowDrawn = mShouldFace;
    mDrawnYaw = mYaw;
    return UIControl::CopyData();
}

void EEUICCommandUnits::FUN_006413e6()
{
    GE3DPoint point0(-0.25f, 0.5f, 0.0f);
    GE3DPoint point1(0.25f, 0.5f, 0.0f);
    GE3DPoint point3(-0.25f, 0.0f, 0.0f);
    GE3DPoint point2(0.25f, 0.0f, 0.0f);
    GETextureCoordinate coordinate0(0.0f, 0.0f);
    GETextureCoordinate coordinate1(1.0f, 0.0f);
    GETextureCoordinate coordinate3(0.0f, 1.0f);
    GETextureCoordinate coordinate2(1.0f, 1.0f);
    GEVector normal(0.0f, 0.0f, 1.0f);
    GEModel *arrow = gModelManager->CreateModel(2, 4, 1, 0, 1, 0, "Unit Direction Model", 1);

    mArrow = arrow;
    arrow->Reference();
    arrow->GetVertexArray(0)->SetPoint(point0, 0);
    arrow->GetVertexArray(0)->SetPoint(point1, 1);
    arrow->GetVertexArray(0)->SetPoint(point2, 2);
    arrow->GetVertexArray(0)->SetPoint(point3, 3);
    arrow->GetVertexArray(0)->SetNormal(normal, 0);
    arrow->GetVertexArray(0)->SetNormal(normal, 1);
    arrow->GetVertexArray(0)->SetNormal(normal, 2);
    arrow->GetVertexArray(0)->SetNormal(normal, 3);
    arrow->GetVertexArray(0)->SetTextureCoordinate(coordinate0, 0);
    arrow->GetVertexArray(0)->SetTextureCoordinate(coordinate1, 1);
    arrow->GetVertexArray(0)->SetTextureCoordinate(coordinate2, 2);
    arrow->GetVertexArray(0)->SetTextureCoordinate(coordinate3, 3);
    arrow->GetPolygonArray(0)->SetVertexIndex1(0, 0);
    arrow->GetPolygonArray(0)->SetVertexIndex2(0, 1);
    arrow->GetPolygonArray(0)->SetVertexIndex3(0, 2);
    arrow->GetPolygonArray(0)->SetVertexIndex1(1, 0);
    arrow->GetPolygonArray(0)->SetVertexIndex2(1, 2);
    arrow->GetPolygonArray(0)->SetVertexIndex3(1, 3);
    arrow->GetMaterial(0)->SetPolygonStartingIndex(0, 0);
    arrow->GetMaterial(0)->SetPolygonRangeLength(2, 0);
    arrow->GetMaterial(0)->SetVertexStartingIndex(0);
    arrow->GetMaterial(0)->SetVertexRangeLength(4);
    arrow->ComputeBoundingVolumes();
}

S32 EEUICCommandUnits::DrawPolygons()
{
    GEColor white(1.0f, 1.0f, 1.0f);
    GEColor ambientColor = DAT_00919794->GetAmbientColor();
    GETransformation place;
    GEViewport viewport = DAT_00919794->GetViewport(DAT_00918ea8.mValues.mScreenID);
    U32 screen = DAT_00918ea8.mValues.mScreenID;
    float ambientIntensity = DAT_00919794->GetAmbientIntensity();
    U32 lighting = DAT_00919794->GetLighting(screen);
    U32 zBuffer = DAT_00919794->GetZBuffer(screen);
    U32 zCompare = DAT_00919794->GetZCompare(screen);

    if (mIsArrowDrawn) {
        // over all else
        DAT_008d2768.SetDepthRange(0.0f, 0.0f);
        DAT_00919794->SetViewport(DAT_008d2768, screen);
        DAT_00919794->SetZBuffer(2, screen);
        DAT_00919794->SetZCompare(1, screen);
        DAT_00919794->SetAmbientColor(white, screen);
        DAT_00919794->SetAmbientIntensity(1.0f, screen);
        DAT_00919794->SetLighting(0, screen);
        place.SetOrientationYPR(mDrawnYaw, 0.0f, 0.0f);
        place.SetPosition(mPlace);
        mArrow->SetGraphicsCurrentFrame(0);
        mArrow->SetGraphicsScale(EEWorld::DAT_00918300.mCamera.GetZoom() + 0.5f);
        mArrow->SetGraphicsPostModelTransform(place);
        mArrow->PrepareTransforms();
        DAT_00919794->Draw(mArrow, screen, 1.0f, DAT_00918ea8.mValues.mUnknown5b5);
        DAT_008d2768.SetDepthRange(0.0f, 1.0f);
        DAT_00919794->SetViewport(viewport, screen);
        DAT_00919794->SetZBuffer(zBuffer, screen);
        DAT_00919794->SetZCompare(zCompare, screen);
        DAT_00919794->SetAmbientColor(ambientColor, screen);
        DAT_00919794->SetAmbientIntensity(ambientIntensity, screen);
        DAT_00919794->SetLighting(lighting, screen);
    }
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return UIControl::DrawPolygons();
}

void EEUICCommandUnits::FUN_006418b1()
{
    UString name("textures\\Unit Facing Arrow");
    GETextureDescription description;

    description.mVolatility = 1;
    description.mMipLevelsToDrop = 0;
    description.mFrameFormat = 0;
    description.mPixelDepth = DAT_00918ea8.mValues.mTextureBitDepth;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;
    mArrowTexture = gTextureManager->LoadTexture(name, description);
    if (mArrowTexture != NULL) {
        mArrowTexture->Reference();
        mArrowTexture->SetStageAlphaMode(kStageTexture, kAllStages);
        mArrowTexture->SetStageColorMode(kStageTexture, kAllStages);
        mArrowTexture->SetStageMinFilterMode(kFilterLinear, kAllStages);
        mArrowTexture->SetStageMagFilterMode(kFilterLinear, kAllStages);
        mArrowTexture->SetStageMipFilterMode(kFilterLinear, kAllStages);
        mArrowTexture->SetStageMipMapBias(-1.0f, kAllStages);
        mArrowTexture->SetStageTextureAddressingMode(kAddressingClamp, kAllStages);
    }
}

S32 EEUICCommandUnits::MouseMove(const GE2DPoint &location)
{
    GE3DPoint front;
    GE3DPoint rear;
    GE3DPoint start;
    GE3DPoint end;
    GE3DPoint place;
    GE3DLine line;
    float way;
#ifdef PORT
    float farEnough = LookGetPlainWidth(DAT_009197a4->GetWidth(), DAT_009197a4->GetHeight()) * kFarEnough;
#else
    float farEnough = DAT_009197a4->GetWidth() * kFarEnough;
#endif
    float distance = location.DistanceToSquared(mStart);
    KEPT scale = 1.0f / DAT_008d2768.GetHalfWidth();

    front.SetX((location.GetX() - DAT_008d2768.GetXCenter()) * scale);
    front.SetY(-((location.GetY() - DAT_008d2768.GetYCenter()) * scale));
    front.SetZ(0.0f);
    rear.SetX(front.GetX());
    rear.SetY(front.GetY());
    rear.SetZ(1.0f);
    if (!DAT_00918ea8.mValues.mUnknown5b5) {
        DAT_008d2768.DenormalizePerspectivePoint(
            front, DAT_008d2768.GetFrontClippingDistance(), start);
        DAT_008d2768.DenormalizePerspectivePoint(
            rear, DAT_008d2768.GetRearClippingDistance(), end);
    } else {
        DAT_008d2768.DenormalizeOrthographicPoint(front, start);
        DAT_008d2768.DenormalizeOrthographicPoint(rear, end);
    }
    line.Define(start, end);
    line.SolveForZ(mPlace.GetZ(), way, place);
    if (mCanFace && !mShouldFace)
        mShouldFace = distance > farEnough * farEnough;
    if (mShouldFace)
        mYaw = FUN_0064138b(mPlace, place);
    return 0;
}

S32 EEUICCommandUnits::MouseRButtonUp()
{
    GE2DPoint center;
    GE3DPoint from;
    GE3DPoint location;
    GERectangle units;
    RTSTile *tile;
    U32 flags = gISKeyboard->GetModifierState();
    bool wasDragged = mShouldFace;
    bool isOnMap = FUN_0066326e(mStart, tile, location, true);

    if (mCanFace && !mShouldFace) {
        EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection->FUN_005f6377(units);
        units.GetCenter(center);
        from.SetX(center.GetX());
        from.SetY(center.GetY());
        from.SetZ(mPlace.GetZ());
        mYaw = FUN_0064138b(from, mPlace);
        mShouldFace = true;
    }
    mClick->FUN_00403cf1(location.GetX(), location.GetY(), isOnMap, flags, mShouldFace, mYaw, wasDragged);
    SetDisplayMode(kDisplayHidden);
    ReleaseCapturedMouse();
    return 0;
}

void EEUICCommandUnits::FUN_00641c7f(const GE2DPoint &mouse)
{
    EESelectedGroup *selection = EEWorld::DAT_00918300.GetOwnPlayer()->mPredictedSelection;
    U32 flags = gISKeyboard->GetModifierState();
    U32 count = selection->FUN_0055d82a();
    bool canFace = false;
    RTSTile *tile;

    if (FUN_0066326e(mouse, tile, mPlace, true)) {
        for (U32 i = 0; i < count && !canFace; i++) {
            S32 classType = selection->FUN_0055d81b(i)->mClass->mClassType;

            if (classType == kClassNaval || classType == kClassLand || classType == kClassLandCitizen
                || classType == kClassHelicopter || classType == kClassSubmergedNaval || classType == kClassLandPriest
                || classType == kClassNavalPriest || classType == kClassNavalCitizen || classType == kClassLand8
                || classType == kClassLand15 || classType == kClassLandMilitaryHero || classType == kClassLandTransport
                || classType == kClassHelicopterTransport || classType == kClassNavalTransport
#ifdef PORT
                || classType == kClassHelicopterPriest || classType == kClassNavalBuilding
                || classType == kClassCapitalShip || classType == kClassSpaceTransport || classType == kClassSpaceCarrier)
#else
                || classType == kClassHelicopterPriest || classType == kClassNavalBuilding)
#endif
                canFace = true;
            else
                canFace = false;
        }
        mShouldFace = false;
        mCanFace = canFace;
        mStart = mouse;
        SetRectangle(GERectangle(mouse, mouse));
        CaptureKeyboard();
        CaptureMouse();
        ReleaseCapturedKeyboard();
        UpdateMouse(mouse);
        SetDisplayMode(kDisplayShown);
    } else
        mClick->FUN_00403cf1(0.0f, 0.0f, false, flags, false, 0.0f, false);
}

#ifdef PORT
// as small as the constructor makes it, and not the world's size: it's always dirty, and what is under it with it
void EEUICCommandUnits::StretchPictures(float, float)
{
    SetRectangle(GERectangle(DAT_00919470.GetViewRectangle().GetTopLeft(), 2.0f, 2.0f));
}
#endif
