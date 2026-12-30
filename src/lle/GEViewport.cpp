#include "GEViewport.h"
#include "../common/Spend.h"

GEVector GEViewport::sLocalLookAtVector(0.0f, 1.0f, 0.0f);

GEViewport::GEViewport()
{
    mCamera.Apply(sLocalLookAtVector, mCameraLookAtVector);
    mFrontClippingDistance = 1.0f;
    mRearClippingDistance = 10.0f;
    mFieldOfView = kUMHalfPi;
    mOrthographicScale = 0.0f;
    mOrthographicDepthScale = 0.0f;
    mOrthographicDepthOffset = 0.0f;
    mPerspectiveScale = 0.0f;
    mPerspectiveDepthScale = 0.0f;
    mPerspectiveDepthOffset = 0.0f;
    mAspectRatio = 1.0f;
    mAspectRatioMultiplier = 1.0f;
    mFieldOfViewMultiplier = 1.0f;
    mHalfWidth = 0.0f;
    mHalfHeight = 0.0f;
    mXCenter = 0.0f;
    mYCenter = 0.0f;
    mYClippingPlane = 1.0f;
    mNearestDepth = 0.0f;
    mFarthestDepth = 1.0f;
}

GEViewport::GEViewport(const GERectangle &rectangle, const GERectangle &orthographicRectangle,
                       const GETransformation &camera, float frontClippingDistance, float rearClippingDistance,
                       float fieldOfView)
    : mViewRectangle(rectangle), mCamera(camera)
{
    camera.Apply(sLocalLookAtVector, mCameraLookAtVector);
    mOrthographicRectangle = orthographicRectangle;
    mFrontClippingDistance = frontClippingDistance;
    mRearClippingDistance = rearClippingDistance;
    mFieldOfView = fieldOfView;
    KEPT multiplier = UMTan(fieldOfView * 0.5f);
    mFieldOfViewMultiplier = multiplier;
    mHalfWidth = (rectangle.GetRight() - rectangle.GetLeft()) * 0.5f;
    mHalfHeight = (rectangle.GetBottom() - rectangle.GetTop()) * 0.5f;
    mXCenter = (rectangle.GetLeft() + rectangle.GetRight()) * 0.5f;
    mYCenter = (rectangle.GetTop() + rectangle.GetBottom()) * 0.5f;
    mYClippingPlane = mHalfHeight / mHalfWidth;
    if (rectangle.GetTop() != rectangle.GetBottom())
        mAspectRatio = (rectangle.GetRight() - rectangle.GetLeft()) / (rectangle.GetBottom() - rectangle.GetTop());
    else
        mAspectRatio = 1.0f;
    mAspectRatioMultiplier = mAspectRatio / multiplier;
    mNearestDepth = 0.0f;
    mFarthestDepth = 1.0f;
    ComputeOrthographicMatrix();
    ComputePerspectiveMatrix();
    ComputePlanes();
}

GEViewport &GEViewport::operator=(const GEViewport &other)
{
    mOrthographicRectangle = other.mOrthographicRectangle;
    mViewRectangle = other.mViewRectangle;
    mFrontPlane = other.mFrontPlane;
    mRearPlane = other.mRearPlane;
    mBottomPlane = other.mBottomPlane;
    mLeftPlane = other.mLeftPlane;
    mRightPlane = other.mRightPlane;
    mTopPlane = other.mTopPlane;
    mCamera = other.mCamera;
    mCameraInverse = other.mCameraInverse;
    mOrthographicDenormalization = other.mOrthographicDenormalization;
    mPerspectiveDenormalization = other.mPerspectiveDenormalization;
    mOrthographicProjection = other.mOrthographicProjection;
    mPerspectiveProjection = other.mPerspectiveProjection;
    mCameraLookAtVector = other.mCameraLookAtVector;
    mOrthographicScale = other.mOrthographicScale;
    mOrthographicDepthScale = other.mOrthographicDepthScale;
    mOrthographicDepthOffset = other.mOrthographicDepthOffset;
    mPerspectiveScale = other.mPerspectiveScale;
    mPerspectiveDepthScale = other.mPerspectiveDepthScale;
    mPerspectiveDepthOffset = other.mPerspectiveDepthOffset;
    mAspectRatio = other.mAspectRatio;
    mAspectRatioMultiplier = other.mAspectRatioMultiplier;
    mFieldOfView = other.mFieldOfView;
    mFieldOfViewMultiplier = other.mFieldOfViewMultiplier;
    mFrontClippingDistance = other.mFrontClippingDistance;
    mHalfHeight = other.mHalfHeight;
    mHalfWidth = other.mHalfWidth;
    mRearClippingDistance = other.mRearClippingDistance;
    mXCenter = other.mXCenter;
    mYCenter = other.mYCenter;
    mYClippingPlane = other.mYClippingPlane;
    mNearestDepth = other.mNearestDepth;
    mFarthestDepth = other.mFarthestDepth;
    return *this;
}

void GEViewport::ComputeOrthographicMatrix()
{
    if (mRearClippingDistance == 0.0f)
        return;

    KEPT depthScale = 1.0f / (mRearClippingDistance - mFrontClippingDistance);
    mOrthographicScale = mOrthographicRectangle.GetRight() != mOrthographicRectangle.GetLeft()
        ? 2.0f / (mOrthographicRectangle.GetRight() - mOrthographicRectangle.GetLeft()) : 2.0f;
    KEPT scale = depthScale;
    mOrthographicDepthScale = scale;
    mOrthographicDepthOffset = -(depthScale * mFrontClippingDistance);

    KEPT halfWidth = (mOrthographicRectangle.GetRight() - mOrthographicRectangle.GetLeft()) * 0.5f;
    float height = mRearClippingDistance - mFrontClippingDistance;
    mOrthographicDenormalization.SetElement(0, 0, mCamera.GetElement(0, 0) * halfWidth);
    mOrthographicDenormalization.SetElement(0, 1, mCamera.GetElement(0, 2) * halfWidth);
    mOrthographicDenormalization.SetElement(0, 2, mCamera.GetElement(0, 1) * height);
    mOrthographicDenormalization.SetElement(0, 3, mCamera.GetElement(0, 1) * mFrontClippingDistance + mCamera.GetElement(0, 3));
    mOrthographicDenormalization.SetElement(1, 0, mCamera.GetElement(1, 0) * halfWidth);
    mOrthographicDenormalization.SetElement(1, 1, mCamera.GetElement(1, 2) * halfWidth);
    mOrthographicDenormalization.SetElement(1, 2, mCamera.GetElement(1, 1) * height);
    mOrthographicDenormalization.SetElement(1, 3, mCamera.GetElement(1, 1) * mFrontClippingDistance + mCamera.GetElement(1, 3));
    mOrthographicDenormalization.SetElement(2, 0, mCamera.GetElement(2, 0) * halfWidth);
    mOrthographicDenormalization.SetElement(2, 1, mCamera.GetElement(2, 2) * halfWidth);
    mOrthographicDenormalization.SetElement(2, 2, mCamera.GetElement(2, 1) * height);
    mOrthographicDenormalization.SetElement(2, 3, mCamera.GetElement(2, 1) * mFrontClippingDistance + mCamera.GetElement(2, 3));

    mOrthographicProjection.SetElement(0, 0, mOrthographicScale);
    mOrthographicProjection.SetElement(0, 1, 0.0f);
    mOrthographicProjection.SetElement(0, 2, 0.0f);
    mOrthographicProjection.SetElement(0, 3, 0.0f);
    mOrthographicProjection.SetElement(1, 0, 0.0f);
    mOrthographicProjection.SetElement(1, 1, mOrthographicScale / mYClippingPlane);
    mOrthographicProjection.SetElement(1, 2, 0.0f);
    mOrthographicProjection.SetElement(1, 3, 0.0f);
    mOrthographicProjection.SetElement(2, 0, 0.0f);
    mOrthographicProjection.SetElement(2, 1, 0.0f);
    mOrthographicProjection.SetElement(2, 2, mOrthographicDepthScale);
    mOrthographicProjection.SetElement(2, 3, mOrthographicDepthOffset);
    mOrthographicProjection.SetElement(3, 0, 0.0f);
    mOrthographicProjection.SetElement(3, 1, 0.0f);
    mOrthographicProjection.SetElement(3, 2, 0.0f);
    mOrthographicProjection.SetElement(3, 3, 1.0f);
}

void GEViewport::ComputePerspectiveMatrix()
{
    if (mRearClippingDistance == 0.0f)
        return;

    KEPT perspectiveScale = 1.0f / UMTan(mFieldOfView * 0.5f);
    mPerspectiveScale = perspectiveScale;
    KEPT depth = mRearClippingDistance - mFrontClippingDistance;
    KEPT depthScale = mRearClippingDistance / depth;
    mPerspectiveDepthScale = depthScale;
    mPerspectiveDepthOffset = -(depthScale * mFrontClippingDistance);

    KEPT width = 1.0f / perspectiveScale;
    KEPT relativeDepth = (float)depth / mRearClippingDistance;
    mPerspectiveDenormalization.SetElement(0, 0, mCamera.GetElement(0, 0) * width);
    mPerspectiveDenormalization.SetElement(0, 1, mCamera.GetElement(0, 2) * width);
    mPerspectiveDenormalization.SetElement(0, 2, mCamera.GetElement(0, 1) * relativeDepth);
    mPerspectiveDenormalization.SetElement(0, 3, mCamera.GetElement(0, 1) * mFrontClippingDistance + mCamera.GetElement(0, 3));
    mPerspectiveDenormalization.SetElement(1, 0, mCamera.GetElement(1, 0) * width);
    mPerspectiveDenormalization.SetElement(1, 1, mCamera.GetElement(1, 2) * width);
    mPerspectiveDenormalization.SetElement(1, 2, mCamera.GetElement(1, 1) * relativeDepth);
    mPerspectiveDenormalization.SetElement(1, 3, mCamera.GetElement(1, 1) * mFrontClippingDistance + mCamera.GetElement(1, 3));
    mPerspectiveDenormalization.SetElement(2, 0, mCamera.GetElement(2, 0) * width);
    mPerspectiveDenormalization.SetElement(2, 1, mCamera.GetElement(2, 2) * width);
    mPerspectiveDenormalization.SetElement(2, 2, mCamera.GetElement(2, 1) * relativeDepth);
    mPerspectiveDenormalization.SetElement(2, 3, mCamera.GetElement(2, 1) * mFrontClippingDistance + mCamera.GetElement(2, 3));

    mPerspectiveProjection.SetElement(0, 0, mPerspectiveScale);
    mPerspectiveProjection.SetElement(0, 1, 0.0f);
    mPerspectiveProjection.SetElement(0, 2, 0.0f);
    mPerspectiveProjection.SetElement(0, 3, 0.0f);
    mPerspectiveProjection.SetElement(1, 0, 0.0f);
    mPerspectiveProjection.SetElement(1, 1, mAspectRatioMultiplier);
    mPerspectiveProjection.SetElement(1, 2, 0.0f);
    mPerspectiveProjection.SetElement(1, 3, 0.0f);
    mPerspectiveProjection.SetElement(2, 0, 0.0f);
    mPerspectiveProjection.SetElement(2, 1, 0.0f);
    mPerspectiveProjection.SetElement(2, 2, mPerspectiveDepthScale);
    mPerspectiveProjection.SetElement(2, 3, mPerspectiveDepthOffset);
    mPerspectiveProjection.SetElement(3, 0, 0.0f);
    mPerspectiveProjection.SetElement(3, 1, 0.0f);
    mPerspectiveProjection.SetElement(3, 2, 1.0f);
    mPerspectiveProjection.SetElement(3, 3, 0.0f);
}

void GEViewport::ComputePlanes()
{
    GE3DPoint point;
    GEVector normal;
    float angle = mFieldOfView * 0.5f;

    point.SetY(mFrontClippingDistance);
    normal.SetY(1.0f);
    mFrontPlane.Define(point, normal);
    point.SetY(mRearClippingDistance);
    normal.SetY(-1.0f);
    mRearPlane.Define(point, normal);

    point.SetY(0.0f);
    normal.SetX(UMCos(angle));
    normal.SetY(UMSin(angle));
    normal.Normalize();
    mLeftPlane.Define(point, normal);
    normal.SetX(-normal.GetX());
    mRightPlane.Define(point, normal);

    float halfHeight = mHalfHeight;
    float halfWidth = mHalfWidth;
    angle = UMArcTan(UMTan(mFieldOfView * 0.5f) * (halfHeight - 1.0f) / (halfWidth - 1.0f));
    normal.SetX(0.0f);
    normal.SetY(UMSin(angle));
    normal.SetZ(UMCos(angle));
    normal.Normalize();
    mBottomPlane.Define(point, normal);
    normal.SetZ(-normal.GetZ());
    mTopPlane.Define(point, normal);
}

void GEViewport::GetFrustrumWorldPlanes(const GERectangle &rectangle, std::vector<GE3DPlane> &planes,
                                        bool orthographic) const
{
    std::vector<GE3DPoint> points;

    GetFrustrumWorldPoints(rectangle, points, orthographic);
    planes.resize(6);
    SPEND(1, points.size());  // probably an assertion's remains
    planes[0].Define(points[4], points[2], points[0]);
    planes[1].Define(points[1], points[3], points[5]);
    planes[2].Define(points[0], points[2], points[3]);
    planes[3].Define(points[4], points[5], points[7]);
    planes[4].Define(points[0], points[1], points[4]);
    planes[5].Define(points[6], points[7], points[2]);
}

void GEViewport::GetFrustrumWorldPoints(const GERectangle &rectangle, std::vector<GE3DPoint> &points,
                                        bool orthographic) const
{
    GE3DPoint world;
    GE3DPoint point;
    GERectangle area(rectangle);
    KEPT scale = 1.0f / mHalfWidth;

    if (area.GetRight() - area.GetLeft() <= 2.0f)
        area.SetRight(area.GetLeft() + 2.0f);
    if (area.GetBottom() - area.GetTop() <= 2.0f)
        area.SetBottom(area.GetTop() + 2.0f);
    point.SetX((area.GetLeft() - mXCenter) * scale);
    point.SetY(-(area.GetTop() - mYCenter) * scale);
    point.SetZ(0.0f);
    if (!orthographic) {
        DenormalizePerspectivePoint(point, mFrontClippingDistance, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizePerspectivePoint(point, mRearClippingDistance, world);
        points.push_back(world);
        point.SetX((area.GetRight() - mXCenter) * (float)scale);
        point.SetY(-(area.GetTop() - mYCenter) * (float)scale);
        point.SetZ(0.0f);
        DenormalizePerspectivePoint(point, mFrontClippingDistance, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizePerspectivePoint(point, mRearClippingDistance, world);
        points.push_back(world);
        point.SetX((area.GetLeft() - mXCenter) * (float)scale);
        point.SetY(-(area.GetBottom() - mYCenter) * (float)scale);
        point.SetZ(0.0f);
        DenormalizePerspectivePoint(point, mFrontClippingDistance, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizePerspectivePoint(point, mRearClippingDistance, world);
        points.push_back(world);
        point.SetX((area.GetRight() - mXCenter) * (float)scale);
        point.SetY(-(area.GetBottom() - mYCenter) * (float)scale);
        point.SetZ(0.0f);
        DenormalizePerspectivePoint(point, mFrontClippingDistance, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizePerspectivePoint(point, mRearClippingDistance, world);
        points.push_back(world);
    } else {
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetX((area.GetRight() - mXCenter) * (float)scale);
        point.SetY(-(area.GetTop() - mYCenter) * (float)scale);
        point.SetZ(0.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetX((area.GetLeft() - mXCenter) * (float)scale);
        point.SetY(-(area.GetBottom() - mYCenter) * (float)scale);
        point.SetZ(0.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetX((area.GetRight() - mXCenter) * scale);
        point.SetY(-(area.GetBottom() - mYCenter) * scale);
        point.SetZ(0.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
        point.SetZ(1.0f);
        DenormalizeOrthographicPoint(point, world);
        points.push_back(world);
    }
}

void GEViewport::SetFieldOfView(float fieldOfView)
{
    if (fieldOfView != mFieldOfView) {
        mFieldOfView = fieldOfView;
        KEPT multiplier = UMTan(fieldOfView * 0.5f);
        mFieldOfViewMultiplier = multiplier;
        mAspectRatioMultiplier = mAspectRatio / multiplier;
        ComputePerspectiveMatrix();
        ComputePlanes();
    }
}

void GEViewport::SetFrontClippingDistance(float distance)
{
    if (distance >= mRearClippingDistance)
        mRearClippingDistance = distance + 1.0f;
    mFrontClippingDistance = distance;
    ComputeOrthographicMatrix();
    ComputePerspectiveMatrix();
    ComputePlanes();
}

void GEViewport::SetRearClippingDistance(float distance)
{
    if (distance <= mFrontClippingDistance)
        mFrontClippingDistance = distance * 0.5f;
    mRearClippingDistance = distance;
    ComputeOrthographicMatrix();
    ComputePerspectiveMatrix();
    ComputePlanes();
}

void GEViewport::SetViewRectangle(const GERectangle &rectangle)
{
    if (mViewRectangle != rectangle) {
        mViewRectangle = rectangle;
        mHalfWidth = (rectangle.GetRight() - rectangle.GetLeft()) * 0.5f;
        mHalfHeight = (rectangle.GetBottom() - rectangle.GetTop()) * 0.5f;
        mXCenter = (rectangle.GetLeft() + rectangle.GetRight()) * 0.5f;
        mYCenter = (rectangle.GetTop() + rectangle.GetBottom()) * 0.5f;
        mYClippingPlane = mHalfHeight / mHalfWidth;
        if (rectangle.GetTop() != rectangle.GetBottom())
            mAspectRatio = (rectangle.GetRight() - rectangle.GetLeft()) / (rectangle.GetBottom() - rectangle.GetTop());
        else
            mAspectRatio = 1.0f;
        mAspectRatioMultiplier = mAspectRatio / mFieldOfViewMultiplier;
        ComputePlanes();
    }
}
