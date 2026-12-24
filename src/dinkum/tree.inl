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
inline pair<A, B> make_pair(const A &a, const B &b)
{
    return pair<A, B>(a, b);
}

// A tree's allocator and its order: a class of its own, as its constructor is a
// function of its own where it isn't inline
template <class Compare, class Allocator>
class treebase {
protected:
    treebase(const Allocator &from, Compare compare);

    Allocator mAllocator;
    Compare mCompare;
};

template <class K, class V, class Compare, class Allocator>
class tree : public treebase<Compare, Allocator> {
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
        bool operator==(const iterator &other) const { return mNode == other.mNode; }
        bool operator!=(const iterator &other) const { return !(*this == other); }

    private:
        void Next();

        Node *mNode;
    };

    tree(const Compare &compare, const Allocator &from) : treebase<Compare, Allocator>(from, compare) { Init(); }
    tree(const tree &other) 
        : treebase<Compare, Allocator>(other.get_allocator(), other.key_comp()) { Init(); Copy(other); }
    ~tree() { Tidy(); }
    tree &operator=(const tree &other);

    Allocator get_allocator() const { return mAllocator; }
    Compare key_comp() const { return mCompare; }

    iterator begin() const { return iterator(Left(mHead)); }
    iterator end() const { return iterator(mHead); }
    size_type size() const { return mSize; }
    bool empty() const { return size() == 0; }

    iterator find(const K &key) const;
    pair<iterator, bool> insert(const V &value);
    iterator erase(iterator where);
    iterator erase(iterator first, iterator last);
    size_type erase(const K &key);
    void clear();

private:
    void Init();
    void Copy(const tree &other);
    void Tidy();

    Node *mHead;
    size_type mSize;
};

}

#endif
