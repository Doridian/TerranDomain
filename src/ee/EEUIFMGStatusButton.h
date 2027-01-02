// EEUIFMGStatusButton: a button of the panel for the selected units: an order, or something to build or
// research, with how many of it wait (from RTTI). "User Interface Thread\EEUIFMGStatusButton.cpp".
#ifndef EE_EEUIFMGSTATUSBUTTON_H
#define EE_EEUIFMGSTATUSBUTTON_H

#include "../common/StaticAssert.h"
#include "../lle/UIButton.h"
#include "../lle/UWideString.h"

class EEButtonObject;
class EETechTreeNode;
class GEBitmap;
class GEText;
class UIControlsTable;
class UIManager;

// The orders, by their numbers in dbbuttons (our names, after the table's)
enum {
    kOrderBuild = 0,                // shows what can be built
    kOrderBack = 1,                 // and goes back
    kOrderUnload = 2,
    kOrderStop = 3,
    kOrderTimedRally = 5,
    kOrderAttackGround = 6,
    kOrderRallyPoint = 7,
    kOrderFighterRally = 9,
    kOrderBomberRally = 10,
    kOrderAtomicRally = 12,
    kOrderTimedRally13 = 13,
    kOrderTimedFighterRally = 14,
    kOrderTimedBomberRally = 15,
    kOrderPatrol = 18,
    kOrderReplantFarms = 19,
    kOrderConvert = 20,
    kOrderClearAirport = 22,
    kOrderExplore = 23,
    kOrderGarrison = 24,
    kOrderLock = 25,
    kOrderUnlock = 26,
    kOrderRepairMechs = 27,
    kOrderSelfDestruct = 28,
    kOrderBehavior = 29,            // opens the row of behaviours
    kOrderFormation = 30,           // and that of formations
    kOrderDisband = 31,
    kOrderHeal = 34,
    kOrderAssimilate = 35,
#ifdef PORT                         // The Art of Conquest's
    kOrderParatroopersRally = 38,
    kOrderFanaticism = 40,
    kOrderHurryOn = 41,             // Just In Time Manufacturing: what shows is how it is
    kOrderHurryOff = 42,
#endif
    kNumOrders = 50
};

#ifdef PORT
// The market's: buys food, wood, stone or iron, then sells them
const U32 kOrderTrades = 1500;
const U32 kTradeCount = 8;
#endif

class EEUIFMGStatusButton : public UIButton {
public:
    EEUIFMGStatusButton(UIManager *manager, const GERectangle &rectangle, const UIControlsTable &data);
    virtual ~EEUIFMGStatusButton();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetHelpString(UWideString &text) const;
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

protected:
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo();
    virtual void TabbedFrom();
    virtual void ButtonUp();

public:
    void FUN_0065787c();                        // lets go of its picture
    void FUN_00658032();                        // its hot key goes down
    void FUN_0065803a();                        // and up
    void FUN_00658176();                        // gives the order
    void FUN_00658587(U32 order);               // it's for an order now
    void FUN_006585bf(S32 technology, U32 unitClass, U32 unitID);    // or for a technology, of the unit

#ifdef PORT
    bool CanBeOrdered() const;                  // now, by those selected
    bool GiveConquestOrder();                   // false if it isn't one of The Art of Conquest's
#endif

    void AddCount(U32 count) { mCount += count; }           // our names, from here
    void ClearCount() { mCount = 0; }
    bool GetIsOrder() const { return mIsOrder; }
    S32 GetTechnology() const { return mTechnology; }

    UWideString mUnknown104;                    // 104
    U32 mWhenSaid;                              // 118 when it was last said what is missing (these: our names)
    EEButtonObject *mButton;                    // 11c its picture, or NULL
    GEBitmap *mDither;                          // 120 over what can't be had
    GEBitmap *mPicture;                         // 124
    GEText *mBuildQueue;                        // 128 the original's name, from an assertion: how many wait
    S32 mTechnology;                            // 12c
    U32 mUnitClass;                             // 130
    float mUnknown134;                          // 134 40
    float mUnknown138;                          // 138 40
    U32 mUnitID;                                // 13c
    U32 mCount;                                 // 140 how many wait
    U32 mOrder;                                 // 144
    bool mIsOrder;                              // 148 not a technology
    bool mShowsCount;                           // 149
    bool mCanBeHad;                             // 14a
    bool mHasPicture;                           // 14b
};

ASSERT_SIZE(EEUIFMGStatusButton, 0x14c);

#endif
