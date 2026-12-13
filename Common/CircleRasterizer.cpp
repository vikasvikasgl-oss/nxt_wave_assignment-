#include "CircleRasterizer.h"
#include "Config.h"
#include <algorithm>
#include <cmath>

namespace
{
    //! Convert a vertical y-interval [yLo, yHi] into clipped grid row indices [outStart, outEnd].
    void rowRangeForInterval(double yLo, double yHi, int& outStart, int& outEnd)
    {
        const int rawStart = static_cast<int>(std::ceil(yLo - ArticulusConfig::CELL_HALF_EXTENT));
        const int rawEnd = static_cast<int>(std::floor(yHi + ArticulusConfig::CELL_HALF_EXTENT));
        outStart = (std::max)(0, rawStart);
        outEnd = (std::min)(ArticulusConfig::GRID_MAX_INDEX, rawEnd);
    }
}

// Column-sweep circle rasterization algorithm:
//   Idea: Each grid point (i, j) owns the closed cell [i - 0.5, i + 0.5] x [j - 0.5, j + 0.5].
//   For each column i in [0, 19]:
//     1. Clip the column strip [i - 0.5, i + 0.5] against the circle's horizontal extent [cx - R, cx + R].
//        Let [lo, hi] be the clipped interval; skip column i if lo > hi.
//     2. Compute minimum and maximum horizontal offsets from cx on [lo, hi]:
//          m = 0 if cx in [lo, hi], else min(|lo - cx|, |hi - cx|)
//          M = max(|lo - cx|, |hi - cx|)
//     3. By continuity of y(x) = cy +/- sqrt(R^2 - (x - cx)^2) on [lo, hi], the upper and lower
//        circle arcs sweep exact vertical intervals:
//          hmax = sqrt(max(R^2 - m^2, 0))
//          hmin = sqrt(max(R^2 - M^2, 0))
//          Upper arc: [cy - hmax, cy - hmin]
//          Lower arc: [cy + hmin, cy + hmax]
//     4. A row cell [j - 0.5, j + 0.5] intersects [yLo, yHi] iff j in [ceil(yLo - 0.5), floor(yHi + 0.5)].
//        Clamp lowerStart past upperEnd when the two arcs meet (hmin == 0) so no point is duplicated.
//   Complexity: O(N + k) time where N = 20 is the grid dimension and k is the number of highlighted points.

std::vector<GridPoint> CircleRasterizer::rasterize(double cx, double cy, double radius)
{
    std::vector<GridPoint> points;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(radius) || radius <= 0.0) {
        return points;
    }

    const double radiusSq = radius * radius;
    const double half = ArticulusConfig::CELL_HALF_EXTENT;

    for (int col = 0; col < ArticulusConfig::GRID_SIZE; ++col) {
        const double colCenter = static_cast<double>(col);
        const double lo = (std::max)(colCenter - half, cx - radius);
        const double hi = (std::min)(colCenter + half, cx + radius);
        if (lo > hi) {
            continue;
        }

        const double m = (cx >= lo && cx <= hi)
            ? 0.0
            : (std::min)(std::fabs(lo - cx), std::fabs(hi - cx));
        const double M = (std::max)(std::fabs(lo - cx), std::fabs(hi - cx));

        const double hMax = std::sqrt((std::max)(radiusSq - m * m, 0.0));
        const double hMin = std::sqrt((std::max)(radiusSq - M * M, 0.0));

        int upperStart = 0;
        int upperEnd = -1;
        rowRangeForInterval(cy - hMax, cy - hMin, upperStart, upperEnd);
        for (int row = upperStart; row <= upperEnd; ++row) {
            points.push_back(GridPoint(col, row));
        }

        int lowerStart = 0;
        int lowerEnd = -1;
        rowRangeForInterval(cy + hMin, cy + hMax, lowerStart, lowerEnd);
        if (upperStart <= upperEnd && lowerStart <= upperEnd) {
            lowerStart = upperEnd + 1;
        }
        for (int row = lowerStart; row <= lowerEnd; ++row) {
            points.push_back(GridPoint(col, row));
        }
    }

    return points;
}

// Brute-force oracle:
//   For every cell (i, j), let d_min be the Euclidean distance from (cx, cy) to the nearest point
//   in the closed square [i - 0.5, i + 0.5] x [j - 0.5, j + 0.5], and d_max be the distance to its
//   farthest corner. By connectedness of the square, the circle of radius R intersects the closed cell
//   if and only if d_min^2 <= R^2 <= d_max^2.
//   Complexity: O(N^2) = 400 cell evaluations.

std::vector<GridPoint> CircleRasterizer::rasterizeBruteForce(double cx, double cy, double radius)
{
    std::vector<GridPoint> points;
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(radius) || radius <= 0.0) {
        return points;
    }

    const double radiusSq = radius * radius;
    const double half = ArticulusConfig::CELL_HALF_EXTENT;

    for (int col = 0; col < ArticulusConfig::GRID_SIZE; ++col) {
        const double cxCell = static_cast<double>(col);
        const double minX = cxCell - half;
        const double maxX = cxCell + half;
        const double nearX = (std::min)((std::max)(cx, minX), maxX);
        const double farX = (cx < cxCell) ? maxX : minX;
        const double dxNear = nearX - cx;
        const double dxFar = farX - cx;

        for (int row = 0; row < ArticulusConfig::GRID_SIZE; ++row) {
            const double cyCell = static_cast<double>(row);
            const double minY = cyCell - half;
            const double maxY = cyCell + half;
            const double nearY = (std::min)((std::max)(cy, minY), maxY);
            const double farY = (cy < cyCell) ? maxY : minY;
            const double dyNear = nearY - cy;
            const double dyFar = farY - cy;

            const double dMinSq = dxNear * dxNear + dyNear * dyNear;
            const double dMaxSq = dxFar * dxFar + dyFar * dyFar;
            if (dMinSq <= radiusSq && radiusSq <= dMaxSq) {
                points.push_back(GridPoint(col, row));
            }
        }
    }

    return points;
}
