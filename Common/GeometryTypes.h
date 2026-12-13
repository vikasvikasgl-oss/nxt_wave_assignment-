#ifndef ARTICULUS_GEOMETRY_TYPES_H
#define ARTICULUS_GEOMETRY_TYPES_H

//! Continuous 2D point in either canvas space (pixels) or grid space (spacings).
struct Point2D
{
    double x;
    double y;

    //! Construct a point initialized to (0, 0).
    Point2D() : x(0.0), y(0.0) {}

    //! Construct a point at (xVal, yVal).
    Point2D(double xVal, double yVal) : x(xVal), y(yVal) {}
};

//! Discrete integer coordinate on the 20x20 grid.
struct GridPoint
{
    int col;
    int row;

    //! Construct a grid coordinate at (0, 0).
    GridPoint() : col(0), row(0) {}

    //! Construct a grid coordinate at (c, r).
    GridPoint(int c, int r) : col(c), row(r) {}

    //! Equality comparison for container lookups and tests.
    bool operator==(const GridPoint& other) const
    {
        return col == other.col && row == other.row;
    }

    //! Strict weak ordering for sorting and set comparisons.
    bool operator<(const GridPoint& other) const
    {
        if (col != other.col) {
            return col < other.col;
        }
        return row < other.row;
    }
};

#endif // ARTICULUS_GEOMETRY_TYPES_H
