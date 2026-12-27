#include "EESEEFindText.h"

#include "../lle/UIEditBox.h"
#include "../lle/UResourceFile.h"
#include "EmpireEarth.h"

#include <mbctype.h>
#include <mbstring.h>
#include <stdlib.h>
#include <string.h>

S32 EESEEFindText::ProcessEvent(UIForm *, UIEntity *entity)
{
    UWideString text;
    UWideString number("");
    UWideString mark("///");
    U32 line = 0;
    U32 count = ((UIEditBox *)entity)->GetLineCount();

    text.CopyString(((UIEditBox *)entity)->GetText(0), 3);
    if (text == mark) {
        text = "";
        const unsigned char *at = _mbsninc((const unsigned char *)((UIEditBox *)entity)->GetText(0), 3);
        while (line < count) {
            if (_mbsnbcmp(at, (const unsigned char *)"", 1) != 0) {
                if (_ismbcdigit((char)*at)) {
                    char digit[4];

                    _mbsncpy((unsigned char *)digit, at, 1);
                    char *end = (char *)_mbsinc((unsigned char *)digit);
                    strcpy(end, "");
                    number += digit;
                    at = _mbsinc(at);
                } else if (_mbsnbcmp(at, (const unsigned char *)",", 1) == 0) {
                    S32 id = atoi(number);

                    gResource->GetString(id, number);
                    text += number;
                    number = "";
                    at = _mbsinc(at);
                } else
                    break;
            } else {
                line++;
                if (line >= count)
                    break;
                at = (const unsigned char *)((UIEditBox *)entity)->GetLine(line);
            }
        }
        if (number.GetLength() > 0) {
            S32 id = atoi(number);

            gResource->GetString(id, number);
            text += number;
            number = "";
        }
        if (text.GetLength() > 0)
            ((UIEditBox *)entity)->SetText(text);
    }
    return 0;
}
