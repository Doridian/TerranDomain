// What the user interface has besides its classes (lle's exports). The file's
// name is ours: the exports lie between UResourceFile's and UString's.
#ifndef LLE_USERINTERFACE_H
#define LLE_USERINTERFACE_H

#include "LLEApi.h"
#include "UString.h"
#include "UWideString.h"

#include <vector>

class GEFont;

// the database's tables, in the path that LoadDatabase is given
LLE_API extern UString gDbUIBackgroundFileName;
LLE_API extern UString gDbUIControlsFileName;
LLE_API extern UString gDbUIFormsFileName;
LLE_API extern UString gDbUIControlEventsFileName;
LLE_API extern UString gDbUIFormEventsFileName;
LLE_API extern UString gDbUIFontsFileName;
LLE_API extern UString gDbUIHotKeyFileName;

LLE_API S32 UIInitialize();

// cut into lines of the width, at spaces and new lines
LLE_API void UICreateMultilineTextFromString(const UWideString &string, GEFont *font, U32 width,
                                             std::vector<UWideString> &lines);
// how many characters go into a line, each measured by itself; a tab is four
// spaces, and counts as five characters. If it's cut at spaces, the one there still counts. All if not even
// the first fits
LLE_API U32 UIGetStringCutOffIndex(const UWideString &string, GEFont *font, U32 width, bool cutsAtSpaces,
                                   bool cutsAtNewLines);

#endif
