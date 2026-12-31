#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H

#include "Fonts.h"

// The files of a face: regular, bold, italic, both. The face itself first, then what stands for it: Liberation's are
// as wide as Microsoft's, and nothing free is as Tahoma, but DejaVu's are close.
static const struct {
    const char *mFace;
    const char *mFiles[4];
} kFaces[] = {
    { "Arial", { "arial.ttf", "arialbd.ttf", "ariali.ttf", "arialbi.ttf" } },
    { "Arial", { "LiberationSans-Regular.ttf", "LiberationSans-Bold.ttf", "LiberationSans-Italic.ttf",
                 "LiberationSans-BoldItalic.ttf" } },
    { "Tahoma", { "tahoma.ttf", "tahomabd.ttf", "tahoma.ttf", "tahomabd.ttf" } },
    { "Tahoma", { "DejaVuSansCondensed.ttf", "DejaVuSansCondensed-Bold.ttf", "DejaVuSansCondensed-Oblique.ttf",
                  "DejaVuSansCondensed-BoldOblique.ttf" } },
    { "Times New Roman", { "times.ttf", "timesbd.ttf", "timesi.ttf", "timesbi.ttf" } },
    { "Times New Roman", { "LiberationSerif-Regular.ttf", "LiberationSerif-Bold.ttf", "LiberationSerif-Italic.ttf",
                           "LiberationSerif-BoldItalic.ttf" } },
    { "Courier New", { "cour.ttf", "courbd.ttf", "couri.ttf", "courbi.ttf" } },
    { "Courier New", { "LiberationMono-Regular.ttf", "LiberationMono-Bold.ttf", "LiberationMono-Italic.ttf",
                       "LiberationMono-BoldItalic.ttf" } },
    { "Arial Bold", { "arialbd.ttf", "arialbd.ttf", "arialbi.ttf", "arialbi.ttf" } },
    { "Arial Bold", { "LiberationSans-Bold.ttf", "LiberationSans-Bold.ttf", "LiberationSans-BoldItalic.ttf",
                      "LiberationSans-BoldItalic.ttf" } },
    { "Verdana", { "verdana.ttf", "verdanab.ttf", "verdanai.ttf", "verdanaz.ttf" } },
    // for all of them
    { "", { "DejaVuSans.ttf", "DejaVuSans-Bold.ttf", "DejaVuSans-Oblique.ttf", "DejaVuSans-BoldOblique.ttf" } },
    { "", { "LiberationSans-Regular.ttf", "LiberationSans-Bold.ttf", "LiberationSans-Italic.ttf",
            "LiberationSans-BoldItalic.ttf" } },
    { "", { "NotoSans-Regular.ttf", "NotoSans-Bold.ttf", "NotoSans-Italic.ttf", "NotoSans-BoldItalic.ttf" } },
};

static std::mutex gAccess;                                  // FreeType's library and all below
static FT_Library gLibrary;
static std::map<std::string, std::string> gFiles;           // the paths by the name in small letters

static std::string Small(std::string text)
{
    for (char &letter : text) {
        if (letter >= 'A' && letter <= 'Z')
            letter += 32;
    }
    return text;
}

// The first file of a name counts, as the directories are looked at in their order.
static void Search(const std::string &directory, int depth)
{
    std::error_code error;
    std::vector<std::filesystem::path> files;
    for (std::filesystem::directory_iterator at(directory, error), end; !error && at != end; at.increment(error))
        files.push_back(at->path());
    std::sort(files.begin(), files.end());
    for (const std::filesystem::path &file : files) {
        std::string name = file.filename().string();
        if (name[0] == '.')
            continue;
        if (std::filesystem::is_directory(file, error)) {
            if (depth > 0)
                Search(file.string(), depth - 1);
        } else if (std::filesystem::is_regular_file(file, error))
            gFiles.emplace(Small(name), file.string());
    }
}

static void SearchAll()
{
    const char *own = getenv("TD_FONTS");
    const char *home = getenv("HOME"), *windows = getenv("SystemRoot");
    if (own != NULL)
        Search(own, 1);
    if (windows != NULL)
        Search(std::string(windows) + "/Fonts", 0);
    if (home != NULL) {
        Search(std::string(home) + "/.local/share/fonts", 4);
        Search(std::string(home) + "/.fonts", 4);
    }
    Search("/usr/local/share/fonts", 4);
    Search("/usr/share/fonts", 4);
    Search("/run/current-system/sw/share/X11/fonts", 4);    // NixOS, with fonts.fontDir.enable
}

static int Rounded(FT_Pos value) { return (int)((value + 32) >> 6); }

class FreeTypeFont : public Font {
public:
    FreeTypeFont(FT_Face face) : mFace(face) {}
    virtual ~FreeTypeFont()
    {
        std::lock_guard<std::mutex> lock(gAccess);
        FT_Done_Face(mFace);
    }
    virtual const Letter &Get(unsigned int character);
    bool SetSize(int size);

private:
    FT_Face mFace;
    std::map<unsigned int, std::unique_ptr<Letter>> mLetters;
};

// With the access, as all of the file's
bool FreeTypeFont::SetSize(int size)
{
    const TT_OS2 *os2 = (const TT_OS2 *)FT_Get_Sfnt_Table(mFace, FT_SFNT_OS2);
    if (os2 == NULL || !FT_IS_SCALABLE(mFace) || FT_Set_Pixel_Sizes(mFace, 0, std::min(std::max(size, 1), 1000)) != 0)
        return false;
    FT_Fixed down = mFace->size->metrics.y_scale;
    FT_Fixed across = mFace->size->metrics.x_scale;
    mAscent = Rounded(FT_MulFix(os2->usWinAscent, down));
    mDescent = Rounded(FT_MulFix(os2->usWinDescent, down));
    mAverageWidth = Rounded(FT_MulFix(os2->xAvgCharWidth, across));
    mWidest = Rounded(FT_MulFix(mFace->bbox.xMax - mFace->bbox.xMin, across));
    mWeight = os2->usWeightClass;
    return true;
}

const Letter &FreeTypeFont::Get(unsigned int character)
{
    std::lock_guard<std::mutex> lock(gAccess);
    std::unique_ptr<Letter> &letter = mLetters[character];
    if (letter != NULL)
        return *letter;
    letter.reset(new Letter());
    if (FT_Load_Char(mFace, character, FT_LOAD_TARGET_NORMAL | FT_LOAD_NO_BITMAP) != 0)
        return *letter;
    letter->mAdvance = Rounded(mFace->glyph->metrics.horiAdvance);
    if (FT_Render_Glyph(mFace->glyph, FT_RENDER_MODE_NORMAL) != 0)
        return *letter;
    const FT_Bitmap &bitmap = mFace->glyph->bitmap;
    letter->mLeft = mFace->glyph->bitmap_left;
    letter->mTop = mFace->glyph->bitmap_top;
    letter->mWidth = bitmap.width;
    letter->mHeight = bitmap.rows;
    for (unsigned int row = 0; row < bitmap.rows; row++) {
        const unsigned char *from = bitmap.buffer + (long)row * bitmap.pitch;
        letter->mCoverage.insert(letter->mCoverage.end(), from, from + bitmap.width);
    }
    return *letter;
}

// Without a font there is still a game to play.
class BoxFont : public Font {
public:
    BoxFont(int size)
    {
        mAscent = size;
        mDescent = (size + 3) / 4;
        mAverageWidth = mWidest = std::max(size / 2, 1);
        mWeight = 400;
        mBlank.mAdvance = mAverageWidth;
        mBox = mBlank;
        mBox.mTop = size * 3 / 4;
        mBox.mWidth = std::max(mAverageWidth - 1, 1);
        mBox.mHeight = mBox.mTop;
        mBox.mCoverage.assign(mBox.mWidth * mBox.mHeight, 160);
    }
    virtual const Letter &Get(unsigned int character) { return character > ' ' ? mBox : mBlank; }

private:
    Letter mBlank = {}, mBox;
};

Font *FontOpen(const char *name, int size, bool isBold, bool isItalic, bool isUnderlined)
{
    static bool isSaid;
    std::unique_lock<std::mutex> lock(gAccess);
    Font *font = NULL;
    if (gLibrary == NULL) {
        FT_Init_FreeType(&gLibrary);
        SearchAll();
    }
    for (const auto &one : kFaces) {
        if (one.mFace[0] != 0 && strcasecmp(one.mFace, name) != 0)
            continue;
        std::map<std::string, std::string>::iterator file = gFiles.find(Small(one.mFiles[isBold + 2 * isItalic]));
        FT_Face face;
        if (gLibrary == NULL || file == gFiles.end() || FT_New_Face(gLibrary, file->second.c_str(), 0, &face) != 0)
            continue;
        FreeTypeFont *made = new FreeTypeFont(face);
        if (made->SetSize(size)) {
            font = made;
            break;
        }
        lock.unlock();                      // which its end takes
        delete made;
        lock.lock();
    }
    if (font == NULL) {
        if (!isSaid)
            fprintf(stderr, "fonts: neither %s nor DejaVu, Liberation or Noto Sans is among the system's fonts\n", name);
        isSaid = true;
        font = new BoxFont(size);
    }
    static unsigned int sNumber;
    font->mNumber = ++sNumber;
    font->mIsUnderlined = isUnderlined;
    return font;
}

unsigned int FontNextCharacter(const char *&at, const char *end)
{
    // where 1252 isn't as Unicode
    static const unsigned short kUpper[32] = {
        0x20ac, 0x81, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160, 0x2039, 0x152, 0x8d, 0x17d, 0x8f,
        0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc, 0x2122, 0x161, 0x203a, 0x153, 0x9d, 0x17e, 0x178
    };
    unsigned int first = (unsigned char)*at++;
    int more = first >= 0xf0 && first < 0xf8 ? 3 : first >= 0xe0 && first < 0xf0 ? 2 : first >= 0xc2 && first < 0xe0 ? 1 : 0;
    if (more > 0 && end - at >= more) {
        unsigned int character = first & 0x3f >> more;
        int i = 0;
        for (; i < more && (at[i] & 0xc0) == 0x80; i++)
            character = character << 6 | (at[i] & 0x3f);
        if (i == more) {
            at += more;
            return character;
        }
    }
    return first >= 0x80 && first < 0xa0 ? kUpper[first - 0x80] : first;
}
