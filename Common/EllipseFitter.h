#ifndef ARTICULUS_ELLIPSE_FITTER_H
#define ARTICULUS_ELLIPSE_FITTER_H

#include "GeometryTypes.h"
#include <string>
#include <vector>

//! Result returned by EllipseFitter::fit without performing any rendering.
struct EllipseFitResult
{
    bool valid;
    double centerX;
    double centerY;
    double radiusX;
    double radiusY;
    double angleRad;
    std::string message;

    //! Construct an invalid default result.
    EllipseFitResult()
        : valid(false)
        , centerX(0.0)
        , centerY(0.0)
        , radiusX(0.0)
        , radiusY(0.0)
        , angleRad(0.0)
        , message()
    {
    }
};

//! Fits an ellipse in logical grid space using the numerically stable direct least-squares
//! conic fit subject to the 4ac - b^2 = 1 ellipse constraint.
class EllipseFitter
{
public:
    //! Fit the best ellipse to the provided grid-space points.
    //! \param points   Input points in grid space (at least 5 non-collinear points required).
    //! \return         EllipseFitResult with validity flag, center, semi-axes, rotation, and message.
    static EllipseFitResult fit(const std::vector<Point2D>& points);
};

#endif // ARTICULUS_ELLIPSE_FITTER_H
