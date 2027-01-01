#include "UIFontTable.h"

#include <string.h>

#include "ErrorSystem.h"
#include "FileSystem.h"
#include "GEDeviceContext.h"
#include "UIManager.h"
#include "UResourceFile.h"
#include "UWideString.h"

#include <windows.h>
#ifdef PORT
#include "../common/Look.h"
#endif

std::vector<UIFontTable *> UIFontTable::sFontTable;
std::vector<GEFont *> UIFontTable::sFont;

// a record of the table; the fields' names are ours
struct UIDbFont {
    char mName[100];                            // for those who edit it
    U32 mFieldAt64;
    U32 mFieldAt68;
    U32 mStringTableID;                         // the font's name, in the player's language
    U32 mSize;
    U32 mQuality;
    bool mIsBold;
    bool mIsItalic;
    bool mIsUnderlined;
    bool mIsOutlined;
    bool mIsStyle8;                             // GEFont does nothing with it
};

UIFontTable::UIFontTable()
{
}

S32 UIFontTable::Create(FSFileSpec &file, UIManager *manager)
{
    UWideString name;
    UString unused;
    U32 count = 0;
    U32 read = 0;
    S32 result;

    file.Open(kfsaRead);
    result = file.Read(count);
    if (result == keseOK) {
        sFontTable.resize(count, 0);
        for (U32 i = 0; i < count; i++) {
            UIDbFont data;
            UIFontTable *font;
            result = file.Read((unsigned char *)&data, sizeof(data), read);
            if (strlen(data.mName) > 0) {
                font = new UIFontTable;
                manager->GetStringTable()->GetString(data.mStringTableID, name);
                font->mName.Copy(name, 0, name.GetLength(), 0, true);

                U32 style = 0;
                if (data.mIsStyle8)
                    style |= 8;
                if (data.mIsOutlined)
                    style |= kFontOutlined;
                if (data.mIsUnderlined)
                    style |= kFontUnderlined;
                if (data.mIsItalic)
                    style |= kFontItalic;
                if (data.mIsBold)
                    style |= kFontBold;
                font->mStyle = style;
                font->mQuality = data.mQuality;
                font->mSize = data.mSize;
            } else {
                font = 0;
            }
            sFontTable[i] = font;
        }
    }
    file.Close();
    return result;
}

GEFont *UIFontTable::CreateClosestFont(U32 index, U32 height)
{
    GEFont *result = 0;
    HDC context = GEDeviceContext::GetDeviceContext(0);
    UIFontTable *font = sFontTable[index];
    if (font != 0) {
        result = FindOrCreateFont(font->mName, font->mStyle, font->mQuality,
                                  (U32)(height * (__int64)72 / GetDeviceCaps(context, LOGPIXELSY) + 1));
    }
    GEDeviceContext::ReleaseDeviceContext(0, context);
    return result;
}

// the fonts' vector isn't emptied, but nothing uses it after this
void UIFontTable::DeleteAll()
{
    U32 i;
    for (i = 0; i < sFontTable.size(); i++)
        delete sFontTable[i];
    for (i = 0; i < sFont.size(); i++)
        sFont[i]->Dereference();
    sFontTable.resize(0, 0);
}

GEFont *UIFontTable::GetFont(U32 index)
{
    UIFontTable *font = sFontTable[index];
    return FindOrCreateFont(font->mName, font->mStyle, font->mQuality, font->mSize);
}

#ifdef PORT
GEFont *UIFontTable::GetScaledFont(U32 index)
{
    UIFontTable *font = sFontTable[index];
    return FindOrCreateFont(font->mName, font->mStyle, font->mQuality, LookGetTextSize(font->mSize));
}
#endif

GEFont *UIFontTable::FindOrCreateFont(const UString &name, U32 style, U32 quality, U32 size)
{
    GEFont *result = 0;
    for (U32 i = 0; i < sFont.size(); i++) {
        if (sFont[i]->CompareFont(name, style, quality, size)) {
            result = sFont[i];
            result->Reference();
            break;
        }
    }
    if (result == 0) {
        result = new GEFont(name, size, style, quality);
        result->Reference();
        sFont.push_back(result);
    }
    return result;
}
