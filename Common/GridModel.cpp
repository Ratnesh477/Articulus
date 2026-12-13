#include "GridModel.h"

GridModel::GridModel()
{
}

void GridModel::build(float canvasWidth, float canvasHeight)
{
    // Keep the grid centered inside the canvas with a margin on every side
    // so points never sit flush against the window border. The actual
    // margin/spacing math lives in CoordinateMapper so both this class and
    // any caller that needs pixel<->logical conversions share one source
    // of truth for the grid's geometry.
    _mapper.configure(canvasWidth, canvasHeight, kGridRows, kGridCols);

    _points.clear();
    _points.reserve(kGridPointCount);

    for (int row = 0; row < kGridRows; ++row) {
        for (int col = 0; col < kGridCols; ++col) {
            GridPoint p;
            p.row = row;
            p.col = col;
            p.x = _mapper.pixelX(col);
            p.y = _mapper.pixelY(row);
            p.selected = false;
            _points.push_back(p);
        }
    }
}

void GridModel::setSelected(int index, bool selected)
{
    if (index >= 0 && index < static_cast<int>(_points.size())) {
        _points[index].selected = selected;
    }
}

void GridModel::toggleSelected(int index)
{
    if (index >= 0 && index < static_cast<int>(_points.size())) {
        _points[index].selected = !_points[index].selected;
    }
}

void GridModel::clearSelection()
{
    for (auto& p : _points) {
        p.selected = false;
    }
}

std::vector<int> GridModel::selectedIndices() const
{
    std::vector<int> result;
    for (int i = 0; i < static_cast<int>(_points.size()); ++i) {
        if (_points[i].selected) {
            result.push_back(i);
        }
    }
    return result;
}
