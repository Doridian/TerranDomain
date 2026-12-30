#include <vector>       // first: it declares the operators new[] and delete[] that lle has

#include "GEPhysicalModel.h"

#include "GEViewport.h"
#include "UFloat.h"

enum {
    // how closely Intersects looks: the spheres always, then the boxes, then
    // the triangles (our names)
    kDetailSpheres = 0,
    kDetailBoxes = 1
};

GEPhysicalModel::GEPhysicalModel(GEModel *model, const GETransformation &location, float scale)
{
    mModel = model;
    if (mModel != 0)
        mModel->Reference();
    mLocation = location;
    mScale = scale;
    mFrame = 0;
}

GEPhysicalModel::~GEPhysicalModel()
{
    if (mModel != 0)
        mModel->Dereference();
}

GEPhysicalModel &GEPhysicalModel::operator=(const GEPhysicalModel &other)
{
    if (mModel != 0)
        mModel->Dereference();
    mModel = other.mModel;
    if (mModel != 0)
        mModel->Reference();
    mLocation = other.mLocation;
    mScale = other.mScale;
    mFrame = other.mFrame;
    return *this;
}

// A line with a model and those below it. at is the first place found; with
// withinLine, only what's between the line's ends counts.
bool GEPhysicalModel::Intersects(const GETransformation &location, const GEModel *model, U32 frame,
                                 const GE3DLine &line, U32 detail, float &at, bool withinLine) const
{
    GE3DLine opposite;
    GE3DLine toPlace;
    GE3DPlane plane;
    GETransformation transform(false);
    GE3DPoint point;
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;
    GE3DPoint place;
    GEBoundingBox box;
    GEVector side1;
    GEVector side2;
    GEVector normal;
    float toSide;
    float onSide;
    bool intersects = false;
    U32 i;

    if ((mScale < -0.0001f || mScale > 0.0001f) && model != 0) {
        if (model->GetParentModel() == 0) {
            location.Apply(model->GetInternalTransform(frame), transform);
            if (mScale != 1.0f) {
                transform.Scale(mScale);
                transform.SetX(location.GetX());
                transform.SetY(location.GetY());
                transform.SetZ(location.GetZ());
            }
        } else
            location.Apply(model->GetInternalTransform(frame), transform);
        point = model->GetCenterPoint();
        transform.Apply(point, point1);
        intersects = line.Intersects(point1, model->GetBoundingRadius(frame) * mScale, at);
        if (withinLine)
            intersects = intersects && at >= 0.0f && at <= 1.0f;
        if (intersects && detail > kDetailSpheres) {
            model->GetBoundingBox(frame).Transform(transform, box);
            intersects = box.Intersects(line, at);
            if (withinLine)
                intersects = intersects && at >= 0.0f && at <= 1.0f;
            if (intersects && detail > kDetailBoxes) {
                U32 materialCount = model->GetMaterialCount();
                intersects = false;
                for (i = 0; i < materialCount && !intersects; i++) {
                    GEMaterial *material = model->GetMaterial(i);
                    U32 vertex = material->GetVertexStartingIndex();
                    U32 end = material->GetPolygonStartingIndex(0) + material->GetPolygonRangeLength(0);
                    for (U32 j = material->GetPolygonStartingIndex(0); j < end && !intersects; j++) {
                        ((GEModel *)model)->GetVertexArray(frame)->GetPoint(point, ((GEModel *)model)->GetPolygonArray(0)->GetVertexIndex1(j) + vertex);
                        transform.Apply(point, point1);
                        ((GEModel *)model)->GetVertexArray(frame)->GetPoint(point, ((GEModel *)model)->GetPolygonArray(0)->GetVertexIndex2(j) + vertex);
                        transform.Apply(point, point2);
                        ((GEModel *)model)->GetVertexArray(frame)->GetPoint(point, ((GEModel *)model)->GetPolygonArray(0)->GetVertexIndex3(j) + vertex);
                        transform.Apply(point, point3);
                        side1.SetX(point2.GetX() - point1.GetX());
                        side1.SetY(point2.GetY() - point1.GetY());
                        side1.SetZ(point2.GetZ() - point1.GetZ());
                        side2.SetX(point3.GetX() - point1.GetX());
                        side2.SetY(point3.GetY() - point1.GetY());
                        side2.SetZ(point3.GetZ() - point1.GetZ());
                        side1.CrossProduct(side2, normal);
                        plane.Define(point1, normal);
                        intersects = line.Intersects(plane, at);
                        if (intersects) {
                            // in the triangle if the way to it from the first
                            // corner goes on to the side opposite
                            line.GetPointAt(at, place);
                            if (place != point1) {
                                toPlace.Define(point1, place);
                                opposite.Define(point2, point3);
                                intersects = toPlace.Intersects(opposite, toSide, onSide);
                                if (intersects)
                                    intersects = toSide >= 1.0f && onSide >= 0.0f && onSide <= 1.0f;
                            } else
                                intersects = true;
                            if (withinLine)
                                intersects = intersects && at >= 0.0f && at <= 1.0f;
                        }
                    }
                }
            }
        }
        U32 subModelCount = model->GetSubModelCount();
        for (i = 0; i < subModelCount && !intersects; i++)
            intersects = Intersects(transform, model->GetSubModel(i), frame, line, detail, at, withinLine);
    }
    return intersects;
}

// Another model with this one. When they don't touch and withLine is set, its
// line is tried with the other, in its smallest scale, from end to end.
bool GEPhysicalModel::Intersects(const GETransformation &location, const GEModel *model, U32 frame,
                                 const GE3DLine &line, bool withLine, U32 detail, float xScale, float yScale,
                                 float zScale) const
{
    GETransformation transform(false);
    GETransformation inverse(false);
    GE3DPoint position;
    GE3DPoint inversePosition;
    U32 subModelCount = model->GetSubModelCount();
    float at;
    bool intersects = false;

    if ((mScale < -0.0001f || mScale > 0.0001f) && (xScale < -0.0001f || xScale > 0.0001f)
        && (yScale < -0.0001f || yScale > 0.0001f) && (zScale < -0.0001f || zScale > 0.0001f)) {
        if (model->GetParentModel() == 0) {
            location.Apply(model->GetInternalTransform(frame), transform);
            if (xScale != 1.0f || yScale != 1.0f || zScale != 1.0f) {
                transform.Scale(xScale, yScale, zScale);
                transform.SetX(location.GetX());
                transform.SetY(location.GetY());
                transform.SetZ(location.GetZ());
            }
        } else
            location.Apply(model->GetInternalTransform(frame), transform);

        KEPT x = 1.0f / (xScale * xScale);
        KEPT y = 1.0f / (yScale * yScale);
        KEPT z = 1.0f / (zScale * zScale);
        inverse.SetElement(0, 0, transform.GetElement(0, 0) * x);
        inverse.SetElement(0, 1, transform.GetElement(1, 0) * y);
        inverse.SetElement(0, 2, transform.GetElement(2, 0) * z);
        inverse.SetElement(0, 3, 0.0f);
        inverse.SetElement(1, 0, transform.GetElement(0, 1) * x);
        inverse.SetElement(1, 1, transform.GetElement(1, 1) * y);
        inverse.SetElement(1, 2, transform.GetElement(2, 1) * (float)z);
        inverse.SetElement(1, 3, 0.0f);
        inverse.SetElement(2, 0, transform.GetElement(0, 2) * x);
        inverse.SetElement(2, 1, transform.GetElement(1, 2) * (float)y);
        inverse.SetElement(2, 2, transform.GetElement(2, 2) * (float)z);
        inverse.SetElement(2, 3, 0.0f);
        inverse.SetElement(3, 0, 0.0f);
        inverse.SetElement(3, 1, 0.0f);
        inverse.SetElement(3, 2, 0.0f);
        inverse.SetElement(3, 3, 1.0f);
        position.SetX(-transform.GetX());
        position.SetY(-transform.GetY());
        position.SetZ(-transform.GetZ());
        inverse.Apply(position, inversePosition);
        inverse.SetX(inversePosition.GetX());
        inverse.SetY(inversePosition.GetY());
        inverse.SetZ(inversePosition.GetZ());

        KEPT greatest = xScale > yScale ? xScale : yScale;
        if (greatest <= zScale)
            greatest = zScale;
        intersects = Intersects(mLocation, mModel, transform, inverse, greatest, model, frame, detail);
        for (U32 i = 0; !intersects && i < subModelCount; i++)
            intersects = Intersects(transform, model->GetSubModel(i), frame, line, withLine, detail, xScale, yScale,
                                    zScale);
    }
    if (!intersects && withLine && model->GetParentModel() == 0) {
        KEPT least = xScale;
        if (yScale < least)
            least = yScale;
        if (zScale < least)
            least = zScale;
        if (least < -0.0001f || least > 0.0001f) {
            GEPhysicalModel other((GEModel *)model, location, least);
            other.SetFrame(frame);
            intersects = other.Intersects(line, detail, at, true);
        }
    }
    return intersects;
}

// Up to the box around a triangle
static void MakeBox(const GE3DPoint &point1, const GE3DPoint &point2, const GE3DPoint &point3, GEBoundingBox &box)
{
    GE3DPoint least = point1;
    GE3DPoint greatest = point1;

    if (point2.GetX() < least.GetX())
        least.SetX(point2.GetX());
    else if (point2.GetX() > greatest.GetX())
        greatest.SetX(point2.GetX());
    if (point2.GetY() < least.GetY())
        least.SetY(point2.GetY());
    else if (point2.GetY() > greatest.GetY())
        greatest.SetY(point2.GetY());
    if (point2.GetZ() < least.GetZ())
        least.SetZ(point2.GetZ());
    else if (point2.GetZ() > greatest.GetZ())
        greatest.SetZ(point2.GetZ());
    if (point3.GetX() < least.GetX())
        least.SetX(point3.GetX());
    else if (point3.GetX() > greatest.GetX())
        greatest.SetX(point3.GetX());
    if (point3.GetY() < least.GetY())
        least.SetY(point3.GetY());
    else if (point3.GetY() > greatest.GetY())
        greatest.SetY(point3.GetY());
    if (point3.GetZ() < least.GetZ())
        least.SetZ(point3.GetZ());
    else if (point3.GetZ() > greatest.GetZ())
        greatest.SetZ(point3.GetZ());
    box.Define(least, greatest);
}

// how much of the detail is left for comparing triangles with triangles (our
// name)
static const float kQuality = 0.2f;

// This one's model with another's, in the other's space: spheres, boxes, then
// the boxes around the triangles.
bool GEPhysicalModel::Intersects(const GETransformation &location, const GEModel *model,
                                 const GETransformation &otherTransform, const GETransformation &otherInverse,
                                 float otherScale, const GEModel *other, U32 otherFrame, U32 detail) const
{
    std::vector<std::vector<GEBoundingBox> > boxes;     // for each material, the other's triangles'
    GETransformation transform(false);
    GETransformation toOther(false);
    GE3DPoint point;
    GE3DPoint center;
    GE3DPoint otherCenter;
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;
    GE3DPoint moved1;
    GE3DPoint moved2;
    GE3DPoint moved3;
    GEBoundingBox box;
    GEBoundingBox triangleBox;
    U32 frame = mFrame;
    U32 subModelCount = model->GetSubModelCount();
    bool isFirst = true;
    bool intersects;
    U32 i;

    if (model->GetParentModel() == 0) {
        location.Apply(model->GetInternalTransform(frame), transform);
        if (mScale != 1.0f) {
            transform.Scale(mScale);
            transform.SetX(location.GetX());
            transform.SetY(location.GetY());
            transform.SetZ(location.GetZ());
        }
    } else
        location.Apply(model->GetInternalTransform(frame), transform);
    otherInverse.Apply(transform, toOther);
    float radius = model->GetBoundingRadius(frame) * mScale;
    point = model->GetCenterPoint();
    transform.Apply(point, center);
    float otherRadius = other->GetBoundingRadius(otherFrame);
    otherRadius *= otherScale;
    point = other->GetCenterPoint();
    otherTransform.Apply(point, otherCenter);
    float distance = radius + otherRadius;
    intersects = center.DistanceToSquared(otherCenter) <= distance * distance;
    if (intersects && detail > kDetailSpheres) {
        model->GetBoundingBox(frame).Transform(toOther, box);
        intersects = other->GetBoundingBox(otherFrame).Intersects(box);
        if (intersects && detail > kDetailBoxes) {
            // coarse levels, but none of less than 50 triangles
            U32 lod = URound((float)(1.0f - kQuality) * model->GetLODCount());
            if (lod == model->GetLODCount())
                lod = model->GetLODCount() - 1;
            while (lod > 0 && model->GetPolygonCount(lod) < 50)
                lod--;
            U32 otherLOD = URound((float)(1.0f - kQuality) * other->GetLODCount());
            if (otherLOD == other->GetLODCount())
                otherLOD = other->GetLODCount() - 1;
            while (otherLOD > 0 && other->GetPolygonCount(otherLOD) < 50)
                otherLOD--;
            U32 materialCount = model->GetMaterialCount();
            intersects = false;
            for (i = 0; i < materialCount && !intersects; i++) {
                GEMaterial *material = model->GetMaterial(i);
                U32 vertex = material->GetVertexStartingIndex();
                U32 end = material->GetPolygonStartingIndex(lod) + material->GetPolygonRangeLength(lod);
                for (U32 j = material->GetPolygonStartingIndex(lod); j < end && !intersects; j++) {
                    ((GEModel *)model)->GetVertexArray(frame)->GetPoint(point1, ((GEModel *)model)->GetPolygonArray(lod)->GetVertexIndex1(j) + vertex);
                    ((GEModel *)model)->GetVertexArray(frame)->GetPoint(point2, ((GEModel *)model)->GetPolygonArray(lod)->GetVertexIndex2(j) + vertex);
                    ((GEModel *)model)->GetVertexArray(frame)->GetPoint(point3, ((GEModel *)model)->GetPolygonArray(lod)->GetVertexIndex3(j) + vertex);
                    toOther.Apply(point1, moved1);
                    toOther.Apply(point2, moved2);
                    toOther.Apply(point3, moved3);
                    MakeBox(moved1, moved2, moved3, triangleBox);
                    U32 otherMaterialCount = other->GetMaterialCount();
                    if (isFirst)
                        boxes.resize(otherMaterialCount);
                    intersects = false;
                    for (U32 k = 0; k < otherMaterialCount && !intersects; k++) {
                        GEMaterial *otherMaterial = other->GetMaterial(k);
                        U32 otherVertex = otherMaterial->GetVertexStartingIndex();
                        U32 length = otherMaterial->GetPolygonRangeLength(otherLOD);
                        U32 otherEnd = otherMaterial->GetPolygonStartingIndex(otherLOD) + length;
                        if (isFirst)
                            boxes[k].resize(length);
                        U32 index = 0;
                        for (U32 l = otherMaterial->GetPolygonStartingIndex(otherLOD); l < otherEnd && !intersects;
                             l++) {
                            if (isFirst) {
                                ((GEModel *)other)->GetVertexArray(otherFrame)->GetPoint(point1, ((GEModel *)other)->GetPolygonArray(otherLOD)->GetVertexIndex1(l) + otherVertex);
                                ((GEModel *)other)->GetVertexArray(otherFrame)->GetPoint(point2, ((GEModel *)other)->GetPolygonArray(otherLOD)->GetVertexIndex2(l) + otherVertex);
                                ((GEModel *)other)->GetVertexArray(otherFrame)->GetPoint(point3, ((GEModel *)other)->GetPolygonArray(otherLOD)->GetVertexIndex3(l) + otherVertex);
                                MakeBox(point1, point2, point3, boxes[k][index]);
                            }
                            intersects = boxes[k][index].Intersects(triangleBox);
                            index++;
                        }
                    }
                    isFirst = false;
                }
            }
        }
    }
    for (i = 0; !intersects && i < subModelCount; i++)
        intersects = Intersects(transform, model->GetSubModel(i), otherTransform, otherInverse, otherScale, other,
                                otherFrame, detail);
    return intersects;
}

// Whether the viewport shows any of it: its sphere in perspective, or its box
// in the orthographic rectangle.
bool GEPhysicalModel::Intersects(const GEViewport &viewport, bool orthographic) const
{
    GE3DPoint cameraPoint;
    GE3DPoint point;
    GETransformation transform(false);
    GEBoundingBox box;
    GEVector left(viewport.GetLeftPlane().GetNormal());
    GEVector right(viewport.GetRightPlane().GetNormal());
    GEVector top(viewport.GetTopPlane().GetNormal());
    GEVector bottom(viewport.GetBottomPlane().GetNormal());
    GEViewport view(viewport);
    float front = viewport.GetFrontClippingDistance();
    float rear = viewport.GetRearClippingDistance();
    bool intersects = true;

    mLocation.Apply(mModel->GetInternalTransform(mFrame), transform);
    if (mScale != 1.0f) {
        transform.Scale(mScale);
        transform.SetX(mLocation.GetX());
        transform.SetY(mLocation.GetY());
        transform.SetZ(mLocation.GetZ());
    }
    if (!orthographic) {
        transform.Apply(mModel->GetCenterPoint(), point);
        view.GetCameraInverse().Apply(point, cameraPoint);
        KEPT radius = mModel->GetBoundingRadius(mFrame) * mScale;
        left.Scale(radius, left);
        right.Scale(radius, right);
        top.Scale(radius, top);
        bottom.Scale(radius, bottom);
        if (cameraPoint.GetY() + radius < view.GetFrontClippingDistance()
            || cameraPoint.GetY() - radius > view.GetRearClippingDistance())
            intersects = false;
        else {
            cameraPoint.Add(left, point);
            if (!view.GetLeftPlane().IsPointOnOrAbovePlane(point))
                intersects = false;
            else {
                cameraPoint.Add(right, point);
                if (!view.GetRightPlane().IsPointOnOrAbovePlane(point))
                    intersects = false;
                else {
                    cameraPoint.Add(top, point);
                    if (!view.GetTopPlane().IsPointOnOrAbovePlane(point))
                        intersects = false;
                    else {
                        cameraPoint.Add(bottom, point);
                        if (!view.GetBottomPlane().IsPointOnOrAbovePlane(point))
                            intersects = false;
                    }
                }
            }
        }
    } else {
        GETransformation toCamera(false);
        view.GetCameraInverse().Apply(transform, toCamera);
        mModel->GetBoundingBox(mFrame).Transform(toCamera, box);
        float scale = -view.GetYClippingPlane();
        if (box.GetTopRightBack().GetY() < front || box.GetBottomLeftFront().GetY() > rear
            || box.GetTopRightBack().GetX() < view.GetOrthographicRectangle().GetLeft()
            || view.GetOrthographicRectangle().GetRight() < box.GetBottomLeftFront().GetX()
            || box.GetTopRightBack().GetZ() < view.GetOrthographicRectangle().GetBottom() * scale
            || box.GetBottomLeftFront().GetZ() > view.GetOrthographicRectangle().GetTop() * scale)
            intersects = false;
    }
    return intersects;
}

void GEPhysicalModel::SetModel(GEModel *model)
{
    if (mModel != 0)
        mModel->Dereference();
    mModel = model;
    if (model != 0)
        model->Reference();
}
