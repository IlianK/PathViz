# PathViz

A desktop app (Qt Widgets, C++17) that animates pathfinding algorithms step by
step on a grid you can draw on. It generates mazes, shows each algorithm's
pseudocode with the current line highlighted, measures how long each search
really takes, and lets searches race each other on the same grid.

![A* Search on a grid with mud patches, with the pseudocode drawer open](docs/images/single-view.png)

## Features

- Six searches, animated one small step at a time
- Eight ready-made layouts: empty, scattered walls, mud patches and five maze generators
- Draw walls and mud, and drag the start and goal anywhere
- Mud can be crossed, but costs 5 moves to enter, so cheapest and shortest paths differ
- Optional diagonal moves, and three A* heuristics: Manhattan, Euclidean and Octile
- Play, pause, single step and restart, with adjustable speed
- Live counts of explored cells, frontier size, path length and path cost
- Real search time, independent of the animation speed
- Pseudocode drawer that follows the running algorithm line by line
- Optional animated maze generation, with its own pseudocode
- **Race:** two searches side by side
- **Compare all:** every search at once, ranked at the end
- Runs on Qt 5.15 and Qt 6, on Linux with X11 or Wayland

## Algorithms

| Search | Guarantees |
|---|---|
| **Breadth-First Search** | Fewest moves; ignores mud |
| **Bidirectional BFS** | Fewest moves, searching from both ends; ignores mud |
| **Depth-First Search** | Finds a path, usually a long one |
| **Dijkstra** | Cheapest path |
| **A\* Search** | Cheapest path, if the heuristic never overestimates; explores far less |
| **Greedy Best-First** | Heads straight for the goal; fast, but the path is not always the cheapest |

Mazes are built with **Recursive Backtracker**, **Prim**, **Kruskal**,
**Recursive Division** and **Wilson**. All of them make perfect mazes: exactly
one path between any two cells.

## Build and run

Requires CMake and Qt 5.15 or Qt 6 (Widgets); tested with Qt 5.15 and Qt 6.4.
CMake uses Qt 6 when it is installed, otherwise Qt 5. On Ubuntu / Pop!_OS,
install one of:

```bash
sudo apt install cmake g++ qt6-base-dev
```

```bash
sudo apt install cmake g++ qtbase5-dev
```

Then build and run:

```bash
cmake -S . -B build/Release -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release -j
./build/Release/PathViz
```

Or open `CMakeLists.txt` in Qt Creator.

On a Wayland desktop the Qt 5 build runs through XWayland, which avoids
harmless but noisy Qt warnings. Use `./build/Release/PathViz -platform wayland`
to run natively.

## Using it

### The grid

Pick a **layout** in the toolbar: it is generated right away, and **Generate**
makes a new one of the same kind. Scattered walls and mud patches always leave
the goal reachable. The **size** dropdown offers 25 × 15, 51 × 31 and
101 × 61 cells.

Drag on the grid to draw. **Draw** in the sidebar chooses walls or mud; a
stroke that starts on a cell of that kind erases instead. Drag the green start
or the purple goal to move them. **Clear** removes all walls and mud.

### Searching

1. Pick a search in the sidebar.
2. Use the toolbar:

| Control | What it does |
|---|---|
| **Play** / **Pause** | Start or stop the animation |
| **Step** | Perform exactly one step |
| **Restart** | Search the same grid again from the start |
| **Speed** | Animation speed, from 5 to 20,000 steps per second |

Light blue cells are the frontier (found, not explored yet), dark blue cells
are explored, and the yellow line is the path found. The red cell is the one
the latest step worked on, and red outlines mark the neighbours it looked at.
The stats row shows the path in moves, plus its cost when that differs.

### Options

- **Diagonal moves:** also move diagonally, at a cost of √2. A diagonal move
  can't squeeze between two walls. Turning it on switches the heuristic to
  Octile, which matches diagonal moves.
- **Heuristic:** how A* and Greedy Best-First estimate the distance to the
  goal. With diagonal moves, Manhattan overestimates, so A* may then miss the
  cheapest path.
- **Animate mazes:** build mazes step by step, with the generator's
  pseudocode, instead of instantly. Press **Generate** to watch one again.

### Search time

The real time the search needs on the current grid, measured at full speed
without drawing (median of several runs). It does not depend on the Speed
slider and is re-measured whenever the grid, search or heuristic changes.
After 0.5 seconds the measurement stops and shows "> 0.5 s".

### Pseudocode

The **Pseudocode** tab on the right edge slides a drawer over the grid; the
grid moves aside, so no cells are hidden. It highlights the line the latest
step executed; use **Step** or a low speed to follow along.

### Race and Compare all

**Race** shows two searches side by side on the grid on screen, each picked
from its lane's dropdown. **Compare all** runs all six at once in a 3 × 2 grid.
Click the button again to return to the single view. The toolbar controls
apply to every lane; draw on the grid in the single view.

![Compare all after a race: every search ranked by explored cells](docs/images/compare-all.png)

One shared clock gives every lane the same number of steps per frame, so the
lane that finishes first needed the fewest steps. When all lanes are done they
are ranked, and the status bar shows the result. **Winner by** chooses the
ranking, lower is better: **Explored cells** (default), **Path cost** or
**Search time**. Changing it re-ranks a finished race. Badges show how far
behind each lane is, e.g. `+56%`.

## Tests

```bash
ctest --test-dir build/Release --output-on-failure
```

Runs every search on every layout, with and without diagonal moves, and with
every heuristic. Checks that each path is legal, that BFS and Bidirectional
BFS find the fewest moves, and that Dijkstra and A* (with a heuristic that
never overestimates) find the cheapest path. Also checks unreachable goals,
that every maze generator makes a perfect maze, that layouts are reachable and
repeatable, and the search timer.

## Project layout

| Path | Contents |
|---|---|
| `algorithms/` | One class per search and maze generator, plus `AlgorithmRegistry` |
| `grid.*` | Cells, start and goal, neighbours and move costs |
| `layouts.*` | Ready-made layouts: scattered walls, mud patches and mazes |
| `gridview.*` | Grid drawing, editing, animation timing and stats |
| `raceview.*` | Race and Compare all lanes, shared race clock and ranking |
| `searchtimer.*` | Measurement of the real search time |
| `codeview.*`, `codedrawer.*` | Pseudocode panel and its sliding drawer |
| `mainwindow.*` | Toolbar, sidebar and switching between views |
| `tests/` | Qt Test suite run by ctest |
| `docs/images/` | Screenshots used in this README |

## Adding a search

1. Subclass `Pathfinder` (`algorithms/gridalgorithm.h`), or `BestFirstSearch`
   for a search driven by a priority queue. Implement `searchStep()`,
   `foundLine()` and `pseudocode()`. One call to `searchStep()` does one small
   piece of work, sets `line` to the pseudocode line it executed, calls
   `expand()` for each cell it explores and records in `parent` how it reached
   each cell. The base class traces the path.
2. Register it with a key and display name in
   `algorithms/algorithmregistry.cpp`, e.g.
   `entry<AStar>("AStar", "A* Search")`, and add the files to `CORE_SOURCES` in
   `CMakeLists.txt`. The tests and the Race dropdowns pick it up automatically.
3. Add its key to `kUninformed` or `kInformed` in `mainwindow.cpp` for a
   sidebar button, and to `kGridKeys` in `raceview.cpp` to include it in
   **Compare all**.

## License

PathViz is free software, licensed under the
[GNU General Public License v3.0](LICENSE). You may use, change and share it;
if you distribute a program based on it, that program must also be released
under the GPLv3 with its source code.
