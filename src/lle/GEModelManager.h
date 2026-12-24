// GEModelManager: the models by their file's name, each loaded once, and those
// made in memory (lle's exports).
#ifndef LLE_GEMODELMANAGER_H
#define LLE_GEMODELMANAGER_H

#include "GEModel.h"
#include "TSLocks.h"
#include "UString.h"

#include <map>

class FSPath;

class LLE_API GEModelManager {
public:
    GEModelManager(FSPath *path);
    ~GEModelManager();

    void DumpAllLoadedMedia(FSFileSpec &file);
    U32 GetMemoryFootprint() { return mMemoryFootprint; }
    U32 GetModelCount() { return mModels.size(); }
    void SetModelPath(FSPath *path);

    // the name without the .cem; 0 if it can't be loaded
    GEModel *LoadModel(const UString &name, GEModel::FrameMap &sharedFrames);
    GEModel *CreateModel(U32 polygonCount, U32 vertexCount, U32 materialCount, U32 tagPointCount, U32 frameCount,
                         U32 subModelCount, const UString &name, U32 vertexType);
    GEModel *CreateSubModel(U32 polygonCount, U32 vertexCount, U32 materialCount, U32 tagPointCount, U32 frameCount,
                            U32 subModelCount, U32 vertexType, U32 index, GEModel *parent);
    // both leave alone what others hold a reference to
    S32 RemoveAllModels();
    S32 RemoveModel(GEModel *model);
    void VerifyModels();

private:
    typedef std::map<UString, GEModel *> ModelMap;

    ModelMap mModels;
    FSPath *mModelPath;
    TSCriticalSection *mCriticalSection;
    U32 mMemoryFootprint;                       // in bytes
};

ASSERT_SIZE(GEModelManager, 0x18);

#endif
