# Algorithm Explanation

## Shared foundation

- **`GridModel`** (`Common/`) owns the 20×20 (400-point) grid: for each
  point it stores its logical `(row, col)`, its pixel `(x, y)`, and a
  `selected` flag. `GridModel::build(width, height)` computes pixel
  positions via `CoordinateMapper`, keeping the grid centered with a 10%
  margin on each side.
- **`CoordinateMapper`** (`Common/`) converts between the grid's logical
  row/column space and canvas pixel space. It's kept separate from
  `GridModel` specifically because Problem 1's circle center is stored
  in *exact pixel coordinates* (never snapped to the grid), so the two
  coordinate systems have to coexist and be converted between
  cleanly — that conversion lives in one place.
- **`GeometryUtils`** (`Common/`) has the small, shared math: Euclidean
  distance, "find nearest grid point to a pixel, or -1 if nothing is
  close enough", and a collinearity test.

## Problem 1 — Circle Rasterization

**Grid generation / coordinate mapping / radius calculation:** standard
— see `GridModel`/`CoordinateMapper` above, and the Euclidean distance
formula for the live radius during the drag (`MyCanvas::onMouseMotion`).

**Nearest-point selection strategy (the part the assignment leaves
open):** `CircleRasterizer::rasterize()` sweeps the circle's
circumference by **angle**, not by thresholding every point's distance
error independently:

1. The circumference is divided into `N` angular sectors, where `N` is
   chosen so each sector spans roughly one grid-spacing of arc length
   (`N = round(2·π·r / avgSpacing)`, clamped to `[8, 360]`).
2. For every grid point, compute its angle from the circle's center and
   its radial error `e = |distance_to_center - r|`.
3. Each point is assigned to the one sector its angle falls in; within
   a sector, only the point with the *smallest* `e` survives as that
   sector's candidate.
4. A sector's candidate is kept only if its error is within roughly one
   grid-spacing of the ideal circumference (so a circle much larger or
   smaller than the whole grid doesn't force a bad match); otherwise
   that sector is simply left empty.
5. Duplicate indices (two sectors can legitimately pick the same
   nearby point for a small circle) are removed.

Sweeping by angle, rather than a single global error threshold, is what
avoids both failure modes called out in the assignment: picking *every*
point "close enough" (over-selection), and gaps around the
circumference where no single point happens to be close in isolation
but one sector's best point still represents that arc well.

**Inner/outer circle:** once the representative points are chosen, the
inner radius is the *minimum* distance from the center among them, and
the outer radius is the *maximum* — both as specified in the
assignment.

**Reset / empty selection:** a new mouse-down always clears the
previous circle, grid highlighting, and fit result before starting a
new drag. A released drag with `radius <= 0` (a click with no
movement) is handled explicitly and draws nothing, rather than passing
a zero/negative radius into the rasterizer.

## Problem 2 — Best-Fit Circle

**Point selection:** `GeometryUtils::findNearestPoint` finds the
closest grid point to a click and only accepts it if it's within half a
grid-spacing — a click far from every point selects nothing, per the
assignment.

**Circle fit — Algebraic Least-Squares (Kåsa's method), exactly as
recommended:**

Starting from the circle equation `(x-a)² + (y-b)² = r²`, expand and
collect into the linear form `x² + y² + Ax + By + C = 0`. For each
selected point, this gives one linear equation in the unknowns
`A, B, C`. Minimizing the sum of squared residuals over all selected
points and setting the partial derivatives to zero gives the 3×3
normal-equation system:

```
Sxx·A + Sxy·B + Sx·C = -Sx3
Sxy·A + Syy·B + Sy·C = -Sy3
Sx·A  + Sy·B  + n·C  = -S2
```

where `Sxx = Σx²`, `Sxy = Σxy`, `Sx3 = Σx·(x²+y²)`, `S2 = Σ(x²+y²)`,
etc. This is solved with Gaussian elimination and partial pivoting
(`CircleFitter::solve3x3`), then:

```
a = -A/2,  b = -B/2,  r = sqrt(A²/4 + B²/4 - C)
```

**Numerical note (found during testing, and fixed):** the matrix above
mixes terms on wildly different scales — `Sxx` can be ~10⁵–10⁸ while
`Sx`/`n` are ~10²–10¹ for points spread across a few hundred pixels.
An early version of this solver used `float` arithmetic with a fixed
*absolute* pivot tolerance, which occasionally misreported a
perfectly well-posed fit as "degenerate" purely from rounding error.
The fix (also applied to the ellipse fit below) is to accumulate and
solve in `double`, and to treat a pivot as "singular" only once it has
collapsed to a tiny *fraction* of the largest entry in the system, not
against a fixed absolute number. This was caught by generating a known
rotated ellipse's points on the actual 20×20 pixel grid and confirming
the fit recovered the right center/axes/rotation (see Testing Report).

**Invalid-input handling:**

| Condition | Handling |
|---|---|
| 0 or 1 or 2 selected points | `Status::NotEnoughPoints` — printed, nothing drawn. |
| 3+ points, but collinear (or otherwise singular) | Gaussian elimination detects the singular system → `Status::DegenerateFit`. |
| Repeated/duplicate points | Same singular-system path → `Status::DegenerateFit`. |
| Fit succeeds but `radius² ≤ 0` or a non-finite result | `Status::InvalidResult` (defensive; not expected to trigger for a real fit, but checked). |
| Valid, well-posed points | `Status::Success`, circle drawn. |

## Extra credit — Best-Fit Ellipse

**Method:** a linear least-squares fit of the general conic

```
A·x² + B·xy + C·y² + D·x + E·y = 1
```

i.e. the conic `a·x² + b·xy + c·y² + d·x + e·y + f = 0` with its scale
fixed by setting `f = -1`. This turns the fit into a plain 5-unknown
linear least-squares problem (`EllipseFitter::fit`), avoiding the
generalized eigenvalue solver that a fully constrained (Fitzgibbon-style)
direct ellipse fit would need — which would mean hand-rolling a
general eigensolver, a much larger and more failure-prone piece of
"third-party-library-free" numerical code for an optional task.

**Known limitation of this simplification:** a true conic that passes
very close to the coordinate origin (`f ≈ 0`) can't be represented by
`f = -1` and will fit poorly. For points picked on the on-screen 20×20
grid (always comfortably away from pixel `(0,0)`), this is not a
practical concern, but it's a real trade-off worth documenting rather
than hiding.

**Recovering center / axes / rotation:** once `A..E` are fit,
`discriminant = B² - 4AC` must be negative for the conic to actually be
an ellipse (otherwise `Status::NotAnEllipse`). Using the half-coefficient
form `a, b=B/2, c, d=D/2, e=E/2, f=-1`:

- **Center** solves the 2×2 linear system `[a b; b c]·[x0,y0] = [-d,-e]`.
- **Semi-axes and rotation** come from the closed-form eigendecomposition
  of the symmetric 2×2 matrix `[[a,b],[b,c]]` (solved directly with the
  standard 2×2 symmetric-eigenvalue formula — no iterative/library
  eigensolver needed): each eigenvalue `λᵢ` gives one axis length via
  `axis² = -det(full 3×3 quadratic form) / (det(2×2 form) · λᵢ)`, and its
  eigenvector gives that axis's direction. The larger axis is reported
  as the semi-major axis, and its eigenvector's angle as the rotation.

**Validated against synthetic data** (see Testing Report) for a
rotated ellipse, a near-circular ellipse, and axis-aligned horizontal/
vertical ellipses, with center, semi-axes and rotation all recovered
correctly (within floating-point tolerance) in every case.

**Invalid-input handling:** mirrors Problem 2's circle fit —
`NotEnoughPoints` (fewer than 5, the minimum to determine 5 unknowns),
`DegenerateFit` (singular system — collinear/repeated points),
`NotAnEllipse` (fitted conic is a hyperbola/parabola for this point
set), and `InvalidResult` (defensive non-finite/non-positive check).
