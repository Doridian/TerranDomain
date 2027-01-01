#include "../../src/common/Look.h"

#include <math.h>
#include <string>

Look gLook;

void LookChooseSize(U32 &width, U32 &height)
{
    if (!gLook.mFillsWindow || gLook.mGetWindowSize == NULL)
        return;
    U32 windowWidth = 0;
    U32 windowHeight = 0;
    gLook.mGetWindowSize(windowWidth, windowHeight);
    if (windowWidth < 320 || windowHeight < 240)        // minimized, or not there yet
        return;
    width = windowWidth;
    height = windowHeight;
    if (width * 3 < height * 4)
        height = width * 3 / 4;
}

U32 LookGetExcess(U32 width, U32 height)
{
    U32 plain = (height * 4 + 1) / 3;
    return gLook.mFillsWindow && width > plain ? width - plain : 0;
}

U32 LookGetTextSize(U32 original)
{
    if (!gLook.mFillsWindow || gLook.mHeight == 0)
        return original;
    U32 height = gLook.mHeight < 614 ? 614 : gLook.mHeight;
    return (original * height + 384) / 768;
}

float LookGetFieldOfView(float original)
{
    if (!gLook.mFillsWindow || LookGetExcess(gLook.mWidth, gLook.mHeight) == 0)
        return original;
    return 2.0f * atanf(tanf(original * 0.5f) * gLook.mWidth / LookGetPlainWidth(gLook.mWidth, gLook.mHeight));
}

bool SetLook(const char *which)
{
    static const struct {
        const char *mName;
        bool Look::*mSwitch;
    } kSwitches[] = {
        { "fill", &Look::mFillsWindow }, { "smooth", &Look::mIsSmooth }, { "edges", &Look::mHasSmoothEdges },
        { "sharp", &Look::mIsSharp }, { "far", &Look::mSeesFar },
        { "shadows", &Look::mHasShadows }, { "waves", &Look::mHasWaves }, { "light", &Look::mHasFineLight },
        { "comforts", &Look::mHasComforts },
    };
    std::string all = which;
    for (size_t at = 0; at <= all.size();) {
        size_t end = all.find(',', at);
        if (end == std::string::npos)
            end = all.size();
        std::string word = all.substr(at, end - at);
        at = end + 1;
        bool isKnown = word.empty();
        for (const auto &each : kSwitches) {
            if (word == "original" || word == "all")
                gLook.*each.mSwitch = word == "all";
            else if (word.empty() || (word[0] != '+' && word[0] != '-') || word.substr(1) != each.mName)
                continue;
            else
                gLook.*each.mSwitch = word[0] == '+';
            isKnown = true;
        }
        if (!isKnown)
            return false;
    }
    return true;
}
