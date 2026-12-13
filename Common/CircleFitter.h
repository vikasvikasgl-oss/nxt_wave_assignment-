#ifndef ARTICULUS_CIRCLE_FITTER_H
#define ARTICULUS_CIRCLE_FITTER_H

#include "GeometryTypes.h"
#include <string>
#include <vector>

//! Result returned by CircleFitter::fit without performing any rendering.
struct CircleFitResult
{
    bool valid;
    double centerX;
    double centerY;
    double radius;
    double algebraicGeometricSse;
    double geometricSse;
    std::string message;

    //! Construct an invalid default result.
    CircleFitResult()
        : valid(false)
        , centerX(0.0)
        , centerY(0.0)
        , radius(0.0)
        , algebraicGeometricSse(0.0)
        , geometricSse(0.0)
        , message()
    {
    }
};

//! Fits a circle in logical grid space that minimizes the sum of squared geometric
//! (orthogonal point-to-circle) distances from a set of selected 2D points.
class CircleFitter
{
public:
    //! Fit the best geometric circle to the provided grid-space points.
    //! \param points   Input points in grid space (at least 3 non-collinear points required).
    //! \return         CircleFitResult containing validity flag, parameters, errors, and status message.
    static CircleFitResult fit(const std::vector<Point2D>& points);
};

#endif // ARTICULUS_CIRCLE_FITTER_H
