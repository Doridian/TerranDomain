// UList: a list linked both ways, its nodes from a pool. A template: its
// names, but for the classes', are ours.
#ifndef LLE_ULIST_H
#define LLE_ULIST_H

#include "LLEApi.h"
#include "UMemoryPool.h"

template <class T>
struct UListNode {
    UListNode() : mPrevious(0), mNext(0) {}

    T mData;
    UListNode *mPrevious;
    UListNode *mNext;
};

template <class T>
class UList {
public:
    typedef UListNode<T> Node;

    UList() : mFirst(0), mCount(0) {}
    ~UList() { Clear(); }

    Node *GetFirst() const { return mFirst; }
    U32 GetCount() const { return mCount; }
    bool GetIsEmpty() const { return mFirst == 0; }

    Node *Find(T data) const                // 0 if it isn't there
    {
        Node *found = 0;
        for (Node *node = mFirst; node != 0; node = node->mNext) {
            if (node->mData == data) {
                found = node;
                break;
            }
        }
        return found;
    }

    void Clear()
    {
        Node *node = mFirst;
        while (node != 0) {
            Node *next = node->mNext;
            Remove(node);
            node = next;
        }
        mFirst = 0;
        mCount = 0;
    }
    void InsertFirst(const T &data);
    // after 0: as the first
    void InsertAfter(Node *node, const T &data);
    void InsertBefore(Node *node, const T &data);
    void Remove(Node *node);

    static UMemoryPool<Node> sPool;

private:
    Node *mFirst;
    U32 mCount;
};

template <class T>
UMemoryPool<UListNode<T> > UList<T>::sPool;

template <class T>
void UList<T>::InsertFirst(const T &data)
{
    Node *added = sPool.New();
    added->mData = data;
    added->mPrevious = 0;
    added->mNext = 0;
    added->mNext = mFirst;
    if (mFirst != 0)
        mFirst->mPrevious = added;
    mFirst = added;
    ++mCount;
}

template <class T>
void UList<T>::InsertAfter(Node *node, const T &data)
{
    Node *added = sPool.New();
    added->mData = data;
    added->mPrevious = 0;
    added->mNext = 0;
    if (node != 0) {
        if (node->mNext != 0) {
            added->mPrevious = node;
            added->mNext = node->mNext;
            added->mNext->mPrevious = added;
            node->mNext = added;
        } else {
            added->mPrevious = node;
            node->mNext = added;
        }
    } else {
        added->mNext = mFirst;
        if (mFirst != 0)
            mFirst->mPrevious = added;
        mFirst = added;
    }
    ++mCount;
}

template <class T>
void UList<T>::InsertBefore(Node *node, const T &data)
{
    Node *added = sPool.New();
    added->mData = data;
    added->mPrevious = 0;
    added->mNext = 0;
    added->mData = data;            // the same again
    added->mPrevious = 0;
    added->mNext = 0;
    if (node != 0) {
        if (node->mPrevious != 0) {
            added->mPrevious = node->mPrevious;
            added->mNext = node;
            node->mPrevious = added;
            added->mPrevious->mNext = added;
        } else {
            added->mNext = mFirst;
            node->mPrevious = added;
            mFirst = added;
        }
    } else {
        added->mNext = mFirst;
        if (mFirst != 0)
            mFirst->mPrevious = added;
        mFirst = added;
    }
    ++mCount;
}

template <class T>
void UList<T>::Remove(Node *node)
{
    if (node->mPrevious != 0)
        node->mPrevious->mNext = node->mNext;
    else
        mFirst = node->mNext;
    if (node->mNext != 0)
        node->mNext->mPrevious = node->mPrevious;
    sPool.Delete(node);
    --mCount;
}

#endif
