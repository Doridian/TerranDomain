// The game without sound or player, to compare what it computes with the original (docs/REPLAY.md):
//   play GAME OWN RECORDING HASHES TICKS [FIRST LAST DUMP]
//   play GAME OWN RECORDING HASHES TICKS PICTURES EVERY
// The second draws, too, in a window that isn't shown, and writes a picture to the directory PICTURES every so many ticks.
//   play --host PEOPLE [--send GO] [--random SEED EVERY] GAME OWN RECORDING HASHES TICKS
//   play --join NUMBER ADDRESS [--send GO] [--random SEED EVERY] GAME OWN RECORDING HASHES TICKS
// With --send only the host has the scenario or saved game, and starts once there is a file GO.
// These two play the recording's map together, a copy each, over the network (tools/nativenet.py).
// GAME is the game's directory, which is only read, and OWN another, on top of it, with settings.txt (the registry's
// values) and what the game writes.
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <windows.h>

#include "../../src/common/Edition.h"
#include "../../src/common/Fixes.h"
#include "../RandomMaps.h"
#include "../network/Network.h"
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
    ReplayArguments replay = {};
    for (; count > 2 && strncmp(arguments[1], "--", 2) == 0; count -= 2, arguments += 2) {
        std::string what = arguments[1];
        if (what == "--send")
            replay.mGo = arguments[2];
        else if (what == "--host")
            replay.mPeople = (U32)atoi(arguments[2]);
        else if (what == "--join" && count > 3) {
            replay.mNumber = (U32)atoi(arguments[2]);
            replay.mAddress = arguments[3];
            count--, arguments++;
        } else if (what == "--random" && count > 3) {
            replay.mRandomSeed = (U32)atoi(arguments[2]);
            replay.mRandomEvery = (U32)atoi(arguments[3]);
            count--, arguments++;
        }
    }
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
    replay.mRecording = arguments[3];
    replay.mHashes = arguments[4];
    replay.mTicks = (U32)atoi(arguments[5]);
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
    const char *base = getenv("TD_BASE");                   // then GAME is The Art of Conquest's, and this Empire Earth's
    if (base != NULL && base[0] != 0)
        EditionSetConquest(base);
    PlatformOpenRegistry(own + "/settings.txt");
    RenderRegister();
    RandomMapsRegister();
    SilentRegisterSound();
    if (replay.mPeople != 0 || replay.mNumber != 0) {
        const char *server = getenv("TD_SERVER");
        NetworkRegister("");
        NetworkSetInternet(server != NULL && server[0] != 0);
    } else
        SilentRegisterNetwork();
    if (!ReplayOpen(replay))
        return 2;
    char none[1] = { 0 };
    WinMain(NULL, NULL, none, 0);
    fprintf(stderr, "play: the game ended before the recording\n");
    return 1;
}
