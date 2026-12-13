#include "MyCanvas.h"
#include "GeometryUtils.h"
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

namespace
{
    const GLubyte kGray[3] = { 160, 160, 160 };
    const GLubyte kBlue[3] = { 0, 80, 220 };
    const GLubyte kRed[3] = { 200, 0, 0 };
    const GLfloat kFitLineWidth = 2.2f;
    const int kEllipseSegments = 72;

    const char* CircleStatusMessage(CircleFitter::Status status)
    {
        switch (status) {
        case CircleFitter::Status::Success:          return "fitted successfully";
        case CircleFitter::Status::NotEnoughPoints:  return "need at least 3 selected points";
        case CircleFitter::Status::DegenerateFit:    return "selected points are collinear/degenerate";
        case CircleFitter::Status::InvalidResult:    return "fit produced an invalid (non-finite) result";
        }
        return "unknown";
    }

    const char* EllipseStatusMessage(EllipseFitter::Status status)
    {
        switch (status) {
        case EllipseFitter::Status::Success:         return "fitted successfully";
        case EllipseFitter::Status::NotEnoughPoints: return "need at least 5 selected points";
        case EllipseFitter::Status::DegenerateFit:   return "selected points are collinear/degenerate";
        case EllipseFitter::Status::NotAnEllipse:    return "fitted conic is not an ellipse for these points";
        case EllipseFitter::Status::InvalidResult:   return "fit produced an invalid (non-finite) result";
        }
        return "unknown";
    }
}

MyCanvas::MyCanvas()
: _gridBuilt(false)
, _hasCircle(false)
, _hasEllipse(false)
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

void MyCanvas::reportStatus(const char* label, bool ok, const char* detail)
{
    std::cout << label << ": " << (ok ? "OK - " : "FAILED - ") << detail << std::endl;
}

void MyCanvas::handlePointClick(int x, int y)
{
    // Step 2: identify the nearest grid point and require the click be
    // within a selection threshold, so a click far from any point does
    // not select an arbitrary one. Half a grid spacing is a reasonable,
    // generous-but-not-sloppy threshold.
    const float threshold = 0.5f * std::min(_grid.horizontalSpacing(), _grid.verticalSpacing());
    const int index = GeometryUtils::findNearestPoint(_grid.points(), static_cast<float>(x), static_cast<float>(y), threshold);
    if (index >= 0) {
        _grid.toggleSelected(index);
    }
}

void MyCanvas::generateBestFitCircle()
{
    const std::vector<int> selected = _grid.selectedIndices();
    std::vector<float> xs, ys;
    xs.reserve(selected.size());
    ys.reserve(selected.size());
    for (int idx : selected) {
        xs.push_back(_grid.point(idx).x);
        ys.push_back(_grid.point(idx).y);
    }

    _circleResult = CircleFitter::fit(xs, ys);
    _hasCircle = _circleResult.ok();
    _hasEllipse = false; // circle and ellipse display are mutually exclusive
    reportStatus("Best-fit circle", _circleResult.ok(), CircleStatusMessage(_circleResult.status));
}

void MyCanvas::generateBestFitEllipse()
{
    const std::vector<int> selected = _grid.selectedIndices();
    std::vector<float> xs, ys;
    xs.reserve(selected.size());
    ys.reserve(selected.size());
    for (int idx : selected) {
        xs.push_back(_grid.point(idx).x);
        ys.push_back(_grid.point(idx).y);
    }

    _ellipseResult = EllipseFitter::fit(xs, ys);
    _hasEllipse = _ellipseResult.ok();
    _hasCircle = false;
    reportStatus("Best-fit ellipse (extra credit)", _ellipseResult.ok(), EllipseStatusMessage(_ellipseResult.status));
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _hasCircle = false;
    _hasEllipse = false;
    _circleResult = CircleFitter::Result();
    _ellipseResult = EllipseFitter::Result();
}

void MyCanvas::display()
{
    ensureGridBuilt();
    clear();

    for (const GridPoint& p : _grid.points()) {
        if (p.selected) {
            drawPoint(static_cast<GLint>(p.x), static_cast<GLint>(p.y), kBlue[0], kBlue[1], kBlue[2]);
        } else {
            drawPoint(static_cast<GLint>(p.x), static_cast<GLint>(p.y), kGray[0], kGray[1], kGray[2]);
        }
    }

    if (_hasCircle && _circleResult.ok()) {
        drawCircle(static_cast<GLint>(_circleResult.centerX), static_cast<GLint>(_circleResult.centerY),
                   static_cast<GLuint>(_circleResult.radius), kRed[0], kRed[1], kRed[2], kFitLineWidth);
    }

    if (_hasEllipse && _ellipseResult.ok()) {
        // No ellipse helper exists on Canvas (only drawCircle), so the
        // rotated ellipse is rasterized here with its own GL_LINE_LOOP,
        // sampling the parametric form and applying the same
        // "pixel space is Y-down, GL space is Y-up" flip that
        // Canvas::drawPoint/drawCircle apply internally.
        glLineWidth(kFitLineWidth);
        glColor3ub(kRed[0], kRed[1], kRed[2]);
        glBegin(GL_LINE_LOOP);
        const float cosT = std::cos(_ellipseResult.rotationRadians);
        const float sinT = std::sin(_ellipseResult.rotationRadians);
        for (int i = 0; i < kEllipseSegments; ++i) {
            const float t = static_cast<float>(i) * 2.0f * 3.14159265358979323846f / static_cast<float>(kEllipseSegments);
            const float localX = _ellipseResult.semiMajor * std::cos(t);
            const float localY = _ellipseResult.semiMinor * std::sin(t);
            const float worldX = _ellipseResult.centerX + localX * cosT - localY * sinT;
            const float worldY = _ellipseResult.centerY + localX * sinT + localY * cosT;
            const float glY = static_cast<float>(_height) - worldY;
            glVertex2f(worldX + 0.5f, glY + 0.5f);
        }
        glEnd();
        glLineWidth(1.3f);
    }

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    ensureGridBuilt();
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        handlePointClick(x, y);
    }
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    ensureGridBuilt();
    switch (key) {
    case 'g':
    case 'G':
        generateBestFitCircle();
        break;
    case 'e':
    case 'E':
        generateBestFitEllipse();
        break;
    case 'c':
    case 'C':
        clearAll();
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
    refresh();
}
