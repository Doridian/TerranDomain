// EECBUIListBox: a list of bonuses for a civilization, or of the game's civilizations, by their categories (from RTTI).
//
// A line is one text with its parts between slashes: the category, the bonus, its number, its cost as the first of its
// category, how much that grows, its cost now and how much it is. Only the second is shown, with the last before it and
// the cost to the right. A line with a category's name instead of the bonus stands above its bonuses.
#ifndef EE_EECBUILISTBOX_H
#define EE_EECBUILISTBOX_H

#include "../common/StaticAssert.h"
#include "../lle/GEColor.h"
#include "../lle/UILBString.h"
#include "../lle/UWideString.h"

#include <vector>

class UIControlsTable;

// A line's parts. The original's name of the second is keecbuiFormatIndexUpgradeName; the others are ours
enum {
    keecbuiFormatIndexCategory = 0,
    keecbuiFormatIndexUpgradeName = 1,
    keecbuiFormatIndexFirstCost = 2,            // or "Category"
    keecbuiFormatIndexUpgrade = 3,
    keecbuiFormatIndexCostIncrease = 4,
    keecbuiFormatIndexCost = 5,
    keecbuiFormatIndexAmount = 6
};

class EECBUIListBox : public UILBString {
public:
    EECBUIListBox(const UIControlsTable &table, U32 id, std::vector<UWideString> &lines, GEFont *font,
                  const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness, bool isTabable);
    virtual ~EECBUIListBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetTabable() const;
    virtual void AppendStringArray(std::vector<UWideString> &lines);
    virtual void ChangeSelectionIndex(U32 index, bool shouldTrigger, bool shouldScroll);
    virtual void DeleteLine(U32 index);
    virtual void FUN_00665b2f(const UWideString &line);                 // appends it, and its category's if it isn't there
    virtual S32 FUN_006667c8(unsigned short &bonus, U32 &firstCost, U32 &costIncrease);    // the selected line's
    virtual void FUN_0066696d(const std::vector<unsigned short> &bought);       // shows all others
    virtual void FUN_006669f8(const std::vector<unsigned short> &bought);       // shows these
    virtual void FUN_00666288(bool isAvailable);                        // works out the costs anew
    virtual void FUN_00666bb5();                                        // selects the first

protected:
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual void TabbedTo();

public:
    bool FUN_00665a2d(const UWideString &line);                         // appends its category's line
    void FUN_00665c85(const std::vector<unsigned short> &bonuses, bool isAvailable);
    S32 FUN_00665f0a(const GERectangle &rectangle, GEText *text, const UWideString &line);      // draws a category's
    S32 FUN_00665fc7(const GERectangle &rectangle, GEText *text, const UWideString &line);      // draws a bonus's
    bool FUN_00666309(U32 index, UWideString &category);
    static bool FUN_00666353(const UWideString &line, UWideString &category);
    static bool FUN_00666366(const UWideString &line, U32 &costIncrease);
    static bool FUN_00666379(const UWideString &line, UWideString &name);
    S32 FUN_0066638c(unsigned short bonus, U32 &index);                 // a bonus's line
    bool FUN_0066640d(unsigned short bonus, UWideString &line, bool isAvailable, S32 number);
    bool FUN_00666631(const UWideString &category, U32 *index);         // whether a category has a line
    bool FUN_00666708(U32 index, UWideString *line);                    // whether it is a bonus's
    static bool FUN_00666761(const UWideString &line);                  // the same
    static bool FUN_00666798(const UWideString &line, U32 &firstCost);
    bool FUN_00666850(U32 index, UWideString &line);
    static bool GetToken(const UWideString &line, U32 index, UWideString &token);       // the original's name
    static bool FUN_006668ee(const UWideString &line, U32 index, U32 &value);
    static bool FUN_00666949(const UWideString &line, unsigned short &bonus);
    bool FUN_00666a3d(const UWideString &category);                     // deletes a category's line
    bool FUN_00666ad8(const UWideString &line);                         // the same, if there's no bonus of this one's left
    void FUN_00666bc1();                                                // sorts it, if it's to be

    static UWideString DAT_00943418;            // between the parts
    static UWideString DAT_00943400;            // the third of a category's line

    // these are our names
    void SetCategoryColor(const GEColor &color) { mCategoryColor = color; }
    void SetCanSelect(bool canSelect) { mCanSelect = canSelect; }
    void SetShowsCosts(bool showsCosts) { mShowsCosts = showsCosts; }
    void SetIsSorted(bool isSorted) { mIsSorted = isSorted; }

    // the fields' names are ours
    GEColor mCategoryColor;                     // 13c
    GEColor mCopiedCategoryColor;               // 148
    bool mCanSelect;                            // 154
    bool mCopiedShowsCosts;                     // 155
    bool mShowsCosts;                           // 156
    bool mIsSorted;                             // 157
    bool mIsTabable;                            // 158
};

ASSERT_SIZE(EECBUIListBox, 0x15c);

#endif
