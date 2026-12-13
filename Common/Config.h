#ifndef ARTICULUS_CONFIG_H
#define ARTICULUS_CONFIG_H

//! Centralized compile-time configuration constants for the Articulus assignment.
//! All grid dimensions, visual styling parameters, tolerances, and iteration limits
//! are grouped here to eliminate magic numbers and duplication across projects.
namespace ArticulusConfig
{
    //! Number of grid points along each axis (20x20 grid, indices 0..19).
    static const int GRID_SIZE = 20;
    //! Maximum valid zero-based grid coordinate index.
    static const int GRID_MAX_INDEX = GRID_SIZE - 1;
    //! Total number of points in the grid.
    static const int GRID_POINT_COUNT = GRID_SIZE * GRID_SIZE;
    //! Margin divisor in GridMapper: spacing = min(width, height) / 21.
    static const double GRID_MARGIN_DIVISOR = 21.0;
    //! Half-width of each grid point's owning cell in grid space.
    static const double CELL_HALF_EXTENT = 0.5;
    //! Maximum pick distance from a grid point center as a multiple of grid spacing.
    static const double GRID_PICK_RADIUS_FACTOR = 0.5;

    //! Initial GLUT window width in pixels.
    static const unsigned int INITIAL_WINDOW_WIDTH = 400u;
    //! Initial GLUT window height in pixels.
    static const unsigned int INITIAL_WINDOW_HEIGHT = 400u;

    //! Rendered point diameter in pixels (matches skeleton default).
    static const float POINT_SIZE_PX = 10.0f;
    //! Default line width in pixels (matches skeleton default).
    static const float DEFAULT_LINE_WIDTH_PX = 1.3f;
    //! Problem 1 user-drawn circle line width in pixels.
    static const float P1_USER_CIRCLE_WIDTH_PX = 4.0f;
    //! Problem 1 inner/outer bounding circle line width in pixels.
    static const float P1_BOUND_CIRCLE_WIDTH_PX = 1.5f;
    //! Problem 2 best-fit circle line width in pixels.
    static const float P2_FIT_CIRCLE_WIDTH_PX = 2.0f;
    //! Problem 2 extra-credit best-fit ellipse line width in pixels.
    static const float P2_FIT_ELLIPSE_WIDTH_PX = 2.0f;

    //! Number of line-loop segments used by Canvas::drawCircle.
    static const int CIRCLE_SEGMENTS = 72;
    //! Number of line-loop segments used by Canvas::drawEllipse (>= 72).
    static const int ELLIPSE_SEGMENTS = 120;

    //! Horizontal padding in pixels for on-screen status text.
    static const float STATUS_TEXT_X_PX = 8.0f;
    //! Vertical distance from bottom edge in pixels for on-screen status text baseline.
    static const float STATUS_TEXT_BOTTOM_MARGIN_PX = 5.0f;

    //! RGB color components (0-255): white canvas background.
    static const unsigned char COLOR_BG_R = 255u;
    static const unsigned char COLOR_BG_G = 255u;
    static const unsigned char COLOR_BG_B = 255u;

    //! RGB color components: unselected grid point (190, 190, 190).
    static const unsigned char COLOR_GRAY_R = 190u;
    static const unsigned char COLOR_GRAY_G = 190u;
    static const unsigned char COLOR_GRAY_B = 190u;

    //! RGB color components: selected/highlighted grid point (0, 0, 255).
    static const unsigned char COLOR_BLUE_R = 0u;
    static const unsigned char COLOR_BLUE_G = 0u;
    static const unsigned char COLOR_BLUE_B = 255u;

    //! RGB color components: Problem 1 original user circle (0, 0, 139).
    static const unsigned char COLOR_DARK_BLUE_R = 0u;
    static const unsigned char COLOR_DARK_BLUE_G = 0u;
    static const unsigned char COLOR_DARK_BLUE_B = 139u;

    //! RGB color components: Problem 1 inner/outer circles and Problem 2 fitted circle (255, 0, 0).
    static const unsigned char COLOR_RED_R = 255u;
    static const unsigned char COLOR_RED_G = 0u;
    static const unsigned char COLOR_RED_B = 0u;

    //! RGB color components: Problem 2 extra-credit fitted ellipse (0, 128, 0).
    static const unsigned char COLOR_ELLIPSE_R = 0u;
    static const unsigned char COLOR_ELLIPSE_G = 128u;
    static const unsigned char COLOR_ELLIPSE_B = 0u;

    //! RGB color components: on-screen error/warning status text.
    static const unsigned char COLOR_STATUS_ERROR_R = 180u;
    static const unsigned char COLOR_STATUS_ERROR_G = 0u;
    static const unsigned char COLOR_STATUS_ERROR_B = 0u;

    //! Minimum points required for circle fitting.
    static const int MIN_CIRCLE_FIT_POINTS = 3;
    //! Minimum points required for ellipse fitting.
    static const int MIN_ELLIPSE_FIT_POINTS = 5;
    //! Maximum Gauss-Newton refinement iterations for circle fitting.
    static const int GAUSS_NEWTON_MAX_ITER = 20;
    //! Convergence step threshold for Gauss-Newton refinement.
    static const double GAUSS_NEWTON_STEP_TOL = 1e-10;
    //! Minimum pivot magnitude accepted by Gaussian elimination.
    static const double SOLVER_PIVOT_TOL = 1e-12;
    //! Collinearity rejection threshold: lambda_min <= tol * lambda_max.
    static const double COLLINEAR_EIGEN_RATIO_TOL = 1e-9;
    //! Distance threshold below which a point is skipped in Gauss-Newton Jacobian evaluation.
    static const double GEOM_DIST_EPS = 1e-12;
    //! Maximum allowed fitted circle radius in grid spacings.
    static const double MAX_CIRCLE_FIT_RADIUS = 1000.0;
    //! Positivity tolerance for the ellipse conic discriminant (4ac - b^2).
    static const double ELLIPSE_CONIC_TOL = 1e-12;
    //! Maximum allowed fitted ellipse semi-axis in grid spacings.
    static const double MAX_ELLIPSE_SEMI_AXIS = 1000.0;
    //! Maximum Newton polishing steps for depressed cubic roots in 3x3 eigensolver.
    static const int CUBIC_NEWTON_ITER = 4;

    //! Mathematical constant pi.
    static const double PI = 3.14159265358979323846;

    //! ASCII code for the Escape key.
    static const unsigned char KEY_ESC = 27u;
}

#endif // ARTICULUS_CONFIG_H
