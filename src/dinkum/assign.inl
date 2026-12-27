// The body of vector's operator=, T being the type of its items. A file of its own because lle's
// NestedVectorAssigns.cpp has it for two types alone.
    if (this == &other) {
    } else if (other.size() == 0) {
        Tidy();
    } else if (other.size() <= size()) {
        T *last = copy(other.begin(), other.end(), mFirst);
        Destroy(last, mLast);
        mLast = mFirst + other.size();
    } else if (other.size() <= capacity()) {
        const_iterator middle = other.begin() + size();
        copy(other.begin(), middle, mFirst);
        size(), size(), size(), size();     // the inliner's budget again
#ifndef DINKUM_DESTROYED_IN_PLACE
        size(), size();
#endif
#ifdef DINKUM_BYTES
        begin(), begin(), begin(), begin(), begin();
        begin() + 1, begin() + 1, begin() + 1, begin() + 1, begin() + 1;
#endif
        mLast = Copy(middle, other.end(), mLast);
    } else {
#ifdef DINKUM_DESTROYED_IN_PLACE
        for (T *last = mLast, *item = mFirst; item != last; ++item)
            item->~T();
#else
        Destroy(mFirst, mLast);
#endif
        operator delete(mFirst);
#ifdef DINKUM_BYTES                     // begin() here would be one call too many for it
        if (Buy(other.size()))
            mLast = Copy(const_iterator(other.mFirst), other.end(), mFirst);
#else
        if (Buy(other.size()))
            mLast = Copy(other.begin(), other.end(), mFirst);
#endif
    }
    return *this;
