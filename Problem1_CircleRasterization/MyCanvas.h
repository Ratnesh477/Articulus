#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "GridModel.h"
#include "CircleRasterizer.h"

//! MyCanvas implements Problem 1 (Circle Rasterization): the user drags
//! out a circle with the mouse, and the canvas highlights the 20x20 grid
//! points that best represent its circumference, along with the original,
//! inner and outer circles.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    //! Builds the grid the first time display() runs (canvas size is not
    //! known until the GLUT window actually exists).
    void ensureGridBuilt();
    //! Clears any in-progress or finalized circle and grid highlighting,
    //! ready for a new drag to begin.
    void resetCircleState();
    //! Runs CircleRasterizer against the current finalized circle and
    //! stores/highlights the result.
    void rasterizeCurrentCircle();

    GridModel _grid;
    bool _gridBuilt;

    bool _dragging;
    bool _hasCircle;
    float _centerX;
    float _centerY;
    float _radius;

    CircleRasterizer::Result _lastResult;
};

#endif // MyCanvas_h
