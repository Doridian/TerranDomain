// The game without sound or player, to compare what it computes with the original (docs/REPLAY.md):
//   play GAME OWN RECORDING HASHES TICKS [FIRST LAST DUMP]
//   play GAME OWN RECORDING HASHES TICKS PICTURES EVERY
// The second draws, too, in a window that isn't shown, and writes a picture to the directory PICTURES every so many ticks.
// GAME is the game's directory, which is only read, and OWN another, on top of it, with settings.txt (the registry's
// values) and what the game writes.
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <windows.h>

#include "../../src/common/Fixes.h"
#include "../RandomMaps.h"
#include "../Replay.h"
#include "../platform/Modules.h"
#include "../platform/Registry.h"
#include "../render/Rasterizer.h"
#include "../silent/Plugins.h"

#ifdef TD_HAS_PICTURE
#include "../picture/OpenGL.h"
#include "../picture/Window.h"

static const char *sPictures;
static U32 sEvery;

static void SavePicture(U32 tick)
{
    if (tick % sEvery != 0)
        return;
    char name[32];
    snprintf(name, sizeof(name), "/%06u.ppm", tick);
    std::string file = sPictures + std::string(name);
    if (!OpenGLSavePicture(file.c_str()))
        fprintf(stderr, "play: no frame was drawn after tick %u\n", tick);
}
#endif

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR commandLine, int);

int main(int count, char **arguments)
{
    if (count != 6 && count != 8 && count != 9) {
        fprintf(stderr, "play GAME OWN RECORDING HASHES TICKS [FIRST LAST DUMP | PICTURES EVERY]\n");
        return 2;
    }
    const char *fixes = getenv("TD_FIX"), *unknown;         // else none: as the original
    if (fixes != NULL && !SetFixes(fixes, &unknown)) {
        fprintf(stderr, "play: TD_FIX: no fix %s\n", unknown);
        return 2;
    }
    std::string own = arguments[2];
    ReplayArguments replay = { arguments[3], arguments[4], (U32)atoi(arguments[5]), 0, 0, NULL, NULL };
    if (count == 9) {
        replay.mFirstDumped = atoi(arguments[6]);
        replay.mLastDumped = atoi(arguments[7]);
        replay.mDump = arguments[8];
    }
    if (count == 8) {
#ifdef TD_HAS_PICTURE
        sPictures = arguments[6];
        sEvery = max(atoi(arguments[7]), 1);
        replay.mAfterTick = SavePicture;
        WindowOptions options = { 1024, 768, false, false };
        if (!WindowOpen(options))
            return 2;
#else
        fprintf(stderr, "play: built without SDL3, so it can't draw\n");
        return 2;
#endif
    }
    PlatformMount('C', own, true);
    PlatformMount('C', arguments[1], false);
    PlatformOpenRegistry(own + "/settings.txt");
    RenderRegister();
    RandomMapsRegister();
    SilentRegisterSound();
    SilentRegisterNetwork();
    if (!ReplayOpen(replay))
        return 2;
    char none[1] = { 0 };
    WinMain(NULL, NULL, none, 0);
    fprintf(stderr, "play: the game ended before the recording\n");
    return 1;
}
