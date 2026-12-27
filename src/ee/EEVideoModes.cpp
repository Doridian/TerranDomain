#define DINKUM_VECTOR_ONE_CONSTRUCTOR
// The list of renderers, screens and video modes that the game could use
#include "../lle/GERasterizer.h"
#include "EEVideoModes.h"

// The least video memory that is believed: 1280 x 1024 at 24 bits, about
const U32 kMinVideoMemory = 4096000;

std::vector<RasterizerEntry> DAT_00919880;

void FUN_0053bd15()
{
    RasterizerEntry rasterizerEntry;
    ScreenEntry screenEntry;
    VideoModeEntry modeEntry;
    GEVideoMode last = {0, 0, 0, 0};
    U32 memory;

    if (GERasterizer::GetActiveRasterizer() == NULL) {
        DAT_00919880.clear();
        for (U32 i = 0; i < GERasterizer::GetRasterizerCount(); i++) {
            GERasterizer *rasterizer = GERasterizer::GetRasterizer(i);
            if (rasterizer->Activate() != 0)
                continue;
            rasterizerEntry.mIndex = i;
            rasterizerEntry.mName.CopyString(rasterizer->GetName(), rasterizer->GetName().GetLength());
            DAT_00919880.push_back(rasterizerEntry);
            for (U32 j = 0; j < rasterizer->GetScreenCount(); j++) {
                GEScreen *screen = rasterizer->GetScreen(j);
                screenEntry.mIndex = j;
                screenEntry.mName.CopyString(screen->GetName(), screen->GetName().GetLength());
                DAT_00919880.back().mScreens.push_back(screenEntry);

                bool isKnown = rasterizer->GetTotalVideoMemory(j, memory) == 0;
                if (memory < kMinVideoMemory)
                    memory = kMinVideoMemory;
                for (U32 k = 0; k < screen->GetModeCount(); k++) {
                    GEVideoMode mode = screen->GetMode(k);
                    if ((mode.mPixelDepth == 16 || (mode.mPixelDepth == 32 && screen->Get32BitDeviceSupport())) &&
                        mode.mWidth >= 640 && mode.mHeight >= 480 &&
                        (mode.mPixelDepth != last.mPixelDepth || mode.mHeight != last.mHeight ||
                         mode.mWidth != last.mWidth)) {
                        bool fits;
                        if (isKnown)
                            fits = memory >= mode.mPixelDepth / 8 * mode.mHeight * mode.mWidth * 3;
                        else
                            fits = true;
                        if (fits) {
                            sprintf(modeEntry.mName, "%u x %u x %u Bit", mode.mWidth, mode.mHeight, mode.mPixelDepth);
                            modeEntry.mMode = mode;
                            modeEntry.mIndex = k;
                            DAT_00919880.back().mScreens.back().mModes.push_back(modeEntry);
                        }
                    }
                    last = mode;
                }
            }
            rasterizer->Deactivate();
        }
    }
}
