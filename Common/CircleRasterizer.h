#ifndef ARTICULUS_CIRCLE_RASTERIZER_H
#define ARTICULUS_CIRCLE_RASTERIZER_H

#include "GeometryTypes.h"
#include <vector>

//! Rasterizes a continuous circle onto the 20x20 discrete integer grid.
//! Nearest-neighbor rule (closed cell intersection):
//!   Each grid point (i, j) owns the closed unit square cell [i - 0.5, i + 0.5] x [j - 0.5, j + 0.5].
//!   Point (i, j) is highlighted if and only if the circle of center (cx, cy) and radius R
//!   intersects that closed cell.
class CircleRasterizer
{
public:
    //! Rasterize a circle using the O(N + k) analytical column-sweep algorithm.
    //! \param cx       Circle center X in grid space.
    //! \param cy       Circle center Y in grid space.
    //! \param radius   Circle radius in grid spacings.
    //! \return         Highlighted grid points in ascending (col, row) order.
    //!                 Returns an empty vector if radius <= 0 or inputs are non-finite.
    static std::vector<GridPoint> rasterize(double cx, double cy, double radius);

    //! Brute-force O(N^2) oracle testing every grid cell against the closed-cell distance bounds.
    //! Intended as a ground-truth reference for unit tests.
    //! \param cx       Circle center X in grid space.
    //! \param cy       Circle center Y in grid space.
    //! \param radius   Circle radius in grid spacings.
    //! \return         Highlighted grid points in ascending (col, row) order.
    static std::vector<GridPoint> rasterizeBruteForce(double cx, double cy, double radius);
};

#endif // ARTICULUS_CIRCLE_RASTERIZER_H
