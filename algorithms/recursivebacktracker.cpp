#include "recursivebacktracker.h"

QStringList RecursiveBacktracker::pseudocode() const
{
    return {
        "recursiveBacktracker(grid):",
        "  fill the grid with walls",
        "  open start; stack = [start]",
        "  while stack is not empty:",
        "    cell = stack.top()",
        "    if cell has unvisited cells 2 steps away:",
        "      next = random unvisited one of them",
        "      open the wall between cell and next",
        "      open next; stack.push(next)",
        "    else:",
        "      stack.pop()   // dead end: back up",
    };
}

void RecursiveBacktracker::open(int cell)
{
    grid->setWall(cell, false);
    visited[cell] = 1;
}

void RecursiveBacktracker::resetState()
{
    placeMarkersInCorners();
    grid->fill(Grid::Cell::Wall);
    visited.fill(0, grid->cellCount());
    stack.clear();
    open(grid->start());
    stack.append(grid->start());
    setMark(grid->start(), Frontier);
    line = 2;
}

bool RecursiveBacktracker::doStep()
{
    if (stack.isEmpty()) {
        current = -1;
        return true;
    }
    const int cell = stack.last();
    current = cell;

    int neighbors[4];
    const int count = mazeNeighbors(cell, neighbors);
    int options[4];
    int unvisited = 0;
    for (int i = 0; i < count; ++i)
        if (!visited[neighbors[i]])
            options[unvisited++] = neighbors[i];

    if (unvisited == 0) {
        stack.removeLast();
        setMark(cell, None);
        line = 10;
        if (stack.isEmpty()) {
            current = -1;
            return true;
        }
        setMark(between(cell, stack.last()), None);   // the passage back leaves the stack too
        return false;
    }

    const int next = options[rng.bounded(unvisited)];
    const int wall = between(cell, next);
    open(wall);
    open(next);
    setMark(wall, Frontier);
    setMark(next, Frontier);
    stack.append(next);
    touched.append(wall);
    current = next;
    line = 8;
    return false;
}
