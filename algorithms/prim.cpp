#include "prim.h"

QStringList Prim::pseudocode() const
{
    return {
        "prim(grid):",
        "  fill the grid with walls; open start",
        "  frontier = closed cells 2 steps from start",
        "  while frontier is not empty:",
        "    cell = take a random cell from frontier",
        "    link = a random open cell 2 steps away",
        "    open the wall between them, open cell",
        "    add its closed cells 2 steps away to frontier",
    };
}

void Prim::resetState()
{
    placeMarkersInCorners();
    grid->fill(Grid::Cell::Wall);
    inMaze.fill(0, grid->cellCount());
    inFrontier.fill(0, grid->cellCount());
    frontier.clear();
    inMaze[grid->start()] = 1;
    addFrontierAround(grid->start());
    line = 2;
}

void Prim::addFrontierAround(int cell)
{
    int n[4];
    const int count = mazeNeighbors(cell, n);
    for (int i = 0; i < count; ++i)
        if (!inMaze[n[i]] && !inFrontier[n[i]]) {
            inFrontier[n[i]] = 1;
            frontier.append(n[i]);
            setMark(n[i], Frontier);
        }
}

bool Prim::doStep()
{
    if (frontier.isEmpty()) {
        current = -1;
        return true;
    }
    const int pick = rng.bounded(int(frontier.size()));
    const int cell = frontier[pick];
    frontier[pick] = frontier.last();
    frontier.removeLast();

    int n[4];
    const int count = mazeNeighbors(cell, n);
    int links[4];
    int linkCount = 0;
    for (int i = 0; i < count; ++i)
        if (inMaze[n[i]]) links[linkCount++] = n[i];
    const int link = links[rng.bounded(linkCount)];

    const int wall = between(cell, link);
    grid->setWall(wall, false);
    grid->setWall(cell, false);
    inMaze[cell] = 1;
    setMark(cell, None);
    addFrontierAround(cell);
    current = cell;
    touched.append(wall);
    line = 6;
    return frontier.isEmpty();
}
