#include "MyCanvas.h"
#include <iostream>
#include <cmath>

namespace
{
    // How many colors we need: gray (unselected), blue (selected).
    const GLubyte kGray[3] = { 160, 160, 160 };
    const GLubyte kBlue[3] = { 0, 80, 220 };
    const GLubyte kRed[3] = { 200, 0, 0 };

    const GLfloat kThickLineWidth = 3.0f;
    const GLfloat kThinLineWidth = 1.2f;
}

MyCanvas::MyCanvas()
: _gridBuilt(false)
, _dragging(false)
, _hasCircle(false)
, _centerX(0.0f)
, _centerY(0.0f)
, _radius(0.0f)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::ensureGridBuilt()
{
    if (!_gridBuilt) {
        _grid.build(static_cast<float>(_width), static_cast<float>(_height));
        _gridBuilt = true;
    }
}

void MyCanvas::resetCircleState()
{
    _grid.clearSelection();
    _dragging = false;
    _hasCircle = false;
    _radius = 0.0f;
    _lastResult = CircleRasterizer::Result();
}

void MyCanvas::rasterizeCurrentCircle()
{
    _grid.clearSelection();
    _lastResult = CircleRasterizer::rasterize(_grid, _centerX, _centerY, _radius);
    if (_lastResult.hasSelection) {
        for (int idx : _lastResult.selectedIndices) {
            _grid.setSelected(idx, true);
        }
    }
}

void MyCanvas::display()
{
    ensureGridBuilt();

    clear();

    // Step 4: always draw the base grid first (gray, or blue if selected).
    for (const GridPoint& p : _grid.points()) {
        if (p.selected) {
            drawPoint(static_cast<GLint>(p.x), static_cast<GLint>(p.y), kBlue[0], kBlue[1], kBlue[2]);
        } else {
            drawPoint(static_cast<GLint>(p.x), static_cast<GLint>(p.y), kGray[0], kGray[1], kGray[2]);
        }
    }

    if (_dragging && _radius > 0.0f) {
        // Live preview while dragging: thick blue, same styling the
        // finalized "original circle" will use.
        drawCircle(static_cast<GLint>(_centerX), static_cast<GLint>(_centerY),
                   static_cast<GLuint>(_radius), kBlue[0], kBlue[1], kBlue[2], kThickLineWidth);
    } else if (_hasCircle && _radius > 0.0f) {
        // Finalized circle: thick blue original, thin red inner/outer.
        drawCircle(static_cast<GLint>(_centerX), static_cast<GLint>(_centerY),
                   static_cast<GLuint>(_radius), kBlue[0], kBlue[1], kBlue[2], kThickLineWidth);
        if (_lastResult.hasSelection) {
            drawCircle(static_cast<GLint>(_centerX), static_cast<GLint>(_centerY),
                       static_cast<GLuint>(_lastResult.innerRadius), kRed[0], kRed[1], kRed[2], kThinLineWidth);
            drawCircle(static_cast<GLint>(_centerX), static_cast<GLint>(_centerY),
                       static_cast<GLuint>(_lastResult.outerRadius), kRed[0], kRed[1], kRed[2], kThinLineWidth);
        }
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    ensureGridBuilt();

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            // Step 1: start a brand new circle. Reset any previous result
            // and store the exact mouse-down position as the center --
            // never snapped to the nearest grid point.
            resetCircleState();
            _centerX = static_cast<float>(x);
            _centerY = static_cast<float>(y);
            _dragging = true;
        } else if (state == GLUT_UP) {
            // Step 3: finalize the circle and rasterize it.
            if (_dragging) {
                _dragging = false;
                if (_radius > 0.0f) {
                    _hasCircle = true;
                    rasterizeCurrentCircle();
                } else {
                    // Zero-radius case: nothing to rasterize, handled
                    // safely rather than drawing/crashing on a degenerate
                    // circle.
                    _hasCircle = false;
                }
            }
        }
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    // Step 2: while the left button is held, continuously update the
    // radius from the Euclidean distance between the current mouse
    // position and the stored center.
    if (_dragging) {
        const float dx = static_cast<float>(x) - _centerX;
        const float dy = static_cast<float>(y) - _centerY;
        _radius = std::sqrt(dx * dx + dy * dy);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
    refresh();
}
