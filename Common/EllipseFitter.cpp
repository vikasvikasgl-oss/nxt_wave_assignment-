#include "EllipseFitter.h"
#include "Config.h"
#include "LinearSolver.h"
#include <algorithm>
#include <cmath>

namespace
{
    EllipseFitResult makeFailure(const std::string& msg)
    {
        EllipseFitResult res;
        res.valid = false;
        res.message = msg;
        return res;
    }
}

// Direct least-squares ellipse fitting algorithm (numerically stable split form, Halir-Flusser):
//   1. Validate input count >= 5, finite coordinates, and non-collinear covariance.
//   2. Normalize points by centroid (mx, my) and RMS radius s: u = (x - mx)/s, v = (y - my)/s.
//   3. Split the conic a*u^2 + b*u*v + c*v^2 + d*u + e*v + f = 0 into quadratic a1 = [a, b, c]^T
//      and linear a2 = [d, e, f]^T, building mean scatter matrices S1, S2, S3 from [u^2, uv, v^2]
//      and [u, v, 1].
//   4. Eliminate a2 via S3 * T = -S2^T (a2 = T * a1) using LinearSolver::solve.
//   5. Form the reduced 3x3 matrix M = C1^{-1} * (S1 + S2 * T), where C1 = [[0,0,2],[0,-1,0],[2,0,0]]
//      encodes the ellipse constraint 4ac - b^2 = 1.
//   6. Solve the 3x3 eigenproblem M * a1 = lambda * a1 using LinearSolver::solve3x3Eigen and pick
//      the eigenvector satisfying 4ac - b^2 > 0 with minimal algebraic energy a1^T (S1 + S2*T) a1.
//   7. Recover center, semi-axes, and rotation angle from the conic coefficients, reject non-ellipses
//      or degenerate/unbounded axes, and map back from normalized coordinates to grid space.
//   Complexity: O(M) to form scatter matrices plus O(1) for 3x3 linear/eigen solves.

EllipseFitResult EllipseFitter::fit(const std::vector<Point2D>& points)
{
    if (static_cast<int>(points.size()) < ArticulusConfig::MIN_ELLIPSE_FIT_POINTS) {
        return makeFailure("Select at least 5 points to fit an ellipse.");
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
        const double dx = points[i].x - meanX;
        const double dy = points[i].y - meanY;
        sxx += dx * dx;
        syy += dy * dy;
        sxy += dx * dy;
    }
    sxx /= n;
    syy /= n;
    sxy /= n;

    const double traceCov = sxx + syy;
    const double diffCov = sxx - syy;
    const double discCov = std::sqrt((std::max)(0.0, diffCov * diffCov + 4.0 * sxy * sxy));
    const double lMaxCov = 0.5 * (traceCov + discCov);
    const double lMinCov = 0.5 * (traceCov - discCov);
    if (!std::isfinite(lMaxCov) ||
        lMaxCov <= ArticulusConfig::SOLVER_PIVOT_TOL ||
        lMinCov <= ArticulusConfig::COLLINEAR_EIGEN_RATIO_TOL * lMaxCov) {
        return makeFailure("Selected points are collinear or coincident; cannot fit an ellipse.");
    }

    const double scale = std::sqrt(traceCov);
    if (!std::isfinite(scale) || scale <= ArticulusConfig::SOLVER_PIVOT_TOL) {
        return makeFailure("Selected points are too clustered to fit an ellipse.");
    }

    double S1[3][3] = { { 0.0 } };
    double S2[3][3] = { { 0.0 } };
    std::vector<std::vector<double> > S3(3, std::vector<double>(3, 0.0));

    for (std::size_t i = 0; i < points.size(); ++i) {
        const double u = (points[i].x - meanX) / scale;
        const double v = (points[i].y - meanY) / scale;
        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1[r][c] += d1[r] * d1[c];
                S2[r][c] += d1[r] * d2[c];
                S3[r][c] += d2[r] * d2[c];
            }
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            S1[r][c] /= n;
            S2[r][c] /= n;
            S3[r][c] /= n;
        }
    }

    double T[3][3] = { { 0.0 } };
    for (int col = 0; col < 3; ++col) {
        std::vector<double> rhs(3, 0.0);
        rhs[0] = -S2[col][0];
        rhs[1] = -S2[col][1];
        rhs[2] = -S2[col][2];
        std::vector<double> sol;
        if (!LinearSolver::solve(S3, rhs, sol)) {
            return makeFailure("Singular linear block during ellipse fit; points may be collinear.");
        }
        for (int r = 0; r < 3; ++r) {
            T[r][col] = sol[r];
        }
    }

    double mSym[3][3] = { { 0.0 } };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = S1[r][c];
            for (int k = 0; k < 3; ++k) {
                sum += S2[r][k] * T[k][c];
            }
            mSym[r][c] = sum;
        }
    }

    // M = C1^{-1} * mSym, where C1^{-1} = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]].
    const double M[3][3] = {
        { 0.5 * mSym[2][0], 0.5 * mSym[2][1], 0.5 * mSym[2][2] },
        { -mSym[1][0],      -mSym[1][1],      -mSym[1][2] },
        { 0.5 * mSym[0][0], 0.5 * mSym[0][1], 0.5 * mSym[0][2] }
    };

    double evals[3] = { 0.0 };
    double evecs[3][3] = { { 0.0 } };
    int rootCount = 0;
    if (!LinearSolver::solve3x3Eigen(M, evals, evecs, rootCount)) {
        return makeFailure("Failed to solve ellipse eigensystem.");
    }

    bool found = false;
    double bestEnergy = 0.0;
    double bestA1[3] = { 0.0, 0.0, 0.0 };

    for (int i = 0; i < rootCount; ++i) {
        const double va = evecs[i][0];
        const double vb = evecs[i][1];
        const double vc = evecs[i][2];
        const double cond = 4.0 * va * vc - vb * vb;
        if (!std::isfinite(cond) || cond <= ArticulusConfig::ELLIPSE_CONIC_TOL) {
            continue;
        }
        const double normFactor = 1.0 / std::sqrt(cond);
        const double cand[3] = { va * normFactor, vb * normFactor, vc * normFactor };
        double energy = 0.0;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                energy += cand[r] * mSym[r][c] * cand[c];
            }
        }
        if (!found || energy < bestEnergy) {
            found = true;
            bestEnergy = energy;
            bestA1[0] = cand[0];
            bestA1[1] = cand[1];
            bestA1[2] = cand[2];
        }
    }

    if (!found) {
        return makeFailure("Selected points do not form an ellipse (4ac - b^2 <= 0).");
    }

    double a = bestA1[0];
    double b = bestA1[1];
    double c = bestA1[2];
    double d = T[0][0] * a + T[0][1] * b + T[0][2] * c;
    double e = T[1][0] * a + T[1][1] * b + T[1][2] * c;
    double f = T[2][0] * a + T[2][1] * b + T[2][2] * c;

    if (a < 0.0) {
        a = -a; b = -b; c = -c; d = -d; e = -e; f = -f;
    }

    const double denom = b * b - 4.0 * a * c; // Strictly negative because 4ac - b^2 > 0.
    const double uc = (2.0 * c * d - b * e) / denom;
    const double vc = (2.0 * a * e - b * d) / denom;
    const double fc = a * uc * uc + b * uc * vc + c * vc * vc + d * uc + e * vc + f;
    const double rhs = -fc;

    if (!std::isfinite(uc) || !std::isfinite(vc) || !std::isfinite(rhs) ||
        rhs <= ArticulusConfig::ELLIPSE_CONIC_TOL) {
        return makeFailure("Degenerate or imaginary ellipse.");
    }

    const double trQ = a + c;
    const double diffQ = a - c;
    const double radQ = std::sqrt(diffQ * diffQ + b * b);
    const double l1 = 0.5 * (trQ + radQ);
    const double l2 = 0.5 * (trQ - radQ);

    if (!std::isfinite(l1) || !std::isfinite(l2) ||
        l1 <= ArticulusConfig::ELLIPSE_CONIC_TOL ||
        l2 <= ArticulusConfig::ELLIPSE_CONIC_TOL) {
        return makeFailure("Degenerate ellipse with non-positive semi-axes.");
    }

    double rx = std::sqrt(rhs / l1) * scale;
    double ry = std::sqrt(rhs / l2) * scale;
    double theta = 0.5 * std::atan2(b, a - c);

    // Canonicalize so rx >= ry and theta is the angle of the major semi-axis.
    if (rx < ry) {
        std::swap(rx, ry);
        theta += 0.5 * ArticulusConfig::PI;
    }

    const double cx = meanX + uc * scale;
    const double cy = meanY + vc * scale;

    if (!std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(rx) || !std::isfinite(ry) || !std::isfinite(theta) ||
        rx <= 0.0 || ry <= 0.0 ||
        rx > ArticulusConfig::MAX_ELLIPSE_SEMI_AXIS ||
        ry > ArticulusConfig::MAX_ELLIPSE_SEMI_AXIS) {
        return makeFailure("Fitted ellipse is unbounded or poorly conditioned.");
    }

    EllipseFitResult result;
    result.valid = true;
    result.centerX = cx;
    result.centerY = cy;
    result.radiusX = rx;
    result.radiusY = ry;
    result.angleRad = theta;
    result.message = "Ellipse fit succeeded.";
    return result;
}
