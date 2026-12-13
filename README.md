# Articulus – Software Engineer (C++) Assignment

**Candidate submission.** Two mandatory problems (Circle Rasterization, Best-Fit
Circle) plus the optional extra-credit Best-Fit Ellipse, built on top of the
company-supplied GLUT/OpenGL `Canvas` framework.

## Development environment

- **Primary/intended target:** Windows, Visual Studio 2013+ (the supplied
  `Assignment.sln`/`Assignment.vcxproj` template, `glut.h` + `glut32.lib`/
  `glut32.dll`).
- **Also verified on Linux**, using the system FreeGLUT + OpenGL (Mesa)
  instead of `glut32.lib`. Both problems were actually built and run
  end-to-end on Linux (Ubuntu 24.04, GCC 13, FreeGLUT 3.4) during
  development, driving the real mouse/keyboard event handlers and
  capturing the live rendered window — see *Deliverable 6: Screenshots*
  below and the Testing Report. This cross-platform verification is why
  I'm confident the algorithms are correct, not just "it compiles."

### Build instructions

**Windows / Visual Studio:**
1. Open `Articulus_Cpp_Assignment.sln`.
2. Make sure a Windows SDK + v120 (or newer, retarget if prompted)
   toolset is installed.
3. Build `Problem1_CircleRasterization` and/or `Problem2_BestFitCircle`
   (Release or Debug, Win32).
4. Run. Each project copies/keeps its own `glut32.dll` next to the
   project; if Visual Studio does not place it next to the built `.exe`
   automatically, copy `glut32.dll` into the output folder (same folder
   as the `.exe`) before running.

**Linux / macOS (CMake, FreeGLUT):**
```bash
sudo apt install freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev   # Debian/Ubuntu
cd Problem1_CircleRasterization && mkdir build && cd build && cmake .. && make && ./problem1
cd Problem2_BestFitCircle     && mkdir build && cd build && cmake .. && make && ./problem2
```

### Run instructions

Both programs open a 400×400 window showing a centered 20×20 grid of
gray points.

## Problem 1 controls — Circle Rasterization

| Input | Action |
|---|---|
| Left-click + drag | Draw a circle: press at the center, drag out to set the radius, release to finalize. |
| Release | Finalizes the circle, rasterizes it against the grid, and draws the thick blue original circle plus the thin red inner/outer circles. |
| Press and drag again | Resets everything (previous circle, highlighted points) and starts a new circle. |
| `ESC` | Quit. |

## Problem 2 controls — Best-Fit Circle (+ extra credit)

| Input | Action |
|---|---|
| Left-click a grid point | Toggle that point's selection (gray ↔ blue). Clicks far from any point are ignored. |
| `G` | Generate and draw the best-fit **circle** (red) through the selected points. |
| `E` | *(extra credit)* Generate and draw the best-fit **ellipse** (red) through the selected points instead. |
| `C` | Clear the grid, the selection, and any fitted circle/ellipse. |
| `ESC` | Quit. |

`G`/`E` print a one-line status (success, or why the fit couldn't be
computed — e.g. "need at least 3 selected points") to the console/
terminal, since the supplied `Canvas` framework has no on-screen text
rendering.

## Algorithm descriptions

See `Documentation/Algorithm_Explanation.md`.

## Known limitations

- The grid is sized once, for the window's initial 400×400 size; if the
  window is resized, the grid does not re-center (a resizable GLUT
  window is a nicety the starter project already had, but re-fitting
  the grid on resize wasn't called for by the assignment and was left
  out to keep the grid/coordinate-mapping code simple).
- The extra-credit ellipse fit uses a linear (non-Fitzgibbon) conic fit
  that fixes the conic's scale (`F = -1`); see
  `Documentation/Algorithm_Explanation.md` for why, and the one edge
  case (a true ellipse passing almost exactly through the fit's
  implicit origin) where this is weaker than a full constrained fit.
  It is not a practical concern for points picked on the on-screen
  grid.
- Status/error messages for Problem 2's `G`/`E`/`C` keys go to the
  console, not the canvas, since `Canvas` has no text-drawing API.

## Repository layout

See the folder structure below (`Documentation/Algorithm_Explanation.md`
and `Documentation/Testing_Report.md` have the write-ups;
`Documentation/Screenshots/` has the captured output).
