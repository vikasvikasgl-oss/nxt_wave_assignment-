# Testing Report and Verification Matrix

## Verification Environment Notice

This solution was authored on **Windows 11 (`10.0.26300.0`)**.
- **Verified with `MinGW.org GCC-6.3.0-1` (`mingw32`, `-std=c++11 -Wall -Wextra -Werror`)**:
  - `Tests.exe` compiled with 0 warnings and passed **89 / 89** assertions (`Tests complete: 89 passed, 0 failed.`).
  - `Problem1_CircleRasterization.exe` and `Problem2_BestFitCircle.exe` compiled with 0 warnings on project source files and linked against `glut32.dll`, `-lopengl32`, `-lglu32`.
  - Problem 1 launched and processed left-button down/up events, logging zero-radius and off-grid messages to stdout.
- **Still `NOT VERIFIED` locally**:
  - Visual Studio 2013 (`v120`) / MSBuild compilation (no Visual Studio or VC++ Build Tools installed on this machine).
  - Interactive GUI rendering, keyboard shortcuts (`G`, `E`, `C`, `ESC`), window resize, and real unobscured screenshots (automated window capture was occluded by the active IDE window).

---

## Automated Unit Tests (`Tests/main.cpp`)

All assertions below ran in `Tests.exe` built with `g++ -std=c++11 -Wall -Wextra -Werror -O2 -static-libgcc -static-libstdc++`:

| Test Case | Expected Result | Actual Result | Status |
| :--- | :--- | :--- | :--- |
| `GridMapper` round-trip (`400x400`) | `gridToCanvas(canvasToGrid(p)) == p` within `1e-11` | Passed (all 20 X/Y assertions within `1e-11`) | `PASS` |
| `GridMapper` nearest-point pick & margin rejection | Hits within `0.5*s`, misses outside `0.5*s` & margins | Passed | `PASS` |
| `GridMapper` non-square resize (`840x420`) & `0x0` guard | Uniform `s = 20`, `0x0` ignored safely | Passed | `PASS` |
| `GridModel` toggle, count, bounds, clear | Safe out-of-bounds, accurate toggle & clear | Passed | `PASS` |
| `CircleRasterizer` sweep vs brute-force oracle (`20,000` random circles) | `0` mismatches across inside/outside/tiny/large circles | Passed (`0` mismatches) | `PASS` |
| `CircleRasterizer` invalid inputs (`R=0`, `R<0`, `NaN`, `Inf`, outside grid) | Empty vector, no crash | Passed | `PASS` |
| `CircleRasterizer` corner/boundary & sample (`(9.5, 9.5, 5.0)`) | Exact oracle match (`52` points for sample circle) | Passed | `PASS` |
| `CircleRasterizer` 8-fold symmetry around `(9.5, 9.5)` | All reflections present in output | Passed | `PASS` |
| `LinearSolver` 3x3 solve & singular matrix rejection | Exact solution `(2, 3, -1)`, singular returns `false` | Passed | `PASS` |
| `CircleFitter` 12 grid points on `r=5` circle at `(10, 10)` | `(10, 10, 5)` within `1e-9` | Passed | `PASS` |
| `CircleFitter` 3 non-collinear points circumcircle | `(5, 2, 4)` within `1e-9` | Passed | `PASS` |
| `CircleFitter` rejection (`<3` pts, collinear, nearly collinear, 20-pt row, `r>1000`) | Rejected with specific diagnostic message | Passed | `PASS` |
| `CircleFitter` partial noisy arc refinement | `geometricSse < algebraicGeometricSse` | Passed | `PASS` |
| `EllipseFitter` horizontal, vertical, rotated (`35 deg`), nearly circular | Center, semi-axes, implicit residual `< 1e-8` | Passed | `PASS` |
| `EllipseFitter` poorly distributed 5-pt short arc | Valid fit without crash (`residual < 1e-6`) | Passed | `PASS` |
| `EllipseFitter` rejection (`<5` pts, collinear, 4-collinear + 1 degenerate) | Rejected cleanly with message | Passed | `PASS` |

---

## Visual Studio (`v120`) & Manual GUI Verification Checklist

| Check | Steps & Expected Result | Status |
| :--- | :--- | :--- |
| **MSVC (`v120`) Build & DLL Copy** | Build `Articulus.sln` (`Debug\|Win32` & `Release\|Win32`); verify 0 warnings at `/W4` and `glut32.dll` copied next to `.exe`. | `NOT VERIFIED` |
| **Problem 1 Initial Grid** | Launch `Problem1_CircleRasterization.exe`. Verify 400 gray points `(190,190,190)` on white background. Save `docs/screenshots/p1_initial_grid.png`. | `NOT VERIFIED` |
| **Problem 1 Unsnapped Drag & Release** | Press left button between grid points, drag outward (verify thick dark blue preview updates smoothly), release. Verify blue highlighted points, thick dark blue original circle, and two thin red inner/outer circles. Save `docs/screenshots/p1_result.png`. | `NOT VERIFIED` |
| **Problem 1 Reset & Edge Cases** | Drag a second circle (previous state resets); test small, large, off-grid, and zero-radius click (status message on screen + console, no crash). | Partially verified (stdout logged zero-radius & miss; visual rendering `NOT VERIFIED`) |
| **Problem 2 Toggle, `G`, `C`** | Launch `Problem2_BestFitCircle.exe`. Click grid points to toggle blue/gray (verify no double-toggle on release). Save `docs/screenshots/p2_selection.png`. Press `G` to display red fitted circle (`docs/screenshots/p2_fitted_circle.png`). Toggle one more point (fitted circle clears). Press `C` to reset all points. | `NOT VERIFIED` |
| **Problem 2 Invalid Inputs** | Press `G` with 0, 1, 2 points and with collinear points; verify clear on-screen + console status message and no crash. | `NOT VERIFIED` |
| **Problem 2 Extra Credit (`E`)** | Select >= 5 non-collinear points forming an ellipse and press `E`; verify dark green rotated ellipse (`docs/screenshots/p2_fitted_ellipse.png`). Test `< 5` and collinear points with `E`. Verify `G` still fits circles without regression. | `NOT VERIFIED` |
| **Window Resize & `ESC`** | Resize both windows to wide/tall aspect ratios and minimize/restore; verify grid stays centered and square, and `ESC` exits cleanly. | `NOT VERIFIED` |
