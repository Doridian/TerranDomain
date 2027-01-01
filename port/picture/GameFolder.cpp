#include "GameFolder.h"

#include <SDL3/SDL.h>
#include <filesystem>
#include <fstream>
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

struct Choice {
    bool mIsDone = false;
    bool mHasFailed = false;            // there is no dialog here
    std::string mFolder;
};

static void SDLCALL Chosen(void *data, const char *const *folders, int)
{
    Choice *choice = (Choice *)data;

    // maybe on a thread of its own: the event has the main one look
    choice->mHasFailed = folders == NULL;
    if (folders != NULL && folders[0] != NULL)
        choice->mFolder = folders[0];
    SDL_Event event = {};
    event.type = SDL_EVENT_USER;
    event.user.data1 = choice;
    SDL_PushEvent(&event);
}

static std::string Ask()
{
    Choice choice;
    SDL_Event event;

    SDL_ShowOpenFolderDialog(Chosen, &choice, NULL, NULL, false);
    while (!choice.mIsDone) {
        if (!SDL_WaitEvent(&event))
            return "";
        if (event.type == SDL_EVENT_USER && event.user.data1 == &choice)
            choice.mIsDone = true;
    }
    if (choice.mHasFailed)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "TerranDomain",
                                 "There is no dialog to choose a folder here. Start TerranDomain in Empire Earth's folder, "
                                 "or from a terminal with --game and the folder.", NULL);
    return choice.mFolder;
}

static bool AskWhether(const char *text)
{
    const SDL_MessageBoxButtonData buttons[] = { { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit" },
                                                 { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Choose folder" } };
    const SDL_MessageBoxData box = { SDL_MESSAGEBOX_INFORMATION, NULL, "TerranDomain", text, 2, buttons, NULL };
    int pressed = 0;

    return SDL_ShowMessageBox(&box, &pressed) && pressed == 1;
}

static std::string Variable(const char *name)
{
    const char *value = SDL_getenv(name);
    return value != NULL ? value : "";
}

std::string FindGameFolder(const std::string &memory, bool mayAsk)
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
    const char *text = "TerranDomain needs your own copy of Empire Earth. Choose the folder where it is installed: "
                       "the one that has \"Empire Earth.exe\".";
    while (AskWhether(text)) {
        if (Take(Ask(), found)) {
            std::ofstream(FromUTF8(memory)) << found << "\n";
            break;
        }
        text = "That isn't Empire Earth's folder: it has to have \"Empire Earth.exe\" and \"Language.dll\" in it.";
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return found;
}
