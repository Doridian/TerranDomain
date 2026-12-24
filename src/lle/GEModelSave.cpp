// GEModel: to a file (docs/FORMATS.md, "Models").
#include "GEModel.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"

static const char kModelMagic[] = "SSMF";

// The first model takes the scale out of all before it's written.
S32 GEModel::Save(FSFileSpec &file)
{
    S32 result;
    S32 position;

    if (mParentModel == 0) {
        ComputeBoundingVolumes();
        SortTagPoints();
        mGraphicsScale = 1.0f;
        RemoveScale();
    }
    if (file.GetIsOpen()) {
        result = file.GetPosition(position);
        if (result == keseOK) {
            result = SaveHeaderChunk(file);
            if (result == keseOK) {
                result = SaveCountsChunk(file);
                if (result == keseOK) {
                    result = SaveMiscellaneousChunk(file);
                    if (result == keseOK) {
                        result = SavePolygonsChunk(file);
                        if (result == keseOK) {
                            result = SaveMaterialsChunk(file);
                            if (result == keseOK) {
                                result = SaveTagPointsChunk(file);
                                if (result == keseOK) {
                                    result = SaveFrameChunk(file);
                                    if (result == keseOK)
                                        for (U32 i = 0; i < mSubModelCount; i++)
                                            mSubModels[i]->Save(file);
                                }
                            }
                        }
                    }
                }
            }
            if (result != keseOK)
                file.SetPosition(position, 0, false);
        }
    } else
        result = kErrorNotOpen;
    if (result == kErrorNative)
        ESGetNativeError();
    return result;
}

S32 GEModel::SaveHeaderChunk(FSFileSpec &file)
{
    S32 result;
    U32 written;

    result = file.Write(kModelMagic, 4, written);
    if (result == keseOK && written == 4) {
        {
            unsigned short majorVersion = 2;
            result = file.Write(majorVersion);
        }
        if (result == keseOK) {
            unsigned short minorVersion = 0;
            result = file.Write(minorVersion);
        }
    }
    return result;
}

S32 GEModel::SaveCountsChunk(FSFileSpec &file)
{
    S32 result = file.Write(mPolygonCount);

    if (result != keseOK)
        return result;
    result = file.Write(mVertexCount);
    if (result != keseOK)
        return result;
    result = file.Write(mTagPointCount);
    if (result != keseOK)
        return result;
    result = file.Write(mMaterialCount);
    if (result != keseOK)
        return result;
    result = file.Write(mFrameCount);
    if (result != keseOK)
        return result;
    result = file.Write(mSubModelCount);
    if (result != keseOK)
        return result;
    result = file.Write(mLODCount);
    return result;
}

S32 GEModel::SaveMiscellaneousChunk(FSFileSpec &file)
{
    S32 result = mName.Save(file);

    if (result == keseOK)
        result = mCenterPoint.Save(file);
    return result;
}

S32 GEModel::SavePolygonsChunk(FSFileSpec &file)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mLODCount; i++) {
        result = file.Write(mPolygonArrays[i]->GetSize());
        if (result == keseOK) {
            for (U32 j = 0; j < mPolygonArrays[i]->GetSize() && result == keseOK; j++) {
                result = file.Write(mPolygonArrays[i]->GetVertexIndex1(j));
                if (result == keseOK) {
                    result = file.Write(mPolygonArrays[i]->GetVertexIndex2(j));
                    if (result == keseOK)
                        result = file.Write(mPolygonArrays[i]->GetVertexIndex3(j));
                }
            }
        }
    }
    return result;
}

S32 GEModel::SaveMaterialsChunk(FSFileSpec &file)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mMaterialCount && result == keseOK; i++) {
        result = mMaterials[i]->GetName().Save(file);
        if (result == keseOK) {
            result = file.Write(mMaterials[i]->GetTextureIndex());
            if (result == keseOK) {
                for (U32 j = 0; j < mLODCount && result == keseOK; j++) {
                    result = file.Write(mMaterials[i]->GetPolygonStartingIndex(j));
                    if (result == keseOK)
                        result = file.Write(mMaterials[i]->GetPolygonRangeLength(j));
                }
                if (result == keseOK) {
                    result = file.Write(mMaterials[i]->GetVertexStartingIndex());
                    if (result == keseOK) {
                        result = file.Write(mMaterials[i]->GetVertexRangeLength());
                        if (result == keseOK)
                            result = mTextureFilenames[i].Save(file);
                    }
                }
            }
        }
    }
    return result;
}

S32 GEModel::SaveTagPointsChunk(FSFileSpec &file)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mTagPointCount && result == keseOK; i++)
        result = mTagPointNames[i].Save(file);
    return result;
}

S32 GEModel::SaveFrameChunk(FSFileSpec &file)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mFrameCount; i++) {
        result = file.Write(mBoundingRadii[i]);
        if (result != keseOK)
            break;
        result = SaveVertexSubChunk(file, i);
        if (result != keseOK)
            break;
        result = SaveTagPointsSubChunk(file, i);
        if (result != keseOK)
            break;
        result = mInternalTransforms[i].Save(file);
        if (result != keseOK)
            break;
        result = mBoundingBoxes[i].Save(file);
        if (result != keseOK)
            break;
    }
    return result;
}

S32 GEModel::SaveVertexSubChunk(FSFileSpec &file, U32 frame)
{
    S32 result = keseOK;
    GEVector normal;
    GE3DPoint point;
    GETextureCoordinate coordinate;

    for (U32 i = 0; i < mVertexCount; i++) {
        mVertexArrays[frame]->GetPoint(point, i);
        result = point.Save(file);
        if (result != keseOK)
            break;
        mVertexArrays[frame]->GetNormal(normal, i);
        result = normal.Save(file);
        if (result != keseOK)
            break;
        mVertexArrays[frame]->GetTextureCoordinate(coordinate, i);
        result = coordinate.Save(file);
        if (result != keseOK)
            break;
    }
    return result;
}

S32 GEModel::SaveTagPointsSubChunk(FSFileSpec &file, U32 frame)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mTagPointCount; i++) {
        result = mTagPoints[frame][i].Save(file);
        if (result != keseOK)
            break;
    }
    return result;
}
