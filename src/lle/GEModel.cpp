#include "GEModel.h"

#include "ErrorSystem.h"
#include "GEModelManager.h"
#include "GERasterizer.h"

GEModel::GEModel(GEModelManager *manager)
{
    mGraphicsScale = 1.0f;
    mParentModel = 0;
    mOpacity = 1.0f;
    mSubModels = 0;
    mBoundingRadii = 0;
    mFractionalFramePosition = 0.0f;
    mTagPoints = 0;
    mTagPointNames = 0;
    mTextureFilenames = 0;
    mBoundingBoxes = 0;
    mInternalTransforms = 0;
    mPolygonArrays = 0;
    mVertexArrays = 0;
    mGraphicsCurrentFrame = 0;
    mGraphicsNextFrame = 0;
    mPolygonCount = 0;
    mVertexCount = 0;
    mMaterialCount = 0;
    mTagPointCount = 0;
    mManager = manager;
    mLODCount = 1;
}

GEModel::GEModel(U32 polygonCount, U32 vertexCount, U32 materialCount, U32 tagPointCount, U32 frameCount,
                 U32 subModelCount, const UString &name, U32 vertexType, GEModelManager *manager)
{
    FrameMap sharedFrames;

    mGraphicsScale = 1.0f;
    mOpacity = 1.0f;
    mParentModel = 0;
    mGraphicsCurrentFrame = 0;
    mFractionalFramePosition = 0.0f;
    mGraphicsNextFrame = 0;
    mLODCount = 1;
    mName = name;
    mPolygonCount = polygonCount;
    mVertexCount = vertexCount;
    mMaterialCount = materialCount;
    mTagPointCount = tagPointCount;
    mFrameCount = frameCount;
    mSubModelCount = subModelCount;
    AllocateInternalData(vertexType, sharedFrames);
    mManager = manager;
}

GEModel::~GEModel()
{
    U32 i;

    for (i = 0; i < mFrameCount; i++) {
        FrameMap::iterator shared = mSharedFrames.find(i);
        if (shared == mSharedFrames.end()) {
            delete mVertexArrays[i];
            delete[] mTagPoints[i];
        }
    }
    for (i = 0; i < mLODCount; i++)
        delete mPolygonArrays[i];
    delete[] mBoundingBoxes;
    delete[] mBoundingRadii;
    delete[] mTagPoints;
    delete[] mPolygonArrays;
    delete[] mVertexArrays;
    delete[] mInternalTransforms;
    if (mMaterials != 0) {
        for (i = 0; i < mMaterialCount; i++)
            mMaterials[i]->Dereference();
        delete[] mMaterials;
    }
    delete[] mTextureFilenames;
    delete[] mTagPointNames;
    if (mSubModels != 0) {
        for (i = 0; i < mSubModelCount; i++)
            SetSubModel(0, i);
        delete[] mSubModels;
    }
}

S32 GEModel::AllocateInternalData(U32 vertexType, FrameMap &sharedFrames)
{
    S32 result = keseOK;
    U32 i;
    FrameMap::iterator shared;

    mGraphicsCurrentFrame = 0;
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
    mVertexArrays = new GEVertexArray *[mFrameCount];
    for (i = 0; i < mFrameCount; i++) {
        shared = sharedFrames.find(i);
        if (shared == sharedFrames.end())
            mVertexArrays[i] = rasterizer->CreateVertexArray(vertexType, mVertexCount);
    }
    mPolygonArrays = new GEPolygonArray *[mLODCount];
    mPolygonArrays[0] = rasterizer->CreatePolygonArray(mPolygonCount);
    for (i = 1; i < mLODCount; i++)
        mPolygonArrays[i] = 0;
    mSharedFrames = sharedFrames;

    mInternalTransforms = new GETransformation[mFrameCount];
    if (mInternalTransforms != 0) {
        mSubModels = new GEModel *[mSubModelCount];
        if (mSubModels != 0) {
            memset(mSubModels, 0, mSubModelCount * sizeof(GEModel *));
            mBoundingBoxes = new GEBoundingBox[mFrameCount];
            if (mBoundingBoxes != 0) {
                mGraphicsBoundingBox = &mBoundingBoxes[mGraphicsCurrentFrame];
                mBoundingRadii = new float[mFrameCount];
                if (mBoundingRadii != 0) {
                    mTagPoints = new GE3DPoint *[mFrameCount];
                    if (mTagPoints != 0) {
                        for (i = 0; i < mFrameCount; i++) {
                            if (result == keseOK && mTagPointCount > 0) {
                                shared = sharedFrames.find(i);
                                if (shared == sharedFrames.end()) {
                                    mTagPoints[i] = new GE3DPoint[mTagPointCount];
                                    if (mTagPoints[i] == 0)
                                        result = kErrorNoMemory;
                                }
                            } else
                                mTagPoints[i] = 0;
                        }
                        mGraphicsTagPoints = mTagPoints[0];
                    } else
                        result = kErrorNoMemory;
                } else {
                    mTagPoints = 0;
                    result = kErrorNoMemory;
                }
            } else {
                mTagPoints = 0;
                result = kErrorNoMemory;
            }
        } else {
            mTagPoints = 0;
            result = kErrorNoMemory;
        }
    } else {
        mTagPoints = 0;
        result = kErrorNoMemory;
    }
    for (i = 0; i < mFrameCount; i++) {
        shared = sharedFrames.find(i);
        if (shared != sharedFrames.end()) {
            mVertexArrays[i] = mVertexArrays[i + shared->second];
            mTagPoints[i] = mTagPoints[i + shared->second];
        }
    }

    if (result == keseOK) {
        mMaterials = new GEMaterial *[mMaterialCount];
        if (mMaterials != 0) {
            for (i = 0; i < mMaterialCount; i++) {
                if (result == keseOK) {
                    mMaterials[i] = new GEMaterial(rasterizer->GetScreenID() + 1, mLODCount);
                    if (mMaterials[i] == 0)
                        result = kErrorNoMemory;
                } else
                    mMaterials[i] = 0;
            }
        } else
            result = kErrorNoMemory;
    } else
        mMaterials = 0;

    if (result == keseOK) {
        mTextureFilenames = new UString[mMaterialCount];
        if (mTagPointCount > 0)
            mTagPointNames = new UString[mTagPointCount];
        else
            mTagPointNames = 0;
    } else {
        mTextureFilenames = 0;
        mTagPointNames = 0;
    }
    return result;
}

void GEModel::ComputeBoundingBoxes()
{
    GE3DPoint least;
    GE3DPoint greatest;
    GE3DPoint point;
    U32 i;

    for (i = 0; i < mFrameCount; i++) {
        mVertexArrays[i]->GetPoint(least, 0);
        mVertexArrays[i]->GetPoint(greatest, 0);
        for (U32 j = 0; j < mVertexCount; j++) {
            mVertexArrays[i]->GetPoint(point, j);
            if (point.GetX() < least.GetX())
                least.SetX(point.GetX());
            else if (point.GetX() > greatest.GetX())
                greatest.SetX(point.GetX());
            if (point.GetY() < least.GetY())
                least.SetY(point.GetY());
            else if (point.GetY() > greatest.GetY())
                greatest.SetY(point.GetY());
            if (point.GetZ() < least.GetZ())
                least.SetZ(point.GetZ());
            else if (point.GetZ() > greatest.GetZ())
                greatest.SetZ(point.GetZ());
        }
        mBoundingBoxes[i].Define(least, greatest);
    }
    for (i = 0; i < mSubModelCount; i++)
        mSubModels[i]->ComputeBoundingBoxes();
}

// The centre is the average of the boxes' corners, for all frames.
void GEModel::ComputeBoundingVolumes()
{
    GE3DPoint point;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float scale = 1.0f / ((KEPT)mFrameCount * 2.0f);
    U32 i;

    ComputeBoundingBoxes();
    for (i = 0; i < mSubModelCount; i++)
        mSubModels[i]->ComputeBoundingVolumes();
    for (i = 0; i < mFrameCount; i++) {
        GE3DPoint least;
        GE3DPoint greatest;
        least = mBoundingBoxes[i].GetBottomLeftFront();
        greatest = mBoundingBoxes[i].GetTopRightBack();
        x += least.GetX() + greatest.GetX();
        y += least.GetY() + greatest.GetY();
        z += least.GetZ() + greatest.GetZ();
    }
    mCenterPoint.SetX(scale * x);
    mCenterPoint.SetY(scale * y);
    mCenterPoint.SetZ(scale * z);
    for (i = 0; i < mFrameCount; i++) {
        float greatest = 0.0f;
        for (U32 j = 0; j < mVertexCount; j++) {
            mVertexArrays[i]->GetPoint(point, j);
            KEPT distance = mCenterPoint.DistanceToSquared(point);
            if (distance > greatest)
                greatest = distance;
        }
        mBoundingRadii[i] = UMFastMath::Sqrt(greatest);
    }
}

// Each vertex's normal is the average of its triangles', by their size.
void GEModel::ComputeModelNormals()
{
    GEVector side1;
    GEVector side2;
    GEVector normal;
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;
    GEVector *normals = new GEVector[mVertexCount];

    if (normals != 0) {
        for (U32 i = 0; i < mFrameCount; i++) {
            GEVertexArray *vertices = mVertexArrays[i];
            U32 j;
#ifdef PORT
            for (j = 0; i > 0 && j < mVertexCount; j++)
                normals[j] = GEVector(0.0f, 0.0f, 0.0f);        // the original goes on with the frame's before
#endif
            for (j = 0; j < mPolygonCount; j++) {
                vertices->GetPoint(point1, mPolygonArrays[0]->GetVertexIndex1(j));
                vertices->GetPoint(point2, mPolygonArrays[0]->GetVertexIndex2(j));
                vertices->GetPoint(point3, mPolygonArrays[0]->GetVertexIndex3(j));
                side1.SetX(point2.GetX() - point1.GetX());
                side1.SetY(point2.GetY() - point1.GetY());
                side1.SetZ(point2.GetZ() - point1.GetZ());
                side2.SetX(point3.GetX() - point1.GetX());
                side2.SetY(point3.GetY() - point1.GetY());
                side2.SetZ(point3.GetZ() - point1.GetZ());
                side2.CrossProduct(side1, normal);
                normals[mPolygonArrays[0]->GetVertexIndex1(j)] += normal;
                normals[mPolygonArrays[0]->GetVertexIndex2(j)] += normal;
                normals[mPolygonArrays[0]->GetVertexIndex3(j)] += normal;
            }
            for (j = 0; j < mVertexCount; j++) {
                normals[j].Normalize();
                vertices->SetNormal(normals[j], j);
            }
        }
        delete[] normals;
    }
}

void GEModel::Dereference()
{
    if (GetReferenceCount() > 2) {
        UReferenceCounter::Dereference();
        return;
    }
    if (GetReferenceCount() > 1)
        UReferenceCounter::Dereference();
    mManager->RemoveModel(this);
}

U32 GEModel::GetPolygonCount(U32 lod) const
{
    U32 count = 0;

    for (U32 i = 0; i < mMaterialCount; i++)
        count += mMaterials[i]->GetPolygonRangeLength(lod);
    return count;
}

U32 GEModel::GetPolygonCountOfHierarchy(U32 lod) const
{
    U32 count = GetPolygonCount(lod);

    for (U32 i = 0; i < mSubModelCount; i++)
        count += mSubModels[i]->GetPolygonCountOfHierarchy(lod);
    return count;
}

void GEModel::PrepareTransforms()
{
    GETransformation transform(false);
    GETransformation scaled(false);
    float scale = mGraphicsScale;
    U32 count = mSubModelCount;

    mInternalTransforms[mGraphicsCurrentFrame].Apply(mPreModelTransform, transform);
    scaled.SetElement(0, 0, transform.GetElement(0, 0) * scale);
    scaled.SetElement(0, 1, transform.GetElement(0, 1) * scale);
    scaled.SetElement(0, 2, transform.GetElement(0, 2) * scale);
    scaled.SetElement(0, 3, transform.GetElement(0, 3));
    scaled.SetElement(1, 0, transform.GetElement(1, 0) * scale);
    scaled.SetElement(1, 1, transform.GetElement(1, 1) * scale);
    scaled.SetElement(1, 2, transform.GetElement(1, 2) * scale);
    scaled.SetElement(1, 3, transform.GetElement(1, 3));
    scaled.SetElement(2, 0, transform.GetElement(2, 0) * scale);
    scaled.SetElement(2, 1, transform.GetElement(2, 1) * scale);
    scaled.SetElement(2, 2, transform.GetElement(2, 2) * scale);
    scaled.SetElement(2, 3, transform.GetElement(2, 3));
    scaled.SetElement(3, 0, 0.0f);
    scaled.SetElement(3, 1, 0.0f);
    scaled.SetElement(3, 2, 0.0f);
    scaled.SetElement(3, 3, 1.0f);
    mPostModelTransform.Apply(scaled, mGraphicsTransform);
    for (U32 i = 0; i < count; i++)
        mSubModels[i]->PrepareTransforms();
}

// Applies the scale in a frame's transformation, and its parents', to what it
// transforms, and leaves only the turn and the place.
void GEModel::RemoveModelScale(U32 frame, const GETransformation &parent, float xScale, float yScale, float zScale)
{
    GE3DPoint point;
    GE3DPoint moved;
    GE3DPoint origin;
    GEBoundingBox box;
    GETransformation internal;
    GETransformation unscaled;
    GETransformation scale;
    GETransformation transform;
    GEVector axis;
    GEVector normal;
    GEVector scaledNormal;
    U32 subModelCount = mSubModelCount;
    U32 i;

    internal = mInternalTransforms[frame];
    parent.Apply(internal, transform);
    axis.SetX(internal.GetElement(0, 0));
    axis.SetY(internal.GetElement(1, 0));
    axis.SetZ(internal.GetElement(2, 0));
    KEPT xLength = axis.GetMagnitude();
    float xTotal = xLength * xScale;
    axis.SetX(internal.GetElement(0, 1));
    axis.SetY(internal.GetElement(1, 1));
    axis.SetZ(internal.GetElement(2, 1));
    KEPT yLength = axis.GetMagnitude();
    float yTotal = yLength * yScale;
    axis.SetX(internal.GetElement(0, 2));
    axis.SetY(internal.GetElement(1, 2));
    axis.SetZ(internal.GetElement(2, 2));
    KEPT zLength = axis.GetMagnitude();
    float zTotal = zLength * zScale;
    scale.SetElement(0, 0, xTotal);
    scale.SetElement(1, 1, yTotal);
    scale.SetElement(2, 2, zTotal);
    if (frame == 0) {
        scale.Apply(mCenterPoint, moved);
        mCenterPoint = moved;
    }
    KEPT greatest = xTotal;
    if (yTotal > greatest)
        greatest = yTotal;
    if (zTotal > greatest)
        greatest = zTotal;
    mBoundingRadii[frame] *= greatest;
    mBoundingBoxes[frame].Transform(scale, box);
    mBoundingBoxes[frame] = box;
    U32 vertexCount = mVertexArrays[frame]->GetSize();
    for (i = 0; i < vertexCount; i++) {
        mVertexArrays[frame]->GetPoint(point, i);
        scale.Apply(point, moved);
        mVertexArrays[frame]->SetPoint(moved, i);
        mVertexArrays[frame]->GetNormal(normal, i);
        scale.Apply(normal, scaledNormal);
        // the original gets it, so the vertex keeps the old one
        mVertexArrays[frame]->GetNormal(scaledNormal, i);
    }
    U32 tagPointCount = mTagPointCount;
    for (i = 0; i < tagPointCount; i++) {
        scale.Apply(mTagPoints[frame][i], moved);
        mTagPoints[frame][i] = moved;
    }
    unscaled.SetElement(0, 0, internal.GetElement(0, 0));
    unscaled.SetElement(0, 1, internal.GetElement(0, 1));
    unscaled.SetElement(0, 2, internal.GetElement(0, 2));
    unscaled.SetElement(0, 3, 0.0f);
    unscaled.SetElement(1, 0, internal.GetElement(1, 0));
    unscaled.SetElement(1, 1, internal.GetElement(1, 1));
    unscaled.SetElement(1, 2, internal.GetElement(1, 2));
    unscaled.SetElement(1, 3, 0.0f);
    unscaled.SetElement(2, 0, internal.GetElement(2, 0));
    unscaled.SetElement(2, 1, internal.GetElement(2, 1));
    unscaled.SetElement(2, 2, internal.GetElement(2, 2));
    unscaled.SetElement(2, 3, 0.0f);
    unscaled.SetElement(3, 0, 0.0f);
    unscaled.SetElement(3, 1, 0.0f);
    unscaled.SetElement(3, 2, 0.0f);
    unscaled.SetElement(3, 3, 1.0f);
    unscaled.Scale(1.0f / (float)xLength, 1.0f / (float)yLength, 1.0f / (float)zLength);
    point.SetXYZ(0.0f, 0.0f, 0.0f);
    parent.Apply(point, moved);
    transform.Apply(point, origin);
    origin -= moved;
    unscaled.SetPosition(origin);
    mInternalTransforms[frame] = unscaled;
    for (i = 0; i < subModelCount; i++)
        mSubModels[i]->RemoveModelScale(frame, transform, xTotal, yTotal, zTotal);
}

void GEModel::RemoveScale()
{
    GETransformation identity;

    for (U32 i = 0; i < mFrameCount; i++)
        RemoveModelScale(i, identity, 1.0f, 1.0f, 1.0f);
    SetGraphicsCurrentFrame(0);
}

void GEModel::SetFractionalFramePosition(float position)
{
    U32 count = mSubModelCount;

    mFractionalFramePosition = position;
    for (U32 i = 0; i < count; i++)
        mSubModels[i]->SetFractionalFramePosition(position);
}

void GEModel::SetGraphicsCurrentFrame(U32 frame)
{
    U32 count = mSubModelCount;

    mGraphicsCurrentFrame = frame;
    mGraphicsTagPoints = mTagPoints[frame];
    mGraphicsBoundingBox = &mBoundingBoxes[frame];
    for (U32 i = 0; i < count; i++)
        mSubModels[i]->SetGraphicsCurrentFrame(frame);
}

void GEModel::SetGraphicsNextFrame(U32 frame)
{
    U32 count = mSubModelCount;

    mGraphicsNextFrame = frame;
    for (U32 i = 0; i < count; i++)
        mSubModels[i]->SetGraphicsNextFrame(frame);
}

void GEModel::SetSubModel(GEModel *model, U32 index)
{
    if (mSubModels[index] != 0) {
        mSubModels[index]->SetParentModel(0);
        mSubModels[index]->UReferenceCounter::Dereference();
    }
    if (model != 0) {
        model->Reference();
        model->SetParentModel(this);
    }
    mSubModels[index] = model;
}

void GEModel::SetTexture(GETexture *texture, U32 screen)
{
    U32 materialCount = mMaterialCount;
    U32 subModelCount = mSubModelCount;
    U32 i;

    for (i = 0; i < materialCount; i++)
        mMaterials[i]->SetTexture(texture, screen);
    for (i = 0; i < subModelCount; i++)
        mSubModels[i]->SetTexture(texture, screen);
}

U32 GEModel::SizeOf()
{
    U32 size = 3 * sizeof(GETransformation) + sizeof(GE3DPoint) + mName.SizeOf()
        + mSharedFrames.size() * 2 * sizeof(U32) + mFrameCount * sizeof(GETransformation) + 3 * sizeof(U32)
        + mSubModelCount * sizeof(GEModel *);
    U32 i;

    for (i = 0; i < mSubModelCount; i++)
        size += mSubModels[i]->SizeOf();
    size += sizeof(mPolygonArrays) + mLODCount * sizeof(GEPolygonArray *);
    for (i = 0; i < mLODCount; i++)
        size += mPolygonArrays[i]->SizeOf();
    size += (mFrameCount - mSharedFrames.size()) * mVertexArrays[0]->SizeOf() + 2 * sizeof(U32);
    size += mMaterialCount * sizeof(GEMaterial *);
    for (i = 0; i < mMaterialCount; i++)
        size += mMaterials[i]->SizeOf();
    size += (mFrameCount - mSharedFrames.size()) * mTagPointCount * sizeof(GE3DPoint)
        + mFrameCount * (sizeof(GEBoundingBox) + sizeof(GE3DPoint *)) + 5 * sizeof(U32);
    for (i = 0; i < mMaterialCount; i++)
        size += mTextureFilenames[i].SizeOf();
    size += sizeof(mTagPointNames);
    for (i = 0; i < mTagPointCount; i++)
        size += mTagPointNames[i].SizeOf();
    return size + mFrameCount * sizeof(float) + 0x60;
}

// By their names' first characters.
void GEModel::SortTagPoints()
{
    UString name;
    U32 frameCount = mFrameCount;
    U32 tagPointCount = mTagPointCount;
    U32 i;

    for (i = 0; i < tagPointCount; i++) {
        U32 first = i;
        for (U32 j = i + 1; j < tagPointCount; j++)
            if (((const char *)mTagPointNames[j])[0] < ((const char *)mTagPointNames[first])[0])
                first = j;
        if (first != i) {
            name = mTagPointNames[i];
            mTagPointNames[i] = mTagPointNames[first];
            mTagPointNames[first] = name;
            for (U32 k = 0; k < frameCount; k++) {
                GE3DPoint *points = mTagPoints[k];
                GE3DPoint point;
                point = points[i];
                points[i] = points[first];
                points[first] = point;
            }
        }
    }
    for (i = 0; i < mSubModelCount; i++)
        mSubModels[i]->SortTagPoints();
}

// Whether no triangle has two corners in the same place, in any frame.
bool GEModel::Verify() const
{
    GE3DPoint point1;
    GE3DPoint point2;
    GE3DPoint point3;
    U32 materialCount = mMaterialCount;
    U32 frameCount = mFrameCount;
    bool isRight = true;
    U32 i;

    for (i = 0; i < frameCount; i++) {
        GEVertexArray *vertices = mVertexArrays[i];
        for (U32 j = 0; j < materialCount; j++) {
            GEMaterial *material = mMaterials[j];
            U32 k = material->GetPolygonStartingIndex(0);
            U32 end = k + material->GetPolygonRangeLength(0);
            U32 vertex = material->GetVertexStartingIndex();
            for (; k < end; k++) {
                vertices->GetPoint(point1, mPolygonArrays[0]->GetVertexIndex1(k) + vertex);
                vertices->GetPoint(point2, mPolygonArrays[0]->GetVertexIndex2(k) + vertex);
                vertices->GetPoint(point3, mPolygonArrays[0]->GetVertexIndex3(k) + vertex);
                if (point1 == point2 || point1 == point3 || point2 == point3)
                    isRight = false;
            }
        }
    }
    if (isRight) {
        for (i = 0; i < mSubModelCount; i++) {
            isRight = mSubModels[i]->Verify();
            if (!isRight)
                break;
        }
    }
    return isRight;
}
