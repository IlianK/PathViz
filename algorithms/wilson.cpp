#include "wilson.h"

#include <algorithm>

QStringList Wilson::pseudocode() const
{
    return {
        "wilson(grid):",
        "  fill with walls; add a random cell to the maze",
        "  while some cells are not in the maze:",
        "    walk = [a random cell outside the maze]",
        "    while the walk hasn't reached the maze:",
        "      step to a random cell 2 steps away",
        "      if it is on the walk already: erase the loop",
        "    carve the walk into the maze",
    };
}

void Wilson::resetState()
{
    placeMarkersInCorners();
    grid->fill(Grid::Cell::Wall);
    inMaze.fill(0, grid->cellCount());
    walkIndex.fill(-1, grid->cellCount());
    walk.clear();
    pending = mazeCells();
    for (int i = pending.size() - 1; i > 0; --i)
        std::swap(pending[i], pending[rng.bounded(i + 1)]);
    nextPending = 1;
    carving = -1;
    cellsLeft = pending.size() - 1;
    if (!pending.isEmpty()) {
        inMaze[pending[0]] = 1;
        grid->setWall(pending[0], false);
    }
    line = 1;
}

void Wilson::startWalk()
{
    while (inMaze[pending[nextPending]]) ++nextPending;
    const int c = pending[nextPending];
    walk = {c};
    walkIndex[c] = 0;
    setMark(c, Frontier);
    current = c;
    line = 3;
}

bool Wilson::doStep()
{
    if (cellsLeft == 0) {
        current = -1;
        return true;
    }
    if (walk.isEmpty()) {
        startWalk();
        return false;
    }

    if (carving >= 0) {
        // Carve one walk cell and the passage to the next
        const int c = walk[carving];
        const int link = between(c, walk[carving + 1]);
        grid->setWall(c, false);
        grid->setWall(link, false);
        setMark(c, None);
        setMark(link, None);
        inMaze[c] = 1;
        walkIndex[c] = -1;
        --cellsLeft;
        current = c;
        line = 7;
        if (++carving == walk.size() - 1) {
            walk.clear();
            carving = -1;
        }
        return cellsLeft == 0;
    }

    int n[4];
    const int count = mazeNeighbors(walk.last(), n);
    const int next = n[rng.bounded(count)];
    const int link = between(walk.last(), next);
    current = next;
    touched.append(link);
    if (walkIndex[next] >= 0) {
        // Back on its own trail: drop the loop
        const int keep = walkIndex[next] + 1;
        for (int i = walk.size() - 1; i >= keep; --i) {
            setMark(walk[i], None);
            setMark(between(walk[i - 1], walk[i]), None);
            walkIndex[walk[i]] = -1;
        }
        walk.resize(keep);
        line = 6;
        return false;
    }
    setMark(link, Frontier);
    walk.append(next);
    line = 5;
    if (inMaze[next]) {
        carving = 0;   // reached the maze: carve the walk next
    } else {
        walkIndex[next] = walk.size() - 1;
        setMark(next, Frontier);
    }
    return false;
}
