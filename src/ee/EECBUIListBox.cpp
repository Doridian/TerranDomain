// EECBUIListBox: a list of bonuses, or civilizations, by their categories
#include "EECBUIListBox.h"

#include "../lle/ErrorSystem.h"
#include "../lle/UIControlsTable.h"
#include "../lle/UIForm.h"
#include "../lle/UResourceFile.h"
#include "EECBEditableCivilization.h"
#include "EECivilizationManager.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <map>
#include <stdio.h>

const S32 kStringBonusKind = 0x7414;            // and its number
const S32 kStringAmount = 0x7c3c;

UWideString EECBUIListBox::DAT_00943418("/");
UWideString EECBUIListBox::DAT_00943400("Category");
static UWideString DAT_009433e8("       ");      // before a bonus
static UWideString DAT_009433d0("  ");           // behind its cost
static GEColor DAT_009433c0(0.0f, 0.0f, 0.0f);
static GEColor DAT_009433b0(1.0f, 1.0f, 1.0f);
static GEColor DAT_009433a0(0.0f, 0.0f, 0.39f);  // the costs
static GEColor DAT_00943390(1.0f, 1.0f, 1.0f);
static float DAT_008b8fec = 0.2f;

EECBUIListBox::EECBUIListBox(const UIControlsTable &table, U32 id, std::vector<UWideString> &lines, GEFont *font,
                             const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness, bool isTabable)
    : UILBString(id, lines, font, true, rectangle, form, index, borderThickness)
{
    table.SetupGEText(mText);
    mCategoryColor = DAT_009433c0;
    mCanSelect = true;
    mShowsCosts = true;
    mIsSorted = true;
    mIsTabable = isTabable;
    SetScrollBarBgColor(DAT_009433b0);
    SetScrollBarBgOpacity(DAT_008b8fec);
    ChangeSelectionIndex(0, false, false);
}

EECBUIListBox::~EECBUIListBox()
{
}

bool EECBUIListBox::FUN_00665a2d(const UWideString &line)
{
    UWideString category;
    UWideString costIncrease;
    UWideString categoryLine;
    bool isAppended = false;

    if (FUN_00666353(line, category) && !FUN_00666631(category, NULL)
        && GetToken(line, keecbuiFormatIndexCostIncrease, costIncrease)) {
        categoryLine = category + DAT_00943418 + costIncrease + DAT_00943418 + DAT_00943400;
        UILBString::AppendLine(categoryLine);
        FUN_00666bc1();
        isAppended = true;
    }
    return isAppended;
}

void EECBUIListBox::FUN_00665b2f(const UWideString &line)
{
    UILBString::AppendLine(line);
    if (!FUN_00665a2d(line))
        FUN_00666bc1();
}

void EECBUIListBox::AppendStringArray(std::vector<UWideString> &lines)
{
    UWideString line;

    for (std::vector<UWideString>::iterator i = lines.begin(); i != lines.end(); ++i) {
        line = *i;
        FUN_00665b2f(line);
    }
}

// A category's line can't be selected: takes the next in the direction that the selection moves, or else the other way
void EECBUIListBox::ChangeSelectionIndex(U32 index, bool shouldTrigger, bool shouldScroll)
{
    if (mCanSelect) {
        if (!FUN_00666708(index, NULL)) {
            U32 current;

            if (mAutoSelect)
                return;
            if (GetCurrentSelection(current) != keseOK)
                current = 0;
            if (current < index) {
                for (S32 i = index + 1; i < (S32)GetLineCount(); i++) {
                    if (FUN_00666708(i, NULL)) {
                        UILBString::ChangeSelectionIndex(i, shouldTrigger, shouldScroll);
                        return;
                    }
                }
                for (S32 j = index - 1; j >= 0; j--) {
                    if (FUN_00666708(j, NULL)) {
                        UILBString::ChangeSelectionIndex(j, shouldTrigger, shouldScroll);
                        return;
                    }
                }
            } else {
                for (S32 j = index - 1; j >= 0; j--) {
                    if (FUN_00666708(j, NULL)) {
                        UILBString::ChangeSelectionIndex(j, shouldTrigger, shouldScroll);
                        return;
                    }
                }
                for (S32 i = index + 1; i < (S32)GetLineCount(); i++) {
                    if (FUN_00666708(i, NULL)) {
                        UILBString::ChangeSelectionIndex(i, shouldTrigger, shouldScroll);
                        return;
                    }
                }
            }
        } else {
            UILBString::ChangeSelectionIndex(index, shouldTrigger, shouldScroll);
        }
    } else {
        FUN_00666bb5();
    }
}

void EECBUIListBox::FUN_00665c85(const std::vector<unsigned short> &bonuses, bool isAvailable)
{
    std::map<UWideString, U32> shown;
    UWideString line;
    UWideString category;
    UWideString costIncrease;
    UWideString categoryLine;
    bool isSorted = mIsSorted;

    DeleteAllEntries();
    mIsSorted = false;
    for (std::vector<unsigned short>::const_iterator i = bonuses.begin(); i != bonuses.end(); ++i) {
        if (FUN_0066640d(*i, line, isAvailable, 0)) {
            UILBString::AppendLine(line);
            if (FUN_00666353(line, category) && shown.find(category) == shown.end()
                && GetToken(line, keecbuiFormatIndexCostIncrease, costIncrease)) {
                categoryLine = category + DAT_00943418 + costIncrease + DAT_00943418 + DAT_00943400;
                UILBString::AppendLine(categoryLine);
                shown[category] = 1;
            }
        }
    }
    mIsSorted = isSorted;
    FUN_00666bc1();
    FUN_00666288(isAvailable);
}

S32 EECBUIListBox::CopyData()
{
    S32 result = UILBString::CopyData();

    if (mSelectedIndex == 0)
        mCopiedHasSelection = false;
    mCopiedCategoryColor = mCategoryColor;
    mCopiedShowsCosts = mShowsCosts;
    return result;
}

void EECBUIListBox::DeleteLine(U32 index)
{
    UWideString category;
    UWideString line;

    if (FUN_00666309(index, category) && FUN_00666850(index, line)) {
        UILBString::DeleteLine(index);
        FUN_00666ad8(line);
    }
}

S32 EECBUIListBox::FUN_00665f0a(const GERectangle &rectangle, GEText *text, const UWideString &line)
{
    UWideString category;
    UWideString costIncrease;
    S32 result = kErrorNotFound;

    if (GetToken(line, 0, category) && GetToken(line, 1, costIncrease)) {
        text->SetAlignment(kTextLeft);
        text->SetText(category);
        text->SetFgColor(mCopiedCategoryColor);
        text->SetLocation(GE2DPoint(rectangle.GetLeft(), rectangle.GetTop()));
        result = mForm->DrawClippedText(rectangle, text, this);
    }
    return result;
}

S32 EECBUIListBox::FUN_00665fc7(const GERectangle &rectangle, GEText *text, const UWideString &line)
{
    UWideString amount;
    UWideString name;
    UWideString cost;
    S32 result = kErrorNotFound;

    if (GetToken(line, keecbuiFormatIndexUpgradeName, name) && GetToken(line, keecbuiFormatIndexAmount, amount)
        && GetToken(line, keecbuiFormatIndexCost, cost)) {
        amount += " ";
        text->SetAlignment(kTextLeft);
        text->SetText(DAT_009433e8 + amount + name);
        text->SetLocation(GE2DPoint(rectangle.GetTopLeft()));
        text->SetFgColor(DAT_009433c0);
        result = mForm->DrawClippedText(rectangle, text, this);
        if (result == keseOK && mCopiedShowsCosts) {
            text->SetAlignment(kTextRight);
            text->SetLocation(GE2DPoint(rectangle.GetRight(), rectangle.GetTop()));
            text->SetText(cost + DAT_009433d0);
            text->SetFgColor(DAT_009433a0);
            result = mForm->DrawClippedText(rectangle, text, this);
        }
    }
    return result;
}

S32 EECBUIListBox::DrawPolygons()
{
    return UILBString::DrawPolygons();
}

S32 EECBUIListBox::DrawText()
{
    UWideString line;

    mDrawCount--;

    GERectangle rectangle;

    GEText *text = mText;
    U32 lineHeight = mLineHeight;
    S32 result = keseOK;

    rectangle = GetCopyTextRectangle();
    rectangle.SetLeft(rectangle.GetLeft() + 2.0f);
    rectangle.SetRight(rectangle.GetRight() + 1.0f);
    for (U32 i = 0; i < mListDrawCount && result == keseOK; i++) {
        line = GetCopyLineArray()[i];

        KEPT top = mCopiedTextRectangle.GetTop() + i * lineHeight;

        rectangle.SetTop(top);
        rectangle.SetBottom(top + lineHeight);
        if (FUN_00666761(line))
            result = FUN_00665fc7(rectangle, text, line);
        else
            result = FUN_00665f0a(rectangle, text, line);
    }
    return DrawScrollBarText();
}

void EECBUIListBox::FUN_00666288(bool isAvailable)
{
    UWideString text;
    S32 number = 0;
    U32 bonus = 0;

    for (std::vector<UWideString>::iterator i = mLines.begin(); i != mLines.end(); ++i) {
        if (FUN_00666761(*i)) {
            if (FUN_006668ee(*i, keecbuiFormatIndexUpgrade, bonus)) {
                if (FUN_0066640d(bonus, text, isAvailable, number))
                    *i = text;
                number++;
            }
        } else {
            number = 0;
        }
    }
}

bool EECBUIListBox::FUN_00666309(U32 index, UWideString &category)
{
    UWideString line;
    bool isThere = false;

    if (FUN_00666850(index, line))
        isThere = GetToken(line, keecbuiFormatIndexCategory, category);
    return isThere;
}

bool EECBUIListBox::FUN_00666353(const UWideString &line, UWideString &category)
{
    return GetToken(line, keecbuiFormatIndexCategory, category);
}

bool EECBUIListBox::FUN_00666366(const UWideString &line, U32 &costIncrease)
{
    return FUN_006668ee(line, keecbuiFormatIndexCostIncrease, costIncrease);
}

bool EECBUIListBox::FUN_00666379(const UWideString &line, UWideString &name)
{
    return GetToken(line, keecbuiFormatIndexUpgradeName, name);
}

S32 EECBUIListBox::FUN_0066638c(unsigned short bonus, U32 &index)
{
    UWideString line;
    S32 result = kErrorNotFound;
    unsigned short other = 0;

    for (U32 i = 0; i < GetNumLines(); i++) {
        if (FUN_00666850(i, line) && FUN_00666949(line, other) && other == bonus) {
            index = i;
            result = keseOK;
            break;
        }
    }
    return result;
}

// The number is that of the bonus among those of its category that have been bought: the last one is the first to go
bool EECBUIListBox::FUN_0066640d(unsigned short bonus, UWideString &line, bool isAvailable, S32 number)
{
    U32 cost = 0;
    bool isDone = false;
    U32 category;
    U32 kind;
    float amount;
    float firstCost;
    S32 categoryString;

    DAT_00913bd8.FUN_00669a6a(bonus, &category, &kind);

    bool isThere = DAT_00913bd8.FUN_006699d1(bonus, &amount, &firstCost);
    S32 costIncrease = DAT_00913bd8.FUN_0066952c(bonus);

    if (isThere && amount != 0.0f && DAT_00913bd8.FUN_0066994b(category, &categoryString)) {
        static UWideString categoryName;
        S32 result = gResource->GetString(categoryString, categoryName);

        if (DAT_00943518 != NULL) {
            if (isAvailable)
                cost = DAT_00943518->FUN_00665265(bonus);
            else
                cost = DAT_00943518->FUN_0066529f(bonus) - costIncrease * number;
        }
        if (result == keseOK) {
            static UWideString kindName;
            static UWideString format;
            static UWideString amountText;

            categoryString = kStringBonusKind + kind;
            result = gResource->GetString(categoryString, kindName);
            gResource->GetString(kStringAmount, format);
            sprintf(amountText, format, amount * 100.0f);
            if (result == keseOK) {
                sprintf(line, "%s%s%s%s%d%s%d%s%d%s%d%s%s", (const char *)categoryName, (const char *)DAT_00943418,
                        (const char *)kindName, (const char *)DAT_00943418, (S32)(firstCost * 100.0f),
                        (const char *)DAT_00943418, bonus, (const char *)DAT_00943418, costIncrease,
                        (const char *)DAT_00943418, cost, (const char *)DAT_00943418, (const char *)amountText);
                isDone = true;
            }
        }
    }
    return isDone;
}

bool EECBUIListBox::FUN_00666631(const UWideString &category, U32 *index)
{
    UWideString other;
    UWideString line;
    UWideString token;
    bool isThere = false;

    for (U32 i = 0; i < GetNumLines(); i++) {
        if (FUN_00666850(i, line) && GetToken(line, keecbuiFormatIndexFirstCost, token) && token == DAT_00943400
            && GetToken(line, keecbuiFormatIndexCategory, other) && other == category) {
            isThere = true;
            if (index != NULL)
                *index = i;
            break;
        }
    }
    return isThere;
}

bool EECBUIListBox::FUN_00666708(U32 index, UWideString *line)
{
    UWideString text;
    bool isBonus = false;

    if (FUN_00666850(index, text)) {
        isBonus = FUN_00666761(text);
        if (isBonus && line != NULL)
            *line = text;
    }
    return isBonus;
}

bool EECBUIListBox::FUN_00666761(const UWideString &line)
{
    UWideString token;
    bool isBonus = false;

    if (GetToken(line, keecbuiFormatIndexUpgrade, token))
        isBonus = true;
    return isBonus;
}

bool EECBUIListBox::FUN_00666798(const UWideString &line, U32 &firstCost)
{
    UWideString unused;

    return FUN_006668ee(line, keecbuiFormatIndexFirstCost, firstCost);
}

S32 EECBUIListBox::FUN_006667c8(unsigned short &bonus, U32 &firstCost, U32 &costIncrease)
{
    UWideString line;
    U32 index;
    S32 result = GetCurrentSelection(index);

    if (result == keseOK) {
        if (index != 0) {
            if (FUN_00666850(index, line) && FUN_00666949(line, bonus) && FUN_00666798(line, firstCost)
                && FUN_00666366(line, costIncrease))
                result = keseOK;
        } else {
            result = kErrorNotFound;
        }
    }
    return result;
}

bool EECBUIListBox::FUN_00666850(U32 index, UWideString &line)
{
    bool isThere = false;

    if (index < GetNumLines()) {
        line = GetData(index);
        isThere = true;
    }
    return isThere;
}

bool EECBUIListBox::GetToken(const UWideString &line, U32 index, UWideString &token)
{
    std::vector<UWideString> tokens;
    bool isThere = false;

    if (line.Tokenize(DAT_00943418, tokens) && index < tokens.size()) {
        token = tokens[index];
        isThere = true;
    }
    return isThere;
}

bool EECBUIListBox::FUN_006668ee(const UWideString &line, U32 index, U32 &value)
{
    UWideString token;

    bool isThere = GetToken(line, index, token);

    if (isThere)
        isThere = sscanf(token, "%u", &value) == 1;
    else
        value = 0;
    return isThere;
}

bool EECBUIListBox::FUN_00666949(const UWideString &line, unsigned short &bonus)
{
    U32 value;
    bool isThere = FUN_006668ee(line, keecbuiFormatIndexUpgrade, value);

    if (isThere)
        bonus = value;
    return isThere;
}

// Whether a bonus is one of those bought (our name)
struct IsAmong_00666c54 {
    IsAmong_00666c54(const std::vector<unsigned short> &bonuses) : mBonuses(bonuses) {}

    bool operator()(unsigned short bonus) const
    {
        bool isAmong = false;

        for (std::vector<unsigned short>::const_iterator i = mBonuses.begin(); i != mBonuses.end(); ++i) {
            if (bonus == *i) {
                isAmong = true;
                break;
            }
        }
        return isAmong;
    }

    const std::vector<unsigned short> &mBonuses;
};

// Those that are taken out leave copies of the last ones behind: nobody shortens the list
void EECBUIListBox::FUN_0066696d(const std::vector<unsigned short> &bought)
{
    std::vector<unsigned short> bonuses;

    bonuses = DAT_00913bd8.FUN_00669a90();
#ifdef PORT
    bonuses.erase(std::remove_if(bonuses.begin(), bonuses.end(), IsAmong_00666c54(bought)), bonuses.end());
#else
    std::remove_if(bonuses.begin(), bonuses.end(), IsAmong_00666c54(bought));
#endif
    FUN_00665c85(bonuses, true);
}

void EECBUIListBox::FUN_006669f8(const std::vector<unsigned short> &bought)
{
    std::vector<unsigned short> unused;

    FUN_00665c85(bought, false);
}

S32 EECBUIListBox::MouseLButtonUp()
{
    return UILBString::MouseLButtonUp();
}

S32 EECBUIListBox::MouseMove(const GE2DPoint &location)
{
    return UILBString::MouseMove(location);
}

bool EECBUIListBox::FUN_00666a3d(const UWideString &category)
{
    UWideString other;
    UWideString line;
    bool isDeleted = false;

    for (U32 i = 0; i < GetNumLines(); i++) {
        if (FUN_00666850(i, line) && GetToken(line, keecbuiFormatIndexCategory, other) && other == category) {
            UILBString::DeleteLine(i);
            isDeleted = true;
            break;
        }
    }
    return isDeleted;
}

bool EECBUIListBox::FUN_00666ad8(const UWideString &inFormattedString)
{
    UWideString other;
    UWideString category;
    UWideString theInputEntry;
    bool isDeleted = false;

    if (!GetToken(inFormattedString, keecbuiFormatIndexUpgradeName, theInputEntry))
        ESVerify("C:\\sssi development\\Empire Earth\\Civilization Builder\\EECBUIListBox.cpp", 1254,
                 "this->GetToken(inFormattedString, keecbuiFormatIndexUpgradeName, theInputEntry)");
    if (FUN_00666353(inFormattedString, category)) {
        bool isThere = false;

        for (U32 i = 0; i < GetNumLines(); i++) {
            if (FUN_00666708(i, NULL) && FUN_00666309(i, other) && other == category) {
                isThere = true;
                break;
            }
        }
        if (!isThere)
            isDeleted = FUN_00666a3d(category);
    }
    return isDeleted;
}

void EECBUIListBox::FUN_00666bb5()
{
    UILBString::ChangeSelectionIndex(0, false, false);
}

void EECBUIListBox::FUN_00666bc1()
{
    if (mIsSorted)
        Sort();
}

void EECBUIListBox::TabbedTo()
{
    if (!mAutoSelect && mCanSelect && !mHasSelection && !FUN_00666708(mSelectedIndex, NULL))
        ChangeSelectionIndex(0, false, true);
    SetDirty(true);
}

bool EECBUIListBox::GetTabable() const
{
    return mIsTabable;
}
