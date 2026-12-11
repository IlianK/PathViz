#include "recursivedivision.h"

QStringList RecursiveDivision::pseudocode() const
{
    return {
        "recursiveDivision(chamber):",
        "  if chamber is one cell thin: return",
        "  pick a wall across it (across the long side)",
        "  build the wall, leaving one random gap",
        "  recursiveDivision(one side)",
        "  recursiveDivision(other side)",
    };
}

void RecursiveDivision::resetState()
{
    placeMarkersInCorners();
    grid->fill(Grid::Cell::Open);
    auto lastOdd = [](int n) { return qMax(1, (n - 2) % 2 == 1 ? n - 2 : n - 3); };
    const int x1 = lastOdd(grid->width());
    const int y1 = lastOdd(grid->height());
    for (int y = 0; y < grid->height(); ++y)
        for (int x = 0; x < grid->width(); ++x)
            if (x < 1 || y < 1 || x > x1 || y > y1)
                grid->setWall(grid->index(x, y), true);   // the border
    chambers = {{1, 1, x1, y1}};
    wallCells.clear();
    nextWallCell = 0;
}

bool RecursiveDivision::doStep()
{
    if (nextWallCell < wallCells.size()) {
        current = wallCells[nextWallCell++];
        grid->setWall(current, true);
        line = 3;
        return nextWallCell == wallCells.size() && chambers.isEmpty();
    }
    if (chambers.isEmpty()) {
        current = -1;
        return true;
    }

    const Chamber c = chambers.takeLast();
    current = -1;
    if (c.x0 == c.x1 || c.y0 == c.y1) {
        line = 1;
        return chambers.isEmpty();
    }

    // Walls go on even coordinates, gaps on odd ones, so every cell stays reachable
    const int w = c.x1 - c.x0;
    const int h = c.y1 - c.y0;
    const bool vertical = w > h || (w == h && rng.bounded(2) == 0);
    wallCells.clear();
    nextWallCell = 0;
    if (vertical) {
        const int wx = c.x0 + 1 + 2 * rng.bounded(w / 2);
        const int gap = c.y0 + 2 * rng.bounded(h / 2 + 1);
        for (int y = c.y0; y <= c.y1; ++y)
            if (y != gap) wallCells << grid->index(wx, y);
        chambers << Chamber{wx + 1, c.y0, c.x1, c.y1} << Chamber{c.x0, c.y0, wx - 1, c.y1};
    } else {
        const int wy = c.y0 + 1 + 2 * rng.bounded(h / 2);
        const int gap = c.x0 + 2 * rng.bounded(w / 2 + 1);
        for (int x = c.x0; x <= c.x1; ++x)
            if (x != gap) wallCells << grid->index(x, wy);
        chambers << Chamber{c.x0, wy + 1, c.x1, c.y1} << Chamber{c.x0, c.y0, c.x1, wy - 1};
    }
    line = 2;
    return false;
}
