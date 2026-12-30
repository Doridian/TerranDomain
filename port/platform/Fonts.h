// The fonts that the game writes with (docs/PORT.md, "Text"): letters as pictures, with the sizes that Windows would
// give them, by FreeType. The faces that the game asks for aren't ours to ship: a face is looked for among the player's
// fonts, and then what stands for it.
#ifndef TD_FONTS_H
#define TD_FONTS_H

#include <vector>

struct Letter {
    int mAdvance;                           // to the next one's place
    int mLeft, mTop;                        // from there, and from the base line up, to the picture
    int mWidth, mHeight;
    std::vector<unsigned char> mCoverage;   // 0 to 255, row by row from the top
};

class Font {
public:
    virtual ~Font() {}
    virtual const Letter &Get(unsigned int character) = 0;      // Unicode's number. Stays as long as the font
    int mAscent, mDescent;                  // of a line, in pixels
    int mAverageWidth, mWidest;
    int mWeight;
    bool mIsUnderlined;
    unsigned int mNumber;                   // no other font has or had it
};

// size: of the em square, in pixels. Never NULL: without any font at all, one whose letters are boxes, which is said
// once on stderr.
Font *FontOpen(const char *face, int size, bool isBold, bool isItalic, bool isUnderlined);

// The next character of a text, and past it. Text is UTF-8; a byte that isn't is one of the game's codepage, 1252.
unsigned int FontNextCharacter(const char *&at, const char *end);

#endif
