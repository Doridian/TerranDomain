// UMemoryPool: hands out items from chunks of them, and from the heap once the
// chunks are full. A template: its names, but for the class', are ours.
#ifndef LLE_UMEMORYPOOL_H
#define LLE_UMEMORYPOOL_H

#include "LLEApi.h"
#include "UWideString.h"

#include <typeinfo>
#include <vector>
#include <windows.h>

template <class T>
class UMemoryPoolChunk {
public:
    UMemoryPoolChunk(U32 count)
    {
        mCount = count;
        mItems = new T[count];
        mFree = new U32[count];
        for (S32 i = count - 1; i >= 0; i--)
            mFree[i] = i;
        mLastFree = &mFree[count - 1];
    }
    ~UMemoryPoolChunk()
    {
        delete[] mItems;
        delete[] mFree;
    }

    T *GetItems() const { return mItems; }
    S32 GetCount() const { return mCount; }
    S32 GetFreeCount() const { return mLastFree + 1 - mFree; }
    T *New()
    {
        --mLastFree;
        return &mItems[mLastFree[1]];
    }
    void Delete(T *item)
    {
        ++mLastFree;
        *mLastFree = item - mItems;
    }
    void FUN_005f284f(std::vector<T *> &items) const        // adds those in use (ee's)
    {
        std::vector<S32> isFree;
        std::vector<S32> used;
        S32 count = mCount - GetFreeCount();
        if (count > 0) {
            isFree.resize(mCount, -1);
            for (U32 *free = mFree; free <= mLastFree; ++free)
                isFree[*free] = *free;
            S32 i;
            for (i = isFree.size() - 1; i >= 0; i--) {
                if (isFree[i] == -1)
                    used.push_back(i);
            }
            for (i = used.size() - 1; i >= 0; i--)
                items.push_back(&mItems[used[i]]);
        }
    }

private:
    T *mItems;
    U32 *mFree;                 // the free items' indices
    U32 *mLastFree;
    U32 mCount;
};

template <class T>
class UMemoryPool {
public:
    UMemoryPool();
    virtual ~UMemoryPool() { Clear(); }

    bool Clear();               // false while there are items in use
    void DumpStats(bool toDebugger);
    U32 GetUsedCount() const;
    void FUN_005f21cb(std::vector<T *> &items) const        // adds those in use (ee's)
    {
        if (!IsEmpty()) {
            for (S32 i = mChunkCount - 1; i >= 0; i--)
                mChunks[i]->FUN_005f284f(items);
        }
    }
    T *New();
    void Delete(T *item);
    // not while there are items in use
    bool SetSize(U32 itemsPerChunk, U32 maximumChunks, U32 chunks);

private:
    typedef UMemoryPoolChunk<T> Chunk;

    bool Grow();
    bool IsEmpty() const { return mChunks == 0; }

    Chunk **mChunks;
    Chunk *mCurrent;            // one with free items, or 0
    Chunk **mLast;
    T **mItems;                 // of each chunk
    U32 mHeapNews;
    U32 mHeapDeletes;
    U32 mItemsPerChunk;
    U32 mMaximumChunks;
    U32 mChunkCount;
    S32 mRequests;
    S32 mDeletions;
    S32 mPeak;
    bool mIsSizeSet;
};

template <class T>
UMemoryPool<T>::UMemoryPool()
    : mChunks(0), mCurrent(0), mLast(0), mItems(0), mHeapNews(0), mHeapDeletes(0), mItemsPerChunk(250),
      mMaximumChunks(1), mChunkCount(0), mRequests(0), mDeletions(0), mPeak(0), mIsSizeSet(false)
{
}

template <class T>
U32 UMemoryPool<T>::GetUsedCount() const
{
    U32 result = 0;
    if (mChunks != 0) {
        for (S32 i = mChunkCount - 1; i >= 0; i--)
            result += mChunks[i]->GetCount() - mChunks[i]->GetFreeCount();
    }
    return result;
}

template <class T>
bool UMemoryPool<T>::Clear()
{
    bool result = GetUsedCount() == 0;
    if (result) {
        for (U32 i = 0; i < mChunkCount; i++)
            delete mChunks[i];
        delete[] mChunks;
        delete[] mItems;
        mChunks = 0;
        mItems = 0;
        mLast = 0;
        mChunkCount = 0;
        mCurrent = 0;
    }
    return result;
}

template <class T>
void UMemoryPool<T>::DumpStats(bool toDebugger)
{
    UWideString text;
    sprintf(text, "!UMemoryPool< %s >: Stats are:\n\tRequests: %d\n\tDeletions: %d\n\tPeak usage: %d\n"
                  "\tNormalNews: %d\n\tNormalDeletes: %d\n\tLeaks: %d\n",
            typeid(T).name(), mRequests, mDeletions, mPeak, mHeapNews, mHeapDeletes, mRequests - mDeletions);
    if (toDebugger)
        OutputDebugString(text);
}

template <class T>
T *UMemoryPool<T>::New()
{
    T *result = 0;
    bool isFull = IsEmpty();
    if (!isFull && mCurrent == 0) {
        isFull = true;
        for (Chunk **chunk = mChunks; chunk != mLast; ++chunk) {
            if ((*chunk)->GetFreeCount() != 0) {
                mCurrent = *chunk;
                isFull = false;
                break;
            }
        }
    }
    if (isFull)
        Grow();
    if (mCurrent != 0) {
        result = mCurrent->New();
        if (mCurrent->GetFreeCount() == 0)
            mCurrent = 0;
    } else {
        for (Chunk **chunk = mChunks; chunk != mLast; ++chunk) {
            if ((*chunk)->GetFreeCount() > 0) {
                result = (*chunk)->New();
                mCurrent = (*chunk)->GetFreeCount() > 0 ? *chunk : 0;
                break;
            }
        }
    }
    if (result == 0) {
        result = new T;
        ++mHeapNews;
    }
    ++mRequests;
    if (mPeak < mRequests - mDeletions)
        mPeak = mRequests - mDeletions;
    return result;
}

template <class T>
void UMemoryPool<T>::Delete(T *item)
{
    U32 i;
    for (i = 0; i < mChunkCount; i++) {
#ifdef PORT
        // as a U32 the difference would be cut off, and one from far away be taken for an item of this chunk
        if ((size_t)item - (size_t)mItems[i] < mItemsPerChunk * sizeof(T)) {
#else
        if ((U32)(item - mItems[i]) < mItemsPerChunk) {
#endif
            mCurrent = mChunks[i];
            mCurrent->Delete(item);
            ++mDeletions;
            return;
        }
    }
    ++mHeapDeletes;
    delete item;
    ++mDeletions;
}

template <class T>
bool UMemoryPool<T>::SetSize(U32 itemsPerChunk, U32 maximumChunks, U32 chunks)
{
    bool result = IsEmpty();
    if (!result) {
        result = true;
        for (U32 i = 0; i < mChunkCount && result == true; i++)
            result = mChunks[i]->GetCount() - mChunks[i]->GetFreeCount() == 0;
        if (result)
            Clear();
    }
    if (result) {
        mItemsPerChunk = itemsPerChunk;
        mMaximumChunks = maximumChunks;
        mChunkCount = chunks;
        mChunks = new Chunk *[mMaximumChunks];
        mItems = new T *[mMaximumChunks];
        memset(mChunks, 0, mMaximumChunks * sizeof(*mChunks));
        memset(mItems, 0, mMaximumChunks * sizeof(*mItems));
        for (U32 i = 0; i < mChunkCount; i++) {
            mChunks[i] = new Chunk(mItemsPerChunk);
            mItems[i] = mChunks[i]->GetItems();
        }
        mCurrent = mChunks[0];
        mLast = &mChunks[mChunkCount - 1];
    }
    mIsSizeSet = true;
    return result;
}

template <class T>
bool UMemoryPool<T>::Grow()
{
    bool result = false;
    if (mChunkCount < mMaximumChunks) {
        if (mChunks == 0) {
            SetSize(mItemsPerChunk, mMaximumChunks, 1);
        } else {
            mChunks[mChunkCount] = new Chunk(mItemsPerChunk);
            mItems[mChunkCount] = mChunks[mChunkCount]->GetItems();
            mCurrent = mChunks[mChunkCount];
            mLast = &mChunks[mChunkCount];
            ++mChunkCount;
        }
        result = true;
    }
    return result;
}

#endif
