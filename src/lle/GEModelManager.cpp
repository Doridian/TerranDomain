#include "GEModelManager.h"

#include "ErrorSystem.h"
#include "FSPath.h"
#include "TSScheduler.h"

static U32 sCreatedModelCount = 0;

// The original looks up the names of a file that failed, for a message that
// isn't in this build.
static inline void ReportFile(const UString &volume, const UString &directory, const UString &file) {}

GEModelManager::GEModelManager(FSPath *path)
{
    mModelPath = path;
    mMemoryFootprint = 0;
    if (mModelPath != 0)
        mModelPath->Reference();
    ES_VERIFY_AT(ES_SOURCE("Graphics Engine\\GEModelManager.cpp"), 42,
                 TSScheduler::CreateCriticalSection(this->mCriticalSection) == keseOK);
}

GEModelManager::~GEModelManager()
{
    RemoveAllModels();
    if (mModelPath != 0)
        mModelPath->Dereference();
    TSScheduler::DestroyCriticalSection(mCriticalSection);
}

GEModel *GEModelManager::CreateModel(U32 polygonCount, U32 vertexCount, U32 materialCount, U32 tagPointCount,
                                     U32 frameCount, U32 subModelCount, const UString &name, U32 vertexType)
{
    UString key;
    GEModel *model;

    mCriticalSection->Enter();
    sprintf(key, "GEModelManager::CreateModel(%s_%d)", (const char *)name, sCreatedModelCount++);
    model = new GEModel(polygonCount, vertexCount, materialCount, tagPointCount, frameCount, subModelCount, key,
                        vertexType, this);
    mModels[key] = model;
    mCriticalSection->Leave();
    return model;
}

GEModel *GEModelManager::CreateSubModel(U32 polygonCount, U32 vertexCount, U32 materialCount, U32 tagPointCount,
                                        U32 frameCount, U32 subModelCount, U32 vertexType, U32 index,
                                        GEModel *parent)
{
    GEModel *model;

    mCriticalSection->Enter();
    model = new GEModel(polygonCount, vertexCount, materialCount, tagPointCount, frameCount, subModelCount,
                        parent->GetName(), vertexType, this);
    parent->SetSubModel(model, index);
    model->UReferenceCounter::Dereference();
    mCriticalSection->Leave();
    return model;
}

void GEModelManager::DumpAllLoadedMedia(FSFileSpec &file)
{
    ModelMap::iterator i;

    mCriticalSection->Enter();
    fprintf(file, "\n\n*********Model Manager - Current Loaded Files In Memory*********\n\n");
    for (i = mModels.begin(); i != mModels.end(); ++i)
        fprintf(file, "The %s model file is loaded in memory with a reference count of %d.\n",
                (const char *)i->first, i->second->GetReferenceCount());
    mCriticalSection->Leave();
}

GEModel *GEModelManager::LoadModel(const UString &name, GEModel::FrameMap &sharedFrames)
{
    UString path = name + ".cem";
    FSFileSpec *file = 0;
    GEModel *model = 0;
    ModelMap::iterator i;

    TSScheduler::GetCurrentThreadIndex();
    mCriticalSection->Enter();
    i = mModels.find(path);
    if (i != mModels.end())
        model = i->second;
    else if (mModelPath->FindFile(path, file) == keseOK) {
        if (file->Open(kfsaRead) == keseOK) {
            model = new GEModel(this);
            if (model->Load(*file, sharedFrames, true) == keseOK) {
                mModels[path] = model;
                mMemoryFootprint += model->SizeOf();
            } else {
                ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
                model->UReferenceCounter::Dereference();
                model = 0;
            }
            if (file->Close() != keseOK)
                ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
        } else
            ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
        delete file;
    }
    mCriticalSection->Leave();
    TSScheduler::GetCurrentThreadIndex();
    return model;
}

S32 GEModelManager::RemoveAllModels()
{
    S32 result = keseOK;
    ModelMap::iterator i;

    mCriticalSection->Enter();
    for (i = mModels.begin(); i != mModels.end();) {
        GEModel *model = i->second;
        if (model->GetReferenceCount() == 1) {
            mMemoryFootprint -= model->SizeOf();
            model->UReferenceCounter::Dereference();
            i = mModels.erase(i);
        } else {
            result = kErrorRunning;
            ++i;
        }
    }
    mCriticalSection->Leave();
    return result;
}

S32 GEModelManager::RemoveModel(GEModel *model)
{
    S32 result = kErrorNotFound;
    ModelMap::iterator i;

    mCriticalSection->Enter();
    for (i = mModels.begin(); i != mModels.end(); ++i) {
        if (i->second == model) {
            if (model->GetReferenceCount() == 1) {
                mMemoryFootprint -= model->SizeOf();
                model->UReferenceCounter::Dereference();
                mModels.erase(i);
                result = keseOK;
            } else
                result = kErrorRunning;
            break;
        }
    }
    mCriticalSection->Leave();
    return result;
}

void GEModelManager::SetModelPath(FSPath *path)
{
    if (mModelPath != 0)
        mModelPath->Dereference();
    mModelPath = path;
    if (path != 0)
        path->Reference();
}

void GEModelManager::VerifyModels()
{
    ModelMap::iterator i = mModels.begin();

    mCriticalSection->Enter();
    for (; i != mModels.end(); ++i)
        i->second->Verify();
    mCriticalSection->Leave();
}
