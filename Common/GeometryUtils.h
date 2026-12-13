#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <vector>
#include "GridModel.h"

//! Small, free-standing geometric helpers shared by Problem 1 and
//! Problem 2. Kept separate from GridModel/CircleRasterizer/CircleFitter
//! so the same distance/nearest-point math is written and tested once.
namespace GeometryUtils
{
    //! Euclidean distance between two pixel positions.
    float distance(float x1, float y1, float x2, float y2);

    //! Index of the grid point nearest to (pixelX, pixelY), or -1 if
    //! every point is farther away than maxPickDistance. maxPickDistance
    //! should normally be a fraction of the grid spacing so a click far
    //! from any point does not select something arbitrary (see Problem 2,
    //! step 2: "Clicks far away from grid points should not select an
    //! arbitrary point.").
    int findNearestPoint(const std::vector<GridPoint>& points,
                          float pixelX, float pixelY,
                          float maxPickDistance);

    //! True if three points are (numerically) collinear, i.e. the
    //! triangle they form has ~zero area. Used to reject degenerate
    //! circle/ellipse fits.
    bool areCollinear(float x1, float y1,
                       float x2, float y2,
                       float x3, float y3,
                       float epsilon);
}

#endif // GeometryUtils_h
