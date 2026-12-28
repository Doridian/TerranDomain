// A text that scrolls through in a given time: how long it waits before and after.
#include "../difftest/Difftest.h"
#include "../ee/Replace.h"

#include <string.h>

#define private public
#define protected public
#include "../../src/lle/GEFont.h"
#include "../../src/lle/GEText.h"
#include "../../src/lle/UITLScrolling.h"

namespace {

Test *sTest;

template <class T>
struct Memory {                                 // zeros
    Memory() { memset(mBytes, 0, sizeof(mBytes)); }
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }

    U32 mBytes[(sizeof(T) + 3) / 4];
};

GERectangle RandomRectangle(Test &t)
{
    float left = (float)t.Random(0, 1000);
    float top = (float)t.Random(0, 1000);
    return GERectangle(left, top, left + t.Random(1, 1000), top + t.Random(1, 1000));
}

// instead of the other ScrollText
void __fastcall ScrollText(UITLScrolling *, int, float linesPerSecond, S32 startDelay, S32 endDelay,
                                  S32 startOffset, S32 endOffset)
{
    sTest->Put(linesPerSecond);
    sTest->Put(startDelay);
    sTest->Put(endDelay);
    sTest->Put(startOffset);
    sTest->Put(endOffset);
}

DIFFTEST(ScrollTextInTime, "?ScrollText@UITLScrolling@@QAEXKK@Z")
{
    void (UITLScrolling::*scroll)(U32, U32);
    Memory<GEFont> font;
    font->mReferenceCount = 1;
    GEText text(font);

    sTest = &t;
    t.Function(scroll);
    Replace(t, "?ScrollText@UITLScrolling@@QAEXMJJJJ@Z", (void *)ScrollText);
    while (t.Case(3000)) {
        Memory<UITLScrolling> label;
        bool isWhole = t.OneIn(2);

        label->mText = &text;
        new ((void *)&label->mLines) std::vector<UWideString *>;
        label->mLines.resize(t.Random(0, 40), 0);
        label->mNumberLinesDisplayed = t.Random(0, 20);
        font->mHeight = t.Random(5, 40);
        label->mTextRectangle = RandomRectangle(t);
        label->mRectangle = RandomRectangle(t);
        if (!isWhole) {
            label->mTextRectangle.SetBottom(label->mTextRectangle.GetBottom() + t.RandomFloat(-1.0f, 1.0f));
            label->mRectangle.SetBottom(label->mRectangle.GetBottom() + t.RandomFloat(-1.0f, 1.0f));
        }
        (label->*scroll)(t.Random(0, 30000) * t.Random(1, 4), t.Random());
    }
}

}
