// What map and set are made of (see map). Members that are functions of their
// own in the original are only declared.
#ifndef DINKUM_TREE
#define DINKUM_TREE

#include "memory.inl"
#ifdef DINKUM_BODIES
#include "stdexcept"
#endif

namespace std {

template <class T>
struct less {
    bool operator()(const T &left, const T &right) const { return left < right; }
};

template <class T>
struct greater {
    bool operator()(const T &left, const T &right) const { return left > right; }
};

template <class A, class B>
struct pair {
    pair() : first(A()), second(B()) {}
    pair(const A &a, const B &b) : first(a), second(b) {}
    template <class C, class D>
    pair(const pair<C, D> &other) : first(other.first), second(other.second) {}
#ifdef DINKUM_MADE_IN_PLACE // a class with this one is constructed where a function returns it
    pair(const pair &other) : first(other.first), second(other.second) {}
#endif

    A first;
    B second;
};

template <class A, class B>
inline bool operator<(const pair<A, B> &left, const pair<A, B> &right)
{
    return left.first < right.first || !(right.first < left.first) && left.second < right.second;
}

template <class A, class B>
inline pair<A, B> make_pair(const A &a, const B &b)
{
    return pair<A, B>(a, b);
}

inline void SwapColors(bool &left, bool &right)         // our name
{
    bool isBlack = left;
    left = right;
    right = isBlack;
}

// The comparison and the allocator, as the library's own base passes them: one
// by reference, the other by value. Its constructor is a function of its own
// where little is inlined (lle:100446ce). In ee it is one more often: a call
// that does nothing costs what is inlined, as it seems to (docs/DECOMPILING.md).
template <class Compare, class Allocator>
class tree_base {
protected:
#if defined(LLE_BUILD) || defined(DINKUM_INLINE_DEEPER) || defined(PORT)
    tree_base(const Compare &compare, Allocator from) : mCompare(compare), mAllocator(from) {}
#else
    void Nothing() {}
    tree_base(const Compare &compare, Allocator from) : mCompare(compare), mAllocator(from) { Nothing(); }
#endif

    Compare mCompare;
    Allocator mAllocator;
};

}

struct TreeInstances;

namespace std {

template <class K, class V, class Compare, class Allocator>
class tree : protected tree_base<Compare, Allocator> {
    typedef tree_base<Compare, Allocator> Base;
    friend struct ::TreeInstances;             // TreeInstances.h

    struct Node {
        Node *mLeft;
        Node *mParent;
        Node *mRight;
        V mValue;
        bool mIsBlack;
        bool mIsNil;
    };

public:
    static Node *&Left(Node *node) { return node->mLeft; }
    static Node *&Parent(Node *node) { return node->mParent; }
    static Node *&Right(Node *node) { return node->mRight; }
    static bool &IsBlack(Node *node) { return node->mIsBlack; }
    static bool &IsNil(Node *node) { return node->mIsNil; }
    Node *&Root() { return Parent(mHead); }
    Node *&First() { return Left(mHead); }
    Node *&Last() { return Right(mHead); }
    static V &Value(Node *node) { return node->mValue; }
    // a value begins with its key: it's the key in a set, a pair in a map
    static const K &KeyOf(const V &value) { return *(const K *)&value; }
    static const K &Key(Node *node) { return KeyOf(Value(node)); }
    static Node *Leftmost(Node *node)
    {
        while (!node->mLeft->mIsNil)
            node = node->mLeft;
        return node;
    }
    static Node *Rightmost(Node *node)
    {
        while (!node->mRight->mIsNil)
            node = node->mRight;
        return node;
    }

    typedef size_t size_type;

    class iterator {
    public:
        iterator() : mNode(0) {}
        iterator(Node *node) : mNode(node) {}

        V &operator*() const { return Value(mNode); }
        V *operator->() const { return &**this; }
        iterator &operator++() { Next(); return *this; }
        iterator operator++(int) { iterator before = *this; ++*this; return before; }
        iterator &operator--() { Previous(); return *this; }
        bool operator==(const iterator &other) const { return mNode == other.mNode; }
        bool operator!=(const iterator &other) const { return !(*this == other); }
#ifdef DINKUM_BODIES
        friend bidirectional_iterator_tag IteratorCategory(const iterator &) { return bidirectional_iterator_tag(); }
#endif

    private:
        friend class tree<K, V, Compare, Allocator>;
#ifdef DINKUM_BODIES // as vector's
        void Next()
        {
            if (mNode->mIsNil) {
            } else if (!mNode->mRight->mIsNil) {
                mNode = Leftmost(mNode->mRight);
            } else {
                Node *parent;
                while (!(parent = mNode->mParent)->mIsNil && mNode == parent->mRight)
                    mNode = parent;
                mNode = parent;
            }
        }
        void Previous()
        {
            if (mNode->mIsNil) {
                mNode = mNode->mRight;
            } else if (!mNode->mLeft->mIsNil) {
                mNode = Rightmost(mNode->mLeft);
            } else {
                Node *parent;
                while (!(parent = mNode->mParent)->mIsNil && mNode == parent->mLeft)
                    mNode = parent;
                if (!parent->mIsNil)
                    mNode = parent;
            }
        }
#else
        void Next();
        void Previous();
#endif

        Node *mNode;
    };

    class reverse_iterator {
    public:
        reverse_iterator() {}
        explicit reverse_iterator(iterator at) : mAt(at) {}

        V &operator*() const { iterator before = mAt; return *--before; }
        reverse_iterator &operator++() { --mAt; return *this; }
        bool operator==(const reverse_iterator &other) const { return mAt == other.mAt; }
        bool operator!=(const reverse_iterator &other) const { return !(*this == other); }

    private:
        iterator mAt;                   // the one after it
    };

    tree(const Compare &compare, const Allocator &from) : Base(compare, from) { Init(); }
    tree(const tree &other) : Base(other.key_comp(), other.get_allocator()) { Init(); Copy(other); }
    ~tree() { Tidy(); }
#ifdef DINKUM_BODIES // as vector's
    tree &operator=(const tree &other)
    {
        if (this != &other) {
            erase(begin(), end());
            mCompare = other.mCompare;
            Copy(other);
        }
        return *this;
    }
#else
    tree &operator=(const tree &other);
#endif

    Allocator get_allocator() const { return mAllocator; }
    Compare key_comp() const { return mCompare; }

    iterator begin() const { return iterator(Left(mHead)); }
    iterator end() const { return iterator(mHead); }
    reverse_iterator rbegin() const { return reverse_iterator(end()); }
    reverse_iterator rend() const { return reverse_iterator(begin()); }
    size_type size() const { return mSize; }
    bool empty() const { return size() == 0; }

    iterator lower_bound(const K &key) const { return iterator(LowerBound(key)); }
    iterator upper_bound(const K &key) const { return iterator(UpperBound(key)); }
    pair<iterator, iterator> equal_range(const K &key) const
    {
        return pair<iterator, iterator>(lower_bound(key), upper_bound(key));
    }
#ifdef DINKUM_BODIES // as vector's
    size_type max_size() const { size_type count = (size_type)(-1) / sizeof(V); return 0 < count ? count : 1; }

    iterator erase(iterator where)
    {
        if (IsNil(where.mNode))
            out_of_range("invalid map/set<T> iterator")._Raise();
        Node *erased = where.mNode;
        ++where;
        Node *by = erased;              // the one that leaves its place
        Node *child;                    // which takes that
        Node *parent;
        if (IsNil(Left(by)))
            child = Right(by);
        else if (IsNil(Right(by)))
            child = Left(by);
        else
            by = Leftmost(Right(by)), child = Right(by);
        if (by == erased) {
            parent = Parent(erased);
            if (!IsNil(child))
                Parent(child) = parent;
            if (Root() == erased)
                Root() = child;
            else if (Left(parent) == erased)
                Left(parent) = child;
            else
                Right(parent) = child;
            if (First() == erased)
                if (IsNil(Right(erased)))
                    First() = parent;
                else
                    First() = Leftmost(child);
            if (Last() == erased)
                if (IsNil(Left(erased)))
                    Last() = parent;
                else
                    Last() = Rightmost(child);
        } else {
            Parent(Left(erased)) = by;
            Left(by) = Left(erased);
            if (by == Right(erased)) {
                parent = by;
            } else {
                parent = Parent(by);
                if (!IsNil(child))
                    Parent(child) = parent;
                Left(parent) = child;
                Right(by) = Right(erased);
                Parent(Right(erased)) = by;
            }
            if (Root() == erased)
                Root() = by;
            else if (Left(Parent(erased)) == erased)
                Left(Parent(erased)) = by;
            else
                Right(Parent(erased)) = by;
            Parent(by) = Parent(erased);
            SwapColors(IsBlack(by), IsBlack(erased));
        }
        if (IsBlack(erased) == true) {
            for (; child != Root() && IsBlack(child) == true; parent = Parent(child)) {
                if (child == Left(parent)) {
                    Node *sibling = Right(parent);
                    if (IsBlack(sibling) == false) {
                        IsBlack(sibling) = true;
                        IsBlack(parent) = false;
                        TurnLeft(parent);
                        sibling = Right(parent);
                    }
                    if (IsNil(sibling)) {
                        child = parent;
                    } else if (IsBlack(Left(sibling)) == true && IsBlack(Right(sibling)) == true) {
                        IsBlack(sibling) = false;
                        child = parent;
                    } else {
                        if (IsBlack(Right(sibling)) == true) {
                            IsBlack(Left(sibling)) = true;
                            IsBlack(sibling) = false;
                            TurnRight(sibling);
                            sibling = Right(parent);
                        }
                        IsBlack(sibling) = IsBlack(parent);
                        IsBlack(parent) = true;
                        IsBlack(Right(sibling)) = true;
                        TurnLeft(parent);
                        break;
                    }
                } else {
                    Node *sibling = Left(parent);
                    if (IsBlack(sibling) == false) {
                        IsBlack(sibling) = true;
                        IsBlack(parent) = false;
                        TurnRight(parent);
                        sibling = Left(parent);
                    }
                    if (IsNil(sibling)) {
                        child = parent;
                    } else if (IsBlack(Right(sibling)) == true && IsBlack(Left(sibling)) == true) {
                        IsBlack(sibling) = false;
                        child = parent;
                    } else {
                        if (IsBlack(Left(sibling)) == true) {
                            IsBlack(Right(sibling)) = true;
                            IsBlack(sibling) = false;
                            TurnLeft(sibling);
                            sibling = Left(parent);
                        }
                        IsBlack(sibling) = IsBlack(parent);
                        IsBlack(parent) = true;
                        IsBlack(Left(sibling)) = true;
                        TurnRight(parent);
                        break;
                    }
                }
            }
            IsBlack(child) = true;
        }
        Destroy(&Value(erased));
        operator delete(erased);
        if (0 < mSize)
            --mSize;
        return where;
    }

    void clear()
    {
        erase(begin(), end());
    }

    iterator erase(iterator first, iterator last)
    {
        if (size() == 0 || first != begin() || last != end()) {
            while (first != last)
                erase(first++);
            return first;
        }
        EraseNodes(mHead->mParent);
        mHead->mParent = mHead;
        mSize = 0;
        mHead->mLeft = mHead;
        mHead->mRight = mHead;
        return begin();
    }

    size_type erase(const K &key)
    {
        pair<iterator, iterator> range = equal_range(key);
        size_type count = 0;
        Distance(range.first, range.second, count);
        erase(range.first, range.second);
        return count;
    }

    iterator find(const K &key) const
    {
        iterator found = lower_bound(key);
        return found == end() || mCompare(key, Key(found.mNode)) ? end() : found;
    }

    pair<iterator, bool> insert(const V &value)
    {
        Node *node = mHead->mParent;
        Node *parent = mHead;
        bool isLeft = true;
        while (!node->mIsNil) {
            parent = node;
            isLeft = mCompare(KeyOf(value), Key(node));
            node = isLeft ? node->mLeft : node->mRight;
        }
        iterator before = iterator(parent);
        if (!isLeft)
            ;
        else if (before == begin())
            return pair<iterator, bool>(InsertAt(true, parent, value), true);
        else
            --before;
        if (mCompare(Key(before.mNode), KeyOf(value)))
            return pair<iterator, bool>(InsertAt(isLeft, parent, value), true);
        else
            return pair<iterator, bool>(before, false);
    }

    pair<iterator, bool> InsertMulti(const V &value)
    {
        Node *node = mHead->mParent;
        Node *parent = mHead;
        bool isLeft = true;
        while (!node->mIsNil) {
            parent = node;
            isLeft = mCompare(KeyOf(value), Key(node));
            node = isLeft ? node->mLeft : node->mRight;
        }
        return pair<iterator, bool>(InsertAt(isLeft, parent, value), true);
    }
#else
    iterator erase(iterator where);
    iterator find(const K &key) const;
    pair<iterator, bool> insert(const V &value);
    pair<iterator, bool> InsertMulti(const V &value);    // multimap's insert: a key can be there more than once
    iterator erase(iterator first, iterator last);
    size_type erase(const K &key);
    void clear();
#endif

private:
#ifdef DINKUM_BODIES
    void Init()
    {
        mHead = BuyNode(0, true);
        mHead->mIsNil = true;
        mHead->mParent = mHead;
        mHead->mLeft = mHead;
        mHead->mRight = mHead;
        mSize = 0;
    }

    void Tidy()
    {
        erase(begin(), end());
        operator delete(mHead);
        mHead = 0;
        mSize = 0;
    }

    Node *LowerBound(const K &key) const
    {
        Node *node = mHead->mParent;
        Node *found = mHead;
        while (!node->mIsNil) {
            if (mCompare(Key(node), key)) {
                node = node->mRight;
            } else {
                found = node;
                node = node->mLeft;
            }
        }
        return found;
    }

    Node *UpperBound(const K &key) const
    {
        Node *node = mHead->mParent;
        Node *found = mHead;
        while (!node->mIsNil) {
            if (mCompare(key, Key(node))) {
                found = node;
                node = node->mLeft;
            } else {
                node = node->mRight;
            }
        }
        return found;
    }

    void EraseNodes(Node *node)
    {
        for (Node *next = node; !next->mIsNil; node = next) {
            EraseNodes(next->mRight);
            next = next->mLeft;
            Destroy(&node->mValue);
            operator delete(node);
        }
    }

    void Copy(const tree &other)
    {
        Parent(mHead) = CopyNodes(other.mHead->mParent, mHead);
        mSize = other.size();
        if (!mHead->mParent->mIsNil) {
            mHead->mLeft = Leftmost(mHead->mParent);
            mHead->mRight = Rightmost(mHead->mParent);
        } else {
            mHead->mLeft = mHead;
            mHead->mRight = mHead;
        }
    }

    // a node and all below it, for a tree of this kind (our name)
    Node *CopyNodes(Node *from, Node *parent)
    {
        Node *first = mHead;
        if (!IsNil(from)) {
            Node *node = BuyNode(parent, IsBlack(from));
            begin(), begin(), begin(), begin();         // the inliner's budget: the pair's constructor is a call
            mAllocator.construct(&Value(node), Value(from));
            Left(node) = mHead;
            Right(node) = mHead;
            if (IsNil(first))
                first = node;
            Left(node) = CopyNodes(Left(from), node);
            Right(node) = CopyNodes(Right(from), node);
        }
        return first;
    }

    iterator InsertAt(bool isLeft, Node *parent, const V &value)
    {
        if (max_size() - 1 <= mSize)
            length_error("map/set<T> too long")._Raise();
        Node *added = BuyNode(parent, false);
        Left(added) = mHead;
        Right(added) = mHead;
        mAllocator.construct(&Value(added), value);
        ++mSize;
        if (parent == mHead) {
            Root() = added;
            First() = added;
            Last() = added;
        } else if (isLeft) {
            Left(parent) = added;
            if (parent == First())
                First() = added;
        } else {
            Right(parent) = added;
            if (parent == Last())
                Last() = added;
        }
        for (Node *node = added; IsBlack(Parent(node)) == false;) {
            if (Parent(node) == Left(Parent(Parent(node)))) {
                Node *uncle = Right(Parent(Parent(node)));
                if (IsBlack(uncle) == false) {
                    IsBlack(Parent(node)) = true;
                    IsBlack(uncle) = true;
                    IsBlack(Parent(Parent(node))) = false;
                    node = Parent(Parent(node));
                } else {
                    if (node == Right(Parent(node))) {
                        node = Parent(node);
                        TurnLeft(node);
                    }
                    IsBlack(Parent(node)) = true;
                    IsBlack(Parent(Parent(node))) = false;
                    TurnRight(Parent(Parent(node)));
                }
            } else {
                Node *uncle = Left(Parent(Parent(node)));
                if (IsBlack(uncle) == false) {
                    IsBlack(Parent(node)) = true;
                    IsBlack(uncle) = true;
                    IsBlack(Parent(Parent(node))) = false;
                    node = Parent(Parent(node));
                } else {
                    if (node == Left(Parent(node))) {
                        node = Parent(node);
                        TurnRight(node);
                    }
                    IsBlack(Parent(node)) = true;
                    IsBlack(Parent(Parent(node))) = false;
                    TurnLeft(Parent(Parent(node)));
                }
            }
        }
        IsBlack(Root()) = true;
        return iterator(added);
    }

    // the turns that keep the tree balanced (our names)
    void TurnLeft(Node *node)
    {
        Node *right = node->mRight;
        node->mRight = right->mLeft;
        if (!right->mLeft->mIsNil)
            right->mLeft->mParent = node;
        right->mParent = node->mParent;
        if (node == mHead->mParent)
            mHead->mParent = right;
        else if (node == node->mParent->mLeft)
            node->mParent->mLeft = right;
        else
            node->mParent->mRight = right;
        right->mLeft = node;
        node->mParent = right;
    }

    void TurnRight(Node *node)
    {
        Node *left = node->mLeft;
        node->mLeft = left->mRight;
        if (!left->mRight->mIsNil)
            left->mRight->mParent = node;
        left->mParent = node->mParent;
        if (node == mHead->mParent)
            mHead->mParent = left;
        else if (node == node->mParent->mRight)
            node->mParent->mRight = left;
        else
            node->mParent->mLeft = left;
        left->mRight = node;
        node->mParent = left;
    }
#else
    Node *LowerBound(const K &key) const;
    Node *UpperBound(const K &key) const;
    void Init();
    void Tidy();
    void Copy(const tree &other);
    iterator InsertAt(bool isLeft, Node *parent, const V &value);   // and balances the tree (our name)
    void EraseNodes(Node *node);                // it and all below it (our name)
#endif
    Node *BuyNode(Node *parent, bool isBlack)
    {
        Node *node = (Node *)operator new(sizeof(Node));
        node->mParent = parent;
        node->mIsBlack = isBlack;
        node->mIsNil = false;
        return node;
    }

    Node *mHead;
    size_type mSize;
};

}

#endif
