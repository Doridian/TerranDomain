// GEViewport: the camera, and how what it sees comes onto the screen (lle's
// exports). The camera looks along its y, x is to the right and z up; on the
// screen, y is up and z is the depth.
#ifndef LLE_GEVIEWPORT_H
#define LLE_GEVIEWPORT_H

#include "GERectangle.h"
#include "GETransformation.h"

#include <vector>

class LLE_API GEViewport {
public:
    GEViewport();
    GEViewport(const GERectangle &viewRectangle, const GERectangle &orthographicRectangle,
               const GETransformation &camera, float frontClippingDistance, float rearClippingDistance,
               float fieldOfView);
    ~GEViewport() {}

    GEViewport &operator=(const GEViewport &other);

    // from what the camera sees to the screen, from -1 to 1, and back. They
    // give the w to divide by, or take it; nothing is divided here
    void NormalizeOrthographicCameraPoint(const GE3DPoint &point, GE3DPoint &result, float &w)
    {
        result.SetX(mOrthographicScale * point.GetX());
        result.SetY(mOrthographicScale * point.GetZ());
        result.SetZ(mOrthographicDepthScale * point.GetY() + mOrthographicDepthOffset);
        w = 1.0f;
    }
    void NormalizePerspectiveCameraPoint(const GE3DPoint &point, GE3DPoint &result, float &w)
    {
        result.SetX(mPerspectiveScale * point.GetX());
        result.SetY(mPerspectiveScale * point.GetZ());
        result.SetZ(mPerspectiveDepthScale * point.GetY() + mPerspectiveDepthOffset);
        w = point.GetY();
    }
    void DenormalizeOrthographicPoint(const GE3DPoint &point, GE3DPoint &result) const
    {
        mOrthographicDenormalization.Apply(point, result);
    }
    void DenormalizePerspectivePoint(const GE3DPoint &point, float w, GE3DPoint &result) const
    {
        GE3DPoint scaled(point.GetX() * w, point.GetY() * w, point.GetZ() * w);
        mPerspectiveDenormalization.Apply(scaled, result);
    }

    // six planes that look outwards: front, rear, left, right, top and bottom;
    // eight points: the left top, right top, left bottom and right bottom, each
    // at the front and the rear
    void GetFrustrumWorldPlanes(std::vector<GE3DPlane> &planes, bool orthographic) const
    {
        GetFrustrumWorldPlanes(mViewRectangle, planes, orthographic);
    }
    void GetFrustrumWorldPlanes(const GERectangle &rectangle, std::vector<GE3DPlane> &planes, bool orthographic) const;
    void GetFrustrumWorldPoints(std::vector<GE3DPoint> &points, bool orthographic) const
    {
        GetFrustrumWorldPoints(mViewRectangle, points, orthographic);
    }
    void GetFrustrumWorldPoints(const GERectangle &rectangle, std::vector<GE3DPoint> &points, bool orthographic) const;

    const GERectangle &GetOrthographicRectangle() const { return mOrthographicRectangle; }
    const GERectangle &GetViewRectangle() const { return mViewRectangle; }
    // in the camera's space
    const GE3DPlane &GetFrontPlane() const { return mFrontPlane; }
    const GE3DPlane &GetRearPlane() const { return mRearPlane; }
    const GE3DPlane &GetLeftPlane() const { return mLeftPlane; }
    const GE3DPlane &GetRightPlane() const { return mRightPlane; }
    const GE3DPlane &GetTopPlane() const { return mTopPlane; }
    const GE3DPlane &GetBottomPlane() const { return mBottomPlane; }
    const GETransformation &GetCamera() const { return mCamera; }
    const GETransformation &GetCameraInverse() const { return mCameraInverse; }
    const GEVector &GetCameraLookAtVector() const { return mCameraLookAtVector; }
    const GETransformation &GetOrthographicProjection() const { return mOrthographicProjection; }
    const GETransformation &GetPerspectiveProjection() const { return mPerspectiveProjection; }
    float GetAspectRatioMultiplier() const { return mAspectRatioMultiplier; }
    void GetDepthRange(float &nearest, float &farthest) const { nearest = mNearestDepth; farthest = mFarthestDepth; }
    float GetFieldOfView() const { return mFieldOfView; }
    float GetFieldOfViewMultiplier() const { return mFieldOfViewMultiplier; }
    float GetFrontClippingDistance() const { return mFrontClippingDistance; }
    float GetRearClippingDistance() const { return mRearClippingDistance; }
    float GetHalfHeight() const { return mHalfHeight; }
    float GetHalfWidth() const { return mHalfWidth; }
    float GetXCenter() const { return mXCenter; }
    float GetYCenter() const { return mYCenter; }
    float GetYClippingPlane() const { return mYClippingPlane; }

    void SetCamera(const GETransformation &camera)
    {
        mCamera = camera;
        mCamera.Apply(sLocalLookAtVector, mCameraLookAtVector);
        mCamera.MakeInverse(mCameraInverse);
        ComputeOrthographicMatrix();
        ComputePerspectiveMatrix();
    }
    void SetDepthRange(float nearest, float farthest) { mNearestDepth = nearest; mFarthestDepth = farthest; }
    void SetFieldOfView(float fieldOfView);
    void SetFrontClippingDistance(float distance);      // moves the other when it's not in front of it
    void SetRearClippingDistance(float distance);
    void SetOrthographicRectangle(const GERectangle &rectangle)
    {
        mOrthographicRectangle = rectangle;
        ComputeOrthographicMatrix();
    }
    void SetViewRectangle(const GERectangle &rectangle);

private:
    void ComputeOrthographicMatrix();
    void ComputePerspectiveMatrix();
    void ComputePlanes();

    GERectangle mOrthographicRectangle;     // in the world's units
    GERectangle mViewRectangle;             // in pixels
    GE3DPlane mFrontPlane;
    GE3DPlane mRearPlane;
    GE3DPlane mLeftPlane;
    GE3DPlane mRightPlane;
    GE3DPlane mTopPlane;
    GE3DPlane mBottomPlane;
    GETransformation mCamera;
    GETransformation mCameraInverse;
    GETransformation mOrthographicDenormalization; // the camera after undoing the projection
    GETransformation mPerspectiveDenormalization; // the same
    GETransformation mOrthographicProjection;
    GETransformation mPerspectiveProjection;
    GEVector mCameraLookAtVector;
    float mOrthographicScale;
    float mOrthographicDepthScale;
    float mOrthographicDepthOffset;
    float mPerspectiveScale;
    float mPerspectiveDepthScale;
    float mPerspectiveDepthOffset;
    float mAspectRatio;                         // the view rectangle's width by its height
    float mAspectRatioMultiplier;
    float mFieldOfView;                         // across, in radians
    float mFieldOfViewMultiplier;               // the tangent of half of it
    float mFrontClippingDistance;
    float mHalfHeight;
    float mHalfWidth;
    float mRearClippingDistance;
    float mXCenter;
    float mYCenter;
    float mYClippingPlane;                      // half the height by half the width
    float mNearestDepth;
    float mFarthestDepth;

    static GEVector sLocalLookAtVector;
};

ASSERT_SIZE(GEViewport, 0x288);

#endif
