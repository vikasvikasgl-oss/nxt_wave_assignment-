#include "GridModel.h"

GridModel::GridModel()
{
    clear();
}

void GridModel::clear()
{
    for (int r = 0; r < ArticulusConfig::GRID_SIZE; ++r) {
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            _selected[r][c] = false;
        }
    }
}

bool GridModel::isValidIndex(int col, int row)
{
    return col >= 0 && col < ArticulusConfig::GRID_SIZE &&
           row >= 0 && row < ArticulusConfig::GRID_SIZE;
}

bool GridModel::isSelected(int col, int row) const
{
    if (!isValidIndex(col, row)) {
        return false;
    }
    return _selected[row][col];
}

void GridModel::setSelected(int col, int row, bool selected)
{
    if (!isValidIndex(col, row)) {
        return;
    }
    _selected[row][col] = selected;
}

bool GridModel::toggle(int col, int row)
{
    if (!isValidIndex(col, row)) {
        return false;
    }
    _selected[row][col] = !_selected[row][col];
    return _selected[row][col];
}

void GridModel::setSelectedPoints(const std::vector<GridPoint>& points)
{
    clear();
    for (std::size_t i = 0; i < points.size(); ++i) {
        setSelected(points[i].col, points[i].row, true);
    }
}

std::vector<GridPoint> GridModel::selectedGridPoints() const
{
    std::vector<GridPoint> result;
    for (int r = 0; r < ArticulusConfig::GRID_SIZE; ++r) {
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            if (_selected[r][c]) {
                result.push_back(GridPoint(c, r));
            }
        }
    }
    return result;
}

std::vector<Point2D> GridModel::selectedPoints() const
{
    std::vector<Point2D> result;
    for (int r = 0; r < ArticulusConfig::GRID_SIZE; ++r) {
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            if (_selected[r][c]) {
                result.push_back(Point2D(static_cast<double>(c), static_cast<double>(r)));
            }
        }
    }
    return result;
}

int GridModel::selectedCount() const
{
    int count = 0;
    for (int r = 0; r < ArticulusConfig::GRID_SIZE; ++r) {
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            if (_selected[r][c]) {
                ++count;
            }
        }
    }
    return count;
}
