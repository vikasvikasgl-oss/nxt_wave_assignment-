# Algorithms and Mathematical Derivations

This document explains the geometric representations, algorithms, numerical stability measures, and time/space complexities used across `Common/`.

---

## 1. Coordinate Spaces and `GridMapper`

The application separates **canvas pixel space** (origin at top-left, `+x` right, `+y` down) from **logical grid space** (20x20 lattice of points at integer coordinates $(i, j) \in \{0, \dots, 19\}^2$ with unit spacing $1$).

Given window dimensions $(W, H)$ with $W > 0, H > 0$:
$$s = \frac{\min(W, H)}{21}, \qquad o_x = \frac{W - 19s}{2}, \qquad o_y = \frac{H - 19s}{2}.$$

- **Grid $\to$ Canvas:** $(p_x, p_y) = (o_x + g_x s,\; o_y + g_y s)$.
- **Canvas $\to$ Grid:** $(g_x, g_y) = \left(\frac{p_x - o_x}{s},\; \frac{p_y - o_y}{s}\right)$ (stored as `double` without snapping).
- **Nearest-Point Picking (`pickGridPoint`):** Rounds $(g_x, g_y)$ to the nearest integer indices $(c, r) = (\lfloor g_x + 0.5 \rfloor, \lfloor g_y + 0.5 \rfloor)$, checks $0 \le c, r \le 19$, and accepts the click only if the Euclidean pixel distance from $(p_x, p_y)$ to $(o_x + cs, o_y + rs)$ is at most $0.5\,s$.

**Complexity:** $O(1)$ time and $O(1)$ space. Resizing to zero width or height is ignored to protect against division by zero when minimizing the window.

---

## 2. Circle Rasterization (`CircleRasterizer`)

### Closed-Cell Nearest-Neighbor Rule
Each grid point $(i, j)$ owns the closed unit square cell:
$$C_{i,j} = [i - 0.5,\, i + 0.5] \times [j - 0.5,\, j + 0.5].$$
Point $(i, j)$ is highlighted if and only if the circle $\{(x, y) : (x - c_x)^2 + (y - c_y)^2 = R^2\}$ intersects $C_{i,j}$. (Equivalently, every point on $C_{i,j}$ is closer to $(i, j)$ in $L_\infty$ than to any other lattice point, so $(i, j)$ is the Voronoi nearest neighbor of the cell.)

### $O(N + k)$ Column-Sweep Algorithm
For $R \le 0$ or non-finite inputs, the result is empty. Otherwise, for each column $i \in \{0, \dots, 19\}$:
1. Clip the column strip $[i - 0.5,\, i + 0.5]$ against the circle's horizontal bounds $[c_x - R,\, c_x + R]$ to obtain $[lo, hi]$. Skip if $lo > hi$.
2. Compute minimum and maximum horizontal distances from $c_x$ on $[lo, hi]$:
   $$m = \begin{cases} 0 & \text{if } c_x \in [lo, hi], \\ \min(|lo - c_x|, |hi - c_x|) & \text{otherwise}, \end{cases} \qquad M = \max(|lo - c_x|, |hi - c_x|).$$
3. By continuity of $y_{\pm}(x) = c_y \pm \sqrt{R^2 - (x - c_x)^2}$ over $[lo, hi]$, let:
   $$h_{\max} = \sqrt{\max(R^2 - m^2, 0)}, \qquad h_{\min} = \sqrt{\max(R^2 - M^2, 0)}.$$
   The upper and lower arcs sweep the exact vertical intervals:
   $$I_{\text{upper}} = [c_y - h_{\max},\, c_y - h_{\min}], \qquad I_{\text{lower}} = [c_y + h_{\min},\, c_y + h_{\max}].$$
4. A row cell $[j - 0.5, j + 0.5]$ intersects $[y_{\text{lo}}, y_{\text{hi}}]$ iff $j \in [\lceil y_{\text{lo}} - 0.5 \rceil,\, \lfloor y_{\text{hi}} + 0.5 \rfloor]$, clipped to $[0, 19]$. When $h_{\min} = 0$, the lower row range is clamped past `upperEnd` so no point is emitted twice.

**Complexity:** $O(N + k)$ time where $N = 20$ columns and $k$ is the number of highlighted points.

### Brute-Force Reference Oracle
For unit testing, `rasterizeBruteForce` tests every cell $C_{i,j}$ in $O(N^2)$ time: let $d_{\min}$ be the distance from $(c_x, c_y)$ to the clamped nearest point in $C_{i,j}$ and $d_{\max}$ the distance to the farthest corner of $C_{i,j}$. By connectedness of $C_{i,j}$, the circle intersects $C_{i,j}$ iff $d_{\min}^2 \le R^2 \le d_{\max}^2$.

---

## 3. Inner and Outer Bounding Circles

In Problem 1, after rasterizing $(c_x, c_y, R)$ into highlighted grid points, all highlighted points and $(c_x, c_y)$ are mapped to canvas pixels. Using the exact unsnapped center $(p_{cx}, p_{cy})$:
$$r_{\text{inner}} = \min_{(i,j) \in H} \|P_{i,j} - P_c\|_2, \qquad r_{\text{outer}} = \max_{(i,j) \in H} \|P_{i,j} - P_c\|_2.$$
If $H = \emptyset$ (zero radius or circle outside the grid), no red bounding circles are drawn and a status message is shown.

---

## 4. Linear System & 3x3 Eigensolver (`LinearSolver`)

- **`LinearSolver::solve`:** Dense Gaussian elimination with partial pivoting ($O(n^3)$). At step $k$, it selects the row $p \ge k$ maximizing $|A_{p,k}|$ and aborts if $|A_{p,k}| \le 10^{-12}$ or any entry is non-finite.
- **`LinearSolver::solve3x3Eigen`:** Computes the characteristic polynomial $\det(\lambda I - M) = \lambda^3 + a_2\lambda^2 + a_1\lambda + a_0 = 0$, reduces it to the depressed cubic $t^3 + pt + q = 0$, extracts real roots via Vieta's trigonometric formula (or Cardano when discriminant $> 0$), polishes roots with Newton steps, and computes each eigenvector as the normalized cross-product of the two best-conditioned rows of $M - \lambda I$ (with orthogonal fallback for rank $\le 1$).

---

## 5. Best-Fit Circle (`CircleFitter`)

Given $M$ selected points $\{(x_i, y_i)\}$ in grid space:
1. **Input & Collinearity Validation:** Reject if $M < 3$ or non-finite. Compute centroid $(\bar{x}, \bar{y})$ and $2\times 2$ covariance eigenvalues $\lambda_{\max} \ge \lambda_{\min}$. Reject if $\lambda_{\max} \le 10^{-12}$ or $\lambda_{\min} \le 10^{-9}\lambda_{\max}$ (coincident or collinear points).
2. **Algebraic Initialization:** In centroid-relative coordinates $u_i = x_i - \bar{x},\; v_i = y_i - \bar{y}$, fit $u^2 + v^2 + Au + Bv + C = 0$ by forming the $3\times 3$ normal equations $X^T X [A, B, C]^T = X^T y$ with row $[u_i, v_i, 1]$ and $y_i = -(u_i^2 + v_i^2)$, solved via `LinearSolver::solve`. Recover:
   $$a = \bar{x} - \frac{A}{2}, \qquad b = \bar{y} - \frac{B}{2}, \qquad r = \sqrt{\frac{A^2 + B^2}{4} - C}.$$
3. **Gauss-Newton Geometric Refinement:** Minimize $\sum_{i=1}^M (d_i - r)^2$ where $d_i = \sqrt{(x_i - a)^2 + (y_i - b)^2}$. For each point with $d_i \ge 10^{-12}$, the residual and Jacobian row are:
   $$f_i = d_i - r, \qquad J_i = \left[-\frac{x_i - a}{d_i},\; -\frac{y_i - b}{d_i},\; -1\right].$$
   Solve $(J^T J)\,\Delta = -J^T f$ with `LinearSolver::solve` for up to $20$ iterations, stopping early when $\|\Delta\|_2 < 10^{-10}$. Keep the refined circle only if its geometric SSE is strictly lower than the algebraic fit's geometric SSE.
4. **Post-Fit Bounds:** Reject non-finite values, $r \le 0$, or $r > 1000$ grid spacings.

**Complexity:** $O(M \cdot K)$ with $M \le 400$ and $K \le 20$.

---

## 6. Best-Fit Ellipse (`EllipseFitter`, Extra Credit)

Given $M \ge 5$ non-collinear points in grid space:
1. **Normalization:** Shift by centroid $(\bar{x}, \bar{y})$ and scale by RMS distance $s = \sqrt{\frac{1}{M}\sum ((x_i-\bar{x})^2 + (y_i-\bar{y})^2)}$ so $(u_i, v_i)$ are $O(1)$.
2. **Split Conic Design Matrices (Halir-Flusser form of $4ac - b^2 = 1$):**
   For conic $a u^2 + b uv + c v^2 + d u + e v + f = 0$, split $\mathbf{a}_1 = [a, b, c]^T$ and $\mathbf{a}_2 = [d, e, f]^T$. Form mean scatter matrices $S_1 = \frac{1}{M}D_1^T D_1$, $S_2 = \frac{1}{M}D_1^T D_2$, $S_3 = \frac{1}{M}D_2^T D_2$ where row $i$ of $D_1$ is $[u_i^2, u_i v_i, v_i^2]$ and of $D_2$ is $[u_i, v_i, 1]$.
3. **Schur Complement & Reduced $3\times 3$ Eigenproblem:**
   Solve $S_3 T = -S_2^T$ via `LinearSolver::solve` (rejecting singular $S_3$). Form $M_{\text{sym}} = S_1 + S_2 T$ and $M = C_1^{-1} M_{\text{sym}}$, where $C_1 = \begin{pmatrix} 0 & 0 & 2 \\ 0 & -1 & 0 \\ 2 & 0 & 0 \end{pmatrix}$ enforces $4ac - b^2 = 1$.
4. **Eigensolver & Geometric Conversion:** Solve $M\mathbf{a}_1 = \lambda \mathbf{a}_1$ via `LinearSolver::solve3x3Eigen`, select the eigenvector with $4ac - b^2 > 10^{-12}$ minimizing $\mathbf{a}_1^T M_{\text{sym}} \mathbf{a}_1$, and recover $\mathbf{a}_2 = T \mathbf{a}_1$. Center in normalized space is:
   $$u_c = \frac{2cd - be}{b^2 - 4ac}, \qquad v_c = \frac{2ae - bd}{b^2 - 4ac}.$$
   With $f_c = a u_c^2 + b u_c v_c + c v_c^2 + d u_c + e v_c + f$ (after orienting $a > 0$), compute quadratic eigenvalues $\lambda_{1,2} = \frac{1}{2}\left((a+c) \pm \sqrt{(a-c)^2 + b^2}\right)$, semi-axes $r_x = s\sqrt{-f_c / \lambda_1}$, $r_y = s\sqrt{-f_c / \lambda_2}$, and rotation $\theta = \frac{1}{2}\operatorname{atan2}(b, a - c)$ (canonicalized so $r_x \ge r_y$). Reject non-ellipses or semi-axes exceeding $1000$ grid spacings.

**Complexity:** $O(M)$ to accumulate scatter matrices plus $O(1)$ for the $3\times 3$ linear and eigen solves.
