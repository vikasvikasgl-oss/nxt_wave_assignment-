#include "LinearSolver.h"
#include <algorithm>
#include <cmath>

namespace
{
    double clampUnit(double val)
    {
        if (val < -1.0) {
            return -1.0;
        }
        if (val > 1.0) {
            return 1.0;
        }
        return val;
    }

    double cubeRootSigned(double x)
    {
        if (x == 0.0) {
            return 0.0;
        }
        const double mag = std::pow(std::fabs(x), 1.0 / 3.0);
        return (x < 0.0) ? -mag : mag;
    }

    void crossProduct3(const double a[3], const double b[3], double out[3])
    {
        out[0] = a[1] * b[2] - a[2] * b[1];
        out[1] = a[2] * b[0] - a[0] * b[2];
        out[2] = a[0] * b[1] - a[1] * b[0];
    }

    double norm3(const double v[3])
    {
        return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    }

    bool findNullVector3x3(const double mat[3][3], double outVec[3])
    {
        double bestVec[3] = { 0.0, 0.0, 0.0 };
        double bestNorm = 0.0;

        for (int r1 = 0; r1 < 3; ++r1) {
            for (int r2 = r1 + 1; r2 < 3; ++r2) {
                double candidate[3];
                crossProduct3(mat[r1], mat[r2], candidate);
                const double n = norm3(candidate);
                if (n > bestNorm) {
                    bestNorm = n;
                    bestVec[0] = candidate[0];
                    bestVec[1] = candidate[1];
                    bestVec[2] = candidate[2];
                }
            }
        }

        if (bestNorm > ArticulusConfig::SOLVER_PIVOT_TOL) {
            outVec[0] = bestVec[0] / bestNorm;
            outVec[1] = bestVec[1] / bestNorm;
            outVec[2] = bestVec[2] / bestNorm;
            return true;
        }

        // Rank <= 1 fallback: pick a vector orthogonal to the largest-norm row.
        int maxRow = 0;
        double maxRowNorm = 0.0;
        for (int r = 0; r < 3; ++r) {
            const double n = norm3(mat[r]);
            if (n > maxRowNorm) {
                maxRowNorm = n;
                maxRow = r;
            }
        }
        if (maxRowNorm <= ArticulusConfig::SOLVER_PIVOT_TOL) {
            outVec[0] = 1.0;
            outVec[1] = 0.0;
            outVec[2] = 0.0;
            return true;
        }

        const double* row = mat[maxRow];
        double basis[3] = { 1.0, 0.0, 0.0 };
        if (std::fabs(row[0]) > 0.9 * maxRowNorm) {
            basis[0] = 0.0;
            basis[1] = 1.0;
            basis[2] = 0.0;
        }
        crossProduct3(row, basis, bestVec);
        const double n = norm3(bestVec);
        if (n <= ArticulusConfig::SOLVER_PIVOT_TOL) {
            return false;
        }
        outVec[0] = bestVec[0] / n;
        outVec[1] = bestVec[1] / n;
        outVec[2] = bestVec[2] / n;
        return true;
    }
}

// Gaussian elimination with partial pivoting:
//   For column k = 0..n-1:
//     1. Select pivot row p >= k maximizing |A[p][k]| to limit round-off growth.
//     2. Reject if |A[p][k]| <= pivotTol or non-finite.
//     3. Swap rows k and p in both A and b, then eliminate entries below A[k][k].
//   Back-substitute from row n-1 down to 0.
//   Complexity: O(n^3) time, O(n^2) space (here n = 3).

bool LinearSolver::solve(
    std::vector<std::vector<double> > matrix,
    std::vector<double> rhs,
    std::vector<double>& outX,
    double pivotTol)
{
    const std::size_t n = rhs.size();
    if (n == 0 || matrix.size() != n) {
        return false;
    }
    for (std::size_t r = 0; r < n; ++r) {
        if (matrix[r].size() != n || !std::isfinite(rhs[r])) {
            return false;
        }
        for (std::size_t c = 0; c < n; ++c) {
            if (!std::isfinite(matrix[r][c])) {
                return false;
            }
        }
    }

    for (std::size_t k = 0; k < n; ++k) {
        std::size_t pivotRow = k;
        double maxAbs = std::fabs(matrix[k][k]);
        for (std::size_t r = k + 1; r < n; ++r) {
            const double val = std::fabs(matrix[r][k]);
            if (val > maxAbs) {
                maxAbs = val;
                pivotRow = r;
            }
        }

        if (!std::isfinite(maxAbs) || maxAbs <= pivotTol) {
            return false;
        }

        if (pivotRow != k) {
            std::swap(matrix[k], matrix[pivotRow]);
            std::swap(rhs[k], rhs[pivotRow]);
        }

        const double diag = matrix[k][k];
        for (std::size_t r = k + 1; r < n; ++r) {
            const double factor = matrix[r][k] / diag;
            matrix[r][k] = 0.0;
            for (std::size_t c = k + 1; c < n; ++c) {
                matrix[r][c] -= factor * matrix[k][c];
            }
            rhs[r] -= factor * rhs[k];
        }
    }

    outX.assign(n, 0.0);
    for (std::size_t idx = n; idx > 0; --idx) {
        const std::size_t r = idx - 1;
        double sum = rhs[r];
        for (std::size_t c = r + 1; c < n; ++c) {
            sum -= matrix[r][c] * outX[c];
        }
        const double diag = matrix[r][r];
        if (!std::isfinite(diag) || std::fabs(diag) <= pivotTol) {
            return false;
        }
        outX[r] = sum / diag;
        if (!std::isfinite(outX[r])) {
            return false;
        }
    }

    return true;
}

// 3x3 real eigensolver:
//   Characteristic polynomial: det(lambda * I - M) = lambda^3 + a2*lambda^2 + a1*lambda + a0 = 0
//   where a2 = -tr(M), a1 = sum of principal 2x2 minors, a0 = -det(M).
//   Substituting lambda = t - a2 / 3 yields the depressed cubic t^3 + p*t + q = 0.
//   Solve via Vieta trigonometric formula when discriminant <= tol (3 real roots) or Cardano
//   otherwise, polish each root with Newton iterations, and obtain each eigenvector as the
//   normalized cross-product of the two best-conditioned rows of (M - lambda * I).
//   Complexity: O(1).

bool LinearSolver::solve3x3Eigen(
    const double matrix[3][3],
    double outEigenvalues[3],
    double outEigenvectors[3][3],
    int& outCount)
{
    outCount = 0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!std::isfinite(matrix[r][c])) {
                return false;
            }
        }
    }

    const double m00 = matrix[0][0], m01 = matrix[0][1], m02 = matrix[0][2];
    const double m10 = matrix[1][0], m11 = matrix[1][1], m12 = matrix[1][2];
    const double m20 = matrix[2][0], m21 = matrix[2][1], m22 = matrix[2][2];

    const double trace = m00 + m11 + m22;
    const double minorSum = (m00 * m11 - m01 * m10)
                          + (m00 * m22 - m02 * m20)
                          + (m11 * m22 - m12 * m21);
    const double det = m00 * (m11 * m22 - m12 * m21)
                     - m01 * (m10 * m22 - m12 * m20)
                     + m02 * (m10 * m21 - m11 * m20);

    const double a2 = -trace;
    const double a1 = minorSum;
    const double a0 = -det;

    const double shift = a2 / 3.0;
    const double p = a1 - (a2 * a2) / 3.0;
    const double q = (2.0 * a2 * a2 * a2) / 27.0 - (a2 * a1) / 3.0 + a0;
    const double disc = (q * q) * 0.25 + (p * p * p) / 27.0;
    const double scale = (std::max)(1.0, std::fabs(p * p * p) + q * q);

    double roots[3] = { 0.0, 0.0, 0.0 };
    int numRoots = 0;

    if (disc <= ArticulusConfig::SOLVER_PIVOT_TOL * scale) {
        if (p >= -ArticulusConfig::SOLVER_PIVOT_TOL * scale) {
            roots[0] = -shift;
            roots[1] = -shift;
            roots[2] = -shift;
            numRoots = 3;
        } else {
            const double r = std::sqrt(-p / 3.0);
            const double arg = clampUnit(-q / (2.0 * r * r * r));
            const double phi = std::acos(arg);
            for (int k = 0; k < 3; ++k) {
                const double angle = (phi + 2.0 * ArticulusConfig::PI * static_cast<double>(k)) / 3.0;
                roots[k] = 2.0 * r * std::cos(angle) - shift;
            }
            numRoots = 3;
        }
    } else {
        const double s = std::sqrt(disc);
        roots[0] = cubeRootSigned(-q * 0.5 + s) + cubeRootSigned(-q * 0.5 - s) - shift;
        numRoots = 1;
    }

    for (int i = 0; i < numRoots; ++i) {
        double lam = roots[i];
        for (int iter = 0; iter < ArticulusConfig::CUBIC_NEWTON_ITER; ++iter) {
            const double f = ((lam + a2) * lam + a1) * lam + a0;
            const double df = (3.0 * lam + 2.0 * a2) * lam + a1;
            if (std::fabs(df) > ArticulusConfig::SOLVER_PIVOT_TOL) {
                lam -= f / df;
            }
        }
        if (!std::isfinite(lam)) {
            continue;
        }

        double shifted[3][3] = {
            { m00 - lam, m01,       m02 },
            { m10,       m11 - lam, m12 },
            { m20,       m21,       m22 - lam }
        };
        double vec[3] = { 0.0, 0.0, 0.0 };
        if (findNullVector3x3(shifted, vec)) {
            outEigenvalues[outCount] = lam;
            outEigenvectors[outCount][0] = vec[0];
            outEigenvectors[outCount][1] = vec[1];
            outEigenvectors[outCount][2] = vec[2];
            ++outCount;
        }
    }

    return outCount > 0;
}
