#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "Config.h"
#include "EllipseFitter.h"
#include "GridMapper.h"
#include "GridModel.h"
#include "LinearSolver.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    struct TestRunner
    {
        int passed;
        int failed;

        TestRunner() : passed(0), failed(0) {}

        void check(bool condition, const std::string& name, const std::string& detail = "")
        {
            if (condition) {
                ++passed;
            } else {
                ++failed;
                std::cerr << "[FAIL] " << name;
                if (!detail.empty()) {
                    std::cerr << " (" << detail << ")";
                }
                std::cerr << std::endl;
            }
        }

        void checkNear(double actual, double expected, double tol, const std::string& name)
        {
            const double diff = std::fabs(actual - expected);
            if (diff <= tol && std::isfinite(actual)) {
                ++passed;
            } else {
                ++failed;
                std::ostringstream oss;
                oss << "actual=" << actual << ", expected=" << expected << ", diff=" << diff;
                std::cerr << "[FAIL] " << name << " (" << oss.str() << ")" << std::endl;
            }
        }
    };

    // Deterministic 64-bit SplitMix/xorshift PRNG for reproducible fuzz tests.
    class DeterministicRng
    {
    public:
        explicit DeterministicRng(unsigned long long seed) : _state(seed) {}

        double nextDouble(double lo, double hi)
        {
            _state ^= _state >> 12;
            _state ^= _state << 25;
            _state ^= _state >> 27;
            const unsigned long long val = _state * 2685821657736338717ULL;
            const double unit = static_cast<double>(val >> 11) * (1.0 / 9007199254740992.0);
            return lo + unit * (hi - lo);
        }

    private:
        unsigned long long _state;
    };

    bool containsString(const std::string& haystack, const std::string& needle)
    {
        return haystack.find(needle) != std::string::npos;
    }

    double maxEllipseImplicitResidual(
        const std::vector<Point2D>& pts,
        const EllipseFitResult& fit)
    {
        const double cosT = std::cos(fit.angleRad);
        const double sinT = std::sin(fit.angleRad);
        double maxErr = 0.0;
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double dx = pts[i].x - fit.centerX;
            const double dy = pts[i].y - fit.centerY;
            const double u = (dx * cosT + dy * sinT) / fit.radiusX;
            const double v = (-dx * sinT + dy * cosT) / fit.radiusY;
            const double err = std::fabs(u * u + v * v - 1.0);
            if (err > maxErr) {
                maxErr = err;
            }
        }
        return maxErr;
    }

    void testGridMapper(TestRunner& tr)
    {
        GridMapper mapper(400, 400);
        tr.checkNear(mapper.spacing(), 400.0 / 21.0, 1e-12, "Mapper initial 400x400 spacing");

        // Round-trip canvas -> grid -> canvas across arbitrary points.
        for (int i = 0; i < 10; ++i) {
            const double px = 17.3 + static_cast<double>(i) * 35.1;
            const double py = 22.7 + static_cast<double>(i) * 31.9;
            const Point2D gp = mapper.canvasToGrid(px, py);
            const Point2D rt = mapper.gridToCanvas(gp.x, gp.y);
            tr.checkNear(rt.x, px, 1e-11, "Mapper round-trip X");
            tr.checkNear(rt.y, py, 1e-11, "Mapper round-trip Y");
        }

        // Nearest-point lookup: inside 0.5*s hits, outside 0.5*s misses, margins miss.
        const Point2D c57 = mapper.gridToCanvas(5.0, 7.0);
        int col = -1;
        int row = -1;
        tr.check(mapper.pickGridPoint(c57.x, c57.y, col, row) && col == 5 && row == 7,
            "Mapper pick exact center (5, 7)");
        tr.check(mapper.pickGridPoint(c57.x + 0.45 * mapper.spacing(), c57.y, col, row) && col == 5 && row == 7,
            "Mapper pick within 0.5*s");
        tr.check(!mapper.pickGridPoint(c57.x + 0.45 * mapper.spacing(), c57.y + 0.45 * mapper.spacing(), col, row),
            "Mapper reject corner beyond 0.5*s Euclidean");
        tr.check(!mapper.pickGridPoint(2.0, 2.0, col, row), "Mapper reject outer margin");

        // Non-square window resize and zero-size guard.
        mapper.resize(840, 420);
        tr.checkNear(mapper.spacing(), 420.0 / 21.0, 1e-12, "Mapper resize 840x420 spacing");
        tr.checkNear(mapper.originX(), (840.0 - 19.0 * 20.0) * 0.5, 1e-12, "Mapper resize 840x420 originX");
        tr.checkNear(mapper.originY(), 20.0, 1e-12, "Mapper resize 840x420 originY");

        mapper.resize(0, 0);
        tr.check(mapper.width() == 840 && mapper.height() == 420, "Mapper ignores 0x0 resize");
    }

    void testGridModel(TestRunner& tr)
    {
        GridModel model;
        tr.check(model.selectedCount() == 0, "GridModel starts empty");
        tr.check(model.toggle(3, 4) && model.isSelected(3, 4), "GridModel toggle on");
        tr.check(!model.toggle(3, 4) && !model.isSelected(3, 4), "GridModel toggle off");
        tr.check(!model.toggle(-1, 0) && !model.toggle(20, 5), "GridModel out-of-bounds safe");
        model.setSelected(0, 0, true);
        model.setSelected(19, 19, true);
        tr.check(model.selectedCount() == 2, "GridModel selectedCount == 2");
        model.clear();
        tr.check(model.selectedCount() == 0, "GridModel clear resets all");
    }

    void testCircleRasterizer(TestRunner& tr)
    {
        // Invalid / zero / non-finite cases must return empty and never crash.
        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        const double infVal = std::numeric_limits<double>::infinity();
        tr.check(CircleRasterizer::rasterize(9.5, 9.5, 0.0).empty(), "Rasterizer R=0 empty");
        tr.check(CircleRasterizer::rasterize(9.5, 9.5, -2.0).empty(), "Rasterizer R<0 empty");
        tr.check(CircleRasterizer::rasterize(nanVal, 5.0, 3.0).empty(), "Rasterizer NaN center empty");
        tr.check(CircleRasterizer::rasterize(5.0, 5.0, infVal).empty(), "Rasterizer Inf radius empty");
        tr.check(CircleRasterizer::rasterize(-10.0, -10.0, 2.0).empty(), "Rasterizer outside grid empty");

        // Compare sweep vs brute-force oracle on 20,000 random circles.
        DeterministicRng rng(20261213ULL);
        int mismatches = 0;
        for (int i = 0; i < 20000; ++i) {
            const double cx = rng.nextDouble(-6.0, 25.0);
            const double cy = rng.nextDouble(-6.0, 25.0);
            const double r = (i % 3 == 0)
                ? rng.nextDouble(0.01, 1.0)
                : ((i % 3 == 1) ? rng.nextDouble(0.5, 12.0) : rng.nextDouble(10.0, 32.0));

            const std::vector<GridPoint> sweep = CircleRasterizer::rasterize(cx, cy, r);
            const std::vector<GridPoint> oracle = CircleRasterizer::rasterizeBruteForce(cx, cy, r);
            if (sweep != oracle) {
                ++mismatches;
            }
        }
        tr.check(mismatches == 0, "Rasterizer sweep matches brute-force on 20,000 random circles");

        // Cell corner & boundary edge cases.
        const double halfDiag = std::sqrt(0.5);
        const struct EdgeCase { double cx; double cy; double r; std::size_t expectedCount; } edges[] = {
            { 9.5, 9.5, 0.5, 4u },
            { 9.5, 9.5, halfDiag, 4u },
            { 10.0, 10.0, 0.5, 5u },
            { 9.5, 9.5, 5.0, 52u },
            { 0.0, 0.0, 0.5, 3u }
        };
        for (std::size_t k = 0; k < sizeof(edges) / sizeof(edges[0]); ++k) {
            const std::vector<GridPoint> sweep = CircleRasterizer::rasterize(edges[k].cx, edges[k].cy, edges[k].r);
            const std::vector<GridPoint> oracle = CircleRasterizer::rasterizeBruteForce(edges[k].cx, edges[k].cy, edges[k].r);
            tr.check(sweep == oracle && sweep.size() == edges[k].expectedCount,
                "Rasterizer corner/edge case matches oracle and expected count");
        }

        // 8-fold symmetry around grid center (9.5, 9.5).
        const std::vector<GridPoint> symPts = CircleRasterizer::rasterize(9.5, 9.5, 6.25);
        bool symmetric = !symPts.empty();
        for (std::size_t i = 0; i < symPts.size(); ++i) {
            const int c = symPts[i].col;
            const int r = symPts[i].row;
            const GridPoint mirrors[3] = {
                GridPoint(19 - c, r),
                GridPoint(c, 19 - r),
                GridPoint(r, c)
            };
            for (int m = 0; m < 3; ++m) {
                if (!std::binary_search(symPts.begin(), symPts.end(), mirrors[m])) {
                    symmetric = false;
                }
            }
        }
        tr.check(symmetric, "Rasterizer preserves 8-fold symmetry at grid center (9.5, 9.5)");
    }

    void testLinearSolver(TestRunner& tr)
    {
        std::vector<std::vector<double> > A(3, std::vector<double>(3, 0.0));
        A[0][0] = 2.0;  A[0][1] = 1.0;  A[0][2] = -1.0;
        A[1][0] = -3.0; A[1][1] = -1.0; A[1][2] = 2.0;
        A[2][0] = -2.0; A[2][1] = 1.0;  A[2][2] = 2.0;
        std::vector<double> b(3, 0.0);
        b[0] = 8.0; b[1] = -11.0; b[2] = -3.0;
        std::vector<double> x;
        tr.check(LinearSolver::solve(A, b, x), "LinearSolver solves 3x3 system");
        if (x.size() == 3) {
            tr.checkNear(x[0], 2.0, 1e-12, "LinearSolver x[0]");
            tr.checkNear(x[1], 3.0, 1e-12, "LinearSolver x[1]");
            tr.checkNear(x[2], -1.0, 1e-12, "LinearSolver x[2]");
        }

        // Singular matrix must return false.
        A[2][0] = 4.0; A[2][1] = 2.0; A[2][2] = -2.0;
        b[2] = 16.0;
        tr.check(!LinearSolver::solve(A, b, x), "LinearSolver rejects singular system");
    }

    void testCircleFitter(TestRunner& tr)
    {
        // 12 integer grid points on circle centered at (10, 10) with radius 5.
        std::vector<Point2D> circle12;
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            for (int r = 0; r < ArticulusConfig::GRID_SIZE; ++r) {
                const int dc = c - 10;
                const int dr = r - 10;
                if (dc * dc + dr * dr == 25) {
                    circle12.push_back(Point2D(static_cast<double>(c), static_cast<double>(r)));
                }
            }
        }
        tr.check(circle12.size() == 12u, "12 integer points found on radius-5 circle");
        const CircleFitResult r12 = CircleFitter::fit(circle12);
        tr.check(r12.valid, "CircleFitter fits 12-point circle");
        tr.checkNear(r12.centerX, 10.0, 1e-9, "12-point circle centerX");
        tr.checkNear(r12.centerY, 10.0, 1e-9, "12-point circle centerY");
        tr.checkNear(r12.radius, 5.0, 1e-9, "12-point circle radius");

        // 3 non-collinear points -> exact circumcircle.
        // Triangle (1, 2), (9, 2), (5, 6): horizontal chord from x=1..9 at y=2 => center (5, 2), radius 4.
        std::vector<Point2D> tri;
        tri.push_back(Point2D(1.0, 2.0));
        tri.push_back(Point2D(9.0, 2.0));
        tri.push_back(Point2D(5.0, 6.0));
        const CircleFitResult rTri = CircleFitter::fit(tri);
        tr.check(rTri.valid, "CircleFitter fits 3-point circumcircle");
        tr.checkNear(rTri.centerX, 5.0, 1e-9, "3-point circumcircle centerX");
        tr.checkNear(rTri.centerY, 2.0, 1e-9, "3-point circumcircle centerY");
        tr.checkNear(rTri.radius, 4.0, 1e-9, "3-point circumcircle radius");

        // Reject < 3 points.
        std::vector<Point2D> few;
        tr.check(!CircleFitter::fit(few).valid && containsString(CircleFitter::fit(few).message, "at least 3"),
            "CircleFitter rejects 0 points");
        few.push_back(Point2D(1.0, 1.0));
        few.push_back(Point2D(2.0, 2.0));
        tr.check(!CircleFitter::fit(few).valid && containsString(CircleFitter::fit(few).message, "at least 3"),
            "CircleFitter rejects 2 points");

        // Reject collinear, nearly collinear, and full 20-point row.
        std::vector<Point2D> row20;
        for (int c = 0; c < ArticulusConfig::GRID_SIZE; ++c) {
            row20.push_back(Point2D(static_cast<double>(c), 5.0));
        }
        const CircleFitResult rRow = CircleFitter::fit(row20);
        tr.check(!rRow.valid && containsString(rRow.message, "collinear"), "CircleFitter rejects full row of 20");

        std::vector<Point2D> nearlyCollinear;
        nearlyCollinear.push_back(Point2D(0.0, 0.0));
        nearlyCollinear.push_back(Point2D(10.0, 0.0));
        nearlyCollinear.push_back(Point2D(5.0, 1e-6));
        const CircleFitResult rNearCol = CircleFitter::fit(nearlyCollinear);
        tr.check(!rNearCol.valid && containsString(rNearCol.message, "collinear"),
            "CircleFitter rejects nearly collinear points");

        // Reject excessively large radius (> 1000 spacings).
        std::vector<Point2D> hugeArc;
        hugeArc.push_back(Point2D(0.0, 0.0));
        hugeArc.push_back(Point2D(2.0, 0.0));
        hugeArc.push_back(Point2D(1.0, 0.0002)); // radius ~ 2500
        const CircleFitResult rHuge = CircleFitter::fit(hugeArc);
        tr.check(!rHuge.valid && containsString(rHuge.message, "1000"),
            "CircleFitter rejects radius > 1000 spacings");

        // Partial noisy arc: Gauss-Newton refinement lowers geometric SSE vs algebraic fit.
        std::vector<Point2D> arc;
        const double angles[] = { -0.45, -0.30, -0.15, 0.0, 0.15, 0.30, 0.45 };
        const double radialNoise[] = { 0.12, -0.18, 0.08, -0.10, 0.15, -0.09, 0.05 };
        for (int k = 0; k < 7; ++k) {
            const double rad = 6.0 + radialNoise[k];
            arc.push_back(Point2D(9.0 + rad * std::cos(angles[k]), 9.0 + rad * std::sin(angles[k])));
        }
        const CircleFitResult rArc = CircleFitter::fit(arc);
        tr.check(rArc.valid, "CircleFitter fits noisy partial arc");
        tr.check(rArc.geometricSse < rArc.algebraicGeometricSse,
            "CircleFitter Gauss-Newton lowers geometric SSE compared with algebraic fit");
    }

    std::vector<Point2D> sampleEllipse(
        double cx, double cy, double rx, double ry, double theta,
        int count, double startAngle = 0.0, double sweep = 2.0 * ArticulusConfig::PI)
    {
        std::vector<Point2D> pts;
        const double cosT = std::cos(theta);
        const double sinT = std::sin(theta);
        for (int i = 0; i < count; ++i) {
            const double t = startAngle + (sweep * static_cast<double>(i)) / static_cast<double>(count);
            const double lx = rx * std::cos(t);
            const double ly = ry * std::sin(t);
            pts.push_back(Point2D(cx + lx * cosT - ly * sinT, cy + lx * sinT + ly * cosT));
        }
        return pts;
    }

    void testEllipseFitter(TestRunner& tr)
    {
        // Horizontal ellipse.
        const std::vector<Point2D> horiz = sampleEllipse(9.5, 9.5, 6.0, 3.0, 0.0, 12);
        const EllipseFitResult eH = EllipseFitter::fit(horiz);
        tr.check(eH.valid, "EllipseFitter fits horizontal ellipse");
        tr.checkNear(eH.centerX, 9.5, 1e-8, "Horizontal ellipse centerX");
        tr.checkNear(eH.centerY, 9.5, 1e-8, "Horizontal ellipse centerY");
        tr.checkNear(eH.radiusX, 6.0, 1e-8, "Horizontal ellipse major radius");
        tr.checkNear(eH.radiusY, 3.0, 1e-8, "Horizontal ellipse minor radius");
        tr.check(maxEllipseImplicitResidual(horiz, eH) < 1e-8, "Horizontal ellipse residual");

        // Vertical ellipse.
        const std::vector<Point2D> vert = sampleEllipse(8.0, 11.0, 7.0, 2.5, ArticulusConfig::PI * 0.5, 12);
        const EllipseFitResult eV = EllipseFitter::fit(vert);
        tr.check(eV.valid, "EllipseFitter fits vertical ellipse");
        tr.checkNear(eV.radiusX, 7.0, 1e-8, "Vertical ellipse major radius");
        tr.checkNear(eV.radiusY, 2.5, 1e-8, "Vertical ellipse minor radius");
        tr.check(maxEllipseImplicitResidual(vert, eV) < 1e-8, "Vertical ellipse residual");

        // Rotated ellipse (35 degrees).
        const double rotAngle = 35.0 * ArticulusConfig::PI / 180.0;
        const std::vector<Point2D> rot = sampleEllipse(9.5, 9.5, 7.0, 3.0, rotAngle, 14);
        const EllipseFitResult eR = EllipseFitter::fit(rot);
        tr.check(eR.valid, "EllipseFitter fits rotated ellipse");
        tr.checkNear(eR.radiusX, 7.0, 1e-8, "Rotated ellipse major radius");
        tr.checkNear(eR.radiusY, 3.0, 1e-8, "Rotated ellipse minor radius");
        tr.check(maxEllipseImplicitResidual(rot, eR) < 1e-8, "Rotated ellipse residual");

        // Nearly circular ellipse.
        const std::vector<Point2D> nearCirc = sampleEllipse(9.0, 9.0, 5.05, 5.0, 0.35, 12);
        const EllipseFitResult eNC = EllipseFitter::fit(nearCirc);
        tr.check(eNC.valid, "EllipseFitter fits nearly circular ellipse");
        tr.checkNear(eNC.radiusX, 5.05, 1e-8, "Nearly circular major radius");
        tr.checkNear(eNC.radiusY, 5.0, 1e-8, "Nearly circular minor radius");

        // Poorly distributed points (5 points along a narrow 45-degree arc).
        const std::vector<Point2D> shortArc = sampleEllipse(9.5, 9.5, 6.0, 3.0, 0.4, 5, 0.1, 0.8);
        const EllipseFitResult eArc = EllipseFitter::fit(shortArc);
        tr.check(eArc.valid && maxEllipseImplicitResidual(shortArc, eArc) < 1e-6,
            "EllipseFitter fits 5-point short arc without crash");

        // Reject fewer than 5 points.
        std::vector<Point2D> fourPts(horiz.begin(), horiz.begin() + 4);
        const EllipseFitResult eFew = EllipseFitter::fit(fourPts);
        tr.check(!eFew.valid && containsString(eFew.message, "at least 5"),
            "EllipseFitter rejects fewer than 5 points");

        // Reject collinear points.
        std::vector<Point2D> col5;
        for (int i = 0; i < 5; ++i) {
            col5.push_back(Point2D(static_cast<double>(i), 2.0 * static_cast<double>(i)));
        }
        const EllipseFitResult eCol = EllipseFitter::fit(col5);
        tr.check(!eCol.valid && containsString(eCol.message, "collinear"),
            "EllipseFitter rejects 5 collinear points");

        // Reject 4 points on a line + 1 point off the line (degenerate conic, 4ac - b^2 <= 0).
        std::vector<Point2D> linePlusOne;
        linePlusOne.push_back(Point2D(0.0, 0.0));
        linePlusOne.push_back(Point2D(1.0, 0.0));
        linePlusOne.push_back(Point2D(2.0, 0.0));
        linePlusOne.push_back(Point2D(3.0, 0.0));
        linePlusOne.push_back(Point2D(1.0, 1.0));
        const EllipseFitResult eDeg = EllipseFitter::fit(linePlusOne);
        tr.check(!eDeg.valid, "EllipseFitter rejects 4-collinear + 1 degenerate configuration");
    }
}

int main()
{
    TestRunner tr;
    testGridMapper(tr);
    testGridModel(tr);
    testCircleRasterizer(tr);
    testLinearSolver(tr);
    testCircleFitter(tr);
    testEllipseFitter(tr);

    std::cout << "Tests complete: " << tr.passed << " passed, " << tr.failed << " failed." << std::endl;
    return (tr.failed == 0) ? 0 : 1;
}
