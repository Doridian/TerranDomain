#include "GameFolder.h"

#include "../installer/Installer.h"

#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdio.h>
#include <system_error>
#include <vector>

static std::filesystem::path FromUTF8(const std::string &text) { return std::filesystem::u8path(text); }

static bool HasFile(const std::filesystem::path &folder, const char *wanted)
{
    std::error_code error;
    for (std::filesystem::directory_iterator at(folder, error), end; !error && at != end; at.increment(error)) {
        if (SDL_strcasecmp(at->path().filename().u8string().c_str(), wanted) == 0)
            return true;
    }
    return false;
}

bool IsGameFolder(const std::string &folder)
{
    return !folder.empty() && HasFile(FromUTF8(folder), "Empire Earth.exe") && HasFile(FromUTF8(folder), "Language.dll");
}

bool IsConquestFolder(const std::string &folder)
{
    return !folder.empty() && HasFile(FromUTF8(folder), "EE-AOC.exe") && HasFile(FromUTF8(folder), "Language.dll");
}

std::string FindConquestFolder(const std::string &game, const std::string &unpacked)
{
    std::error_code error;
    std::filesystem::path beside = std::filesystem::absolute(FromUTF8(game), error).lexically_normal();
    beside = beside.has_filename() ? beside.parent_path() : beside.parent_path().parent_path();
    for (const char *name : { kInstallerConquest, "aoc" }) {
        std::string folder = (beside / name).u8string();
        if (IsConquestFolder(folder))
            return folder;
    }
    return IsConquestFolder(unpacked) ? unpacked : std::string();
}

// The folder itself, or the one in it: the Gold Edition has the game and its expansion beside each other
static bool Take(const std::string &folder, std::string &out)
{
    for (const std::string &each : { folder, folder + "/Empire Earth" }) {
        if (!folder.empty() && IsGameFolder(each)) {
            out = each;
            return true;
        }
    }
    return false;
}

// A bar that fills, in a window of its own
class ProgressWindow {
public:
    explicit ProgressWindow(bool isShown) : mWindow(NULL), mRenderer(NULL), mPercent(-1), mIsClosed(false)
    {
        if (isShown && SDL_Init(SDL_INIT_VIDEO))
            SDL_CreateWindowAndRenderer("TerranDomain", 480, 90, SDL_WINDOW_HIGH_PIXEL_DENSITY, &mWindow, &mRenderer);
    }
    ~ProgressWindow()
    {
        if (mRenderer != NULL)
            SDL_DestroyRenderer(mRenderer);
        if (mWindow != NULL)
            SDL_DestroyWindow(mWindow);
    }

    // false once the player has closed it
    bool Show(uint64_t done, uint64_t all)
    {
        SDL_Event event;
        int percent = all == 0 ? 100 : (int)(done * 100 / all), width = 0, height = 0;

        if (mWindow == NULL)
            return true;
        while (SDL_PollEvent(&event))
            mIsClosed = mIsClosed || event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        if (percent == mPercent || mRenderer == NULL)
            return !mIsClosed;
        mPercent = percent;
        char text[64];
        snprintf(text, sizeof(text), "Unpacking Empire Earth: %d %%", percent);
        SDL_SetWindowTitle(mWindow, text);
        SDL_GetCurrentRenderOutputSize(mRenderer, &width, &height);
        float scale = width / 480.0f;
        SDL_FRect frame = { 20 * scale, 45 * scale, 440 * scale, 24 * scale }, full = frame;
        full.w = frame.w * percent / 100;
        SDL_SetRenderDrawColor(mRenderer, 20, 17, 13, 255);
        SDL_RenderClear(mRenderer);
        SDL_SetRenderDrawColor(mRenderer, 58, 45, 24, 255);
        SDL_RenderFillRect(mRenderer, &frame);
        SDL_SetRenderDrawColor(mRenderer, 214, 169, 68, 255);
        SDL_RenderFillRect(mRenderer, &full);
        SDL_SetRenderScale(mRenderer, 1.5f * scale, 1.5f * scale);
        SDL_SetRenderDrawColor(mRenderer, 232, 220, 192, 255);
        SDL_RenderDebugText(mRenderer, 20 / 1.5f, 20 / 1.5f, text);
        SDL_SetRenderScale(mRenderer, 1, 1);
        SDL_RenderPresent(mRenderer);
        return !mIsClosed;
    }

private:
    ProgressWindow(const ProgressWindow &);

    SDL_Window *mWindow;
    SDL_Renderer *mRenderer;
    int mPercent;
    bool mIsClosed;
};

static bool Unpack(const std::string &installer, const char *part, bool (*isWhole)(const std::string &), const std::string &folder,
                   bool isShown, std::string &problem)
{
    struct Stopped {};
    std::error_code error;
    const std::filesystem::path whole = FromUTF8(folder), half = FromUTF8(folder + ".part");
    std::unique_ptr<InstallerSource> source(InstallerOpenFile(installer));

    if (!source) {
        problem = "The file can't be read.";
        return false;
    }
    std::filesystem::remove_all(half, error);
    try {
        ProgressWindow window(isShown);
        problem = InstallerUnpack(*source, part, half.u8string(), [&](uint64_t done, uint64_t all) {
            if (!window.Show(done, all))
                throw Stopped();
        });
    } catch (const Stopped &) {
        problem = "Unpacking was stopped.";
    }
    if (problem.empty() && !isWhole(half.u8string()))
        problem = "The installer doesn't have the whole game in it.";
    if (problem.empty()) {
        // only now, so that what is there is always whole
        std::filesystem::remove_all(whole, error);
        std::filesystem::rename(half, whole, error);
        if (!error)
            return true;
        problem = "The unpacked folder can't be renamed: " + error.message() + ".";
    }
    std::filesystem::remove_all(half, error);
    return false;
}

bool UnpackGame(const std::string &installer, const std::string &folder, bool isShown, std::string &problem)
{
    return Unpack(installer, kInstallerGame, IsGameFolder, folder, isShown, problem);
}

bool UnpackConquest(const std::string &installer, const std::string &folder, bool isShown, std::string &problem)
{
    return Unpack(installer, kInstallerConquest, IsConquestFolder, folder, isShown, problem);
}

struct Choice {
    bool mIsDone = false;
    bool mHasFailed = false;            // there is no dialog here
    std::string mPath;
};

static void SDLCALL Chosen(void *data, const char *const *paths, int)
{
    Choice *choice = (Choice *)data;

    // maybe on a thread of its own: the event has the main one look
    choice->mHasFailed = paths == NULL;
    if (paths != NULL && paths[0] != NULL)
        choice->mPath = paths[0];
    SDL_Event event = {};
    event.type = SDL_EVENT_USER;
    event.user.data1 = choice;
    SDL_PushEvent(&event);
}

static std::string Ask(bool isForInstaller)
{
    static const SDL_DialogFileFilter kInstallers[] = { { "GOG's installer", "exe" } };
    Choice choice;
    SDL_Event event;

    if (isForInstaller)
        SDL_ShowOpenFileDialog(Chosen, &choice, NULL, kInstallers, 1, NULL, false);
    else
        SDL_ShowOpenFolderDialog(Chosen, &choice, NULL, NULL, false);
    while (!choice.mIsDone) {
        if (!SDL_WaitEvent(&event))
            return "";
        if (event.type == SDL_EVENT_USER && event.user.data1 == &choice)
            choice.mIsDone = true;
    }
    if (choice.mHasFailed)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "TerranDomain",
                                 "There is no dialog to choose files here. Start TerranDomain in Empire Earth's folder, "
                                 "or from a terminal with --game and the folder or GOG's installer.", NULL);
    return choice.mPath;
}

enum { kQuit, kFolder, kInstaller };

static int AskWhat(const std::string &text)
{
    const SDL_MessageBoxButtonData buttons[] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, kQuit, "Quit" },
                                                 { 0, kFolder, "Choose folder" },
                                                 { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, kInstaller, "Choose installer" } };
    const SDL_MessageBoxData box = { SDL_MESSAGEBOX_INFORMATION, NULL, "TerranDomain", text.c_str(), 3, buttons, NULL };
    int pressed = kQuit;

    return SDL_ShowMessageBox(&box, &pressed) && pressed > kQuit ? pressed : kQuit;
}

static std::string Variable(const char *name)
{
    const char *value = SDL_getenv(name);
    return value != NULL ? value : "";
}

std::string FindGameFolder(const std::string &memory, const std::string &unpacked, bool mayAsk)
{
    std::error_code error;
    std::string found, remembered;
    std::vector<std::string> places = { std::filesystem::current_path(error).u8string() };

    if (const char *program = SDL_GetBasePath())
        places.push_back(program);
    if (!Variable("APPIMAGE").empty())          // the package's own file, not what is in it
        places.push_back(FromUTF8(Variable("APPIMAGE")).parent_path().u8string());
    std::ifstream file(FromUTF8(memory));
    std::getline(file, remembered);
    places.push_back(remembered);
    places.push_back(unpacked);
#ifdef _WIN32
    for (const char *folder : { "C:/GOG Games/", "C:/Program Files (x86)/GOG Galaxy/Games/", "C:/Program Files (x86)/GOG.com/" }) {
        for (const char *name : { "Empire Earth Gold", "Empire Earth Gold Edition" })
            places.push_back(std::string(folder) + name);
    }
#endif
    for (const std::string &place : places) {
        if (Take(place, found))
            return found;
    }
    if (!mayAsk || !SDL_Init(SDL_INIT_VIDEO))
        return "";
    std::string text = "TerranDomain needs your own copy of Empire Earth.\n\nChoose GOG's installer of the Gold Edition "
                       "(setup_empire_earth_gold_...exe),\nwhich is unpacked and not run, or the folder where the game is "
                       "installed:\nthe one that has \"Empire Earth.exe\".";
    while (int what = AskWhat(text)) {
        std::string path = Ask(what == kInstaller);
        if (path.empty())
            continue;
        if (what == kInstaller) {
            if (UnpackGame(path, unpacked, true, text)) {
                std::filesystem::remove(FromUTF8(memory), error);
                found = unpacked;
                break;
            }
            continue;
        }
        if (Take(path, found)) {
            std::ofstream(FromUTF8(memory)) << found << "\n";
            break;
        }
        text = "That isn't Empire Earth's folder: it has to have \"Empire Earth.exe\" and \"Language.dll\" in it.";
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return found;
}
