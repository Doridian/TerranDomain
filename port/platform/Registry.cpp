// Windows' registry as a text file: a line for each value, "KEY\tNAME\tnumber\t5" or "...\ttext\t...".
// Without a file (PlatformOpenRegistry) it's in memory only.
// first: they aren't meant for windows.h's min and max
#include <chrono>
#include <filesystem>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

#include "Platform.h"
#include "Registry.h"

struct Value {
    DWORD mType;
    std::string mData;          // a number's as its four bytes
};

struct Before {
    bool operator()(const std::string &a, const std::string &b) const { return strcasecmp(a.c_str(), b.c_str()) < 0; }
};
typedef std::map<std::string, Value, Before> Values;
typedef std::map<std::string, Values, Before> Keys;

// functions: the constructors of the engine's globals come here before ours have run
static std::mutex &TheLock() { static std::mutex &made = *new std::mutex; return made; }
static Keys &AllKeys() { static Keys &made = *new Keys; return made; }
static std::string &TheFile() { static std::string &made = *new std::string; return made; }

enum { kNotFound = 2, kInvalidHandle = 6, kMoreData = 234 };

static std::string Escape(const std::string &text)
{
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        switch (text[i]) {
        case '%': case '\t': case '\n': case '\r': case 0: {
            char code[4];
            snprintf(code, sizeof(code), "%%%02x", (unsigned char)text[i]);
            out += code;
            break;
        }
        default:
            out += text[i];
        }
    }
    return out;
}

static std::string Unescape(const std::string &text)
{
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '%' && i + 2 < text.size()) {
            out += (char)strtol(text.substr(i + 1, 2).c_str(), NULL, 16);
            i += 2;
        } else {
            out += text[i];
        }
    }
    return out;
}

static DWORD NumberOf(const std::string &data)
{
    DWORD number = 0;
    memcpy(&number, data.data(), min(data.size(), sizeof(number)));
    return number;
}

static bool gIsBehind;
static void Write();

void PlatformOpenRegistry(const std::string &path)
{
    std::lock_guard<std::mutex> lock(TheLock());
    if (gIsBehind && !TheFile().empty())
        Write();
    TheFile() = path;
    AllKeys().clear();
    FILE *file = (fopen)(path.c_str(), "rb");
    if (file == NULL)
        return;
    std::string line;
    for (int c; (c = getc(file)) != EOF;) {
        if (c != '\n') {
            line += (char)c;
            continue;
        }
        std::vector<std::string> parts(1);
        for (size_t i = 0; i < line.size(); i++) {
            if (line[i] == '\t')
                parts.push_back(std::string());
            else
                parts.back() += line[i];
        }
        if (parts.size() == 4) {
            Value value;
            value.mType = parts[2] == "number" ? REG_DWORD : REG_SZ;
            value.mData = Unescape(parts[3]);
            if (value.mType == REG_DWORD) {
                DWORD number = (DWORD)strtoul(parts[3].c_str(), NULL, 10);
                value.mData.assign((const char *)&number, sizeof(number));
            }
            AllKeys()[Unescape(parts[0])][Unescape(parts[1])] = value;
        } else if (parts.size() == 1 && !line.empty()) {
            AllKeys()[Unescape(line)];
        }
        line.clear();
    }
    fclose(file);
}

// gIsBehind: whether the file is behind. The game sets a hundred values one after the other, so it's written when there was none
// for a moment, and at the end.
static unsigned int gChanges;

// written beside the old one, which it then replaces. With the lock
static void Write()
{
    gIsBehind = false;
    std::string part = TheFile() + ".new";
    FILE *file = (fopen)(part.c_str(), "wb");
    if (file == NULL)
        return;
    for (Keys::iterator key = AllKeys().begin(); key != AllKeys().end(); ++key) {
        fprintf(file, "%s\n", Escape(key->first).c_str());
        for (Values::iterator at = key->second.begin(); at != key->second.end(); ++at) {
            fprintf(file, "%s\t%s\t", Escape(key->first).c_str(), Escape(at->first).c_str());
            if (at->second.mType == REG_DWORD)
                fprintf(file, "number\t%u\n", NumberOf(at->second.mData));
            else
                fprintf(file, "text\t%s\n", Escape(at->second.mData).c_str());
        }
    }
    bool isWritten = ferror(file) == 0;
    std::error_code error;
    if (fclose(file) == 0 && isWritten)
        std::filesystem::rename(part, TheFile(), error);         // the C library's doesn't replace a file on Windows
}

static void Save()
{
    static bool sHasThread = false;
    if (TheFile().empty())
        return;
    gIsBehind = true;
    gChanges++;
    if (sHasThread)
        return;
    sHasThread = true;
    std::thread([]() {
        for (unsigned int seen = 0;;) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            std::lock_guard<std::mutex> lock(TheLock());
            if (gIsBehind && gChanges == seen)
                Write();
            seen = gChanges;
        }
    }).detach();
}

void PlatformSaveRegistry()
{
    std::lock_guard<std::mutex> lock(TheLock());
    if (gIsBehind && !TheFile().empty())
        Write();
}

struct HKEY__ { std::string mPath; };

static std::string PathOf(HKEY key, LPCSTR name)
{
    std::string path = key == HKEY_LOCAL_MACHINE ? "HKEY_LOCAL_MACHINE" : key == HKEY_CURRENT_USER ? "HKEY_CURRENT_USER"
        : key == HKEY_CLASSES_ROOT ? "HKEY_CLASSES_ROOT" : key == HKEY_USERS ? "HKEY_USERS"
        : key == HKEY_CURRENT_CONFIG ? "HKEY_CURRENT_CONFIG" : key == HKEY_DYN_DATA ? "HKEY_DYN_DATA" : key->mPath;
    if (name != NULL && name[0] != 0)
        path = path + "\\" + name;
    while (path[path.size() - 1] == '\\')
        path.erase(path.size() - 1);
    return path;
}

static LONG Tell(LONG error)
{
    if (error != ERROR_SUCCESS)
        PlatformSetLastError((DWORD)error);
    return error;
}

LONG RegOpenKeyEx(HKEY key, LPCSTR name, DWORD, DWORD, HKEY *opened)
{
    std::lock_guard<std::mutex> lock(TheLock());
    std::string path = PathOf(key, name);
    // the roots are there, and a key that only has others in it
    bool isThere = path.find('\\') == std::string::npos;
    for (Keys::iterator at = AllKeys().begin(); !isThere && at != AllKeys().end(); ++at)
        isThere = strncasecmp(at->first.c_str(), path.c_str(), path.size()) == 0
            && (at->first.size() == path.size() || at->first[path.size()] == '\\');
    if (!isThere)
        return Tell(kNotFound);
    *opened = new HKEY__;
    (*opened)->mPath = path;
    return ERROR_SUCCESS;
}

LONG RegCreateKeyEx(HKEY key, LPCSTR name, DWORD, LPSTR, DWORD, DWORD, void *, HKEY *made, DWORD *how)
{
    std::lock_guard<std::mutex> lock(TheLock());
    std::string path = PathOf(key, name);
    bool isNew = AllKeys().count(path) == 0;
    if (isNew) {
        AllKeys()[path];
        Save();
    }
    if (how != NULL)
        *how = isNew ? 1 : 2;
    *made = new HKEY__;
    (*made)->mPath = path;
    return ERROR_SUCCESS;
}

LONG RegCloseKey(HKEY key)
{
    delete key;
    return ERROR_SUCCESS;
}

LONG RegQueryValueEx(HKEY key, LPCSTR name, DWORD *, DWORD *type, BYTE *data, DWORD *size)
{
    std::lock_guard<std::mutex> lock(TheLock());
    Keys::iterator found = AllKeys().find(PathOf(key, NULL));
    if (found == AllKeys().end() || found->second.count(name) == 0)
        return Tell(kNotFound);
    const Value &value = found->second[name];
    DWORD room = *size;
    *size = (DWORD)value.mData.size();
    if (type != NULL)
        *type = value.mType;
    if (data == NULL)
        return ERROR_SUCCESS;
    if (room < value.mData.size())
        return Tell(kMoreData);
    memcpy(data, value.mData.data(), value.mData.size());
    if (value.mType == REG_SZ && room > value.mData.size())
        data[value.mData.size()] = 0;       // a text kept without its end gets one
    return ERROR_SUCCESS;
}

LONG RegSetValueEx(HKEY key, LPCSTR name, DWORD, DWORD type, const BYTE *data, DWORD size)
{
    std::lock_guard<std::mutex> lock(TheLock());
    Value value;
    value.mType = type;
    value.mData.assign((const char *)data, size);
    AllKeys()[PathOf(key, NULL)][name] = value;
    Save();
    return ERROR_SUCCESS;
}

LONG RegDeleteKey(HKEY key, LPCSTR name)
{
    std::lock_guard<std::mutex> lock(TheLock());
    if (AllKeys().erase(PathOf(key, name)) == 0)
        return Tell(kNotFound);
    Save();
    return ERROR_SUCCESS;
}

LONG RegDeleteValue(HKEY key, LPCSTR name)
{
    std::lock_guard<std::mutex> lock(TheLock());
    Keys::iterator found = AllKeys().find(PathOf(key, NULL));
    if (found == AllKeys().end() || found->second.erase(name) == 0)
        return Tell(kNotFound);
    Save();
    return ERROR_SUCCESS;
}
