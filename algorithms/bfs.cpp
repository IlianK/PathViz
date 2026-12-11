#include "bfs.h"

QStringList BreadthFirstSearch::pseudocode() const
{
    return {
        "bfs(start, goal):",
        "  queue = [start]; seen = {start}",
        "  while queue is not empty:",
        "    cell = queue.popFront()",
        "    if cell == goal: return path(cell)",
        "    for each free neighbor n of cell:",
        "      if n not in seen:",
        "        seen.add(n); parent[n] = cell",
        "        queue.pushBack(n)",
        "  return none   // unreachable",
    };
}

void BreadthFirstSearch::resetState()
{
    Pathfinder::resetState();
    phase = Phase::Init;
    queue.clear();
    queue.reserve(grid->cellCount());
    head = 0;
    seen.fill(0, grid->cellCount());
    cell = -1;
    neighborCount = 0;
    next = 0;
}

Pathfinder::Search BreadthFirstSearch::searchStep()
{
    switch (phase) {
    case Phase::Init:
        queue.append(grid->start());
        seen[grid->start()] = 1;
        setMark(grid->start(), Frontier);
        current = grid->start();
        line = 1;
        phase = Phase::Pop;
        return Search::Running;

    case Phase::Pop:
        if (head == queue.size()) {
            current = -1;
            line = 9;
            return Search::NoPath;
        }
        cell = queue[head++];
        expand(cell);
        if (cell == grid->goal()) {
            line = 4;
            return Search::Found;
        }
        line = 3;
        neighborCount = grid->neighbors(cell, neighbors);
        next = 0;
        if (neighborCount > 0) phase = Phase::Neighbor;
        return Search::Running;

    case Phase::Neighbor: {
        const int n = neighbors[next++];
        current = cell;
        touched.append(n);
        if (seen[n]) {
            line = 6;
        } else {
            seen[n] = 1;
            parent[n] = cell;
            queue.append(n);
            setMark(n, Frontier);
            line = 8;
        }
        if (next == neighborCount) phase = Phase::Pop;
        return Search::Running;
    }
    }
    return Search::Running;
}
