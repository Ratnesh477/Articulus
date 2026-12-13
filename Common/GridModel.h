#ifndef GridModel_h
#define GridModel_h

#include <vector>
#include "CoordinateMapper.h"

//! A single node of the 20x20 reference grid shared by both problems.
//! Row/column are the logical grid position; x/y are the corresponding
//! pixel position on the canvas (origin top-left, Y growing downward,
//! matching the Canvas coordinate convention).
struct GridPoint
{
    int row;
    int col;
    float x;
    float y;
    bool selected;
};

//! GridModel owns the 20x20 (400 point) reference grid used by both
//! Problem 1 (circle rasterization) and Problem 2 (best-fit circle).
//! It is responsible only for storing the grid points and their
//! selection state; it knows nothing about rendering or OpenGL.
class GridModel
{
public:
    static const int kGridRows = 20;
    static const int kGridCols = 20;
    static const int kGridPointCount = kGridRows * kGridCols;

    GridModel();

    //! (Re)builds the grid's pixel positions to fit the given canvas size,
    //! keeping the grid centered with a margin. Selection state is reset.
    void build(float canvasWidth, float canvasHeight);

    //! Read-only access to all grid points.
    const std::vector<GridPoint>& points() const { return _points; }

    //! Number of grid points (always kGridPointCount once built).
    int size() const { return static_cast<int>(_points.size()); }

    //! Access a single point by its flat index (row * kGridCols + col).
    const GridPoint& point(int index) const { return _points[index]; }

    //! Set the selection state of a single point.
    void setSelected(int index, bool selected);

    //! Toggle the selection state of a single point.
    void toggleSelected(int index);

    //! Clear the selection state of every point (does not move them).
    void clearSelection();

    //! Indices of every currently selected point.
    std::vector<int> selectedIndices() const;

    //! Pixel spacing between adjacent grid points (horizontal, vertical).
    float horizontalSpacing() const { return _mapper.horizontalSpacing(); }
    float verticalSpacing() const { return _mapper.verticalSpacing(); }

    //! The coordinate mapper used to place this grid, exposed so callers
    //! (e.g. Problem 1's rasterizer) can convert pixel <-> logical space
    //! using the same mapping the grid itself was built with.
    const CoordinateMapper& mapper() const { return _mapper; }

private:
    std::vector<GridPoint> _points;
    CoordinateMapper _mapper;
};

#endif // GridModel_h
