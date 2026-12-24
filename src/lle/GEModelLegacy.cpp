// GEModel: from a file of the format before 2, which the game's files don't
// use. It has polygons with texture coordinates of their own, points and
// normals in lists, and polygons listed by material and by group;
// ConvertLegacyModel makes of them what the rest expects.
#include "GEModel.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "GEModelVersion.h"

static const UString sPlayerColorGroup("player color");

S32 GEModel::LoadLegacyVersion(FSFileSpec &file, FrameMap &sharedFrames)
{
    S32 result = LoadLegacyCountsChunk(file, sharedFrames);

    if (result == keseOK) {
        result = LoadLegacyMiscellaneousChunk(file);
        if (result == keseOK) {
            result = LoadLegacyPolygonsChunk(file);
            if (result == keseOK) {
                result = LoadLegacyPolygonGroupsChunk(file);
                if (result == keseOK) {
                    result = LoadLegacyMaterialsChunk(file);
                    if (result == keseOK) {
                        result = LoadLegacyVerticesChunk(file);
                        if (result == keseOK) {
                            if (sMajorVersion != 1 || sMinorVersion != 0)
                                result = LoadTagPointsChunk(file);
                            if (result == keseOK) {
                                result = LoadLegacyFrameChunk(file, sharedFrames);
                                if (result == keseOK) {
                                    result = ConvertLegacyModel();
                                    for (U32 i = 0; i < mSubModelCount; i++) {
                                        mSubModels[i] = new GEModel(mManager);
                                        mSubModels[i]->SetParentModel(this);
                                        mSubModels[i]->Load(file, sharedFrames, false);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

S32 GEModel::LoadLegacyCountsChunk(FSFileSpec &file, FrameMap &sharedFrames)
{
    S32 result;
    U32 frameCount;
    U32 materialCount;
    U32 tagPointCount;
    U32 subModelCount;
    U32 polygonCount;
    U32 vertexCount;
    U32 pointCount;
    U32 groupCount;

    subModelCount = 0;
    tagPointCount = 0;
    result = file.Read(frameCount);
    if (result != keseOK)
        return result;
    if (frameCount > 0) {
        result = file.Read(materialCount);
        if (result != keseOK)
            return result;
        if (materialCount > 0) {
            result = file.Read(pointCount);
            if (result != keseOK)
                return result;
            if (pointCount > 0) {
                result = file.Read(polygonCount);
                if (result != keseOK)
                    return result;
                if (polygonCount > 0) {
                    result = file.Read(groupCount);
                    if (result != keseOK)
                        return result;
                    result = file.Read(vertexCount);
                    if (result != keseOK)
                        return result;
                    if (vertexCount > 0) {
                        // the original doesn't look at these two's results
                        if (sMajorVersion != 1 || sMinorVersion != 0) {
                            result = file.Read(tagPointCount);
                            if (result == keseOK && (sMajorVersion != 1 || sMinorVersion >= 2))
                                result = file.Read(subModelCount);
                        }
                        mFrameCount = frameCount;
                        mMaterialCount = materialCount;
                        mTagPointCount = tagPointCount;
                        mSubModelCount = subModelCount;
                        mPolygonCount = polygonCount;
                        mVertexCount = vertexCount;
                        mLegacyGroupCount = groupCount;
                        mLegacyPolygonCount = polygonCount;
                        mLegacyVertexCount = vertexCount;
                        mLegacyPointCount = pointCount;
                        mLegacyPolygons = new LegacyPolygon[mLegacyPolygonCount];
                        mLegacyVertexPoints = new U32[mLegacyVertexCount];
                        mLegacyNormals = new GEVector *[mFrameCount];
                        mLegacyPoints = new GE3DPoint *[mFrameCount];
                        mLegacyMaterialPolygons = new LegacyPolygonList[mMaterialCount];
                        mLegacyGroups = new LegacyPolygonList[mLegacyGroupCount];
                        for (U32 i = 0; i < mFrameCount; i++) {
                            mLegacyNormals[i] = new GEVector[mLegacyVertexCount];
                            mLegacyPoints[i] = new GE3DPoint[mLegacyPointCount];
                        }
                        return AllocateInternalData(kVertexArrayStandard, sharedFrames);
                    }
                }
            }
        }
    }
    return kErrorFailed;
}

S32 GEModel::LoadLegacyFrameChunk(FSFileSpec &file, FrameMap &sharedFrames)
{
    S32 result = keseOK;
    U32 target;
    float radius;

    for (U32 i = 0; i < mFrameCount; i++) {
        FrameMap::iterator shared = sharedFrames.find(i);
        if (shared != sharedFrames.end())
            target = mFrameCount - 1;
        else
            target = i;
        result = file.Read(radius);
        if (result != keseOK)
            break;
        mBoundingRadii[i] = radius;
        result = LoadLegacyVertexPointsSubChunk(file, target);
        if (result != keseOK)
            break;
        result = LoadLegacyVertexNormalsSubChunk(file, target);
        if (result != keseOK)
            break;
        if (sMajorVersion == 1 && sMinorVersion < 3)
            result = LoadLegacyPolygonNormalsSubChunk(file, i);
        if (result != keseOK)
            break;
        if (sMajorVersion != 1 || sMinorVersion != 0) {
            result = LoadTagPointsSubChunk(file, target);
            if (result != keseOK)
                break;
            if (sMajorVersion != 1 || sMinorVersion >= 2) {
                result = mInternalTransforms[i].Load(file);
                if (result != keseOK)
                    break;
                if (sMajorVersion != 1 || sMinorVersion >= 3)
                    result = mBoundingBoxes[i].Load(file);
            }
        }
    }
    return result;
}

S32 GEModel::LoadLegacyMaterialsChunk(FSFileSpec &file)
{
    UString name(256);
    S32 result = keseOK;
    U32 count;
    U32 polygon;
    U32 unused;
    bool hasTexture;

    for (U32 i = 0; i < mMaterialCount && result == keseOK; i++) {
        result = file.Read(count);
        if (result == keseOK) {
            if (count > 0) {
                mLegacyMaterialPolygons[i].mPolygons = new U32[count];
                mLegacyMaterialPolygons[i].mCount = count;
                for (U32 j = 0; j < count; j++) {
                    result = file.Read(polygon);
                    if (result != keseOK)
                        break;
                    mLegacyMaterialPolygons[i].mPolygons[j] = polygon;
                }
                if (result != keseOK)
                    continue;
            } else
                mLegacyMaterialPolygons[i].mCount = 0;
            result = file.Read(hasTexture);
            if (result == keseOK && hasTexture) {
                result = mTextureFilenames[i].Load(file);
                if (result == keseOK)
                    result = file.Read(unused);
            }
        }
    }
    return result;
}

S32 GEModel::LoadLegacyMiscellaneousChunk(FSFileSpec &file)
{
    S32 result = mName.Load(file);
    bool unused;
    U32 value;

    if (result == keseOK) {
        result = mCenterPoint.Load(file);
        if (result == keseOK) {
            result = file.Read(unused);
            if (result == keseOK) {
                if (sMajorVersion != 1 || sMinorVersion >= 3) {
                    for (U32 i = 0; i < mLegacyPointCount && result == keseOK; i++)
                        result = file.Read(value);
                }
            }
        }
    }
    return result;
}

// Only the polygons in the player's colour are kept.
S32 GEModel::LoadLegacyPolygonGroupsChunk(FSFileSpec &file)
{
    UString name(32);
    bool isKept;
    U32 count;
    S32 result = keseOK;
    U32 polygon;

    for (U32 i = 0; i < mLegacyGroupCount; i++) {
        result = name.Load(file);
        if (result != keseOK)
            break;
        result = file.Read(count);
        if (result != keseOK)
            break;
        if (name == sPlayerColorGroup) {
            isKept = true;
            mLegacyGroups[i].mPolygons = new U32[count];
            mLegacyGroups[i].mCount = count;
        } else {
            isKept = false;
            mLegacyGroups[i].mPolygons = 0;
            mLegacyGroups[i].mCount = 0;
        }
        for (U32 j = 0; j < count; j++) {
            result = file.Read(polygon);
            if (result != keseOK)
                goto done;
            if (isKept)
                mLegacyGroups[i].mPolygons[j] = polygon;
        }
    }
done:
    return result;
}

S32 GEModel::LoadLegacyPolygonNormalsSubChunk(FSFileSpec &file, U32)
{
    GEVector normal;                            // computed anew
    S32 result = keseOK;

    for (U32 i = 0; i < mPolygonCount; i++) {
        result = normal.Load(file);
        if (result != keseOK)
            break;
    }
    return result;
}

S32 GEModel::LoadLegacyPolygonsChunk(FSFileSpec &file)
{
    GEColor color;
    S32 result = keseOK;
    float opacity;
    float fogIntensity;
    float unused1;
    float unused2;

    for (U32 i = 0; i < mPolygonCount && result == keseOK; i++) {
        for (U32 j = 0; j < 3; j++) {
            result = file.Read(mLegacyPolygons[i].mVertices[j]);
            if (result != keseOK)
                break;
            result = mLegacyPolygons[i].mTextureCoordinates[j].Load(file);
            if (result != keseOK)
                break;
            color.Load(file);
            result = file.Read(opacity);
            if (result != keseOK)
                break;
            result = file.Read(fogIntensity);
            if (result != keseOK)
                break;
            result = file.Read(unused1);
            if (result != keseOK)
                break;
            result = file.Read(unused2);
            if (result != keseOK)
                break;
        }
    }
    return result;
}

S32 GEModel::LoadLegacyVertexNormalsSubChunk(FSFileSpec &file, U32 frame)
{
    GEVector normal;
    S32 result = keseOK;

    for (U32 i = 0; i < mVertexCount; i++) {
        if (sMajorVersion == 1 && sMinorVersion < 3) {
            result = normal.Load(file);
            if (result != keseOK)
                break;
            mLegacyNormals[frame][i] = normal;
        } else {
            GEVector *quantized;
            result = GEVector::LoadQuantizedIndex(file, quantized);
            if (result != keseOK)
                break;
            mLegacyNormals[frame][i] = *quantized;
        }
    }
    return result;
}

S32 GEModel::LoadLegacyVertexPointsSubChunk(FSFileSpec &file, U32 frame)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mLegacyPointCount; i++) {
        result = mLegacyPoints[frame][i].Load(file);
        if (result != keseOK)
            break;
    }
    return result;
}

S32 GEModel::LoadLegacyVerticesChunk(FSFileSpec &file)
{
    S32 result = keseOK;
    float unused;

    for (U32 i = 0; i < mVertexCount; i++) {
        result = file.Read(mLegacyVertexPoints[i]);
        if (result != keseOK)
            break;
        result = file.Read(unused);
        if (result != keseOK)
            break;
    }
    return result;
}
