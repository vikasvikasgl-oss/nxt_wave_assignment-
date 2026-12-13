#ifndef ARTICULUS_GRID_MAPPER_H
#define ARTICULUS_GRID_MAPPER_H

#include "GeometryTypes.h"

//! Converts bidirectionally between canvas pixel coordinates and the 20x20 logical grid space.
//! Grid points lie at integer coordinates (col, row) for col, row in [0, 19], with unit spacing.
//! Canvas coordinates are pixels with origin at the top-left corner and Y pointing downward.
class GridMapper
{
public:
    //! Construct a mapper initialized for the given window dimensions.
    //! \param width    Canvas width in pixels.
    //! \param height   Canvas height in pixels.
    GridMapper(int width, int height);

    //! Recompute uniform spacing and centered origin after a window resize.
    //! Ignores non-positive dimensions so a minimized window cannot corrupt layout.
    //! \param width    New canvas width in pixels.
    //! \param height   New canvas height in pixels.
    void resize(int width, int height);

    //! Convert a point from logical grid space to canvas pixel space.
    //! \param gx   Grid X coordinate.
    //! \param gy   Grid Y coordinate.
    //! \return     Corresponding canvas pixel coordinate.
    Point2D gridToCanvas(double gx, double gy) const;

    //! Convert a point from canvas pixel space to logical grid space without snapping.
    //! \param px   Canvas X coordinate in pixels.
    //! \param py   Canvas Y coordinate in pixels.
    //! \return     Corresponding continuous grid coordinate.
    Point2D canvasToGrid(double px, double py) const;

    //! Convert a scalar distance from grid units to canvas pixels.
    //! \param gridLength   Length in grid spacings.
    //! \return             Length in pixels.
    double gridToCanvasLength(double gridLength) const;

    //! Convert a scalar distance from canvas pixels to grid units.
    //! \param canvasLength Length in pixels.
    //! \return             Length in grid spacings.
    double canvasToGridLength(double canvasLength) const;

    //! Find the grid point nearest to a canvas click if within the pick radius (0.5 * spacing).
    //! \param px       Canvas click X coordinate in pixels.
    //! \param py       Canvas click Y coordinate in pixels.
    //! \param outCol   Output column index (0..19) when hit.
    //! \param outRow   Output row index (0..19) when hit.
    //! \return         True if the click lies within 0.5 * spacing of a valid grid point.
    bool pickGridPoint(double px, double py, int& outCol, int& outRow) const;

    //! Current grid spacing in pixels.
    double spacing() const;

    //! Canvas X coordinate of grid point (0, 0).
    double originX() const;

    //! Canvas Y coordinate of grid point (0, 0).
    double originY() const;

    //! Current canvas width in pixels.
    int width() const;

    //! Current canvas height in pixels.
    int height() const;

private:
    int _width;
    int _height;
    double _spacing;
    double _originX;
    double _originY;
};

#endif // ARTICULUS_GRID_MAPPER_H
