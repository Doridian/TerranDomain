// GEModel: from a file (docs/FORMATS.md, "Models").
#include "GEModel.h"

#include "ErrorSystem.h"
#include "FSMemoryFile.h"
#include "GEModelVersion.h"
#include "GERasterizer.h"
#include "GEScreen.h"
#include "GETextureManager.h"

static const char kModelMagic[] = "SSMF";       // GEModelSave.cpp's has it too

unsigned short sMinorVersion;
unsigned short sMajorVersion;

// sharedFrames says which frames have another's vertices. The position goes
// back to where it was when it fails.
S32 GEModel::Load(FSFileSpec &file, FrameMap &sharedFrames, bool fromMemory)
{
    FSMemoryFile memory(1000, true, true);
    S32 result = keseOK;
    FSFileSpec *source = &file;
    U32 length;
    S32 position;

    if (fromMemory == true && dynamic_cast<FSMemoryFile *>(&file) == 0) {
        file.GetLength(length);
        memory.Load(file, length);
        memory.SetPosition(0, 0, false);
        source = &memory;
    }
    if (source->GetIsOpen()) {
        result = source->GetPosition(position);
        if (result == keseOK) {
            result = LoadHeaderChunk(*source);
            if (result == keseOK) {
                if (sMajorVersion < 2)
                    result = LoadLegacyVersion(*source, sharedFrames);
                else
                    result = LoadCurrentVersion(*source, sharedFrames);
            }
            if (result != keseOK)
                source->SetPosition(position, 0, false);
        }
        if (result == kErrorNative)
            ESGetNativeError();
    }
    return result;
}

S32 GEModel::LoadCurrentVersion(FSFileSpec &file, FrameMap &sharedFrames)
{
    S32 result = LoadCountsChunk(file, sharedFrames);

    if (result == keseOK) {
        result = LoadMiscellaneousChunk(file);
        if (result == keseOK) {
            result = LoadPolygonsChunk(file);
            if (result == keseOK) {
                result = LoadMaterialsChunk(file);
                if (result == keseOK) {
                    result = LoadTagPointsChunk(file);
                    if (result == keseOK) {
                        result = LoadFrameChunk(file, sharedFrames);
                        if (result == keseOK) {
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
    return result;
}

S32 GEModel::LoadCountsChunk(FSFileSpec &file, FrameMap &sharedFrames)
{
    S32 result;
    U32 polygonCount;
    U32 vertexCount;
    U32 tagPointCount;
    U32 materialCount;
    U32 frameCount;
    U32 subModelCount;
    U32 lodCount;

    subModelCount = 0;
    tagPointCount = 0;
    lodCount = 1;
    result = file.Read(polygonCount);
    if (result != keseOK)
        return result;
    if (polygonCount > 0) {
        result = file.Read(vertexCount);
        if (result != keseOK)
            return result;
        if (vertexCount > 0) {
            result = file.Read(tagPointCount);
            if (result != keseOK)
                return result;
            result = file.Read(materialCount);
            if (result != keseOK)
                return result;
            if (materialCount > 0) {
                result = file.Read(frameCount);
                if (result != keseOK)
                    return result;
                if (frameCount > 0) {
                    result = file.Read(subModelCount);
                    if (result != keseOK)
                        return result;
                    result = file.Read(lodCount);
                    if (result != keseOK)
                        return result;
                    mPolygonCount = polygonCount;
                    mVertexCount = vertexCount;
                    mTagPointCount = tagPointCount;
                    mMaterialCount = materialCount;
                    mFrameCount = frameCount;
                    mSubModelCount = subModelCount;
                    mLODCount = lodCount;
                    return AllocateInternalData(kVertexArrayStandard, sharedFrames);
                }
            }
        }
    }
    return kErrorFailed;
}

// A shared frame's vertices are in the file, too. They are read into the last
// frame's, which comes after it.
S32 GEModel::LoadFrameChunk(FSFileSpec &file, FrameMap &sharedFrames)
{
    S32 result = keseOK;
    U32 target;

    for (U32 i = 0; i < mFrameCount; i++) {
        FrameMap::iterator shared = sharedFrames.find(i);
        if (shared != sharedFrames.end())
            target = mFrameCount - 1;
        else
            target = i;
        result = file.Read(mBoundingRadii[i]);
        if (result != keseOK)
            break;
        result = LoadVertexSubChunk(file, target);
        if (result != keseOK)
            break;
        result = LoadTagPointsSubChunk(file, target);
        if (result != keseOK)
            break;
        result = mInternalTransforms[i].Load(file);
        if (result != keseOK)
            break;
        result = mBoundingBoxes[i].Load(file);
    }
    return result;
}

S32 GEModel::LoadHeaderChunk(FSFileSpec &file)
{
    S32 result;
    char magic[5];
    U32 read;

    result = file.Read(magic, 4, read);
    if (result == keseOK && read == 4) {
        magic[4] = '\0';
        if (strcmp(magic, kModelMagic) == 0) {
            result = file.Read(sMajorVersion);
            if (result == keseOK) {
                if (sMajorVersion == 1 || sMajorVersion == 2) {
                    result = file.Read(sMinorVersion);
                    if (result == keseOK) {
                        if (sMinorVersion != 0 && sMinorVersion != 1 && sMinorVersion != 2 && sMinorVersion != 3)
                            result = kErrorFailed;
                    }
                } else
                    result = kErrorFailed;
            }
        } else
            result = kErrorFailed;
    }
    return result;
}

S32 GEModel::LoadMaterialsChunk(FSFileSpec &file)
{
    UString name;
    S32 result = keseOK;
    U32 value;

    for (U32 i = 0; i < mMaterialCount && result == keseOK; i++) {
        result = name.Load(file);
        if (result == keseOK) {
            mMaterials[i]->SetName(name);
            result = file.Read(value);
            if (result == keseOK) {
                mMaterials[i]->SetTextureIndex(value);
                for (U32 j = 0; j < mLODCount && result == keseOK; j++) {
                    result = file.Read(value);
                    if (result == keseOK) {
                        mMaterials[i]->SetPolygonStartingIndex(value, j);
                        result = file.Read(value);
                        if (result == keseOK)
                            mMaterials[i]->SetPolygonRangeLength(value, j);
                    }
                }
                if (result == keseOK) {
                    result = file.Read(value);
                    if (result == keseOK) {
                        mMaterials[i]->SetVertexStartingIndex(value);
                        result = file.Read(value);
                        if (result == keseOK) {
                            mMaterials[i]->SetVertexRangeLength(value);
                            result = mTextureFilenames[i].Load(file);
                        }
                    }
                }
            }
        }
    }
    return result;
}

S32 GEModel::LoadMiscellaneousChunk(FSFileSpec &file)
{
    S32 result = mName.Load(file);

    if (result == keseOK)
        result = mCenterPoint.Load(file);
    return result;
}

S32 GEModel::LoadPolygonsChunk(FSFileSpec &file)
{
    S32 result = keseOK;
    GERasterizer *rasterizer = GERasterizer::GetActiveRasterizer();
    U32 count;
    U32 vertex;

    for (U32 i = 0; i < mLODCount; i++) {
        result = file.Read(count);
        if (result == keseOK) {
            if (i > 0)
                mPolygonArrays[i] = rasterizer->CreatePolygonArray(count);
            for (U32 j = 0; j < count && result == keseOK; j++) {
                result = file.Read(vertex);
                if (result == keseOK) {
                    mPolygonArrays[i]->SetVertexIndex1(j, vertex);
                    result = file.Read(vertex);
                    if (result == keseOK) {
                        mPolygonArrays[i]->SetVertexIndex2(j, vertex);
                        result = file.Read(vertex);
                        if (result == keseOK)
                            mPolygonArrays[i]->SetVertexIndex3(j, vertex);
                    }
                }
            }
        }
    }
    return result;
}

S32 GEModel::LoadTagPointsChunk(FSFileSpec &file)
{
    S32 result = keseOK;

    for (U32 i = 0; i < mTagPointCount && result == keseOK; i++)
        result = mTagPointNames[i].Load(file);
    return result;
}

S32 GEModel::LoadTexturesForScreen(const GETextureDescription &description, U32 screen)
{
    GETextureManager *manager = GERasterizer::GetActiveRasterizer()->GetTextureManager(screen);
    U32 i;

    for (i = 0; i < mMaterialCount; i++) {
        GEMaterial *material = mMaterials[i];
        material->SetTexture(0, screen);
        if (mTextureFilenames[i].GetLength() > 0) {
            GETexture *texture = manager->LoadTexture(mTextureFilenames[i], description);
            if (texture != 0) {
                material->SetTexture(texture, screen);
                texture->SetStageMinFilterMode(kFilterLinear, kAllStages);
                texture->SetStageMagFilterMode(kFilterLinear, kAllStages);
                texture->SetStageMipFilterMode(kFilterLinear, kAllStages);
            }
        }
    }
    for (i = 0; i < mSubModelCount; i++)
        mSubModels[i]->LoadTexturesForScreen(description, screen);
    return keseOK;
}

S32 GEModel::LoadTagPointsSubChunk(FSFileSpec &file, U32 frame)
{
    GE3DPoint point;
    S32 result = keseOK;

    for (U32 i = 0; i < mTagPointCount; i++) {
        result = point.Load(file);
        if (result != keseOK)
            break;
        mTagPoints[frame][i] = point;
    }
    return result;
}

S32 GEModel::LoadVertexSubChunk(FSFileSpec &file, U32 frame)
{
    S32 result = keseOK;
    GEVector normal;
    GE3DPoint point;
    GETextureCoordinate coordinate;

    for (U32 i = 0; i < mVertexCount; i++) {
        result = point.Load(file);
        if (result != keseOK)
            break;
        mVertexArrays[frame]->SetPoint(point, i);
        result = normal.Load(file);
        if (result != keseOK)
            break;
        mVertexArrays[frame]->SetNormal(normal, i);
        result = coordinate.Load(file);
        if (result != keseOK)
            break;
        mVertexArrays[frame]->SetTextureCoordinate(coordinate, i);
    }
    return result;
}
