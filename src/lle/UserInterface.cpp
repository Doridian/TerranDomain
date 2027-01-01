#include "UserInterface.h"

#include "ErrorSystem.h"
#include "GEText.h"
#include "UIBackgroundTable.h"
#include "UShutdown.h"
#include "../common/Fixes.h"

#include <tchar.h>

UString gDbUIBackgroundFileName("DB\\dbuiback.dat");
UString gDbUIControlsFileName("DB\\dbuicontrols.dat");
UString gDbUIFormsFileName("DB\\dbuiforms.dat");
UString gDbUIControlEventsFileName("DB\\dbuicontrolevents.dat");
UString gDbUIFormEventsFileName("DB\\dbuiformevents.dat");
UString gDbUIFontsFileName("DB\\dbuifonts.dat");
UString gDbUIHotKeyFileName("DB\\dbuihotkey.dat");

static U32 sIsInitialized;

enum { kTabSize = 4 };

static void UITerminate(bool)
{
    UIBackgroundTable::DeleteAll();
}

void UICreateMultilineTextFromString(const UWideString &string, GEFont *font, U32 width,
                                     std::vector<UWideString> &lines)
{
    UWideString line;
    const char *text = string;

    while (_tcscmp(text, "") != 0) {
        U32 count = UIGetStringCutOffIndex(text, font, width, true, true);
        line.CopyString(text, count);
        lines.push_back(line);
        text = _tcsninc(text, count);
    }
}

U32 UIGetStringCutOffIndex(const UWideString &string, GEFont *font, U32 width, bool cutsAtSpaces, bool cutsAtNewLines)
{
    GEText text(font);
    UWideString character;
    float lineWidth = 0.0f;
    U32 indexAfterSpace = 0;
    U32 spaces = 0;
    U32 index = 0;
    bool isAtNewLine = false;
    bool hasSpace = false;
    const char *at = string;

    while (_tcscmp(at, "") != 0) {
        if (spaces == 0) {
            character.CopyString(at, 1);
            if (cutsAtNewLines && _tcsncmp(at, "\n", 1) == 0)
                isAtNewLine = true;
            if (cutsAtSpaces && _istspace(_tcsnextc(at))) {
                hasSpace = true;
                indexAfterSpace = index + 1;
            }
            if (_tcsncmp(at, "\r", 1) == 0) {
                character = "";
            } else if (_tcsncmp(at, "\t", 1) == 0) {
                spaces = kTabSize;
                character = "";
            }
        } else {
            character = " ";
            spaces--;
        }
        text.SetText(character);
        lineWidth += text.GetTextExtent().GetWidth();
        if (lineWidth > width) {
            if (!isAtNewLine && hasSpace)
                index = indexAfterSpace;
            break;
        }
        if (isAtNewLine)
            break;
        if (spaces == 0)
            at = _tcsinc(at);
#ifdef PORT
        if (spaces == 0 || !IsFixed(kFixTabsAreOneCharacter))
#endif
        index++;                                // for each space of a tab, too: docs/BUGS.md
    }
    if (at == (const char *)string && !isAtNewLine)
        index = string.GetLength();
    return index;
}

S32 UIInitialize()
{
    sIsInitialized = 1;
    URegisterShutdown(UITerminate);
    return keseOK;
}
