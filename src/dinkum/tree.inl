// What map and set are made of (see map). Members that are functions of their
// own in the original are only declared.
#ifndef DINKUM_TREE
#define DINKUM_TREE

#include "memory.inl"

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

// The comparison and the allocator, as the library's own base passes them: one
// by reference, the other by value. Its constructor is a function of its own
// where little is inlined (lle:100446ce).
template <class Compare, class Allocator>
class tree_base {
protected:
    tree_base(const Compare &compare, Allocator from) : mCompare(compare), mAllocator(from) {}

    Compare mCompare;
    Allocator mAllocator;
};

template <class K, class V, class Compare, class Allocator>
class tree : protected tree_base<Compare, Allocator> {
    typedef tree_base<Compare, Allocator> Base;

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
    static V &Value(Node *node) { return node->mValue; }

    typedef size_t size_type;

    class iterator {
    public:
        iterator() : mNode(0) {}
        iterator(Node *node) : mNode(node) {}

        V &operator*() const { return Value(mNode); }
        V *operator->() const { return &**this; }
        iterator &operator++() { Next(); return *this; }
        iterator &operator--() { Previous(); return *this; }
        bool operator==(const iterator &other) const { return mNode == other.mNode; }
        bool operator!=(const iterator &other) const { return !(*this == other); }

    private:
        void Next();
        void Previous();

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
    tree &operator=(const tree &other);

    Allocator get_allocator() const { return mAllocator; }
    Compare key_comp() const { return mCompare; }

    iterator begin() const { return iterator(Left(mHead)); }
    iterator end() const { return iterator(mHead); }
    reverse_iterator rbegin() const { return reverse_iterator(end()); }
    reverse_iterator rend() const { return reverse_iterator(begin()); }
    size_type size() const { return mSize; }
    bool empty() const { return size() == 0; }

    iterator find(const K &key) const;
    iterator lower_bound(const K &key) const { return iterator(LowerBound(key)); }
    iterator upper_bound(const K &key) const { return iterator(UpperBound(key)); }
    pair<iterator, iterator> equal_range(const K &key) const
    {
        return pair<iterator, iterator>(lower_bound(key), upper_bound(key));
    }
    pair<iterator, bool> insert(const V &value);
    pair<iterator, bool> InsertMulti(const V &value);    // multimap's insert: a key can be there more than once
    iterator erase(iterator where);
    iterator erase(iterator first, iterator last);
    size_type erase(const K &key);
    void clear();

private:
    Node *LowerBound(const K &key) const;
    Node *UpperBound(const K &key) const;
    void Init();
    void Copy(const tree &other);
    void Tidy();

    Node *mHead;
    size_type mSize;
};

}

#endif
