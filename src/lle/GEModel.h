// GEModel: a 3D model: its triangles in several levels of detail, the vertices,
// the places for things on it (tag points) and the transformation of each
// animation frame, and the models below it (lle's exports). docs/FORMATS.md has
// its file, .cem.
#ifndef LLE_GEMODEL_H
#define LLE_GEMODEL_H

#include "GEBoundingBox.h"
#include "GEMaterial.h"
#include "GEPolygonArray.h"
#include "GETexture.h"
#include "GETransformation.h"
#include "GEVertexArray.h"

#include <map>
#include <vector>

class GEModelManager;
class URandomIntegers;
struct GETextureDescription;

enum {                                          // our names
    kClipFront = 0,
    kClipRear = 1,
    kClipTop = 2,
    kClipBottom = 3,
    kClipLeft = 4,
    kClipRight = 5,
    kClipPlaneCount = 6
};

class LLE_API GEModel : public UReferenceCounter {
    friend class GEModelManager;                // makes them
    friend class GEPhysicalModel;               // reads the triangles of const ones

public:
    // A frame that has another one's vertices, and how many frames on that is
    typedef std::map<U32, S32> FrameMap;

    void Dereference();                         // takes it out of its manager, too

    virtual S32 Load(FSFileSpec &file, FrameMap &sharedFrames, bool fromMemory);
    virtual S32 Save(FSFileSpec &file);
    void SaveData(FSFileSpec &file) {}

    const GEBoundingBox &GetBoundingBox(U32 frame) const { return mBoundingBoxes[frame]; }
    float GetBoundingRadius(U32 frame) const { return mBoundingRadii[frame]; }
    const GE3DPoint &GetCenterPoint() const { return mCenterPoint; }
    bool GetClipToPlane(U32 plane) { return mClipToPlane[plane]; }
    float GetFractionalFramePosition() const { return mFractionalFramePosition; }
    U32 GetFrameCount() const { return mFrameCount; }
    const GETransformation &GetInternalTransform(U32 frame) const { return mInternalTransforms[frame]; }
    U32 GetLODCount() const { return mLODCount; }
    GEMaterial *GetMaterial(U32 index) const { return mMaterials[index]; }
    U32 GetMaterialCount() const { return mMaterialCount; }
    float GetModelOpacity() const { return mOpacity; }
    const UString &GetName() const { return mName; }
    GEModel *GetParentModel() const { return mParentModel; }
    GEPolygonArray *GetPolygonArray(U32 lod) { return mPolygonArrays[lod]; }
    U32 GetPolygonCount() const { return mPolygonCount; }
    U32 GetPolygonCount(U32 lod) const;
    U32 GetPolygonCountOfHierarchy(U32 lod) const;
    GEModel *GetSubModel(U32 index) const { return mSubModels[index]; }
    U32 GetSubModelCount() const { return mSubModelCount; }
    const GE3DPoint &GetTagPoint(U32 index) const { return mGraphicsTagPoints[index]; }
    const GE3DPoint &GetTagPoint(U32 index, U32 frame) const { return mTagPoints[frame][index]; }
    U32 GetTagPointCount() const { return mTagPointCount; }
    GE3DPoint *GetTagPointList() const { return mGraphicsTagPoints; }
    const UString &GetTagPointName(U32 index) const { return mTagPointNames[index]; }
    GEVertexArray *GetVertexArray(U32 frame) { return mVertexArrays[frame]; }

    // what the renderer draws: the current frame, on its way to the next one
    const GEBoundingBox &GetGraphicsBoundingBox() const { return *mGraphicsBoundingBox; }
    float GetGraphicsBoundingRadius() const { return mBoundingRadii[mGraphicsCurrentFrame]; }
    U32 GetGraphicsCurrentFrame() const { return mGraphicsCurrentFrame; }
    const GETransformation &GetGraphicsInternalTransform() const { return mInternalTransforms[mGraphicsCurrentFrame]; }
    U32 GetGraphicsNextFrame() const { return mGraphicsNextFrame; }
    const GETransformation &GetGraphicsPostModelTransform() const { return mPostModelTransform; }
    const GETransformation &GetGraphicsPreModelTransform() const { return mPreModelTransform; }
    float GetGraphicsScale() const { return mGraphicsScale; }
    const GETransformation &GetGraphicsTransform() const { return mGraphicsTransform; }

    void SetClipToPlane(U32 plane, bool isClipped) { mClipToPlane[plane] = isClipped; }
    void SetFractionalFramePosition(float position);
    void SetGraphicsCurrentFrame(U32 frame);
    void SetGraphicsNextFrame(U32 frame);
    void SetGraphicsPostModelTransform(const GETransformation &transform) { mPostModelTransform = transform; }
    void SetGraphicsPreModelTransform(const GETransformation &transform) { mPreModelTransform = transform; }
    void SetGraphicsScale(float scale) { mGraphicsScale = scale; }
    void SetInternalTransform(U32 frame, GETransformation &transform) const { mInternalTransforms[frame] = transform; }
    void SetOpacity(float opacity)
    {
        mOpacity = opacity;
        for (U32 i = 0; i < mSubModelCount; i++)
            mSubModels[i]->SetOpacity(opacity);
    }
    void SetTagPoint(U32 index, const GE3DPoint &point) { mGraphicsTagPoints[index] = point; }
    void SetTagPoint(U32 frame, U32 index, const GE3DPoint &point) { mTagPoints[frame][index] = point; }
    void SetTagPointName(const UString &name, U32 index) { mTagPointNames[index] = name; }
    void SetTexture(GETexture *texture, U32 screen);
    void SetTextureFilename(const UString &name, U32 material) { mTextureFilenames[material] = name; }

    void ComputeBoundingVolumes();
    void ComputeLODReduction(U32 lodCount);
    float ComputeMemoryLocalityEfficiency(U32 material);
    void ComputeModelNormals();
    void ComputeOptimalDataOrdering(S32 generations, S32 repeats);
    void ComputeVertexCacheEfficiency(U32 material, float &missesPerVertex, float &efficiency);
    S32 LoadTexturesForScreen(const GETextureDescription &description, U32 screen);
    void PrepareTransforms();                   // with those below it, before drawing
    void RemoveScale();
    U32 SizeOf();                               // in bytes, with those below it
    void SortTagPoints();
    bool Verify() const;

protected:
    GEModel(GEModelManager *manager);
    GEModel(U32 polygonCount, U32 vertexCount, U32 materialCount, U32 tagPointCount, U32 frameCount,
            U32 subModelCount, const UString &name, U32 vertexType, GEModelManager *manager);
    virtual ~GEModel();

private:
    struct TriListGenome;                       // the optimizers'
    struct VertexListGenome;

    // the format before 2
    struct LegacyPolygon {
        GETextureCoordinate mTextureCoordinates[3];
        U32 mVertices[3];
    };
    struct LegacyPolygonList {
        U32 *mPolygons;
        U32 mCount;
    };

    S32 AllocateInternalData(U32 vertexType, FrameMap &sharedFrames);
    void ComputeBoundingBoxes();
    void RemoveModelScale(U32 frame, const GETransformation &parent, float xScale, float yScale, float zScale);
    void SetParentModel(GEModel *model) { mParentModel = model; }
    void SetSubModel(GEModel *model, U32 index);

    void ComputeInitialTriOrdering(TriListGenome &genome);
    void ComputeInitialVertexOrdering(VertexListGenome &genome, U32 material);
    U32 ComputeMemoryCoherency(const VertexListGenome &genome, U32 material);
    U32 ComputeVertexCacheMisses(const TriListGenome &genome);
    void MutateTriGenes(TriListGenome &genome, URandomIntegers &random, U32 distance, U32 count);
    void MutateVertexGenes(VertexListGenome &genome, URandomIntegers &random, U32 distance, U32 count);
    void OptimizeMemoryCoherency(S32 generations);
    void OptimizeVertexCaching(S32 generations);

    S32 LoadHeaderChunk(FSFileSpec &file);
    S32 LoadCurrentVersion(FSFileSpec &file, FrameMap &sharedFrames);
    S32 LoadCountsChunk(FSFileSpec &file, FrameMap &sharedFrames);
    S32 LoadMiscellaneousChunk(FSFileSpec &file);
    S32 LoadPolygonsChunk(FSFileSpec &file);
    S32 LoadMaterialsChunk(FSFileSpec &file);
    S32 LoadTagPointsChunk(FSFileSpec &file);
    S32 LoadFrameChunk(FSFileSpec &file, FrameMap &sharedFrames);
    S32 LoadVertexSubChunk(FSFileSpec &file, U32 frame);
    S32 LoadTagPointsSubChunk(FSFileSpec &file, U32 frame);

    S32 LoadLegacyVersion(FSFileSpec &file, FrameMap &sharedFrames);
    S32 LoadLegacyCountsChunk(FSFileSpec &file, FrameMap &sharedFrames);
    S32 LoadLegacyMiscellaneousChunk(FSFileSpec &file);
    S32 LoadLegacyPolygonsChunk(FSFileSpec &file);
    S32 LoadLegacyPolygonGroupsChunk(FSFileSpec &file);
    S32 LoadLegacyMaterialsChunk(FSFileSpec &file);
    S32 LoadLegacyVerticesChunk(FSFileSpec &file);
    S32 LoadLegacyFrameChunk(FSFileSpec &file, FrameMap &sharedFrames);
    S32 LoadLegacyVertexPointsSubChunk(FSFileSpec &file, U32 frame);
    S32 LoadLegacyVertexNormalsSubChunk(FSFileSpec &file, U32 frame);
    S32 LoadLegacyPolygonNormalsSubChunk(FSFileSpec &file, U32 frame);
    S32 ConvertLegacyModel();

    S32 SaveHeaderChunk(FSFileSpec &file);
    S32 SaveCountsChunk(FSFileSpec &file);
    S32 SaveMiscellaneousChunk(FSFileSpec &file);
    S32 SavePolygonsChunk(FSFileSpec &file);
    S32 SaveMaterialsChunk(FSFileSpec &file);
    S32 SaveTagPointsChunk(FSFileSpec &file);
    S32 SaveFrameChunk(FSFileSpec &file);
    S32 SaveVertexSubChunk(FSFileSpec &file, U32 frame);
    S32 SaveTagPointsSubChunk(FSFileSpec &file, U32 frame);

    GETransformation mPreModelTransform;
    GETransformation mPostModelTransform;
    GETransformation mGraphicsTransform;        // PrepareTransforms' result
    GE3DPoint mCenterPoint;                     // of the bounding sphere
    UString mName;
    FrameMap mSharedFrames;
    GETransformation *mInternalTransforms;      // one for each frame
    GEModelManager *mManager;
    GEModel *mParentModel;
    GEModel **mSubModels;
    GEPolygonArray **mPolygonArrays;            // one for each level of detail
    GEVertexArray **mVertexArrays;              // one for each frame
    GEMaterial **mMaterials;
    GE3DPoint **mTagPoints;                     // for each frame
    GEBoundingBox *mBoundingBoxes;              // one for each frame
    GEBoundingBox *mGraphicsBoundingBox;        // the current frame's
    GE3DPoint *mGraphicsTagPoints;              // the current frame's
    UString *mTextureFilenames;                 // one for each material
    UString *mTagPointNames;
    float *mBoundingRadii;                      // one for each frame
    float mGraphicsScale;
    float mOpacity;
    float mFractionalFramePosition;
    U32 mGraphicsCurrentFrame;
    U32 mGraphicsNextFrame;
    U32 mSubModelCount;
    U32 mFrameCount;
    U32 mMaterialCount;
    U32 mPolygonCount;                          // of the finest level
    U32 mVertexCount;
    U32 mTagPointCount;
    U32 mLODCount;
    bool mClipToPlane[kClipPlaneCount];

    // only while a file of the format before 2 is loaded
    LegacyPolygon *mLegacyPolygons;
    GE3DPoint **mLegacyPoints;                  // for each frame
    GEVector **mLegacyNormals;
    LegacyPolygonList *mLegacyMaterialPolygons; // for each material
    LegacyPolygonList *mLegacyGroups;
    U32 *mLegacyVertexPoints;                   // each vertex's point
    U32 mLegacyPolygonCount;
    U32 mLegacyPointCount;
    U32 mLegacyVertexCount;
    U32 mLegacyGroupCount;
};

ASSERT_SIZE(GEModel, 0x188);

#endif
