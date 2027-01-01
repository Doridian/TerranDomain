// TerranDomain: Empire Earth, to play.
//   terrandomain [--game DIR|INSTALLER] [--own DIR] [--fullscreen] [--size WxH] [--join CODE] [--server ADDRESS]
//                [--conquest] [--script FILE [--hidden]] [SWITCH...]
// --game: Empire Earth's directory, as the GOG installer has it, or that installer, which is unpacked once (else $TD_GAME, or what
// FindGameFolder finds or the player chooses);
// --conquest: the expansion, The Art of Conquest, which is found beside the game, or in that installer;
// --own: for settings and saved games (else terrandomain/ in $XDG_DATA_HOME, or in %LOCALAPPDATA%); the game's own files are only read.
// --join: the game with this code, or at this address; --server: another meeting server than the public one (docs/NETWORK.md);
// --script: lines of port/picture/Window.h instead of a person, --hidden: without a window. SWITCHes are the game's.
#ifdef TD_HAS_PICTURE
#ifdef __EMSCRIPTEN__
#include <emscripten/wasmfs.h>
#include "../installer/Installer.h"
#include <emscripten/threading.h>
#include <memory>
#endif
#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "../picture/GameFolder.h"
#include "../picture/Window.h"
#include "../platform/Host.h"
#include "../platform/Platform.h"
#include "../platform/Registry.h"
#include "../film/Film.h"
#include "../../src/common/Edition.h"
#include "../../src/common/Fixes.h"
#include "../../src/common/Look.h"
#include "../music/Music.h"
#include "../network/Network.h"
#include "../sound/Mixer.h"

void RenderRegister();
void RandomMapsRegister();
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int);

// The game's own defaults are 800x600 in 16 bits.
static void WriteFirstSettings(const std::string &path)
{
    static const char *kNumbers[][2] = { { "Game Window Width", "1024" }, { "Game Window Height", "768" },
                                         { "Game Bit Depth", "32" }, { "Texture Bit Depth", "32" } };
    const char *key = "HKEY_CURRENT_USER\\Software\\SSSI\\Empire Earth";
    std::ifstream there(path);
    if (there.good())
        return;
    std::ofstream file(path);
    file << key << "\n";
    for (const auto &number : kNumbers)
        file << key << "\t" << number[0] << "\tnumber\t" << number[1] << "\n";
}

// The game calls everybody Unknown, and in a network game no two may have the same name
static void WriteFirstNames()
{
    HKEY key;
    std::string name = "Player " + std::to_string(1000 + std::random_device()() % 9000);
    if (RegCreateKeyEx(HKEY_CURRENT_USER, "Software\\SSSI\\Empire Earth", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL) != ERROR_SUCCESS)
        return;
    for (const char *value : { "Player Name", "Host Game Name" }) {
        char now[256] = "";
        DWORD size = sizeof(now) - 1;
        if (RegQueryValueEx(key, value, NULL, NULL, (BYTE *)now, &size) != ERROR_SUCCESS || strcmp(now, "Unknown") == 0)
            RegSetValueEx(key, value, 0, REG_SZ, (const BYTE *)name.c_str(), name.size());
    }
    RegCloseKey(key);
}

static std::string Variable(const char *name, const std::string &otherwise)
{
    const char *value = getenv(name);
    return value != NULL && value[0] != 0 ? value : otherwise;
}

#ifdef __EMSCRIPTEN__
// port/web/library.ts: the file that was chosen on the page. Reading answers later, with 1, or -1 if it failed
extern "C" double InstallerWebGetSize();
extern "C" void InstallerWebRead(double at, void *data, size_t size, int *answer);
extern "C" void InstallerWebTell(double done, double all);

class WebSource : public InstallerSource {
public:
    virtual uint64_t GetSize() { return (uint64_t)InstallerWebGetSize(); }
    virtual bool Read(uint64_t at, void *data, size_t size)
    {
        int answer = 0;
        InstallerWebRead((double)at, data, size, &answer);
        while (__atomic_load_n(&answer, __ATOMIC_SEQ_CST) == 0)
            emscripten_futex_wait(&answer, 0, 1000);
        return __atomic_load_n(&answer, __ATOMIC_SEQ_CST) == 1;
    }
};

// For the page, which starts the program once for this (port/web/page.ts)
static int UnpackOnPage(const std::string &folder)
{
    WebSource source;
    std::string problem = InstallerUnpack(source, kInstallerGame, folder, [](uint64_t done, uint64_t all) { InstallerWebTell((double)done, (double)all); });
    if (!problem.empty())
        fprintf(stderr, "%s\n", problem.c_str());
    return problem.empty() ? 0 : 1;
}
#endif

#ifndef __EMSCRIPTEN__
// A package has free fonts with it, for systems that have none
static void UsePackagedFonts()
{
    const char *program = SDL_GetBasePath();        // on macOS the app's Resources
    std::error_code error;
    if (program == NULL)
        return;
    for (const char *place : { "fonts", "../share/terrandomain/fonts" }) {
        std::string fonts = std::string(program) + place;
        if (std::filesystem::is_directory(fonts, error))
            SDL_setenv_unsafe("TD_FONTS", fonts.c_str(), 0);
    }
}
#endif

int main(int count, char **arguments)
{
    std::error_code error;
    std::string game = Variable("TD_GAME", "");
#ifdef __EMSCRIPTEN__
    // what the page has put into the browser's storage (port/web/page.js)
    wasmfs_create_directory("/player", 0777, wasmfs_create_opfs_backend());
    game = "/player/TerranDomain/game";
    std::string own = "/player/TerranDomain/own";
    if (count == 2 && strcmp(arguments[1], "--unpack") == 0)
        HostExit(UnpackOnPage(game));
#elif defined(_WIN32)
    std::string own = Variable("LOCALAPPDATA", ".") + "/TerranDomain/game";
#else
    std::string own = Variable("XDG_DATA_HOME", Variable("HOME", ".") + "/.local/share") + "/terrandomain/game";
#endif
    std::string switches;
#ifdef __EMSCRIPTEN__
    std::string server = "wss://netplay.doridian.net/terrandomain";
#else
    std::string server = "netplay.doridian.net";
#endif
    const char *script = NULL;
    bool hasFilms = true, isConquest = false, hasOwn = false;
    WindowOptions options = { 1024, 768, false, true };
    for (int i = 1; i < count; i++) {
        std::string argument = arguments[i];
        bool hasMore = i + 1 < count;
        if (argument == "--game" && hasMore)
            game = arguments[++i];
        else if (argument == "--own" && hasMore)
            own = arguments[++i], hasOwn = true;
        else if (argument == "--script" && hasMore)
            script = arguments[++i];
        else if (argument == "--size" && hasMore)
            sscanf(arguments[++i], "%dx%d", &options.mWidth, &options.mHeight);
        else if (argument == "--server" && hasMore)
            server = arguments[++i];
        else if (argument == "--join" && hasMore)           // the original's switch, with one's own name (CommandLine.cpp)
            switches += std::string(switches.empty() ? "" : " ") + "-joinbyip \"*\" \"" + arguments[++i] + "\"";
        else if (argument == "--conquest")
            isConquest = true;
        else if (argument == "--fullscreen")
            options.mIsFullScreen = true;
        else if (argument == "--hidden")
            options.mIsShown = false;
        else if (argument == "--no-films")
            hasFilms = false;
        else if (argument == "--version") {
            printf("TerranDomain %s\n", TD_RELEASE);
            return 0;
        } else if (argument.compare(0, 2, "--") == 0) {
            fprintf(stderr, "terrandomain [--game DIR|INSTALLER] [--own DIR] [--fullscreen] [--size WxH] [--conquest] [--no-films] [--join CODE] [--server ADDRESS] [SWITCH...]\n");
            return 2;
        } else
            switches += (switches.empty() ? "" : " ") + argument;
    }
    std::filesystem::create_directories(own, error);
#ifndef __EMSCRIPTEN__
    const std::string unpacked = own + "/installed", unpackedConquest = own + "/installed-conquest";
    std::string conquest;
    if (game.empty())
        game = FindGameFolder(own + "/game-folder.txt", unpacked, options.mIsShown);
    else if (std::filesystem::is_regular_file(std::filesystem::u8path(game), error)) {
        std::string problem;
        if (!IsGameFolder(unpacked) && !UnpackGame(game, unpacked, options.mIsShown, problem)) {
            fprintf(stderr, "terrandomain: %s: %s\n", game.c_str(), problem.c_str());
            return 2;
        }
        if (isConquest && !IsConquestFolder(unpackedConquest) && !UnpackConquest(game, unpackedConquest, options.mIsShown, problem)) {
            fprintf(stderr, "terrandomain: %s: %s\n", game.c_str(), problem.c_str());
            return 2;
        }
        game = unpacked;
    }
    if (isConquest && (conquest = FindConquestFolder(game, unpackedConquest)).empty()) {
        fprintf(stderr, "terrandomain: no The Art of Conquest beside %s: give GOG's installer of both with --game\n", game.c_str());
        return 2;
    }
    UsePackagedFonts();
#endif
    if (game.empty()) {
        fprintf(stderr, "terrandomain: give Empire Earth's directory with --game\n");
        return 2;
    }
#ifndef __EMSCRIPTEN__
    if (isConquest) {
        // its settings and saved games are its own
        if (!hasOwn)
            own = std::filesystem::path(own).parent_path().string() + "/conquest";
        std::filesystem::create_directories(own, error);
        EditionSetConquest(game.c_str());
        game = conquest;
    }
#endif
    PlatformMount('C', own, true);
    PlatformMount('C', game, false);
    if (PlatformFindFile("C:\\Language.dll").empty()) {
        fprintf(stderr, "terrandomain: %s isn't Empire Earth's directory: give it with --game\n", game.c_str());
        return 2;
    }
    const char *unknown;
    if (!SetFixes(Variable("TD_FIX", "all").c_str(), &unknown)) {
        fprintf(stderr, "terrandomain: TD_FIX: no fix %s\n", unknown);
        return 2;
    }
    if (!SetLook(("all," + Variable("TD_LOOK", "")).c_str())) {
        fprintf(stderr, "terrandomain: TD_LOOK: original, or fill, smooth, edges, sharp, far, shadows, waves, light and comforts with + or - before them\n");
        return 2;
    }
    WriteFirstSettings(own + "/settings.txt");
    PlatformOpenRegistry(own + "/settings.txt");
    WriteFirstNames();
    if (!WindowOpen(options) || (script != NULL && !WindowPlayScript(script)))
        return 1;
    RenderRegister();
    RandomMapsRegister();
    SoundRegister();
    MusicRegister();
#ifdef TD_HAS_FILM
    if (hasFilms)
        FilmRegister();
#endif
    NetworkRegister(server);
    switches.push_back(0);
    WinMain(NULL, NULL, &switches[0], 0);
    PlatformSaveRegistry();
    HostExit(0);               // some of the game's threads don't end
}
#else
#include <stdio.h>

int main()
{
    fprintf(stderr, "terrandomain: built without SDL3\n");
    return 2;
}
#endif
