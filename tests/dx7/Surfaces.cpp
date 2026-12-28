// Copying a picture into another of another size: the four nearest pixels, weighted.
#define private public
#define protected public
#include "../difftest/Difftest.h"

#include "../../src/dx7/DX7Surface.h"

#include <string.h>

const S32 kLargest = 10;                // both ways, in pixels
const S32 kMargin = 3;                  // a row can be longer than what is seen of it

// as much as DX7Surface has, and what its virtual functions need
struct Picture {
    U32 mSurface[(sizeof(DX7Surface) + 3) / 4];
    U32 mPixels[(kLargest + 2) * (kLargest + kMargin + 2)];
    U32 mLocks;
    bool mLockFails;

    DX7Surface *operator->() { return (DX7Surface *)mSurface; }
};

static Picture sPictures[2];
static void *sFunctions[64];
static Test *sTest;

static S32 __fastcall Lock_(Picture *picture)
{
    sTest->Put((S32)(picture - sPictures));
    picture->mLocks++;
    return picture->mLockFails ? 3 : 0;
}
static S32 __fastcall Unlock_(Picture *picture)
{
    sTest->Put((S32)(picture - sPictures) + 10);
    picture->mLocks--;
    return sTest->OneIn(8) ? 4 : 0;
}
static void WrongFunction() { sTest->Put("another virtual function"); }

// The slots of Lock and Unlock, found out from the class itself: the only ones that say so
struct Slots : public DX7Surface {
    static S32 Of(const unsigned char *thunk)
    {
        // mov eax, [ecx]; jmp [eax + slot]
        return thunk[2] == 0xff && thunk[3] == 0x60 ? thunk[4] / 4 : *(const U32 *)(thunk + 4) / 4;
    }
};

template <class F>
static S32 SlotOf(F function)
{
    union {
        F mFunction;
        const unsigned char *mThunk;
    } both;
    both.mFunction = function;
    return Slots::Of(both.mThunk);
}

static void CopyPictures(Test &t, U32 depth)
{
    S32 (DX7Surface::*copy)(DX7Surface *, GERectangle &, GERectangle &);
    S32 i;

    t.Function(copy);
    sTest = &t;
    for (i = 0; i < 64; i++)
        sFunctions[i] = (void *)WrongFunction;
    sFunctions[SlotOf(&DX7Surface::Lock)] = (void *)Lock_;
    sFunctions[SlotOf(&DX7Surface::Unlock)] = (void *)Unlock_;
    while (t.Case(300)) {
        S32 widths[2];
        S32 heights[2];
        U32 format = depth == 32 ? t.Random(0, 1) : t.Random(2, 7);

        for (i = 0; i < 2; i++) {
            Picture &picture = sPictures[i];

            memset(&picture, 0, sizeof(picture));
            *(void ***)picture.mSurface = sFunctions;
            widths[i] = t.Random(2, kLargest);
            heights[i] = t.Random(2, kLargest);
            picture->mMemory = (unsigned char *)&picture.mPixels[kLargest];
            picture->mBytesPerRow = (widths[i] + t.Random(0, kMargin)) * depth / 8;
            picture->mDescription.mPixelFormat = format;
            picture->mDescription.mPixelDepth = depth;
            picture.mLockFails = t.OneIn(20);
            for (S32 k = 0; k < sizeof(picture.mPixels) / sizeof(picture.mPixels[0]); k++)
                picture.mPixels[k] = t.OneIn(8) ? 0xffffffff : t.Random() << 16 ^ t.Random();
        }

        S32 left = t.Random(0, widths[0] - 2);
        S32 top = t.Random(0, heights[0] - 2);
        S32 toLeft = t.Random(0, widths[1] - 1);
        S32 toTop = t.Random(0, heights[1] - 1);
        GERectangle from((float)left, (float)top, (float)t.Random(left + 1, widths[0] - 1), (float)t.Random(top + 1, heights[0] - 1));
        GERectangle where((float)toLeft, (float)toTop, (float)t.Random(toLeft, widths[1]), (float)t.Random(toTop, heights[1]));

        if (t.OneIn(4)) {                       // not whole pixels
            from.SetRight(from.GetRight() - 0.25f);
            where.SetBottom(where.GetBottom() + 0.5f);
        }
        t.Put(((DX7Surface *)sPictures[0].mSurface->*copy)((DX7Surface *)sPictures[1].mSurface, from, where));
        for (i = 0; i < 2; i++) {
            t.Put(sPictures[i].mPixels, sizeof(sPictures[i].mPixels));
            t.Put(sPictures[i].mLocks);
        }
        t.Put(&from, sizeof(from));
        t.Put(&where, sizeof(where));
    }
}

DIFFTEST(Copy16Bit, "DX7Surface::Copy16BitWithFilter") { CopyPictures(t, 16); }

DIFFTEST(Copy32Bit, "DX7Surface::Copy32BitWithFilter") { CopyPictures(t, 32); }
