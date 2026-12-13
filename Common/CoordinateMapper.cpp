#include "CoordinateMapper.h"

namespace
{
    const float kMarginFraction = 0.10f;
}

CoordinateMapper::CoordinateMapper()
: _marginX(0.0f)
, _marginY(0.0f)
, _spacingX(0.0f)
, _spacingY(0.0f)
{
}

void CoordinateMapper::configure(float canvasWidth, float canvasHeight, int gridRows, int gridCols)
{
    _marginX = canvasWidth * kMarginFraction;
    _marginY = canvasHeight * kMarginFraction;
    const float usableWidth = canvasWidth - 2.0f * _marginX;
    const float usableHeight = canvasHeight - 2.0f * _marginY;
    _spacingX = usableWidth / static_cast<float>(gridCols - 1);
    _spacingY = usableHeight / static_cast<float>(gridRows - 1);
}

float CoordinateMapper::pixelX(int col) const
{
    return _marginX + static_cast<float>(col) * _spacingX;
}

float CoordinateMapper::pixelY(int row) const
{
    return _marginY + static_cast<float>(row) * _spacingY;
}

float CoordinateMapper::logicalCol(float pixelX) const
{
    return (pixelX - _marginX) / _spacingX;
}

float CoordinateMapper::logicalRow(float pixelY) const
{
    return (pixelY - _marginY) / _spacingY;
}
