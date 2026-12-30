// Windows' modules: the plug-ins, which are linked in, and the texts in the player's Language.dll, which is
// read as a file. Its texts are UTF-16 there and UTF-8 here.
// first: they aren't meant for windows.h's min and max
#include <map>
#include <vector>

#include "Platform.h"
#include "Modules.h"

struct Module {
    PlatformFunction mFind;                     // a plug-in's; NULL: a file's texts
    std::map<UINT, std::string> mTexts;
    WORD mLanguage;                             // of the first table
};

static std::map<std::string, PlatformFunction> &Plugins()
{
    static std::map<std::string, PlatformFunction> &sPlugins = *new std::map<std::string, PlatformFunction>;
    return sPlugins;
}

static std::string FileNameOf(const char *path)
{
    std::string name(path);
    size_t last = name.find_last_of("\\/");
    name = last != std::string::npos ? name.substr(last + 1) : name;
    _strlwr(&name[0]);
    return name;
}

void PlatformAddPlugin(const char *file, PlatformFunction find) { Plugins()[FileNameOf(file)] = find; }

// --- the resources of a program for Windows

class Resources {
public:
    Resources(const std::vector<unsigned char> &file) : mFile(file), mStart(0), mSection(0), mSectionSize(0), mAddress(0) {}

    bool Read(Module &module)
    {
        U32 header = Get32(0x3c);
        if (Get16(0) != 0x5a4d || Get32(header) != 0x4550 || Get16(header + 24) != 0x10b)
            return false;
        U32 count = Get16(header + 6);
        U32 sections = header + 24 + Get16(header + 20);
        U32 resources = Get32(header + 24 + 96 + 2 * 8);
        for (U32 i = 0; i < count; i++) {
            U32 at = sections + i * 40;
            U32 address = Get32(at + 12);
            U32 size = Get32(at + 16);
            if (resources >= address && resources - address < size) {
                mAddress = address;
                mSection = Get32(at + 20);
                mSectionSize = size;
                mStart = mSection + resources - address;
            }
        }
        if (mStart == 0)
            return false;
        // the types, the names in each, the languages in each: string tables are the 6th kind
        module.mLanguage = 0;
        U32 types = CountOf(0);
        for (U32 i = 0; i < types; i++) {
            if (IDOf(0, i) != 6)
                continue;
            U32 tables = ChildOf(0, i);
            for (U32 j = 0; j < CountOf(tables); j++) {
                U32 languages = ChildOf(tables, j);
                if (CountOf(languages) == 0)
                    continue;
                if (module.mLanguage == 0)
                    module.mLanguage = (WORD)IDOf(languages, 0);
                ReadTable(module, (IDOf(tables, j) - 1) * 16, ChildOf(languages, 0));
            }
        }
        return true;
    }

private:
    typedef unsigned int U32;

    U32 Get16(size_t at) const { return at + 2 <= mFile.size() ? mFile[at] | mFile[at + 1] << 8 : 0; }
    U32 Get32(size_t at) const { return Get16(at) | Get16(at + 2) << 16; }

    U32 CountOf(U32 directory) const { return Get16(mStart + directory + 12) + Get16(mStart + directory + 14); }
    U32 IDOf(U32 directory, U32 index) const { return Get32(mStart + directory + 16 + index * 8); }
    U32 ChildOf(U32 directory, U32 index) const { return Get32(mStart + directory + 20 + index * 8) & 0x7fffffff; }

    // 16 texts, each its length and its characters
    void ReadTable(Module &module, U32 id, U32 entry)
    {
        U32 address = Get32(mStart + entry);
        U32 size = Get32(mStart + entry + 4);
        if (address < mAddress || address - mAddress > mSectionSize || size > mSectionSize - (address - mAddress))
            return;
        size_t at = mSection + (address - mAddress);
        size_t end = at + size;
        for (U32 i = 0; i < 16 && at + 2 <= end; i++) {
            U32 length = Get16(at);
            at += 2;
            std::string text;
            for (U32 j = 0; j < length && at + 2 <= end; j++, at += 2) {
                U32 c = Get16(at);
                if (c >= 0xd800 && c < 0xdc00 && j + 1 < length) {
                    c = 0x10000 + ((c - 0xd800) << 10) + (Get16(at + 2) - 0xdc00);
                    at += 2;
                    j++;
                }
                PlatformAppendCharacter(text, c);
            }
            if (!text.empty())
                module.mTexts[id + i] = text;
        }
    }

    const std::vector<unsigned char> &mFile;
    size_t mStart;              // of the resources in the file
    size_t mSection;            // of the section that they are in
    U32 mSectionSize;
    U32 mAddress;               // of the section in memory
};

void PlatformAppendCharacter(std::string &text, unsigned int c)
{
    if (c < 0x80) {
        text += (char)c;
    } else if (c < 0x800) {
        text += (char)(0xc0 | c >> 6);
        text += (char)(0x80 | (c & 0x3f));
    } else if (c < 0x10000) {
        text += (char)(0xe0 | c >> 12);
        text += (char)(0x80 | (c >> 6 & 0x3f));
        text += (char)(0x80 | (c & 0x3f));
    } else {
        text += (char)(0xf0 | c >> 18);
        text += (char)(0x80 | (c >> 12 & 0x3f));
        text += (char)(0x80 | (c >> 6 & 0x3f));
        text += (char)(0x80 | (c & 0x3f));
    }
}

static HMODULE Fail(DWORD error)
{
    PlatformSetLastError(error);
    return NULL;
}

HMODULE LoadLibraryEx(LPCSTR path, HANDLE, DWORD)
{
    std::map<std::string, PlatformFunction>::iterator plugin = Plugins().find(FileNameOf(path));
    Module *module = new Module;
    module->mFind = NULL;
    if (plugin != Plugins().end()) {
        module->mFind = plugin->second;
        return (HMODULE)module;
    }
    std::vector<unsigned char> data;
    FILE *file = fopen(path, "rb");
    if (file != NULL) {
        unsigned char part[65536];
        for (size_t count; (count = fread(part, 1, sizeof(part), file)) > 0;)
            data.insert(data.end(), part, part + count);
        fclose(file);
        if (Resources(data).Read(*module) && !module->mTexts.empty())
            return (HMODULE)module;
    }
    delete module;
    return Fail(file != NULL ? 193 : 126);      // no program, or no file
}

HMODULE LoadLibrary(LPCSTR path) { return LoadLibraryEx(path, NULL, 0); }

BOOL FreeLibrary(HMODULE module)
{
    delete (Module *)module;
    return module != NULL;
}

FARPROC GetProcAddress(HMODULE module, LPCSTR name)
{
    FARPROC found = module != NULL && ((Module *)module)->mFind != NULL ? ((Module *)module)->mFind(name) : NULL;
    if (found == NULL)
        Fail(127);
    return found;
}

int LoadString(HINSTANCE instance, UINT id, LPSTR text, int size)
{
    Module *module = (Module *)instance;
    if (module == NULL || size <= 0)
        return 0;
    std::map<UINT, std::string>::iterator found = module->mTexts.find(id);
    if (found == module->mTexts.end()) {
        Fail(1814);             // no such resource
        return 0;
    }
    size_t length = found->second.size();
    if (length > (size_t)size - 1) {
        // cut, but not within a character
        length = (size_t)size - 1;
        while (length > 0 && (found->second[length] & 0xc0) == 0x80)
            length--;
    }
    memcpy(text, found->second.data(), length);
    text[length] = 0;
    return (int)length;
}

// Asked for the first string table's language only (UResourceFile).
BOOL EnumResourceNames(HMODULE module, LPCSTR type, ENUMRESNAMEPROC tell, LPARAM what)
{
    if (module == NULL || type != RT_STRING || ((Module *)module)->mTexts.empty())
        return Fail(1812) != NULL;
    tell(module, type, MAKEINTRESOURCE(((Module *)module)->mTexts.begin()->first / 16 + 1), what);
    return TRUE;
}

BOOL EnumResourceLanguages(HMODULE module, LPCSTR type, LPCSTR name, ENUMRESLANGPROC tell, LPARAM what)
{
    if (module == NULL)
        return Fail(1812) != NULL;
    tell(module, type, name, ((Module *)module)->mLanguage, what);
    return TRUE;
}

WORD GetUserDefaultLangID() { return 0x0409; }     // English: what the game's texts are in is in its own file
DWORD GetVersion() { return 0x0a280105; }           // Windows XP
