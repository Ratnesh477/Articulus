#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "GridModel.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"

//! MyCanvas implements Problem 2 (Best-Fit Circle) plus the optional
//! extra-credit Best-Fit Ellipse: the user selects/deselects grid points
//! by clicking them, then presses:
//!   G - generate and display the best-fit circle through the selected
//!       points.
//!   E - generate and display the best-fit ellipse through the selected
//!       points instead (extra credit).
//!   C - clear the grid, the selection, and any fitted circle/ellipse.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void ensureGridBuilt();
    void handlePointClick(int x, int y);
    void generateBestFitCircle();
    void generateBestFitEllipse();
    void clearAll();

    GridModel _grid;
    bool _gridBuilt;

    bool _hasCircle;
    CircleFitter::Result _circleResult;

    bool _hasEllipse;
    EllipseFitter::Result _ellipseResult;

    // Short status message describing the result of the last G/E
    // command (e.g. why a fit failed); printed to the console since the
    // starter framework has no on-canvas text drawing helper.
    void reportStatus(const char* label, bool ok, const char* detail);
};

#endif // MyCanvas_h
