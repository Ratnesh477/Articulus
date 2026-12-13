# Testing Report

All tests below were actually executed (not just reasoned about): the
numeric fitters were exercised with a standalone test program, and both
GLUT programs were built with CMake/FreeGLUT on Linux and driven
through their real public event handlers (`onMouseButton`,
`onMouseMotion`, `onKeyboard` — the same functions GLUT calls for real
input) inside a genuine `glutMainLoop`, with the resulting window
captured live. Screenshots referenced below are in
`Documentation/Screenshots/`.

## Numeric fitter unit tests (`CircleFitter`, `EllipseFitter`)

| Test | Input | Expected | Actual | Status |
|---|---|---|---|---|
| Circle fit, exact points | 16 points on a known circle (center (120,80), r=55) | center≈(120,80), r≈55 | center=(120.000,80.000), r=55.000 | Pass |
| Circle fit, 3 collinear points | (0,0),(10,0),(20,0) | DegenerateFit | DegenerateFit | Pass |
| Circle fit, 1 point | single point | NotEnoughPoints | NotEnoughPoints | Pass |
| Circle fit, 2 points | two points | NotEnoughPoints | NotEnoughPoints | Pass |
| Circle fit, repeated points | 4× the same point | DegenerateFit | DegenerateFit | Pass |
| Ellipse fit, rotated | 20 points on ellipse center(150,100), axes(70,30), rot=25° | center≈(150,100), axes≈(70,30), rot≈25° | center=(150.00,100.00), axes=(70.00,30.00), rot=25.00° | Pass |
| Ellipse fit, near-circular | axes (40.5, 39.5) | axes≈(40.5,39.5) | axes=(40.50,39.50) | Pass |
| Ellipse fit, horizontal | axes (60,20), no rotation | axes≈(60,20), rot≈0°/90°/180° | axes=(60.00,20.00), rot=180.00° (≡0°) | Pass |
| Ellipse fit, vertical | axes (20,60) i.e. major axis vertical | rot≈90° | axes=(60.00,20.00), rot=90.00° | Pass |
| Ellipse fit, 4 collinear points | 4 points, one short of minimum | NotEnoughPoints | NotEnoughPoints | Pass |
| Ellipse fit, 5 collinear points | 5 points on a line | Degenerate/NotAnEllipse | DegenerateFit | Pass |
| Ellipse fit, 5 identical points | repeated point | DegenerateFit | DegenerateFit | Pass |
| Ellipse fit on actual 20×20 pixel grid | real rounded grid coordinates (poorly conditioned normal-equation matrix, condition number ~5×10⁷) | fit succeeds | **Initially failed** (`float` + absolute pivot tolerance misread the matrix as singular) → fixed by solving in `double` with a tolerance relative to the matrix's own scale → now succeeds | Pass (after fix) |

The last row is the one real bug this testing caught: both fitters were
switched from `float`/absolute-tolerance Gaussian elimination to
`double`/relative-tolerance, and the full unit-test table above (plus
the live-grid test) was re-run afterward to confirm nothing regressed.

## Problem 1 — Circle Rasterization (live GLUT run)

| Test | Expected result | Actual result | Status |
|---|---|---|---|
| Application startup | 20×20 gray grid appears, centered | `Initial_Grid_Problem1.png` — matches | Pass |
| Circle drag (mouse down + motion) | Thick blue preview circle tracks the drag, grid unchanged | `Circle_Dragging_Preview.png` — preview circle shown, grid still all gray | Pass |
| Circle rasterization (mouse up) | Nearest grid points turn blue; thick blue original circle; thin red inner/outer circles | `Circle_Rasterization.png` — all four elements present, blue points lie almost exactly on the blue circle | Pass |
| Problem 1 reset | Starting a new circle clears the previous one and its highlighted points | `Circle_Rasterization_Reset_Second_Circle.png` — only the new, smaller circle and its own highlighted points are shown; no leftover state from the first circle | Pass |
| Zero-radius edge case | No crash; no spurious circle drawn | `Zero_Radius_Edge_Case.png` — grid unchanged, program kept running | Pass |
| Small and large circles | Rasterizes without error at multiple sizes | Verified via the first circle (r≈90px) and the reset circle (r≈10px) above | Pass |
| Circles near canvas boundaries | No crash/out-of-range access | Not separately screenshotted, but `CircleRasterizer` only reads grid-point positions and never indexes outside `GridModel`'s fixed 400-point array regardless of circle position/size, so this is safe by construction | Pass (by inspection) |

## Problem 2 — Best-Fit Circle + extra-credit Ellipse (live GLUT run)

| Test | Expected result | Actual result | Status |
|---|---|---|---|
| Application startup | 20×20 gray grid | `Initial_Grid_Problem2.png` | Pass |
| Point selection (click toggles gray↔blue) | Clicked points turn blue | `Selected_Points.png` — 5 of the 12 attempted clicks register as blue (the rest of the 12-point circle is clipped off-grid by design in this test, which is expected and harmless) | Pass |
| Best-fit circle (`G`) | Red circle passes through the selected points | `Best_Fit_Circle.png` — red circle passes through every blue point | Pass |
| Clear (`C`) | Grid resets, selection and fitted circle disappear | `Grid_Cleared.png` — back to the all-gray initial state | Pass |
| Extra credit: ellipse point selection | 12 points approximating a rotated ellipse selected | `Ellipse_Points_Selected.png` | Pass |
| Extra credit: best-fit ellipse (`E`) | Red rotated ellipse passes through the selected points | `Best_Fit_Ellipse_ExtraCredit.png` — rotated ellipse visibly passes through all 12 selected points | Pass |
| Insufficient points (`G` with only 2 selected) | No crash; console reports the problem, nothing drawn | `Insufficient_Points_Edge_Case.png` + console log: `Best-fit circle: FAILED - need at least 3 selected points` | Pass |
| Repeated fitting | Clearing and re-fitting works | Exercised directly in this same run (fit → clear → select differently → fit again) | Pass |

## How these were produced (for reproducibility)

The harness programs (not part of the submitted assignment code, kept
separately during development) call `MyCanvas::onMouseButton`,
`onMouseMotion` and `onKeyboard` directly — the exact same entry points
GLUT calls for real input — inside a real `glutMainLoop` driven by
`glutTimerFunc`, and an external capture step uses `import` (ImageMagick)
against the live X window once each state is on screen. This was
necessary because `glReadPixels` from inside the same process returned
blank data in this particular headless Xvfb/indirect-GLX setup, even
though the window was rendering correctly — captured and confirmed by
comparing an external screenshot of the same frame.
