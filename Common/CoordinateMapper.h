#ifndef CoordinateMapper_h
#define CoordinateMapper_h

//! CoordinateMapper converts between the grid's logical (row, column)
//! coordinate space and the canvas's pixel coordinate space.
//!
//! Keeping this conversion in its own class (rather than inline inside
//! GridModel or MyCanvas) matters most for Problem 1: the circle the user
//! drags is defined in exact pixel coordinates (never snapped to the
//! grid), while the 20x20 grid is defined in logical row/column space.
//! Both representations need to coexist and be converted between
//! cleanly, which is exactly what this class is for.
class CoordinateMapper
{
public:
    CoordinateMapper();

    //! Recompute margins/spacing for a canvas of the given pixel size,
    //! keeping a 20x20 grid centered with a margin on every side.
    void configure(float canvasWidth, float canvasHeight, int gridRows, int gridCols);

    //! Pixel X/Y position of a given logical grid (row, col).
    float pixelX(int col) const;
    float pixelY(int row) const;

    //! Horizontal/vertical pixel spacing between adjacent grid points.
    float horizontalSpacing() const { return _spacingX; }
    float verticalSpacing() const { return _spacingY; }

    //! Fractional (non-rounded) logical column/row for a pixel position.
    //! Useful for deciding how close a pixel click is to the grid lines.
    float logicalCol(float pixelX) const;
    float logicalRow(float pixelY) const;

private:
    float _marginX;
    float _marginY;
    float _spacingX;
    float _spacingY;
};

#endif // CoordinateMapper_h
