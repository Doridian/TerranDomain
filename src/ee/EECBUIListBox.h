// EECBUIListBox: the lists of the civilization builder, whose lines have titles between them that can't be selected
// (from RTTI). It isn't decompiled yet: this is only what the form of the predefined civilizations needs of it.
#ifndef EE_EECBUILISTBOX_H
#define EE_EECBUILISTBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UILBString.h"

class EECBUIListBox : public UILBString {
public:
    EECBUIListBox(const UIControlsTable &table, U32 id, std::vector<UWideString> &lines, GEFont *font,
                  const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness, bool unknown158);
    virtual ~EECBUIListBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetTabable() const;

protected:
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual void TabbedTo();

public:
    virtual void AppendStringArray(std::vector<UWideString> &lines);
    virtual void ChangeSelectionIndex(U32 index, bool shouldTrigger, bool shouldScroll);
    virtual void DeleteLine(U32 index);
    virtual void FUN_00665b2f(const UWideString &line);     // adds a line, and its title before it
    virtual void FUN_006667c8();                            // (its arguments aren't known)
    virtual void FUN_0066696d();                            // the same
    virtual void FUN_006669f8(const std::vector<unsigned short> &upgrades);     // lists these
    virtual void FUN_00666288();                            // the same
    virtual void FUN_00666bb5();                            // selects none

    // these are our names
    void SetColor(const GEColor &color) { mColor = color; }
    void SetUnknown154(bool unknown154) { mUnknown154 = unknown154; }
    void SetUnknown156(bool unknown156) { mUnknown156 = unknown156; }
    void SetUnknown157(bool unknown157) { mUnknown157 = unknown157; }

    GEColor mColor;                             // 13c
    GEColor mUnknown148;                        // 148
    bool mUnknown154;                           // 154 lines can be selected
    bool mUnknown155;                           // 155
    bool mUnknown156;                           // 156
    bool mUnknown157;                           // 157
    bool mUnknown158;                           // 158
};

ASSERT_SIZE(EECBUIListBox, 0x15c);

extern UWideString DAT_00943418;                // what is between the parts of a line

#endif
