// A file that isn't one: a loader reads random numbers from it, and each read is
// written down by its type. One read fails in the middle, and from some place on all
// do, so that a loader comes to an end whatever it reads as a count.
#ifndef TESTS_EE_SCRIPTEDFILE_H
#define TESTS_EE_SCRIPTEDFILE_H

#include "../difftest/Difftest.h"

#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/FSFile.h"
#include "../../src/lle/UString.h"

class ScriptedFile : public FSFile {
public:
    // reads: how many there are at most; one: which of them fails, though the next don't
    ScriptedFile(Test &t, U32 reads, U32 one) : mTest(&t), mReads(reads), mOne(one), mCount(0), mLastNone(0xffffffff), mMost(200) {}
    // from this read on there's no 0xffffffff, where it would be a count
    void SetLastNone(U32 read) { mLastNone = read; }
    // the largest U32, where most are counts
    void SetMost(U32 most)
    {
        mMost = most;
        mLastNone = 0;
    }

    virtual S32 Create() { return keseOK; }
    virtual S32 Close() { return keseOK; }
    virtual S32 Copy(const UString &, bool, bool) { return keseOK; }
    virtual S32 Delete() { return keseOK; }
    virtual void GetDirectory(UString &) const {}
    virtual const UString &GetDirectory() const { return mName; }
    virtual void GetFile(UString &) const {}
    virtual const UString &GetFile() const { return mName; }
    virtual bool GetIsOpen() const { return true; }
    virtual void GetVolume(UString &) const {}
    virtual const UString &GetVolume() const { return mName; }
    virtual S32 Open(U32) { return keseOK; }
    virtual S32 Read(unsigned char *data, U32 size, U32 &read) { return Bytes((char *)data, size, read, 1); }
    virtual S32 Read(char *data, U32 size, U32 &read) { return Bytes(data, size, read, 2); }
    virtual S32 Read(U32 &value)
    {
        value = 3;                  // if it fails, too: some store it or count to it all the same
        if (Fails(3))
            return keFailed;
        value = mTest->OneIn(10) && mCount <= mLastNone ? 0xffffffff : mTest->OneIn(10) && mMost > 5 ? mTest->Random(5, mMost)
            : mTest->Random(0, mMost < 4 ? mMost : 4);
        return keseOK;
    }
    virtual S32 Read(S32 &value)
    {
        value = 3;
        if (Fails(4))
            return keFailed;
        value = mTest->Random(0, 4);
        return keseOK;
    }
    virtual S32 Read(unsigned short &value) { return Small(value, 5); }
    virtual S32 Read(short &value) { return Small(value, 6); }
    virtual S32 Read(unsigned char &value) { return Small(value, 7); }
    virtual S32 Read(signed char &value) { return Small(value, 8); }
    virtual S32 Read(float &value)
    {
        value = 1.0f;
        if (Fails(9))
            return keFailed;
        value = mTest->OneIn(3) ? 0.0f : mTest->RandomFloat(-100.0f, 100.0f);
        return keseOK;
    }
    virtual S32 Read(double &value)
    {
        value = 1.0;
        if (Fails(10))
            return keFailed;
        value = mTest->Random(-9, 9) * 0.5;
        return keseOK;
    }
    virtual S32 Read(bool &value)
    {
        value = false;
        if (Fails(11))
            return keFailed;
        value = mTest->OneIn(2);
        return keseOK;
    }
    virtual void SetDirectory(const UString &) {}
    virtual void SetFile(const UString &) {}
    virtual void SetVolume(const UString &) {}
    virtual S32 Write(const unsigned char *data, U32 size, U32 &written) { return Note(data, written = size); }
    virtual S32 Write(const char *data, U32 size, U32 &written) { return Note(data, written = size); }
    virtual S32 Write(const U32 &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const S32 &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const unsigned short &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const short &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const unsigned char &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const signed char &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const float &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const double &value) { return Note(&value, sizeof(value)); }
    virtual S32 Write(const bool &value) { return Note(&value, sizeof(value)); }

    // for what loads a part and is replaced: whether that fails
    S32 Part(S32 what)
    {
        mTest->Put(what);
        return Fails(12) ? keFailed : keseOK;
    }
    U32 GetCount() const { return mCount; }

private:
    enum { keFailed = 77 };

    bool Fails(S32 type)
    {
        mTest->Put(type);
        mCount++;
        return mCount == mOne || mCount > mReads;
    }
    template <class T>
    S32 Small(T &value, S32 type)
    {
        value = 0;
        if (Fails(type))
            return keFailed;
        value = (T)mTest->Random(0, 9);
        return keseOK;
    }
    S32 Bytes(char *data, U32 size, U32 &read, S32 type)
    {
        mTest->Put(size);
        if (Fails(type))
            return keFailed;
        for (read = 0; read < size; read++)
            data[read] = (char)mTest->Random('a', 'z');
        return keseOK;
    }
    S32 Note(const void *data, U32 size)
    {
        mTest->Put(data, size);
        return Fails(13) ? keFailed : keseOK;
    }

    Test *mTest;
    U32 mReads;
    U32 mOne;
    U32 mCount;
    U32 mLastNone;
    U32 mMost;
    UString mName;
};

#endif
