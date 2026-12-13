# Articulus Software Engineer C++ Coding Assignment

**Candidate:** VIKAS G L  
**Target Platform:** Windows (Win32 / x86), Visual Studio 2013 (`v120` toolset)  
**Verification Environment Note:** Authored and verified on Windows 11 (`10.0.26300.0`). Core and unit tests (`Tests.exe`: **89 passed, 0 failed**) plus Win32 GLUT builds of both GUI targets compiled with **0 warnings** under `MinGW GCC 6.3.0` (`-std=c++11 -Wall -Wextra -Werror`). Visual Studio / MSBuild (`v120`) compilation, interactive keyboard/GUI checks, and real screenshots remain **NOT VERIFIED** here because Visual Studio / MSBuild VC++ toolsets are not installed on this machine (see [docs/TESTING.md](docs/TESTING.md)).

---

## Folder Structure

- `Articulus.sln` — Visual Studio 2013 solution containing all three projects (`Debug|Win32` and `Release|Win32`).
- `glut/` — Supplied 32-bit GLUT header and binaries (`glut.h`, `glut32.lib`, `glut32.dll`).
- `Common/` — Shared configuration (`Config.h`), OpenGL-free geometry/math core (`GeometryTypes.h`, `GridMapper`, `GridModel`, `CircleRasterizer`, `LinearSolver`, `CircleFitter`, `EllipseFitter`), and extended GLUT wrapper (`Canvas`).
- `Problem1_CircleRasterization/` — Problem 1 executable (`MyCanvas` + `main.cpp`).
- `Problem2_BestFitCircle/` — Problem 2 executable including extra-credit ellipse fitting (`MyCanvas` + `main.cpp`).
- `Tests/` — Standalone OpenGL-free console unit test suite (`main.cpp`).
- `docs/` — Algorithm derivations ([ALGORITHMS.md](docs/ALGORITHMS.md)), test matrix & manual GUI checklist ([TESTING.md](docs/TESTING.md)), and `screenshots/` directory.

---

## Dependencies

- Standard C++11 library (VS 2013 `v120`-compatible subset; no `constexpr`, `noexcept`, or C++14 features).
- Supplied 32-bit GLUT (`glut/glut.h`, `glut/glut32.lib`, `glut/glut32.dll`) and Windows OpenGL/GLU (`opengl32.lib`, `glu32.lib`, linked via `glut.h`/toolchain).
- **No third-party libraries** are used anywhere in the solution.

---

## Build and Run Instructions

All project files keep `<PlatformToolset>v120</PlatformToolset>` and use relative paths only (`..\Common`, `..\glut`), targeting **Win32** (required because `glut32.lib` and `glut32.dll` are 32-bit). Each GUI project copies `..\glut\glut32.dll` into `$(OutDir)` via a post-build step.

### Option 1: Visual Studio 2013 (Native `v120`)
1. Open `Articulus.sln`.
2. Select configuration `Release` (or `Debug`) and platform `Win32`.
3. Build Solution (`Ctrl+Shift+B`).

### Option 2: Command Line (Developer Command Prompt for Visual Studio)
If Visual Studio 2013 (`v120`) is installed:
```bat
msbuild Articulus.sln /p:Configuration=Release /p:Platform=Win32
```

If using a newer Visual Studio (e.g., VS 2019 `v142` or VS 2022 `v143`) without the `v120` toolset installed, override the toolset at build time without modifying the project files:
```bat
msbuild Articulus.sln /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143
```
*(Or in Visual Studio IDE: right-click the solution -> Retarget solution, keeping `v120` in clean source control if submitting for VS 2013.)*

### Running the Binaries
From `Release\` (or `Debug\`):
```bat
Tests.exe
Problem1_CircleRasterization.exe
Problem2_BestFitCircle.exe
```

---

## Controls

### Problem 1 (`Problem1_CircleRasterization.exe`)
- **Left Mouse Button Down:** Clears any previous result and sets the exact, unsnapped circle center at the cursor position.
- **Left Mouse Drag:** Updates the circle radius in real time and previews the dark blue circle.
- **Left Mouse Button Up:** Rasterizes the circle onto the 20x20 grid, highlights the nearest-neighbor grid points in blue, and draws the original circle (thick dark blue) plus the inner and outer bounding circles (thin red).
- **ESC:** Exits the application.

### Problem 2 (`Problem2_BestFitCircle.exe`)
- **Left Mouse Button Down:** Toggles the clicked grid point (within `0.5 * spacing` of its center) between gray (unselected) and blue (selected), clearing any previously displayed fit.
- **`G` or `g`:** Computes and draws the geometric best-fit circle (red) through the selected points.
- **`E` or `e` (Extra Credit):** Computes and draws the direct least-squares best-fit ellipse (dark green) through the selected points.
- **`C` or `c`:** Clears all selected points and any fitted curve, returning the grid to its initial state.
- **ESC:** Exits the application.

---

## Algorithm Summary

- **Coordinate Separation (`GridMapper`):** Canvas pixels and logical `20 x 20` grid space (`[0, 19]^2`) are strictly separated. Uniform spacing `s = min(width, height) / 21` and centered origins `ox = (width - 19s) / 2`, `oy = (height - 19s) / 2` preserve square aspect ratio across any window resize.
- **Circle Rasterization (`CircleRasterizer`):** Uses the closed-cell nearest-neighbor criterion (a grid point `(i, j)` owns `[i - 0.5, i + 0.5] x [j - 0.5, j + 0.5]` and is highlighted iff the circle intersects that closed cell). Computed in `O(N + k)` via an analytical column sweep and cross-checked in `Tests` against an `O(N^2)` closed-cell distance oracle.
- **Best-Fit Circle (`CircleFitter` + `LinearSolver`):** Shifts points to their centroid, solves the 3x3 algebraic normal equations via Gaussian elimination with partial pivoting, then refines `(cx, cy, r)` using up to 20 Gauss-Newton iterations on geometric residuals `d_i - r`. Collinear, sparse (`< 3`), singular, non-positive, or unbounded (`r > 1000`) inputs are rejected with explicit diagnostic messages.
- **Best-Fit Ellipse (`EllipseFitter`, Extra Credit):** Uses the numerically stable split conic formulation (`4ac - b^2 = 1`) on centroid/RMS-normalized coordinates, eliminates the linear parameters `[d, e, f]` via `LinearSolver`, solves the resulting 3x3 eigenproblem analytically via depressed cubic roots + row cross-product nullvectors, and extracts `(cx, cy, rx, ry, angle)`.

Detailed equations and complexity analyses are in [docs/ALGORITHMS.md](docs/ALGORITHMS.md).

---

## Deliberate Design Interpretations

1. **Nearest-Neighbor Rule:** Closed unit cell intersection (`[i - 0.5, i + 0.5] x [j - 0.5, j + 0.5]`), matching the assignment sample image (`52` highlighted points).
2. **Inner & Outer Circles:** Centered at the exact unsnapped user center; radii equal the minimum and maximum canvas distances from the center to the highlighted grid points. If no point is highlighted (`R = 0` or circle misses the grid), no red bounding circles are drawn.
3. **Visual Styling:** Unselected points `(190, 190, 190)`, selected points `(0, 0, 255)`, size `10 px`; Problem 1 user circle `(0, 0, 139)` width `4.0 px` (shown both during drag preview and after release); inner/outer circles `(255, 0, 0)` width `1.5 px`; Problem 2 fitted circle `(255, 0, 0)` width `2.0 px`; Problem 2 fitted ellipse `(0, 128, 0)` width `2.0 px`.
4. **Best-Fit Metric:** Minimizes the sum of squared geometric (orthogonal point-to-circle) distances, rather than purely algebraic residuals.
5. **Stale Result Prevention:** Any point toggle or `C`/`c` press in Problem 2 clears the previous fitted circle or ellipse immediately.
6. **Error Reporting:** Invalid inputs never crash; clear status messages are printed to the console and rendered on screen with GLUT bitmap text (`GLUT_BITMAP_HELVETICA_12`).
7. **Core / UI Decoupling:** `GridModel`, `GridMapper`, `CircleRasterizer`, `CircleFitter`, `LinearSolver`, and `EllipseFitter` contain zero OpenGL/GLUT dependencies and are independently unit-tested in `Tests/`.

---

## Known Limitations

- **Win32 GLUT Dependency:** `glut32.lib` and `glut32.dll` are 32-bit x86 binaries; `x64` builds are intentionally unsupported.
- **Local Verification Status:** C++11 core compilation (`-Wall -Wextra -Werror`, 0 warnings) and all `89` unit tests in `Tests.exe` passed under `MinGW GCC 6.3.0` (`mingw32`). Visual Studio (`v120`) MSBuild compilation, interactive GUI checks, and screenshots remain `NOT VERIFIED` locally; see [docs/TESTING.md](docs/TESTING.md).
