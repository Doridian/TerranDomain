// GEModel: from a file of the format before 2, as eleven of the game's are. It has polygons with texture coordinates of their own, points and
// normals in lists, and polygons listed by material and by group;
// ConvertLegacyModel makes of them what the rest expects.
#include <vector>       // first: it declares the operators new[] and delete[] that lle has

#include "GEModel.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"
#include "GEModelVersion.h"
#include "GERasterizer.h"

static const UString sPlayerColorGroup("player color");

// What ConvertLegacyModel works with; all names are ours
struct NewVertex {              // one more for a vertex that has other texture coordinates in some triangles
    GETextureCoordinate mCoordinate;
    U32 mVertex;                // the old one
};

struct Corner {
    U32 mPolygon;
    U32 mCorner;
};

struct SplitVertex : public NewVertex {
    std::vector<Corner> mCorners;               // that have its coordinates
};

struct NewMaterial {
    UString mName;
    UString mTextureFilename;
    std::vector<U32> mPolygons;
    U32 mTextureIndex;
};

struct Triangle {
    U32 mVertices[3];
};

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

S32 GEModel::ConvertLegacyModel()
{
    SplitVertex split;
    GETextureCoordinate original;
    NewMaterial material;
    GEVector normal;
    std::vector<SplitVertex> splits;
    GE3DPoint point;
    GETextureCoordinate coordinate;
    std::vector<NewVertex> newVertices;
    std::vector<NewMaterial> materials;
    std::vector<std::vector<U32> > materialVertices;
    Corner corner;
    FrameMap::iterator shared;
    U32 frame;
    U32 vertex;
    U32 polygon;
    U32 i;
    U32 j;
    U32 k;

    for (i = 0; i < mLegacyPolygonCount; i++) {
        mPolygonArrays[0]->SetVertexIndex1(i, mLegacyPolygons[i].mVertices[0]);
        mPolygonArrays[0]->SetVertexIndex2(i, mLegacyPolygons[i].mVertices[1]);
        mPolygonArrays[0]->SetVertexIndex3(i, mLegacyPolygons[i].mVertices[2]);
    }
    for (frame = 0; frame < mFrameCount; frame++) {
        shared = mSharedFrames.find(frame);
        if (shared == mSharedFrames.end()) {
            for (i = 0; i < mLegacyVertexCount; i++) {
                mVertexArrays[frame]->SetPoint(mLegacyPoints[frame][mLegacyVertexPoints[i]], i);
                mVertexArrays[frame]->SetNormal(mLegacyNormals[frame][i], i);
            }
            for (i = 0; i < mLegacyPolygonCount; i++) {
                mVertexArrays[frame]->SetTextureCoordinate(mLegacyPolygons[i].mTextureCoordinates[0],
                                                           mLegacyPolygons[i].mVertices[0]);
                mVertexArrays[frame]->SetTextureCoordinate(mLegacyPolygons[i].mTextureCoordinates[1],
                                                           mLegacyPolygons[i].mVertices[1]);
                mVertexArrays[frame]->SetTextureCoordinate(mLegacyPolygons[i].mTextureCoordinates[2],
                                                           mLegacyPolygons[i].mVertices[2]);
            }
        }
    }

    // a vertex has one pair of coordinates from now on: the last triangle's,
    // and for each other pair there's a new vertex behind the old ones
    for (vertex = 0; vertex < mLegacyVertexCount; vertex++) {
        splits.clear();
        mVertexArrays[0]->GetTextureCoordinate(original, vertex);
        for (polygon = 0; polygon < mLegacyPolygonCount; polygon++) {
            for (k = 0; k < 3; k++)
                if (mLegacyPolygons[polygon].mVertices[k] == vertex)
                    break;
            if (k < 3 && mLegacyPolygons[polygon].mTextureCoordinates[k] != original) {
                for (i = 0; i < splits.size(); i++)
                    if (mLegacyPolygons[polygon].mTextureCoordinates[k] == splits[i].mCoordinate)
                        break;
                if (i < splits.size()) {
                    corner.mPolygon = polygon;
                    corner.mCorner = k;
                    splits[i].mCorners.push_back(corner);
                } else {
                    split.mCoordinate = mLegacyPolygons[polygon].mTextureCoordinates[k];
                    split.mVertex = vertex;
                    splits.push_back(split);
                    corner.mPolygon = polygon;
                    corner.mCorner = k;
                    splits[splits.size() - 1].mCorners.push_back(corner);
                }
            }
        }
        for (i = 0; i < splits.size(); i++) {
            newVertices.push_back(splits[i]);
            for (j = 0; j < splits[i].mCorners.size(); j++) {
                if (splits[i].mCorners[j].mCorner == 0)
                    mPolygonArrays[0]->SetVertexIndex1(splits[i].mCorners[j].mPolygon,
                                                       mLegacyVertexCount + newVertices.size() - 1);
                else if (splits[i].mCorners[j].mCorner == 1)
                    mPolygonArrays[0]->SetVertexIndex2(splits[i].mCorners[j].mPolygon,
                                                       mLegacyVertexCount + newVertices.size() - 1);
                else
                    mPolygonArrays[0]->SetVertexIndex3(splits[i].mCorners[j].mPolygon,
                                                       mLegacyVertexCount + newVertices.size() - 1);
            }
        }
    }

    mVertexCount = newVertices.size() + mLegacyVertexCount;
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
    {
        GEVertexArray **vertexArrays = new GEVertexArray *[mFrameCount];        // never deleted
        for (frame = 0; frame < mFrameCount; frame++) {
            shared = mSharedFrames.find(frame);
            if (shared == mSharedFrames.end()) {
                vertexArrays[frame] = rasterizer->CreateVertexArray(kVertexArrayStandard, mVertexCount);
                for (i = 0; i < mLegacyVertexCount; i++) {
                    mVertexArrays[frame]->GetPoint(point, i);
                    mVertexArrays[frame]->GetNormal(normal, i);
                    mVertexArrays[frame]->GetTextureCoordinate(coordinate, i);
                    vertexArrays[frame]->SetPoint(point, i);
                    vertexArrays[frame]->SetNormal(normal, i);
                    vertexArrays[frame]->SetTextureCoordinate(coordinate, i);
                }
                for (j = 0; i < mVertexCount; i++, j++) {
                    coordinate = newVertices[j].mCoordinate;
                    mVertexArrays[frame]->GetNormal(normal, newVertices[j].mVertex);
                    mVertexArrays[frame]->GetPoint(point, newVertices[j].mVertex);
                    vertexArrays[frame]->SetPoint(point, i);
                    vertexArrays[frame]->SetNormal(normal, i);
                    vertexArrays[frame]->SetTextureCoordinate(coordinate, i);
                }
                delete mVertexArrays[frame];
                mVertexArrays[frame] = vertexArrays[frame];
            }
        }
    }
    for (frame = 0; frame < mFrameCount; frame++) {
        shared = mSharedFrames.find(frame);
        if (shared != mSharedFrames.end())
            mVertexArrays[frame] = mVertexArrays[frame + shared->second];
    }

    // the player's colour becomes a material of its own
    U32 count = 0;
    for (i = 0; i < mMaterialCount; i++) {
        if (mLegacyMaterialPolygons[i].mCount > 0) {
            material.mName = mMaterials[i]->GetName();
            material.mTextureFilename = mTextureFilenames[i];
            material.mTextureIndex = count;
            materials.push_back(material);
            count++;
            U32 found = 0;
            bool isFound = false;
            for (U32 group = 0; group < mLegacyGroupCount; group++)
                for (k = 0; k < mLegacyGroups[group].mCount; k++)
                    for (j = 0; j < mLegacyMaterialPolygons[i].mCount; j++)
                        if (mLegacyMaterialPolygons[i].mPolygons[j] == mLegacyGroups[group].mPolygons[k]) {
                            found++;
                            isFound = true;
                        }
            if (isFound) {
                if (found == mLegacyMaterialPolygons[i].mCount) {
                    for (j = 0; j < mLegacyMaterialPolygons[i].mCount; j++) {
                        materials[materials.size() - 1].mName = "player color";
                        materials[materials.size() - 1].mPolygons.push_back(mLegacyMaterialPolygons[i].mPolygons[j]);
                    }
                } else {
                    material.mName = "player color";
                    material.mTextureFilename = mTextureFilenames[i];
                    materials.push_back(material);
                    for (U32 at = 0; at < mLegacyMaterialPolygons[i].mCount; at++) {
                        polygon = mLegacyMaterialPolygons[i].mPolygons[at];
                        bool isPlayerColor = false;
                        for (j = 0; j < mLegacyGroupCount; j++)
                            for (k = 0; k < mLegacyGroups[j].mCount; k++)
                                if (polygon == mLegacyGroups[j].mPolygons[k]) {
                                    materials[materials.size() - 1].mPolygons.push_back(polygon);
                                    isPlayerColor = true;
                                }
                        if (!isPlayerColor)
                            materials[materials.size() - 2].mPolygons.push_back(polygon);
                    }
                }
            } else {
                for (j = 0; j < mLegacyMaterialPolygons[i].mCount; j++)
                    materials[materials.size() - 1].mPolygons.push_back(mLegacyMaterialPolygons[i].mPolygons[j]);
            }
        }
    }

    // the triangles in the materials' order
    Triangle *triangles = new Triangle[mPolygonCount];
    for (i = 0; i < mPolygonCount; i++) {
        triangles[i].mVertices[0] = mPolygonArrays[0]->GetVertexIndex1(i);
        triangles[i].mVertices[1] = mPolygonArrays[0]->GetVertexIndex2(i);
        triangles[i].mVertices[2] = mPolygonArrays[0]->GetVertexIndex3(i);
    }
    U32 next = 0;
    for (i = 0; i < materials.size(); i++)
        for (j = 0; j < materials[i].mPolygons.size(); j++) {
            mPolygonArrays[0]->SetVertexIndex1(next, triangles[materials[i].mPolygons[j]].mVertices[0]);
            mPolygonArrays[0]->SetVertexIndex2(next, triangles[materials[i].mPolygons[j]].mVertices[1]);
            mPolygonArrays[0]->SetVertexIndex3(next, triangles[materials[i].mPolygons[j]].mVertices[2]);
            next++;
        }

    // and vertices of its own for each material
    materialVertices.resize(materials.size());
    for (vertex = 0; vertex < newVertices.size() + mLegacyVertexCount; vertex++)
        for (i = 0; i < materials.size(); i++)
            for (j = 0; j < materials[i].mPolygons.size(); j++)
                if (vertex == triangles[materials[i].mPolygons[j]].mVertices[0]
                    || vertex == triangles[materials[i].mPolygons[j]].mVertices[1]
                    || vertex == triangles[materials[i].mPolygons[j]].mVertices[2]) {
                    materialVertices[i].push_back(vertex);
                    break;
                }
    mVertexCount = 0;
    for (i = 0; i < materialVertices.size(); i++)
        mVertexCount += materialVertices[i].size();
    GEVertexArray **vertexArrays = new GEVertexArray *[mFrameCount];
    for (frame = 0; frame < mFrameCount; frame++) {
        shared = mSharedFrames.find(frame);
        if (shared == mSharedFrames.end()) {
            next = 0;
            vertexArrays[frame] = rasterizer->CreateVertexArray(kVertexArrayStandard, mVertexCount);
            for (i = 0; i < materialVertices.size(); i++)
                for (j = 0; j < materialVertices[i].size(); j++) {
                    mVertexArrays[frame]->GetPoint(point, materialVertices[i][j]);
                    mVertexArrays[frame]->GetNormal(normal, materialVertices[i][j]);
                    mVertexArrays[frame]->GetTextureCoordinate(coordinate, materialVertices[i][j]);
                    vertexArrays[frame]->SetPoint(point, next);
                    vertexArrays[frame]->SetNormal(normal, next);
                    vertexArrays[frame]->SetTextureCoordinate(coordinate, next);
                    next++;
                }
            delete mVertexArrays[frame];
            mVertexArrays[frame] = vertexArrays[frame];
        }
    }
    for (frame = 0; frame < mFrameCount; frame++) {
        shared = mSharedFrames.find(frame);
        if (shared != mSharedFrames.end())
            mVertexArrays[frame] = mVertexArrays[frame + shared->second];
    }

    // a triangle's vertices count from its material's first
    for (i = 0; i < mPolygonCount; i++) {
        triangles[i].mVertices[0] = mPolygonArrays[0]->GetVertexIndex1(i);
        triangles[i].mVertices[1] = mPolygonArrays[0]->GetVertexIndex2(i);
        triangles[i].mVertices[2] = mPolygonArrays[0]->GetVertexIndex3(i);
    }
    U32 start = 0;
    for (i = 0; i < materialVertices.size(); i++) {
        for (j = 0; j < materialVertices[i].size(); j++)
            for (k = 0; k < materials[i].mPolygons.size(); k++) {
                if (triangles[start + k].mVertices[0] == materialVertices[i][j])
                    mPolygonArrays[0]->SetVertexIndex1(start + k, j);
                else if (triangles[start + k].mVertices[1] == materialVertices[i][j])
                    mPolygonArrays[0]->SetVertexIndex2(start + k, j);
                else if (triangles[start + k].mVertices[2] == materialVertices[i][j])
                    mPolygonArrays[0]->SetVertexIndex3(start + k, j);
            }
        start += materials[i].mPolygons.size();
    }

    for (i = 0; i < mMaterialCount; i++)
        mMaterials[i]->Dereference();
    delete[] mMaterials;
    delete[] mTextureFilenames;
    mMaterialCount = materials.size();
    mMaterials = new GEMaterial *[mMaterialCount];
    for (i = 0; i < mMaterialCount; i++)
        mMaterials[i] = new GEMaterial(rasterizer->GetScreenID() + 1, 1);
    mTextureFilenames = new UString[mMaterialCount];
    for (i = 0; i < mMaterialCount; i++)
        mTextureFilenames[i] = materials[i].mTextureFilename;
    U32 polygonStart = 0;
    U32 vertexStart = 0;
    for (i = 0; i < materials.size(); i++) {
        mMaterials[i]->SetName(materials[i].mName);
        mMaterials[i]->SetTextureIndex(materials[i].mTextureIndex);
        mMaterials[i]->SetPolygonStartingIndex(polygonStart, 0);
        mMaterials[i]->SetPolygonRangeLength(materials[i].mPolygons.size(), 0);
        mMaterials[i]->SetVertexStartingIndex(vertexStart);
        mMaterials[i]->SetVertexRangeLength(materialVertices[i].size());
        polygonStart += materials[i].mPolygons.size();
        vertexStart += materialVertices[i].size();
    }

    // the materials' lists of triangles are left
    delete[] vertexArrays;
    delete[] triangles;
    for (i = 0; i < mFrameCount; i++) {
        delete[] mLegacyPoints[i];
        delete[] mLegacyNormals[i];
    }
    for (i = 0; i < mLegacyGroupCount; i++)
        delete[] mLegacyGroups[i].mPolygons;
    delete[] mLegacyPolygons;
    delete[] mLegacyMaterialPolygons;
    delete[] mLegacyGroups;
    delete[] mLegacyVertexPoints;
    delete[] mLegacyPoints;
    delete[] mLegacyNormals;
    return keseOK;
}
