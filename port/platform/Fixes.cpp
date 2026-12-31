#include "../../src/common/Fixes.h"

#include <string>

// a program that says nothing plays as the original
bool gIsFixed[kFixCount];

static const struct {
    const char *mName;
    const char *mKind;
    const char *mWhere;
} kFixes[] = {
#define FIX(name, kind, where) { #name, #kind, where },
#include "../../src/common/Fixes.def"
#undef FIX
};

bool SetFixes(const char *which, const char **unknown)
{
    static std::string sUnknown;
    std::string all = which;
    for (size_t at = 0; at <= all.size();) {
        size_t end = all.find(',', at);
        if (end == std::string::npos)
            end = all.size();
        std::string word = all.substr(at, end - at);
        at = end + 1;
        bool isKnown = word.empty();
        for (int i = 0; i < kFixCount; i++) {
            if (word == "all" || word == "none")
                gIsFixed[i] = word == "all";
            else if (word == std::string("+") + kFixes[i].mName || word == std::string("-") + kFixes[i].mName)
                gIsFixed[i] = word[0] == '+';
            else
                continue;
            isKnown = true;
        }
        if (!isKnown) {
            sUnknown = word;
            *unknown = sUnknown.c_str();
            return false;
        }
    }
    return true;
}

void ListFixes(void (*tell)(const char *name, const char *kind, const char *where))
{
    for (int i = 0; i < kFixCount; i++)
        tell(kFixes[i].mName, kFixes[i].mKind, kFixes[i].mWhere);
}
