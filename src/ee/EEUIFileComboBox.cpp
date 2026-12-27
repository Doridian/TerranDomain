#include "EEUIFileComboBox.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/GERectangle.h"
#include "../lle/UResourceFile.h"
#include "EmpireEarth.h"

#include <set>

EEUIFileComboBox::EEUIFileComboBox(FSPath *path, const UString &pattern, U32 id, U32 textBoxType,
                                   std::vector<UWideString> lines, GEFont *font, const GE2DPoint &location, U32 width,
                                   U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness,
                                   U32 unused)
    : UIComboBox(id, textBoxType, lines, font, GERectangle(location, width, 20.0f), listHeight, form, index,
                 maxCharacters, borderThickness)
{
    UString text;

    mPath = path;
    mPath->Reference();
    mPattern = pattern;
    FUN_0064c023();
}

EEUIFileComboBox::~EEUIFileComboBox()
{
    mPath->Dereference();
}

void EEUIFileComboBox::FUN_0064c023()
{
    FSFileSpec file;
    std::set<UString> files;
    std::set<UString>::iterator it;
    UWideString line;

    files.size(), files.size(), files.size(), files.size(), files.size(), files.size(), files.size(), files.size(), files.size(), files.size(), files.size(), files.size();
    DeleteAllEntries();
    gResource->GetString(0x4e29, line);
    AppendLine(line);
    mPath->ListFiles(mPattern, files);
    for (it = files.begin(); it != files.end(); ++it) {
        line = *it;
        line.InsertString("", line.GetLength() - 4, true);
        AppendLine(line);
    }
    SetCurrentSelection(0);
}

S32 EEUIFileComboBox::FUN_0064c10e(const UWideString &name)
{
    S32 result = kErrorNotFound;
    UWideString line;

    for (U32 i = 0; i < GetListBox()->GetLineCount(); i++) {
        line = GetListBox()->GetData(i);
        if (line == name) {
            result = keseOK;
            SetCurrentSelection(i);
            return result;
        }
    }
    SetCurrentSelection(0);
    return result;
}
