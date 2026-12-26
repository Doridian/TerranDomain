// The members of src/dinkum's containers that are only declared there, as they
// are functions of their own in the original and no work of ours: what they do,
// so that the test program links. Include it, and instantiate what's needed.
// They grow as the original's do, so that the blocks from the heap agree too.
#ifndef DIFFTEST_DINKUM_INL
#define DIFFTEST_DINKUM_INL

// the class is instantiated already, where it's a member of an exported one
#pragma warning(disable: 4660)

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace std {

// --- vector

template <class T, class Allocator>
void vector<T, Allocator>::reserve(size_type count)
{
    if (capacity() < count) {
        T *items = (T *)operator new(count * sizeof(T));
        T *last = Copy(begin(), end(), items);
        if (mFirst != 0) {
            Destroy(mFirst, mLast);
            operator delete(mFirst);
        }
        mFirst = items;
        mLast = last;
        mEnd = items + count;
    }
}

// throws there, for a vector that is too long
template <class T, class Allocator>
void vector<T, Allocator>::Xlen() const
{
    abort();
}

template <class T, class Allocator>
void vector<T, Allocator>::insert(iterator where, size_type count, const T &value)
{
    T copied = value;
    if (count == 0)
        return;
    T *at = where.base();
    T *item;
    if (capacity() < size() + count) {
        size_type grown = capacity() + capacity() / 2;
        if (grown < size() + count)
            grown = size() + count;
        T *items = (T *)operator new(grown * sizeof(T));
        T *to = Copy(const_iterator(mFirst), const_iterator(at), items);
        for (; count > 0; --count, ++to)
            new ((void *)to) T(copied);
        to = Copy(const_iterator(at), const_iterator(mLast), to);
        if (mFirst != 0) {
            Destroy(mFirst, mLast);
            operator delete(mFirst);
        }
        mFirst = items;
        mLast = to;
        mEnd = items + grown;
    } else {
        // from the last one on, into the raw memory or over what's there
        T *last = mLast;
        for (item = last; item != at;) {
            --item;
            if (item + count >= last)
                new ((void *)(item + count)) T(*item);
            else
                item[count] = *item;
        }
        for (item = at; item != at + count; ++item) {
            if (item >= last)
                new ((void *)item) T(copied);
            else
                *item = copied;
        }
        mLast = last + count;
    }
}

template <class T, class Allocator>
vector<T, Allocator> &vector<T, Allocator>::operator=(const vector<T, Allocator> &other)
{
    if (this != &other) {
        size_type i;
        size_type count = other.size();
        if (count == 0) {               // lets go of its memory, too (ee:00453a9b)
            Tidy();
            return *this;
        }
        if (count > capacity()) {
            Tidy();
            Buy(count);
            Copy(other.begin(), other.end(), mFirst);
        } else {
            size_type old = size();
            for (i = 0; i < count; i++) {
                if (i < old)
                    mFirst[i] = other.mFirst[i];
                else
                    new ((void *)(mFirst + i)) T(other.mFirst[i]);
            }
            if (count < old)
                Destroy(mFirst + count, mFirst + old);
        }
        mLast = mFirst + count;
    }
    return *this;
}

// --- tree: a leaf's children, and the root's parent, are the head

template <class K, class V, class Compare, class Allocator>
void tree<K, V, Compare, Allocator>::Init()
{
    mHead = (Node *)operator new(sizeof(Node));
    mHead->mLeft = mHead;
    mHead->mParent = mHead;
    mHead->mRight = mHead;
    mHead->mIsBlack = true;
    mHead->mIsNil = true;
    mSize = 0;
}

template <class K, class V, class Compare, class Allocator>
void tree<K, V, Compare, Allocator>::clear()
{
    // the nodes one by one, each after its children
    Node *node = mHead->mParent;
    while (!node->mIsNil) {
        if (!node->mLeft->mIsNil) {
            node = node->mLeft;
        } else if (!node->mRight->mIsNil) {
            node = node->mRight;
        } else {
            Node *parent = node->mParent;
            if (!parent->mIsNil) {
                if (parent->mLeft == node)
                    parent->mLeft = mHead;
                else
                    parent->mRight = mHead;
            }
            node->mValue.~V();
            operator delete(node);
            node = parent;
        }
    }
    mHead->mLeft = mHead;
    mHead->mParent = mHead;
    mHead->mRight = mHead;
    mSize = 0;
}

template <class K, class V, class Compare, class Allocator>
void tree<K, V, Compare, Allocator>::Tidy()
{
    clear();
    operator delete(mHead);
    mHead = 0;
}

// node for node, the same shape
template <class K, class V, class Compare, class Allocator>
void tree<K, V, Compare, Allocator>::Copy(const tree<K, V, Compare, Allocator> &other)
{
    Node *from = other.mHead->mParent;
    Node *parent = mHead;
    bool isLeft = false;
    if (from->mIsNil)
        return;
    for (;;) {
        Node *node = (Node *)operator new(sizeof(Node));
        new ((void *)&node->mValue) V(from->mValue);
        node->mLeft = mHead;
        node->mRight = mHead;
        node->mParent = parent;
        node->mIsBlack = from->mIsBlack;
        node->mIsNil = false;
        if (parent == mHead)
            mHead->mParent = node;
        else if (isLeft)
            parent->mLeft = node;
        else
            parent->mRight = node;
        // on to the next in this order: node, left, right
        if (!from->mLeft->mIsNil) {
            from = from->mLeft;
            isLeft = true;
            parent = node;
            continue;
        }
        while (from->mRight->mIsNil || !node->mRight->mIsNil) {
            from = from->mParent;
            node = node->mParent;
            if (node == mHead)
                goto copied;
        }
        from = from->mRight;
        isLeft = false;
        parent = node;
    }
copied:
    Node *end;
    for (end = mHead->mParent; !end->mLeft->mIsNil; end = end->mLeft)
        ;
    mHead->mLeft = end;
    for (end = mHead->mParent; !end->mRight->mIsNil; end = end->mRight)
        ;
    mHead->mRight = end;
    mSize = other.mSize;
}

template <class K, class V, class Compare, class Allocator>
tree<K, V, Compare, Allocator> &tree<K, V, Compare, Allocator>::operator=(const tree<K, V, Compare, Allocator> &other)
{
    if (this != &other) {
        clear();
        Copy(other);
    }
    return *this;
}

// a value begins with its key: it's the key in a set, a pair in a map
#define KEY(node) (*(const K *)&(node)->mValue)

template <class K, class V, class Compare, class Allocator>
tree<K, V, Compare, Allocator>::Node *tree<K, V, Compare, Allocator>::LowerBound(const K &key) const
{
    Node *found = mHead;
    Node *node = mHead->mParent;
    while (!node->mIsNil) {
        if (mCompare(KEY(node), key)) {
            node = node->mRight;
        } else {
            found = node;
            node = node->mLeft;
        }
    }
    return found;
}

template <class K, class V, class Compare, class Allocator>
tree<K, V, Compare, Allocator>::Node *tree<K, V, Compare, Allocator>::UpperBound(const K &key) const
{
    Node *found = mHead;
    Node *node = mHead->mParent;
    while (!node->mIsNil) {
        if (mCompare(key, KEY(node))) {
            found = node;
            node = node->mLeft;
        } else {
            node = node->mRight;
        }
    }
    return found;
}

template <class K, class V, class Compare, class Allocator>
tree<K, V, Compare, Allocator>::iterator tree<K, V, Compare, Allocator>::find(const K &key) const
{
    Node *found = mHead;
    Node *node = mHead->mParent;
    while (!node->mIsNil) {
        if (mCompare(KEY(node), key)) {
            node = node->mRight;
        } else {
            found = node;
            node = node->mLeft;
        }
    }
    if (found != mHead && mCompare(key, KEY(found)))
        found = mHead;
    return iterator(found);
}

// the walk to the next one (the iterator's Next, which VC6 can only have for each
// tree on its own), and the turns that keep the tree balanced
template <class Node>
inline Node *TreeNext(Node *node)
{
    if (node->mIsNil)
        return node;
    if (!node->mRight->mIsNil) {
        node = node->mRight;
        while (!node->mLeft->mIsNil)
            node = node->mLeft;
        return node;
    }
    Node *parent = node->mParent;
    while (!parent->mIsNil && node == parent->mRight) {
        node = parent;
        parent = parent->mParent;
    }
    return parent;
}

template <class Node>
inline void TreeReplace(Node *head, Node *old, Node *by)
{
    if (head->mParent == old)
        head->mParent = by;
    else if (old == old->mParent->mLeft)
        old->mParent->mLeft = by;
    else
        old->mParent->mRight = by;
}

template <class Node>
inline void TreeTurnLeft(Node *head, Node *node)
{
    Node *right = node->mRight;
    node->mRight = right->mLeft;
    if (!right->mLeft->mIsNil)
        right->mLeft->mParent = node;
    right->mParent = node->mParent;
    TreeReplace(head, node, right);
    right->mLeft = node;
    node->mParent = right;
}

template <class Node>
inline void TreeTurnRight(Node *head, Node *node)
{
    Node *left = node->mLeft;
    node->mLeft = left->mRight;
    if (!left->mRight->mIsNil)
        left->mRight->mParent = node;
    left->mParent = node->mParent;
    TreeReplace(head, node, left);
    left->mRight = node;
    node->mParent = left;
}

// a new node below parent, and the tree balanced again
template <class Node, class V>
inline Node *TreeAdd(Node *head, Node *parent, bool isLeft, const V &value)
{
    Node *added = (Node *)operator new(sizeof(Node));
    new ((void *)&added->mValue) V(value);
    added->mLeft = head;
    added->mRight = head;
    added->mParent = parent;
    added->mIsBlack = false;
    added->mIsNil = false;
    if (parent == head) {
        head->mParent = added;
        head->mLeft = added;
        head->mRight = added;
    } else if (isLeft) {
        parent->mLeft = added;
        if (parent == head->mLeft)
            head->mLeft = added;
    } else {
        parent->mRight = added;
        if (parent == head->mRight)
            head->mRight = added;
    }
    Node *node = added;
    while (!node->mParent->mIsBlack) {
        Node *grandparent = node->mParent->mParent;
        bool isParentLeft = node->mParent == grandparent->mLeft;
        Node *uncle = isParentLeft ? grandparent->mRight : grandparent->mLeft;
        if (!uncle->mIsBlack) {
            node->mParent->mIsBlack = true;
            uncle->mIsBlack = true;
            grandparent->mIsBlack = false;
            node = grandparent;
        } else if (isParentLeft) {
            if (node == node->mParent->mRight) {
                node = node->mParent;
                TreeTurnLeft(head, node);
            }
            node->mParent->mIsBlack = true;
            grandparent->mIsBlack = false;
            TreeTurnRight(head, grandparent);
        } else {
            if (node == node->mParent->mLeft) {
                node = node->mParent;
                TreeTurnRight(head, node);
            }
            node->mParent->mIsBlack = true;
            grandparent->mIsBlack = false;
            TreeTurnLeft(head, grandparent);
        }
    }
    head->mParent->mIsBlack = true;
    return added;
}

template <class K, class V, class Compare, class Allocator>
pair<tree<K, V, Compare, Allocator>::iterator, bool> tree<K, V, Compare, Allocator>::insert(const V &value)
{
    const K &key = *(const K *)&value;
    Node *parent = mHead;
    Node *node = mHead->mParent;
    bool isLeft = true;
    Node *notLess = mHead;
    while (!node->mIsNil) {
        parent = node;
        isLeft = !mCompare(KEY(node), key);
        if (isLeft)
            notLess = node;
        node = isLeft ? node->mLeft : node->mRight;
    }
    if (notLess != mHead && !mCompare(key, KEY(notLess)))
        return pair<iterator, bool>(iterator(notLess), false);

    Node *added = TreeAdd(mHead, parent, isLeft, value);
    ++mSize;
    return pair<iterator, bool>(iterator(added), true);
}

template <class K, class V, class Compare, class Allocator>
tree<K, V, Compare, Allocator>::iterator tree<K, V, Compare, Allocator>::erase(iterator where)
{
    Node *erased = (Node *)((char *)&*where - (size_t)&((Node *)0)->mValue);
    Node *next = TreeNext(erased);
    Node *child;            // takes the place of the one that's unlinked
    Node *parent;
    bool wasBlack = erased->mIsBlack;
    if (erased->mLeft->mIsNil || erased->mRight->mIsNil) {
        child = erased->mLeft->mIsNil ? erased->mRight : erased->mLeft;
        parent = erased->mParent;
        TreeReplace(mHead, erased, child);
        if (!child->mIsNil)
            child->mParent = parent;
    } else {
        // the next one has no left child: it takes erased's place
        wasBlack = next->mIsBlack;
        child = next->mRight;
        parent = next->mParent;
        if (parent == erased) {
            parent = next;
        } else {
            parent->mLeft = child;
            if (!child->mIsNil)
                child->mParent = parent;
            next->mRight = erased->mRight;
            next->mRight->mParent = next;
        }
        next->mLeft = erased->mLeft;
        next->mLeft->mParent = next;
        next->mParent = erased->mParent;
        TreeReplace(mHead, erased, next);
        next->mIsBlack = erased->mIsBlack;
    }
    if (wasBlack) {
        while (child != mHead->mParent && child->mIsBlack) {
            Node *sibling;
            if (child == parent->mLeft) {
                sibling = parent->mRight;
                if (!sibling->mIsBlack) {
                    sibling->mIsBlack = true;
                    parent->mIsBlack = false;
                    TreeTurnLeft(mHead, parent);
                    sibling = parent->mRight;
                }
                if (sibling->mLeft->mIsBlack && sibling->mRight->mIsBlack) {
                    sibling->mIsBlack = false;
                    child = parent;
                    parent = parent->mParent;
                    continue;
                }
                if (sibling->mRight->mIsBlack) {
                    sibling->mLeft->mIsBlack = true;
                    sibling->mIsBlack = false;
                    TreeTurnRight(mHead, sibling);
                    sibling = parent->mRight;
                }
                sibling->mIsBlack = parent->mIsBlack;
                parent->mIsBlack = true;
                sibling->mRight->mIsBlack = true;
                TreeTurnLeft(mHead, parent);
            } else {
                sibling = parent->mLeft;
                if (!sibling->mIsBlack) {
                    sibling->mIsBlack = true;
                    parent->mIsBlack = false;
                    TreeTurnRight(mHead, parent);
                    sibling = parent->mLeft;
                }
                if (sibling->mLeft->mIsBlack && sibling->mRight->mIsBlack) {
                    sibling->mIsBlack = false;
                    child = parent;
                    parent = parent->mParent;
                    continue;
                }
                if (sibling->mLeft->mIsBlack) {
                    sibling->mRight->mIsBlack = true;
                    sibling->mIsBlack = false;
                    TreeTurnLeft(mHead, sibling);
                    sibling = parent->mLeft;
                }
                sibling->mIsBlack = parent->mIsBlack;
                parent->mIsBlack = true;
                sibling->mLeft->mIsBlack = true;
                TreeTurnRight(mHead, parent);
            }
            break;
        }
        if (child != mHead)
            child->mIsBlack = true;
    }
    erased->mValue.~V();
    operator delete(erased);
    --mSize;
    // the head's ends
    Node *end;
    for (end = mHead->mParent; !end->mIsNil && !end->mLeft->mIsNil; end = end->mLeft)
        ;
    mHead->mLeft = end;
    for (end = mHead->mParent; !end->mIsNil && !end->mRight->mIsNil; end = end->mRight)
        ;
    mHead->mRight = end;
    return iterator(next);
}

template <class K, class V, class Compare, class Allocator>
tree<K, V, Compare, Allocator>::iterator tree<K, V, Compare, Allocator>::erase(iterator first, iterator last)
{
    if (first == begin() && last == end())
        clear();
    else
        while (first != last)
            first = erase(first);
    return first == last ? last : begin();
}

// --- deque

template <class T, class Allocator>
void deque<T, Allocator>::Free()
{
    for (size_type i = 0; i < mMapSize; i++)
        operator delete(mMap[i]);
    operator delete(mMap);
    mMap = 0;
    mMapSize = 0;
}

template <class T, class Allocator>
deque<T, Allocator>::deque(const deque<T, Allocator> &other)
    : mAllocator(other.mAllocator), mMap(0), mMapSize(0), mOffset(0), mSize(0)
{
    for (iterator at(other.mOffset, &other); at != iterator(other.mOffset + other.mSize, &other); ++at)
        push_back(*at);
}

template <class T, class Allocator>
deque<T, Allocator> &deque<T, Allocator>::operator=(const deque<T, Allocator> &other)
{
    if (this != &other) {
        while (!empty())
            pop_back();
        for (iterator at(other.mOffset, &other); at != iterator(other.mOffset + other.mSize, &other); ++at)
            push_back(*at);
    }
    return *this;
}

// room for more blocks: those from the first one on move behind the others
template <class T, class Allocator>
void deque<T, Allocator>::GrowMap(size_type blocks)
{
    size_type first = mOffset / kPerBlock;
    if (blocks < mMapSize / 2 && mMapSize < 0x10000000)
        blocks = mMapSize / 2;
    if (mMapSize == 0 && blocks < 8)
        blocks = 8;
    T **map = (T **)operator new((mMapSize + blocks) * sizeof(T *));
    size_type i;
    for (i = 0; i < mMapSize + blocks; i++)
        map[i] = 0;
    for (i = first; i < mMapSize; i++)
        map[i] = mMap[i];
    for (i = 0; i < first; i++)
        map[(mMapSize + i) % (mMapSize + blocks)] = mMap[i];
    operator delete(mMap);
    mMap = map;
    mMapSize += blocks;
}

#undef KEY

}

#endif
