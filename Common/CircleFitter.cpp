#include "CircleFitter.h"
#include "Config.h"
#include "LinearSolver.h"
#include <algorithm>
#include <cmath>

namespace
{
    double computeGeometricSse(const std::vector<Point2D>& points, double cx, double cy, double r)
    {
        double sse = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const double dx = points[i].x - cx;
            const double dy = points[i].y - cy;
            const double d = std::sqrt(dx * dx + dy * dy);
            const double residual = d - r;
            sse += residual * residual;
        }
        return sse;
    }

    CircleFitResult makeFailure(const std::string& msg)
    {
        CircleFitResult res;
        res.valid = false;
        res.message = msg;
        return res;
    }
}

// Circle fitting algorithm (Algebraic initialization + Gauss-Newton geometric refinement):
//   1. Validate input count >= 3 and finite coordinates.
//   2. Compute centroid (mx, my) and 2x2 point covariance matrix C.
//      Reject collinear or coincident point sets when lambda_min <= 1e-9 * lambda_max.
//   3. Shift to centroid-relative coordinates u_i = x_i - mx, v_i = y_i - my.
//      Solve the 3x3 normal equations of the linear algebraic model:
//        u^2 + v^2 + A*u + B*v + C = 0
//      using Gaussian elimination with partial pivoting (LinearSolver::solve).
//      Recover initial circle: a = mx - A/2, b = my - B/2, r = sqrt((A^2 + B^2)/4 - C).
//   4. Refine (a, b, r) by up to 20 Gauss-Newton iterations minimizing sum_i (d_i - r)^2,
//      where d_i = sqrt((x_i - a)^2 + (y_i - b)^2), Jacobian row is:
//        [ -(x_i - a)/d_i, -(y_i - b)/d_i, -1 ]
//      and step delta solves (J^T J) * delta = -J^T f, stopping when ||delta|| < 1e-10.
//   5. Retain the refined parameters only if they strictly reduce the geometric SSE.
//   6. Reject non-finite results, non-positive radii, or radii > 1000 grid spacings.
//   Complexity: O(M * K) where M is the number of points (<= 400) and K <= 20 iterations.

CircleFitResult CircleFitter::fit(const std::vector<Point2D>& points)
{
    if (static_cast<int>(points.size()) < ArticulusConfig::MIN_CIRCLE_FIT_POINTS) {
        return makeFailure("Select at least 3 points to fit a circle.");
    }

    const double n = static_cast<double>(points.size());
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (!std::isfinite(points[i].x) || !std::isfinite(points[i].y)) {
            return makeFailure("Input contains non-finite coordinates.");
        }
        meanX += points[i].x;
        meanY += points[i].y;
    }
    meanX /= n;
    meanY /= n;

    double sxx = 0.0;
    double syy = 0.0;
    double sxy = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double u = points[i].x - meanX;
        const double v = points[i].y - meanY;
        sxx += u * u;
        syy += v * v;
        sxy += u * v;
    }
    sxx /= n;
    syy /= n;
    sxy /= n;

    const double trace = sxx + syy;
    const double diff = sxx - syy;
    const double disc = std::sqrt((std::max)(0.0, diff * diff + 4.0 * sxy * sxy));
    const double lambdaMax = 0.5 * (trace + disc);
    const double lambdaMin = 0.5 * (trace - disc);

    if (!std::isfinite(lambdaMax) ||
        lambdaMax <= ArticulusConfig::SOLVER_PIVOT_TOL ||
        lambdaMin <= ArticulusConfig::COLLINEAR_EIGEN_RATIO_TOL * lambdaMax) {
        return makeFailure("Selected points are collinear or coincident; cannot fit a circle.");
    }

    // Build 3x3 normal equations for u^2 + v^2 + A*u + B*v + C = 0.
    std::vector<std::vector<double> > normalMat(3, std::vector<double>(3, 0.0));
    std::vector<double> normalRhs(3, 0.0);

    for (std::size_t i = 0; i < points.size(); ++i) {
        const double u = points[i].x - meanX;
        const double v = points[i].y - meanY;
        const double row[3] = { u, v, 1.0 };
        const double target = -(u * u + v * v);
        for (int r = 0; r < 3; ++r) {
            normalRhs[r] += row[r] * target;
            for (int c = 0; c < 3; ++c) {
                normalMat[r][c] += row[r] * row[c];
            }
        }
    }

    std::vector<double> coeffs;
    if (!LinearSolver::solve(normalMat, normalRhs, coeffs)) {
        return makeFailure("Singular linear system during circle fit.");
    }

    const double A = coeffs[0];
    const double B = coeffs[1];
    const double C = coeffs[2];
    const double algX = meanX - 0.5 * A;
    const double algY = meanY - 0.5 * B;
    const double algRadSq = 0.25 * (A * A + B * B) - C;

    if (!std::isfinite(algX) || !std::isfinite(algY) ||
        !std::isfinite(algRadSq) || algRadSq <= 0.0) {
        return makeFailure("Algebraic fit did not yield a valid positive-radius circle.");
    }

    const double algR = std::sqrt(algRadSq);
    const double algSse = computeGeometricSse(points, algX, algY, algR);

    double curX = algX;
    double curY = algY;
    double curR = algR;

    for (int iter = 0; iter < ArticulusConfig::GAUSS_NEWTON_MAX_ITER; ++iter) {
        std::vector<std::vector<double> > jtj(3, std::vector<double>(3, 0.0));
        std::vector<double> jtf(3, 0.0);
        int activeCount = 0;

        for (std::size_t i = 0; i < points.size(); ++i) {
            const double dx = points[i].x - curX;
            const double dy = points[i].y - curY;
            const double d = std::sqrt(dx * dx + dy * dy);
            if (d < ArticulusConfig::GEOM_DIST_EPS) {
                continue;
            }
            ++activeCount;
            const double residual = d - curR;
            const double jRow[3] = { -dx / d, -dy / d, -1.0 };
            for (int r = 0; r < 3; ++r) {
                jtf[r] += -jRow[r] * residual;
                for (int c = 0; c < 3; ++c) {
                    jtj[r][c] += jRow[r] * jRow[c];
                }
            }
        }

        if (activeCount < ArticulusConfig::MIN_CIRCLE_FIT_POINTS) {
            break;
        }

        std::vector<double> delta;
        if (!LinearSolver::solve(jtj, jtf, delta)) {
            break;
        }

        const double nextX = curX + delta[0];
        const double nextY = curY + delta[1];
        const double nextR = curR + delta[2];
        if (!std::isfinite(nextX) || !std::isfinite(nextY) ||
            !std::isfinite(nextR) || nextR <= 0.0) {
            break;
        }

        curX = nextX;
        curY = nextY;
        curR = nextR;

        const double stepNorm = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
        if (stepNorm < ArticulusConfig::GAUSS_NEWTON_STEP_TOL) {
            break;
        }
    }

    const double gnSse = computeGeometricSse(points, curX, curY, curR);
    double bestX = algX;
    double bestY = algY;
    double bestR = algR;
    double bestSse = algSse;

    if (std::isfinite(gnSse) && gnSse < algSse) {
        bestX = curX;
        bestY = curY;
        bestR = curR;
        bestSse = gnSse;
    }

    if (!std::isfinite(bestX) || !std::isfinite(bestY) ||
        !std::isfinite(bestR) || bestR <= 0.0) {
        return makeFailure("Circle fit produced invalid parameters.");
    }
    if (bestR > ArticulusConfig::MAX_CIRCLE_FIT_RADIUS) {
        return makeFailure("Fitted circle radius exceeds 1000 grid spacings (nearly collinear points).");
    }

    CircleFitResult result;
    result.valid = true;
    result.centerX = bestX;
    result.centerY = bestY;
    result.radius = bestR;
    result.algebraicGeometricSse = algSse;
    result.geometricSse = bestSse;
    result.message = "Circle fit succeeded.";
    return result;
}
