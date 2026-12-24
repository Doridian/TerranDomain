#include "UReferenceCounter.h"
#include "FSFileSpec.h"

UReferenceCounter::BucketMap UReferenceCounter::sReferenceDebugInfo;

void UReferenceCounter::DereferenceWithoutDecrementingCount(U32 bucket, const char *owner)
{
    BucketMap::iterator objects = sReferenceDebugInfo.find(bucket);
    if (objects != sReferenceDebugInfo.end()) {
        ObjectMap::iterator references = objects->second->find(this);
        if (references != objects->second->end()) {
            ReferenceMap::iterator reference = references->second->find(owner);
            if (reference != references->second->end()) {
                (*references->second)[owner] = reference->second - 1;
                if (reference->second == 0) {
                    references->second->erase(reference);
                    if (references->second->size() == 0) {
                        delete references->second;
                        objects->second->erase(references);
                        if (objects->second->size() == 0) {
                            delete objects->second;
                            sReferenceDebugInfo.erase(objects);
                        }
                    }
                }
            }
        }
    }
}

void UReferenceCounter::Dereference(U32 bucket, const char *owner)
{
    BucketMap::iterator objects = sReferenceDebugInfo.find(bucket);
    if (objects != sReferenceDebugInfo.end()) {
        ObjectMap::iterator references = objects->second->find(this);
        if (references != objects->second->end()) {
            ReferenceMap::iterator reference = references->second->find(owner);
            if (reference != references->second->end()) {
                (*references->second)[owner] = reference->second - 1;
                if (reference->second == 0) {
                    references->second->erase(reference);
                    if (references->second->size() == 0) {
                        delete references->second;
                        objects->second->erase(references);
                        if (objects->second->size() == 0) {
                            delete objects->second;
                            sReferenceDebugInfo.erase(objects);
                        }
                    }
                }
            }
        }
    }
    Dereference();
}

void UReferenceCounter::Reference(U32 bucket, const char *owner)
{
    BucketMap::iterator objects = sReferenceDebugInfo.find(bucket);
    if (objects != sReferenceDebugInfo.end()) {
        ObjectMap::iterator references = objects->second->find(this);
        if (references != objects->second->end()) {
            ReferenceMap::iterator reference = references->second->find(owner);
            if (reference != references->second->end())
                (*references->second)[owner] = reference->second + 1;
            else
                (*references->second)[owner] = 1;
        } else {
            ReferenceMap *added = new ReferenceMap;
            (*objects->second)[this] = added;
            (*added)[owner] = 1;
        }
    } else {
        ObjectMap *addedObjects = new ObjectMap;
        ReferenceMap *added = new ReferenceMap;
        sReferenceDebugInfo[bucket] = addedObjects;
        (*addedObjects)[this] = added;
        (*added)[owner] = 1;
    }
    mReferenceCount++;
}

void UReferenceCounter::DumpAllLeakedReferences(FSFileSpec &file)
{
    BucketMap::iterator objects;
    ObjectMap::iterator references;
    ReferenceMap::iterator reference;

    fprintf(file, "REFERENCE COUNTED MEMORY LEAKS\n\n");
    for (objects = sReferenceDebugInfo.begin(); objects != sReferenceDebugInfo.end(); ++objects) {
        fprintf(file, "The following Unique ID %d Has Memory Leaks:\n", objects->first);
        for (references = objects->second->begin(); references != objects->second->end(); ++references) {
            fprintf(file, "\tThe following Pointer Address %d Has Memory Leaks:\n", references->first);
            for (reference = references->second->begin(); reference != references->second->end(); ++reference)
                fprintf(file, "\t\tThe following %s with a count of %d (Real reference count of %d)is a memory leak.\n",
                        reference->first, reference->second, references->first->mReferenceCount);
        }
    }
}

// always 0, whatever it finds (the original's bug, or its debug build's)
UReferenceCounter::ObjectMap *UReferenceCounter::GetBucketMap(U32 bucket)
{
    sReferenceDebugInfo.find(bucket);
    return 0;
}
