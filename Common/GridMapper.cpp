#include "GridMapper.h"
#include "Config.h"
#include <algorithm>
#include <cmath>

// Coordinate mapping algorithm:
//   Let W = width, H = height, N = 20 (indices 0..19, spanning 19 intervals).
//   Isotropic grid spacing:
//     s = min(W, H) / 21
//   which reserves at least 1s margin on the narrower axis (and centers on the wider axis):
//     ox = (W - 19 * s) / 2
//     oy = (H - 19 * s) / 2
//   Forward map:  px = ox + gx * s,   py = oy + gy * s
//   Inverse map:  gx = (px - ox) / s, gy = (py - oy) / s
//   Nearest-point pick: round (gx, gy) to integer (col, row) in O(1), reject outside [0, 19],
//   and accept only when Euclidean pixel distance to (col, row) <= 0.5 * s.
//   Complexity: O(1) for all operations.

GridMapper::GridMapper(int width, int height)
    : _width(static_cast<int>(ArticulusConfig::INITIAL_WINDOW_WIDTH))
    , _height(static_cast<int>(ArticulusConfig::INITIAL_WINDOW_HEIGHT))
    , _spacing(1.0)
    , _originX(0.0)
    , _originY(0.0)
{
    resize(_width, _height);
    resize(width, height);
}

void GridMapper::resize(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    _width = width;
    _height = height;
    const double minDim = static_cast<double>((std::min)(_width, _height));
    _spacing = minDim / ArticulusConfig::GRID_MARGIN_DIVISOR;
    const double span = static_cast<double>(ArticulusConfig::GRID_MAX_INDEX) * _spacing;
    _originX = (static_cast<double>(_width) - span) * 0.5;
    _originY = (static_cast<double>(_height) - span) * 0.5;
}

Point2D GridMapper::gridToCanvas(double gx, double gy) const
{
    return Point2D(_originX + gx * _spacing, _originY + gy * _spacing);
}

Point2D GridMapper::canvasToGrid(double px, double py) const
{
    return Point2D((px - _originX) / _spacing, (py - _originY) / _spacing);
}

double GridMapper::gridToCanvasLength(double gridLength) const
{
    return gridLength * _spacing;
}

double GridMapper::canvasToGridLength(double canvasLength) const
{
    return canvasLength / _spacing;
}

bool GridMapper::pickGridPoint(double px, double py, int& outCol, int& outRow) const
{
    const Point2D gp = canvasToGrid(px, py);
    const int col = static_cast<int>(std::floor(gp.x + 0.5));
    const int row = static_cast<int>(std::floor(gp.y + 0.5));

    if (col < 0 || col >= ArticulusConfig::GRID_SIZE ||
        row < 0 || row >= ArticulusConfig::GRID_SIZE) {
        return false;
    }

    const Point2D centerPx = gridToCanvas(static_cast<double>(col), static_cast<double>(row));
    const double dx = px - centerPx.x;
    const double dy = py - centerPx.y;
    const double maxDist = ArticulusConfig::GRID_PICK_RADIUS_FACTOR * _spacing;
    if ((dx * dx + dy * dy) > (maxDist * maxDist)) {
        return false;
    }

    outCol = col;
    outRow = row;
    return true;
}

double GridMapper::spacing() const
{
    return _spacing;
}

double GridMapper::originX() const
{
    return _originX;
}

double GridMapper::originY() const
{
    return _originY;
}

int GridMapper::width() const
{
    return _width;
}

int GridMapper::height() const
{
    return _height;
}
