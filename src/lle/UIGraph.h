// UIGraph: a UGraph with its title, the names of its axes and a grid with their values; what's drawn into it
// is for a derived class (lle's exports).
#ifndef LLE_UIGRAPH_H
#define LLE_UIGRAPH_H

#include "ErrorSystem.h"
#include "GEText.h"
#include "TMTimer.h"
#include "UGraph.h"
#include "UIControl.h"

class LLE_API UIGraph : public UIControl {
public:
    UIGraph(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness);
    virtual ~UIGraph();

    virtual S32 CopyData();                     // and the layout; needs a font
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual S32 MouseLButtonDown() { return keseOK; }
    virtual S32 MouseLButtonUp() { return keseOK; }
    virtual S32 MouseMove(const GE2DPoint &) { return keseOK; }
    virtual S32 MouseRButtonDown() { return keseOK; }
    virtual S32 MouseRButtonUp() { return keseOK; }
    virtual void TabbedTo();
    virtual void TabbedFrom();
    virtual S32 UpdateKeyboard() { return keseOK; }

    virtual S32 DrawXAxisText();
    virtual S32 DrawYAxisText();
    virtual S32 DrawGridText();
    virtual S32 DrawTitleText();
    virtual const UGraph &GetGraph() const { return mGraph; }
    virtual void FormatXValues(float value, UWideString &text) = 0;
    virtual void FormatYValues(float value, UWideString &text) = 0;
    virtual void SetFont(GEFont *font);
    virtual void SetGraph(const UGraph &graph) { mGraph = graph; }
    virtual S32 UpdateMouse(const GE2DPoint &) { return keseOK; }
    virtual void ZoomIn(const GE2DPoint &location);     // which nothing uses yet
    virtual void ZoomOut();

    const GERectangle &GetGraphRectangle() { return mGraphRectangle; }
    float GetLineOpacity() { return mLineOpacity; }
    const GE2DPoint &GetZoomLocation() { return mZoomLocation; }
    void SetDrawGrid(bool drawsGrid) { mDrawsGrid = drawsGrid; }
    void SetFontColor(const GEColor &color);            // the grid's lines, too
    void SetLabelGraph(bool labels) { mLabelsGraph = labels; }
    void SetLabelGrid(bool labels) { mLabelsGrid = labels; }
    void SetLabelXAxis(bool labels) { mLabelsXAxis = labels; }
    void SetLabelYAxis(bool labels) { mLabelsYAxis = labels; }
    void SetLineOpacity(float opacity) { mLineOpacity = opacity; }
    void SetNumberOfGridDivisionsX(U32 count) { mGridDivisionsX = count; }
    void SetNumberOfGridDivisionsY(U32 count) { mGridDivisionsY = count; }
    void SetZoomIncrement(float increment) { mZoomIncrement = increment; }
    void SetZoomScale(float scale) { mZoomScale = scale; }

protected:
    // the fields' names are ours; those of the functions above are the original's
    TMPoll mTimer;                              // a0 of 2 s, nothing starts it
    UGraph mGraph;                              // c0
    UGraph mCopiedGraph;                        // 11c
    GEText *mTitleText;                         // 178 these are 0 without a font
    GEText *mCopiedTitleText;
    GEText *mXAxisText;                         // 180
    GEText *mCopiedXAxisText;
    GEText *mYAxisText;                         // 188
    GEText *mCopiedYAxisText;
    GEText *mGridText;                          // 190
    float mZoomScale;                           // 194 from 1 to 4
    float mCopiedZoomScale;
    U32 mGridDivisionsX;                        // 19c
    U32 mGridDivisionsY;
    S32 mShownMinX;                             // 1a4 what of the graph is shown
    S32 mShownMaxX;
    S32 mShownMinY;
    S32 mShownMaxY;
    GE2DPoint mZoomLocation;                    // 1b4
    GEColor mGridColor;                         // 1bc
    GERectangle mGraphRectangle;                // 1c8 what the texts leave
    GERectangle mCopiedGraphRectangle;          // 1d8
    GERectangle mTitleRectangle;                // 1e8
    GERectangle mXAxisRectangle;                // 1f8
    GERectangle mYAxisRectangle;                // 208
    float mLineOpacity;                         // 218
    float mCopiedLineOpacity;
    float mZoomIncrement;                       // 220
    bool mDrawsGrid;                            // 224
    bool mCopiedDrawsGrid;
    bool mLabelsGrid;                           // 226
    bool mCopiedLabelsGrid;
    bool mLabelsXAxis;                          // 228
    bool mCopiedLabelsXAxis;
    bool mLabelsYAxis;                          // 22a
    bool mCopiedLabelsYAxis;
    bool mLabelsGraph;                          // 22c
    bool mCopiedLabelsGraph;
};

ASSERT_SIZE(UIGraph, 0x230);

#endif
