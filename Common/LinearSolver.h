#ifndef ARTICULUS_LINEAR_SOLVER_H
#define ARTICULUS_LINEAR_SOLVER_H

#include "Config.h"
#include <vector>

//! Provides dense linear system solving and small 3x3 real eigen-decomposition without third-party dependencies.
class LinearSolver
{
public:
    //! Solve the square linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \param matrix   Square coefficient matrix A (copied by value).
    //! \param rhs      Right-hand side vector b (copied by value).
    //! \param outX     Output solution vector x on success.
    //! \param pivotTol Minimum acceptable pivot magnitude before declaring singularity.
    //! \return         True on success; false on dimension mismatch, near-zero pivot, or non-finite values.
    static bool solve(
        std::vector<std::vector<double> > matrix,
        std::vector<double> rhs,
        std::vector<double>& outX,
        double pivotTol = ArticulusConfig::SOLVER_PIVOT_TOL);

    //! Compute real eigenvalues and unit eigenvectors of a general 3x3 real matrix M.
    //! Solves the characteristic cubic det(lambda * I - M) = 0 analytically (with Newton polishing)
    //! and extracts each nullvector from M - lambda * I via maximal row cross-products.
    //! \param matrix           Input 3x3 real matrix.
    //! \param outEigenvalues   Output array of real eigenvalues (first outCount entries populated).
    //! \param outEigenvectors  Output array of corresponding unit eigenvectors (rows).
    //! \param outCount         Number of real eigenvalues found (1 or 3).
    //! \return                 True if at least one valid real eigenpair was found.
    static bool solve3x3Eigen(
        const double matrix[3][3],
        double outEigenvalues[3],
        double outEigenvectors[3][3],
        int& outCount);
};

#endif // ARTICULUS_LINEAR_SOLVER_H
