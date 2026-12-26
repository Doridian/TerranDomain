#include "GERasterizer.h"

#include "ErrorSystem.h"
#include "GEFontBitmap.h"
#include "GEPhysicalModel.h"
#include "TSScheduler.h"

std::vector<GERasterizer *> GERasterizer::sRasterizers;
std::vector<GERasterizer::TransformStack> GERasterizer::sTransformStack;
GERasterizer *GERasterizer::sActiveRasterizer = 0;

GERasterizer::GERasterizer(const UString &name)
    : mAmbientColor(1.0f, 1.0f, 1.0f), mComputedAmbientColor(1.0f, 1.0f, 1.0f), mName(name)
{
    ES_VERIFY_AT(ES_SOURCE("Graphics Engine\\GERasterizer.cpp"), 46,
                 TSScheduler::CreateCriticalSection(this->mDrawingAccess) == keseOK);
    mFont = new GEFont("Arial Bold", 9, 0, kFontQualityAntiAliased);
    mText = new GEText(mFont);
    mText->SetAlignment(0);
    mText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mText->SetBgColor(GEColor(0.0f, 0.0f, 0.0f));
    mText->SetFont(mFont);
    mText->SetIsTransparent(false);
    mText->SetLocation(0.0f, 0.0f);
    mIsActivated = false;
    mWaterRipple1 = 0.0f;
    mIsPolyAreaProfiling = false;
    mCulling = kCullCounterclockwise;
    mScreenID = 1;
    mWaterRipple2 = 0.0f;
    mWaterRipple3 = 0.0f;
}

GERasterizer::~GERasterizer()
{
    mFont->Dereference();
    delete mText;
    TSScheduler::DestroyCriticalSection(mDrawingAccess);
}

S32 GERasterizer::Activate()
{
    S32 result = ActivateRasterizer();
    mIsActivated = result == keseOK;
    sActiveRasterizer = mIsActivated ? this : 0;
    return result;
}

S32 GERasterizer::AddValidScreen(GEScreen *screen)
{
    mScreens.push_back(new Screen(screen));
    return keseOK;
}

S32 GERasterizer::CreateFontBitmap(GEFont *font, U32 screen)
{
    new GEFontBitmap(this, font, screen);
    return keseOK;
}

S32 GERasterizer::Deactivate()
{
    for (U32 i = 0; i < mScreens.size(); i++)
        delete mScreens[i];
    mScreens.clear();
    sActiveRasterizer = 0;
    mIsActivated = false;
    return keseOK;
}

float GERasterizer::GetPixelSize(GEModel *model, GEViewport *viewport, GETransformation &transform, float scale,
                                 bool orthographic)
{
    GE3DPoint cameraPoint;
    GE3DPoint point;
    float radius;
    float left;
    float width;
    float x;
    float w;

    transform.Apply(model->GetCenterPoint(), point);
    viewport->GetCameraInverse().Apply(point, cameraPoint);
    radius = model->GetBoundingRadius(0) * scale;
    x = cameraPoint.GetX();
    cameraPoint.SetX(x - radius);
    if (!orthographic) {
        viewport->NormalizePerspectiveCameraPoint(cameraPoint, point, w);
        left = w != 0.0f ? point.GetX() / w : 0.0f;
        cameraPoint.SetX(x + radius);
        viewport->NormalizePerspectiveCameraPoint(cameraPoint, point, w);
        width = w != 0.0f ? point.GetX() / w - left : 0.0f;
    } else {
        viewport->NormalizeOrthographicCameraPoint(cameraPoint, point, w);
        left = point.GetX();
        cameraPoint.SetX(x + radius);
        viewport->NormalizeOrthographicCameraPoint(cameraPoint, point, w);
        width = point.GetX() - left;
    }
    // from -1 to 1 is the whole width
    return width >= 0.0f ? viewport->GetHalfWidth() * width : viewport->GetHalfWidth() * 2.0f;
}

float GERasterizer::GetPixelSize(const GEPhysicalModel &physicalModel, GEViewport &viewport, bool orthographic)
{
    GE3DPoint cameraPoint;
    float scale = physicalModel.GetScale();
    U32 frame = physicalModel.GetFrame();
    GEModel *model = physicalModel.GetModel();
    GE3DPoint point;
    GETransformation transform(false);
    float radius;
    float left;
    float width;
    float x;
    float w;

    physicalModel.GetLocation().Apply(model->GetInternalTransform(frame), transform);
    if (scale != 1.0f) {
        transform.Scale(scale, scale, scale);
        transform.SetX(physicalModel.GetLocation().GetX());
        transform.SetY(physicalModel.GetLocation().GetY());
        transform.SetZ(physicalModel.GetLocation().GetZ());
    }
    transform.Apply(model->GetCenterPoint(), point);
    viewport.GetCameraInverse().Apply(point, cameraPoint);
    radius = model->GetBoundingRadius(frame) * scale;
    x = cameraPoint.GetX();
    cameraPoint.SetX(x - radius);
    if (!orthographic) {
        viewport.NormalizePerspectiveCameraPoint(cameraPoint, point, w);
        left = w != 0.0f ? point.GetX() / w : 0.0f;
        cameraPoint.SetX(x + radius);
        viewport.NormalizePerspectiveCameraPoint(cameraPoint, point, w);
        width = w != 0.0f ? point.GetX() / w - left : 0.0f;
    } else {
        viewport.NormalizeOrthographicCameraPoint(cameraPoint, point, w);
        left = point.GetX();
        cameraPoint.SetX(x + radius);
        viewport.NormalizeOrthographicCameraPoint(cameraPoint, point, w);
        width = point.GetX() - left;
    }
    // from -1 to 1 is the whole width
    return width >= 0.0f ? viewport.GetHalfWidth() * width : viewport.GetHalfWidth() * 2.0f;
}

void GERasterizer::IsOrthographicModelVisible(GEModel *model, GEViewport *viewport, GETransformation &transform,
                                              bool &isVisible, bool &isClipped)
{
    float front;
    float rear;
    GERectangle rectangle;
    GEBoundingBox box;
    GETransformation cameraTransform(false);
    float scale;
    float top;
    float bottom;
    float left;
    float right;

    front = viewport->GetFrontClippingDistance();
    rear = viewport->GetRearClippingDistance();
    isVisible = true;
    isClipped = false;
    viewport->GetCameraInverse().Apply(transform, cameraTransform);
    model->GetGraphicsBoundingBox().Transform(cameraTransform, box);
    rectangle = viewport->GetOrthographicRectangle();
    left = rectangle.GetLeft();
    right = rectangle.GetRight();
    scale = -viewport->GetYClippingPlane();
    top = rectangle.GetTop() * scale;
    bottom = rectangle.GetBottom() * scale;
    if (box.GetTopRightBack().GetY() >= front) {
        if (box.GetBottomLeftFront().GetY() >= front)
            model->SetClipToPlane(kClipFront, false);
        else {
            model->SetClipToPlane(kClipFront, true);
            isClipped = true;
        }
        if (box.GetBottomLeftFront().GetY() <= rear) {
            if (box.GetTopRightBack().GetY() <= rear)
                model->SetClipToPlane(kClipRear, false);
            else {
                model->SetClipToPlane(kClipRear, true);
                isClipped = true;
            }
            if (box.GetTopRightBack().GetX() >= left) {
                if (box.GetBottomLeftFront().GetX() >= left)
                    model->SetClipToPlane(kClipLeft, false);
                else {
                    model->SetClipToPlane(kClipLeft, true);
                    isClipped = true;
                }
                if (box.GetBottomLeftFront().GetX() <= right) {
                    if (box.GetTopRightBack().GetX() <= right)
                        model->SetClipToPlane(kClipRight, false);
                    else {
                        model->SetClipToPlane(kClipRight, true);
                        isClipped = true;
                    }
                    if (box.GetTopRightBack().GetZ() >= bottom) {
                        if (box.GetBottomLeftFront().GetZ() >= bottom)
                            model->SetClipToPlane(kClipBottom, false);
                        else {
                            model->SetClipToPlane(kClipBottom, true);
                            isClipped = true;
                        }
                        if (box.GetBottomLeftFront().GetZ() <= top) {
                            if (box.GetTopRightBack().GetZ() <= top)
                                model->SetClipToPlane(kClipTop, false);
                            else {
                                model->SetClipToPlane(kClipTop, true);
                                isClipped = true;
                            }
                        } else
                            isVisible = false;
                    } else
                        isVisible = false;
                } else
                    isVisible = false;
            } else
                isVisible = false;
        } else
            isVisible = false;
    } else
        isVisible = false;
}

void GERasterizer::IsPerspectiveModelVisible(GEModel *model, float scale, GEViewport *viewport,
                                             GETransformation &transform, bool &isVisible, bool &isClipped)
{
    GE3DPoint cameraPoint;
    GE3DPoint point;
    GEVector leftNormal = viewport->GetLeftPlane().GetNormal();
    GEVector rightNormal = viewport->GetRightPlane().GetNormal();
    GEVector topNormal = viewport->GetTopPlane().GetNormal();
    GEVector bottomNormal = viewport->GetBottomPlane().GetNormal();
    float radius;

    isVisible = false;
    isClipped = false;
    transform.Apply(model->GetCenterPoint(), point);
    viewport->GetCameraInverse().Apply(point, cameraPoint);
    radius = model->GetGraphicsBoundingRadius() * scale;
    leftNormal.Scale(radius, leftNormal);
    rightNormal.Scale(radius, rightNormal);
    topNormal.Scale(radius, topNormal);
    bottomNormal.Scale(radius, bottomNormal);
    if (cameraPoint.GetY() + radius >= viewport->GetFrontClippingDistance()
        && cameraPoint.GetY() - radius <= viewport->GetRearClippingDistance()) {
        bool isCut;
        U32 cutCount;

        cameraPoint.Add(leftNormal, point);
        if (!viewport->GetLeftPlane().IsPointOnOrAbovePlane(point))
            return;
        cameraPoint.Add(rightNormal, point);
        if (!viewport->GetRightPlane().IsPointOnOrAbovePlane(point))
            return;
        cameraPoint.Add(topNormal, point);
        if (!viewport->GetTopPlane().IsPointOnOrAbovePlane(point))
            return;
        cameraPoint.Add(bottomNormal, point);
        if (!viewport->GetBottomPlane().IsPointOnOrAbovePlane(point))
            return;
        isVisible = true;
        isCut = cameraPoint.GetY() - radius < viewport->GetFrontClippingDistance();
        model->SetClipToPlane(kClipFront, isCut);
        cutCount = isCut;
        isCut = cameraPoint.GetY() + radius > viewport->GetRearClippingDistance();
        model->SetClipToPlane(kClipRear, isCut);
        cutCount += isCut;
        cameraPoint.Subtract(leftNormal, point);
        isCut = viewport->GetLeftPlane().IsPointOnOrBelowPlane(point);
        model->SetClipToPlane(kClipLeft, isCut);
        cutCount += isCut;
        cameraPoint.Subtract(rightNormal, point);
        isCut = viewport->GetRightPlane().IsPointOnOrBelowPlane(point);
        model->SetClipToPlane(kClipRight, isCut);
        cutCount += isCut;
        cameraPoint.Subtract(topNormal, point);
        isCut = viewport->GetTopPlane().IsPointOnOrBelowPlane(point);
        model->SetClipToPlane(kClipTop, isCut);
        cutCount += isCut;
        cameraPoint.Subtract(bottomNormal, point);
        isCut = viewport->GetBottomPlane().IsPointOnOrBelowPlane(point);
        model->SetClipToPlane(kClipBottom, isCut);
        cutCount += isCut;
        isClipped = cutCount != 0;
    }
}

void GERasterizer::SetAlphaTesting(U32 state, U32 screen)
{
    mScreens[screen]->mAlphaTesting = state;
}

void GERasterizer::SetAlphaTestingCompareState(U32 state, U32 screen)
{
    mScreens[screen]->mAlphaTestingCompareState = state;
}

void GERasterizer::SetAlphaTestingRefValue(float value, U32 screen)
{
    mScreens[screen]->mAlphaTestingRefValue = value;
}

void GERasterizer::SetAmbientColor(const GEColor &color, U32 screen)
{
    mAmbientColor = color;
    mComputedAmbientColor.SetRed(color.GetRed() * mAmbientIntensity);
    mComputedAmbientColor.SetGreen(color.GetGreen() * mAmbientIntensity);
    mComputedAmbientColor.SetBlue(color.GetBlue() * mAmbientIntensity);
}

void GERasterizer::SetAmbientIntensity(float intensity, U32 screen)
{
    mAmbientIntensity = intensity;
    mComputedAmbientColor.SetRed(mAmbientColor.GetRed() * intensity);
    mComputedAmbientColor.SetGreen(mAmbientColor.GetGreen() * intensity);
    mComputedAmbientColor.SetBlue(mAmbientColor.GetBlue() * intensity);
}

void GERasterizer::SetAntiAliasing(U32 state, U32 screen)
{
    mScreens[screen]->mAntiAliasing = state;
}

void GERasterizer::SetBlending(U32 source, U32 destination, U32 screen)
{
    mScreens[screen]->mBlendingSource = source;
    mScreens[screen]->mBlendingDestination = destination;
}

void GERasterizer::SetColorKeying(U32 state, U32 screen)
{
    mScreens[screen]->mColorKeying = state;
}

void GERasterizer::SetCulling(U32 state)
{
    mCulling = state;
}

void GERasterizer::SetDisplayNoTextureMode(bool isOn, U32 screen)
{
}

void GERasterizer::SetDisplayOverdrawMode(bool isOn, U32 screen)
{
}

void GERasterizer::SetDithering(U32 state, U32 screen)
{
    mScreens[screen]->mDithering = state;
}

void GERasterizer::SetDrawStyle(U32 style, U32 screen)
{
    mScreens[screen]->mDrawStyle = style;
}

void GERasterizer::SetFog(U32 state, U32 screen)
{
    mScreens[screen]->mFog = state;
}

void GERasterizer::SetFogColor(const GEColor &color, U32 screen)
{
    mScreens[screen]->mFogAttributes.mColor = color;
}

void GERasterizer::SetFogRange(float start, float end, U32 screen)
{
    mScreens[screen]->mFogAttributes.mStart = start;
    mScreens[screen]->mFogAttributes.mEnd = end;
    mScreens[screen]->mFogAttributes.mInverseRange = 1.0f / (end - start);
}

void GERasterizer::SetFogType(U32 type, U32 screen)
{
    mScreens[screen]->mFogAttributes.mType = type;
}

void GERasterizer::SetFogValue(float value, U32 screen)
{
    mScreens[screen]->mFogAttributes.mValue = value;
}

void GERasterizer::SetLighting(U32 state, U32 screen)
{
    mScreens[screen]->mLighting = state;
}

void GERasterizer::SetProjectionMode(U32 mode, U32 screen)
{
    mScreens[screen]->mProjectionMode = mode;
}

void GERasterizer::SetShading(U32 shading, U32 screen)
{
    mScreens[screen]->mShading = shading;
}

void GERasterizer::SetShadingColorSource(U32 source, U32 screen)
{
    mScreens[screen]->mShadingColorSource = source;
}

void GERasterizer::SetSpecular(U32 state, U32 screen)
{
    mScreens[screen]->mSpecular = state;
}

void GERasterizer::SetViewport(const GEViewport &viewport, U32 screen)
{
    GEViewport &target = *mScreens[screen];
    target = viewport;
}

void GERasterizer::SetWaitForVSync(bool waitForVSync, U32 screen)
{
    mScreens[screen]->mWaitForVSync = waitForVSync;
}

void GERasterizer::SetZBuffer(U32 state, U32 screen)
{
    mScreens[screen]->mZBuffer = state;
}

void GERasterizer::SetZCompare(U32 state, U32 screen)
{
    mScreens[screen]->mZCompare = state;
}

GERasterizer::Screen::Screen(GEScreen *screen)
{
    mDrawnPolyArea = 0.0f;
    mScreen = screen;
    mDrawnPolyAreaPerFrame = 0.0f;
    mPrimarySurface = 0;
    mSecondarySurface = 0;
    mDrawnPolyAreaPerSecond = 0.0f;
    mRenderTarget = 0;
    mTexture = 0;
    mWindow = 0;
    mDrawnPolysPerFrame = 0.0f;
    mDrawnPolyCount = 0;
    mFrameCount = 0;
    mScenePolyCount = 0;
    mDrawnPolysPerSecond = 0.0f;
    mTime = 0;
    mTextureChangeCount = 0;
    mIsTextured = false;
    mFramesPerSecond = 0.0f;
    mIsActivated = false;
    mWaitForVSync = true;
    mScenePolysPerFrame = 0.0f;
    mScenePolysPerSecond = 0.0f;
    mTextureChangesPerFrame = 0.0f;
}

GERasterizer::Screen::~Screen()
{
    if (mPrimarySurface != 0)
        mPrimarySurface->Dereference();
    if (mSecondarySurface != 0)
        mSecondarySurface->Dereference();
    if (mRenderTarget != 0)
        mRenderTarget->Dereference();
    if (mTexture != 0)
        mTexture->Dereference();
}

GESurface *GERasterizer::GetPrimarySurface(U32 screen) const
{
    return mScreens[screen]->mPrimarySurface;
}
