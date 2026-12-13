#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <vector>
#include "GridModel.h"

//! CircleRasterizer implements Problem 1's core algorithm: given a
//! user-drawn circle (exact pixel center + radius, never snapped to the
//! grid) and the 20x20 reference grid, it decides which grid points best
//! represent that circle's circumference, and derives the inner/outer
//! circle radii from the chosen points.
//!
//! Selection strategy (documented here because the assignment does not
//! prescribe one): the circle's circumference is divided into angular
//! sectors around its center. For each sector, the grid point whose
//! distance to the center is closest to the ideal radius (i.e. minimal
//! e = |d - r|) is chosen as that sector's representative, provided it is
//! within a sane tolerance of the circle. Sweeping by angle rather than
//! simply thresholding e against every point avoids both pathological
//! over-selection (picking every point "close enough") and gaps around
//! the circumference, since every angular slice gets at most one, best,
//! candidate.
class CircleRasterizer
{
public:
    struct Result
    {
        std::vector<int> selectedIndices;  // indices into GridModel::points()
        float innerRadius = 0.0f;
        float outerRadius = 0.0f;
        bool hasSelection = false;
    };

    //! Rasterizes the circle (centerX, centerY, radius) against grid.
    //! Returns an empty, hasSelection=false result for a non-positive
    //! radius or when no grid point lies near enough to the circle.
    static Result rasterize(const GridModel& grid, float centerX, float centerY, float radius);

private:
    //! Number of angular sectors to sweep, scaled so that sectors are
    //! roughly one grid-spacing apart along the circumference; clamped
    //! to a sane range for very small/large circles.
    static int sectorCountFor(const GridModel& grid, float radius);
};

#endif // CircleRasterizer_h
